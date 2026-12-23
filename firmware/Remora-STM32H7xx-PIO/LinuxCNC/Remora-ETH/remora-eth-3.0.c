/********************************************************************
* Description:  remora-eth-3.0.c
*               LinuxCNC HAL realtime component providing Ethernet UDP
*               communication to a Remora STM32H7 + W5500 board.
*
* Author: Scott Alford (adapted for 64-byte STM32H7 data.h + fixes)
* License: GPL Version 2
********************************************************************/

#include "rtapi.h"          /* RTAPI realtime OS API */
#include "rtapi_app.h"      /* RTAPI realtime module decls */
#include "hal.h"            /* HAL public API decls */

#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <errno.h>
#include <sys/mman.h>
#include <unistd.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>

#include <math.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <netinet/in.h>

#include "remora-eth-3.0.h"

#define MODNAME "remora-eth-3.0"
#define PREFIX "remora"

MODULE_AUTHOR("Scott Alford AKA scotta");
MODULE_DESCRIPTION("Driver for Remora Ethernet capable control board (STM32H7/W5500)");
MODULE_LICENSE("GPL v2");

/***********************************************************************
*                STRUCTURES AND GLOBAL VARIABLES                       *
************************************************************************/

typedef struct {
    hal_bit_t       *enable;
    hal_bit_t       *reset;
    hal_bit_t       *PRUreset;
    bool            resetOld;
    hal_bit_t       *status;
    hal_bit_t       *stepperEnable[JOINTS];
    int             pos_mode[JOINTS];
    hal_float_t     *pos_cmd[JOINTS];           // pin: position command (position units)
    hal_float_t     *vel_cmd[JOINTS];           // pin: velocity command (position units/sec)
    hal_float_t     *pos_fb[JOINTS];            // pin: position feedback (position units)
    hal_s32_t       *count[JOINTS];             // pin: position feedback (raw counts)
    hal_float_t     pos_scale[JOINTS];          // param: steps per position unit
    float           freq[JOINTS];               // param: frequency command sent to PRU
    hal_float_t     *freq_cmd[JOINTS];          // pin: frequency command monitoring
    hal_float_t     maxvel[JOINTS];             // param: max velocity, (pos units/sec)
    hal_float_t     maxaccel[JOINTS];           // param: max accel (pos units/sec^2)
    hal_float_t     *pgain[JOINTS];
    hal_float_t     *ff1gain[JOINTS];
    hal_float_t     *deadband[JOINTS];
    float           old_pos_cmd[JOINTS];        // previous position command (counts)
    float           old_pos_cmd_raw[JOINTS];    // previous position command (counts)
    float           old_scale[JOINTS];          // stored scale value
    float           scale_recip[JOINTS];        // reciprocal value used for scaling
    float           prev_cmd[JOINTS];
    float           cmd_d[JOINTS];              // command derivative
    hal_float_t     *setPoint[VARIABLES];
    hal_float_t     *processVariable[VARIABLES];
    hal_bit_t       *outputs[DIGITAL_OUTPUTS];
    hal_bit_t       *inputs[DIGITAL_INPUTS * 2];
} data_t;

static data_t *data;

#pragma pack(push, 1)

/* Exact binary match to STM32H7 Remora rxData_t (64 bytes) */
typedef union
{
    struct
    {
        uint8_t txBuffer[BUFFER_SIZE];
    };
    struct
    {
        int32_t  header;
        int32_t  jointFreqCmd[JOINTS];
        float    setPoint[VARIABLES];
        uint8_t  jointEnable;
        uint16_t outputs;
        uint8_t  spare0;
    };
} txData_t;

/* Exact binary match to STM32H7 Remora txData_t (64 bytes) */
typedef union
{
    struct
    {
        uint8_t rxBuffer[BUFFER_SIZE];
    };
    struct
    {
        int32_t  header;
        int32_t  jointFeedback[JOINTS];
        float    processVariable[VARIABLES];
        uint16_t inputs;
        uint16_t spare0;
    };
} rxData_t;

#pragma pack(pop)

_Static_assert(sizeof(txData_t) == BUFFER_SIZE, "txData_t must be 64 bytes");
_Static_assert(sizeof(rxData_t) == BUFFER_SIZE, "rxData_t must be 64 bytes");

static txData_t txData;
static rxData_t rxData;

/* other globals */
static int          comp_id;                    // component ID
static const char   *modname = MODNAME;
static const char   *prefix = PREFIX;
static long         old_dtns;                   // update_freq period in nsec
static double       dt;                         // update_freq period in seconds
static double       recip_dt;                   // reciprocal of period

static int32_t      count[JOINTS] = { 0 };
static int32_t      old_count[JOINTS] = { 0 };
static int32_t      filter_count[JOINTS] = { 0 };
static int32_t      accum_diff = 0;

typedef enum CONTROL { POSITION, VELOCITY, INVALID } CONTROL;
char *ctrl_type[JOINTS] = { "p" };
RTAPI_MP_ARRAY_STRING(ctrl_type, JOINTS, "control type (pos or vel)");

int PRU_base_freq = -1;
RTAPI_MP_INT(PRU_base_freq, "PRU base thread frequency");

int recv_timeout_us = 1500;
RTAPI_MP_INT(recv_timeout_us, "UDP receive timeout per transfer in microseconds (default 1500)");

#define DST_PORT 27181
#define SRC_PORT 27181
#define SEND_TIMEOUT_US 10
#define RECV_TIMEOUT_US 10
#define READ_PCK_DELAY_NS 10000
#define MIN_RECV_TIMEOUT_US 100
#define MAX_RECV_TIMEOUT_US 50000

static int udpSocket = -1;
static int errCount = 0;
struct sockaddr_in dstAddr, srcAddr;
static const char *dstAddress = "10.10.10.10";

/***********************************************************************
*                  LOCAL FUNCTION DECLARATIONS                         *
************************************************************************/

static int UDP_init(void);
static void update_freq(void *arg, long period);
static void pru_write(void *arg, long period);
static void pru_read(void *arg, long period);
static bool pru_transfer(int txSize, int rxSize);
static CONTROL parse_ctrl_type(const char *ctrl);

/***********************************************************************
*                       INIT AND EXIT CODE                             *
************************************************************************/

int rtapi_app_main(void)
{
    char name[HAL_NAME_LEN + 1];
    int n, retval;

    for (n = 0; n < JOINTS; n++) {
        if (parse_ctrl_type(ctrl_type[n]) == INVALID) {
            rtapi_print_msg(RTAPI_MSG_ERR,
                    "STEPGEN: ERROR: bad control type '%s' for axis %i (must be 'p' or 'v')\n",
                    ctrl_type[n], n);
            return -1;
        }
    }

    if (PRU_base_freq != -1) {
        if ((PRU_base_freq < 40000) || (PRU_base_freq > 500000)) {
            rtapi_print_msg(RTAPI_MSG_ERR, "ERROR: PRU base frequency incorrect\n");
            return -1;
        }
    } else {
        PRU_base_freq = PRU_BASEFREQ;
    }

    comp_id = hal_init(modname);
    if (comp_id < 0) {
        rtapi_print_msg(RTAPI_MSG_ERR, "%s ERROR: hal_init() failed\n", modname);
        return -1;
    }

    data = hal_malloc(sizeof(data_t));
    if (data == NULL) {
        rtapi_print_msg(RTAPI_MSG_ERR, "%s: ERROR: hal_malloc() failed\n", modname);
        hal_exit(comp_id);
        return -1;
    }

    if (UDP_init() < 0) {
        rtapi_print_msg(RTAPI_MSG_ERR, "Error: The board is unreachable\n");
        hal_exit(comp_id);
        return -1;
    }

    retval = hal_pin_bit_newf(HAL_IN, &(data->enable), comp_id, "%s.enable", prefix);
    if (retval != 0) goto error;

    retval = hal_pin_bit_newf(HAL_IN, &(data->reset), comp_id, "%s.reset", prefix);
    if (retval != 0) goto error;

    retval = hal_pin_bit_newf(HAL_OUT, &(data->status), comp_id, "%s.status", prefix);
    if (retval != 0) goto error;

    for (n = 0; n < JOINTS; n++) {
        data->pos_mode[n] = (parse_ctrl_type(ctrl_type[n]) == POSITION);

        retval = hal_pin_bit_newf(HAL_IN, &(data->stepperEnable[n]), comp_id, "%s.joint.%01d.enable", prefix, n);
        if (retval != 0) goto error;

        retval = hal_pin_float_newf(HAL_IN, &(data->pos_cmd[n]), comp_id, "%s.joint.%01d.pos-cmd", prefix, n);
        if (retval < 0) goto error;
        *(data->pos_cmd[n]) = 0.0;

        if (data->pos_mode[n] == 0) {
            retval = hal_pin_float_newf(HAL_IN, &(data->vel_cmd[n]), comp_id, "%s.joint.%01d.vel-cmd", prefix, n);
            if (retval < 0) goto error;
            *(data->vel_cmd[n]) = 0.0;
        }

        retval = hal_pin_float_newf(HAL_OUT, &(data->freq_cmd[n]), comp_id, "%s.joint.%01d.freq-cmd", prefix, n);
        if (retval < 0) goto error;
        *(data->freq_cmd[n]) = 0.0;

        retval = hal_pin_float_newf(HAL_OUT, &(data->pos_fb[n]), comp_id, "%s.joint.%01d.pos-fb", prefix, n);
        if (retval < 0) goto error;
        *(data->pos_fb[n]) = 0.0;

        retval = hal_param_float_newf(HAL_RW, &(data->pos_scale[n]), comp_id, "%s.joint.%01d.scale", prefix, n);
        if (retval < 0) goto error;
        data->pos_scale[n] = 1.0;

        retval = hal_pin_s32_newf(HAL_OUT, &(data->count[n]), comp_id, "%s.joint.%01d.counts", prefix, n);
        if (retval < 0) goto error;
        *(data->count[n]) = 0;

        retval = hal_pin_float_newf(HAL_IN, &(data->pgain[n]), comp_id, "%s.joint.%01d.pgain", prefix, n);
        if (retval < 0) goto error;
        *(data->pgain[n]) = 0.0;

        retval = hal_pin_float_newf(HAL_IN, &(data->ff1gain[n]), comp_id, "%s.joint.%01d.ff1gain", prefix, n);
        if (retval < 0) goto error;
        *(data->ff1gain[n]) = 0.0;

        retval = hal_pin_float_newf(HAL_IN, &(data->deadband[n]), comp_id, "%s.joint.%01d.deadband", prefix, n);
        if (retval < 0) goto error;
        *(data->deadband[n]) = 0.0;

        retval = hal_param_float_newf(HAL_RW, &(data->maxaccel[n]), comp_id, "%s.joint.%01d.maxaccel", prefix, n);
        if (retval < 0) goto error;
        data->maxaccel[n] = 1.0;
    }

    for (n = 0; n < VARIABLES; n++) {
        retval = hal_pin_float_newf(HAL_IN, &(data->setPoint[n]), comp_id, "%s.SP.%01d", prefix, n);
        if (retval < 0) goto error;
        *(data->setPoint[n]) = 0.0;

        retval = hal_pin_float_newf(HAL_OUT, &(data->processVariable[n]), comp_id, "%s.PV.%01d", prefix, n);
        if (retval < 0) goto error;
        *(data->processVariable[n]) = 0.0;
    }

    for (n = 0; n < DIGITAL_OUTPUTS; n++) {
        retval = hal_pin_bit_newf(HAL_IN, &(data->outputs[n]), comp_id, "%s.output.%02d", prefix, n);
        if (retval != 0) goto error;
        *(data->outputs[n]) = 0;
    }

    for (n = 0; n < DIGITAL_INPUTS; n++) {
        retval = hal_pin_bit_newf(HAL_OUT, &(data->inputs[n]), comp_id, "%s.input.%02d", prefix, n);
        if (retval != 0) goto error;
        *(data->inputs[n]) = 0;

        retval = hal_pin_bit_newf(HAL_OUT, &(data->inputs[n + DIGITAL_INPUTS]), comp_id, "%s.input.%02d.not", prefix, n);
        if (retval != 0) goto error;
        *(data->inputs[n + DIGITAL_INPUTS]) = 1;
    }

error:
    if (retval < 0) {
        rtapi_print_msg(RTAPI_MSG_ERR, "%s: ERROR: pin export failed with err=%i\n", modname, retval);
        if (udpSocket >= 0) close(udpSocket);
        hal_exit(comp_id);
        return -1;
    }

    rtapi_snprintf(name, sizeof(name), "%s.update-freq", prefix);
    retval = hal_export_funct(name, update_freq, data, 1, 0, comp_id);
    if (retval < 0) {
        rtapi_print_msg(RTAPI_MSG_ERR, "%s: ERROR: update function export failed\n", modname);
        hal_exit(comp_id);
        return -1;
    }

    rtapi_snprintf(name, sizeof(name), "%s.write", prefix);
    retval = hal_export_funct(name, pru_write, data, 1, 0, comp_id);
    if (retval < 0) {
        rtapi_print_msg(RTAPI_MSG_ERR, "%s: ERROR: write function export failed\n", modname);
        hal_exit(comp_id);
        return -1;
    }

    rtapi_snprintf(name, sizeof(name), "%s.read", prefix);
    retval = hal_export_funct(name, pru_read, data, 1, 0, comp_id);
    if (retval < 0) {
        rtapi_print_msg(RTAPI_MSG_ERR, "%s: ERROR: read function export failed\n", modname);
        hal_exit(comp_id);
        return -1;
    }

    rtapi_print_msg(RTAPI_MSG_INFO, "%s: installed driver\n", modname);
    hal_ready(comp_id);
    return 0;
}

void rtapi_app_exit(void)
{
    if (udpSocket >= 0) {
        int ret = shutdown(udpSocket, SHUT_RDWR);
        if (ret < 0) {
            rtapi_print("ERROR: can't shutdown socket: %s\n", strerror(errno));
        }
        close(udpSocket);
        udpSocket = -1;
    }
    hal_exit(comp_id);
}

/***********************************************************************
*                   LOCAL FUNCTION DEFINITIONS                         *
************************************************************************/

static int UDP_init(void)
{
    int ret;

    udpSocket = socket(PF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (udpSocket < 0) {
        rtapi_print("ERROR: can't open socket: %s\n", strerror(errno));
        return -errno;
    }

    bzero((char *)&dstAddr, sizeof(dstAddr));
    dstAddr.sin_family = AF_INET;
    dstAddr.sin_addr.s_addr = inet_addr(dstAddress);
    dstAddr.sin_port = htons(DST_PORT);

    bzero((char *)&srcAddr, sizeof(srcAddr));
    srcAddr.sin_family = AF_INET;
    srcAddr.sin_addr.s_addr = htonl(INADDR_ANY);
    srcAddr.sin_port = htons(SRC_PORT);

    ret = bind(udpSocket, (struct sockaddr *)&srcAddr, sizeof(srcAddr));
    if (ret < 0) {
        rtapi_print("ERROR: can't bind: %s\n", strerror(errno));
        close(udpSocket);
        udpSocket = -1;
        return -errno;
    }

    ret = connect(udpSocket, (struct sockaddr *)&dstAddr, sizeof(struct sockaddr_in));
    if (ret < 0) {
        rtapi_print("ERROR: can't connect: %s\n", strerror(errno));
        close(udpSocket);
        udpSocket = -1;
        return -errno;
    }

    struct timeval timeout;
    timeout.tv_sec = 0;
    timeout.tv_usec = RECV_TIMEOUT_US;
    ret = setsockopt(udpSocket, SOL_SOCKET, SO_RCVTIMEO, (char *)&timeout, sizeof(timeout));
    if (ret < 0) {
        rtapi_print("ERROR: can't set receive timeout socket option: %s\n", strerror(errno));
        close(udpSocket);
        udpSocket = -1;
        return -errno;
    }

    timeout.tv_usec = SEND_TIMEOUT_US;
    ret = setsockopt(udpSocket, SOL_SOCKET, SO_SNDTIMEO, (char *)&timeout, sizeof(timeout));
    if (ret < 0) {
        rtapi_print("ERROR: can't set send timeout socket option: %s\n", strerror(errno));
        close(udpSocket);
        udpSocket = -1;
        return -errno;
    }

    return 0;
}

static void update_freq(void *arg, long period)
{
    int i;
    data_t *d = (data_t *)arg;
    double max_ac, vel_cmd, dv, new_vel, max_freq, desired_freq;
    double error, command, feedback;
    float pgain, ff1gain, deadband;

    if (period != old_dtns) {
        old_dtns = period;
        dt = period * 0.000000001;
        recip_dt = 1.0 / dt;
    }

    for (i = 0; i < JOINTS; i++) {
        if (d->pos_scale[i] != d->old_scale[i]) {
            d->old_scale[i] = d->pos_scale[i];
            if ((d->pos_scale[i] < 1e-20) && (d->pos_scale[i] > -1e-20)) {
                d->pos_scale[i] = 1.0;
            }
            d->scale_recip[i] = (1.0 / STEP_MASK) / d->pos_scale[i];
        }

        max_freq = PRU_base_freq;

        if (d->maxvel[i] <= 0.0) {
            d->maxvel[i] = 0.0;
        } else {
            desired_freq = d->maxvel[i] * fabs(d->pos_scale[i]);
            if (desired_freq > max_freq) {
                d->maxvel[i] = max_freq / fabs(d->pos_scale[i]);
            } else {
                max_freq = d->maxvel[i] * fabs(d->pos_scale[i]);
            }
        }

        max_ac = max_freq * recip_dt;

        if (d->maxaccel[i] <= 0.0) {
            d->maxaccel[i] = 0.0;
        } else {
            if ((d->maxaccel[i] * fabs(d->pos_scale[i])) > max_ac) {
                d->maxaccel[i] = max_ac / fabs(d->pos_scale[i]);
            } else {
                max_ac = d->maxaccel[i] * fabs(d->pos_scale[i]);
            }
        }

        if (d->pos_mode[i]) {
            pgain = (*(d->pgain[i]) != 0) ? *(d->pgain[i]) : 1.0f;
            ff1gain = (*(d->ff1gain[i]) != 0) ? *(d->ff1gain[i]) : 1.0f;
            deadband = (*(d->deadband[i]) != 0) ? *(d->deadband[i]) : fabs(1.0 / d->pos_scale[i]);

            command = *(d->pos_cmd[i]);
            feedback = *(d->pos_fb[i]);
            error = command - feedback;

            if (error > deadband) {
                error -= deadband;
            } else if (error < -deadband) {
                error += deadband;
            } else {
                error = 0.0;
            }

            d->cmd_d[i] = (command - d->prev_cmd[i]) * recip_dt;
            d->prev_cmd[i] = command;
            vel_cmd = pgain * error + d->cmd_d[i] * ff1gain;
        } else {
            vel_cmd = *(d->vel_cmd[i]);
        }

        vel_cmd = vel_cmd * d->pos_scale[i];

        if (vel_cmd > max_freq) {
            vel_cmd = max_freq;
        } else if (vel_cmd < -max_freq) {
            vel_cmd = -max_freq;
        }

        dv = max_ac * dt;

        if (vel_cmd > (d->freq[i] + dv)) {
            new_vel = d->freq[i] + dv;
        } else if (vel_cmd < (d->freq[i] - dv)) {
            new_vel = d->freq[i] - dv;
        } else {
            new_vel = vel_cmd;
        }

        /* Bugfix: check stepperEnable for each joint i, not only joint 0 */
        if (*(d->stepperEnable[i]) == 0) {
            new_vel = 0.0;
        }

        d->freq[i] = new_vel;
        *(d->freq_cmd[i]) = d->freq[i];
    }
}

static void pru_read(void *arg, long period)
{
    (void)arg;
    (void)period;
    int i;
    int n = 2;
    int M = 250;

    txData.header = PRU_READ;

    if (*(data->enable)) {
        if ((*(data->reset) && !(data->resetOld)) || *(data->status)) {
            if (!pru_transfer(sizeof(txData.header), BUFFER_SIZE)) {
                data->resetOld = *(data->reset);
                return;
            }

            switch (rxData.header) {
                case PRU_DATA:
                    *(data->status) = 1;

                    for (i = 0; i < JOINTS; i++) {
                        old_count[i] = count[i];
                        count[i] = rxData.jointFeedback[i];
                        accum_diff = count[i] - old_count[i];

                        if (abs(count[i] - old_count[i]) > M && filter_count[i] < n) {
                            ++filter_count[i];
                            count[i] = old_count[i];
                            rtapi_print("Spike filter active[%d][%d]: %d\n", i, filter_count[i], accum_diff);
                        } else {
                            filter_count[i] = 0;
                        }

                        *(data->count[i]) = count[i];
                        *(data->pos_fb[i]) = (double)(count[i]) / data->pos_scale[i];
                    }

                    for (i = 0; i < VARIABLES; i++) {
                        *(data->processVariable[i]) = rxData.processVariable[i];
                    }

                    for (i = 0; i < DIGITAL_INPUTS; i++) {
                        if ((rxData.inputs & (1U << i)) != 0U) {
                            *(data->inputs[i]) = 1;
                            *(data->inputs[i + DIGITAL_INPUTS]) = 0;
                        } else {
                            *(data->inputs[i]) = 0;
                            *(data->inputs[i + DIGITAL_INPUTS]) = 1;
                        }
                    }
                    break;

                case PRU_ACKNOWLEDGE:
                case PRU_ERR:
                    break;

                case PRU_ESTOP:
                    *(data->status) = 0;
                    rtapi_print_msg(RTAPI_MSG_ERR, "An E-stop is active");
                    break;

                default:
                    *(data->status) = 0;
                    rtapi_print("Bad payload = %x\n", rxData.header);
                    break;
            }
        }
    } else {
        *(data->status) = 0;
    }

    data->resetOld = *(data->reset);
}

static void pru_write(void *arg, long period)
{
    (void)arg;
    (void)period;
    int i;

    txData.header = PRU_WRITE;

    for (i = 0; i < JOINTS; i++) {
        txData.jointFreqCmd[i] = data->freq[i];
    }

    for (i = 0; i < JOINTS; i++) {
        if (*(data->stepperEnable[i]) == 1) {
            txData.jointEnable |= (1U << i);
        } else {
            txData.jointEnable &= ~(1U << i);
        }
    }

    for (i = 0; i < VARIABLES; i++) {
        txData.setPoint[i] = *(data->setPoint[i]);
    }

    for (i = 0; i < DIGITAL_OUTPUTS; i++) {
        if (*(data->outputs[i]) == 1) {
            txData.outputs |= (1U << i);
        } else {
            txData.outputs &= ~(1U << i);
        }
    }

    if (*(data->status)) {
        if (!pru_transfer(BUFFER_SIZE, sizeof(rxData.header))) {
            return;
        }

        switch (rxData.header) {
            case PRU_DATA:
            case PRU_ACKNOWLEDGE:
                break;

            case PRU_ERR:
                rtapi_print("Data write error: %x\n", rxData.header);
                break;

            case PRU_ESTOP:
                *(data->status) = 0;
                rtapi_print_msg(RTAPI_MSG_ERR, "An E-stop is active");
                break;

            default:
                *(data->status) = 0;
                rtapi_print("Bad payload = %x\n", rxData.header);
                break;
        }
    }
}

static bool pru_transfer(int txSize, int rxSize)
{
    ssize_t ret;
    long long t1, t2;
    long long timeoutNs;
    int clampedUs = recv_timeout_us;

    if (clampedUs < MIN_RECV_TIMEOUT_US) clampedUs = MIN_RECV_TIMEOUT_US;
    if (clampedUs > MAX_RECV_TIMEOUT_US) clampedUs = MAX_RECV_TIMEOUT_US;
    timeoutNs = (long long)clampedUs * 1000LL;

    ret = send(udpSocket, txData.txBuffer, txSize, MSG_DONTWAIT);
    if (ret != txSize) {
        errCount++;
        if (errCount > 2) {
            *(data->status) = 0;
            rtapi_print("Ethernet SEND ERROR (ret=%zd/%d): %s\n", ret, txSize, strerror(errno));
        }
        return false;
    }

    t1 = rtapi_get_time();
    do {
        ret = recv(udpSocket, rxData.rxBuffer, rxSize, MSG_DONTWAIT);
        if (ret == rxSize) {
            errCount = 0;
            return true;
        }
        if (ret >= 0) {
            /* Short/truncated UDP datagram: reject rather than consuming stale buffer bytes */
            errno = EMSGSIZE;
            break;
        }
        rtapi_delay(READ_PCK_DELAY_NS);
        t2 = rtapi_get_time();
    } while ((t2 - t1) < timeoutNs);

    errCount++;
    if (errCount > 2) {
        *(data->status) = 0;
        rtapi_print("Ethernet RECV ERROR (timeout=%dus, ret=%zd/%d): %s\n",
                    clampedUs, ret, rxSize, strerror(errno));
    }
    return false;
}

static CONTROL parse_ctrl_type(const char *ctrl)
{
    if (!ctrl || !*ctrl || *ctrl == 'p' || *ctrl == 'P') return POSITION;
    if (*ctrl == 'v' || *ctrl == 'V') return VELOCITY;
    return INVALID;
}
