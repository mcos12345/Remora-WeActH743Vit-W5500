#ifndef USB_CDC_LOG_H
#define USB_CDC_LOG_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

/**
 * @brief Initialize USB OTG_FS CDC (PA11/PA12, HSI48+CRS) and the non-blocking log buffer.
 */
void USB_CDC_Init(void);

/**
 * @brief Append a character to the non-blocking ring buffer and boot log.
 *        Never blocks the realtime thread even when the host serial port is closed.
 */
void USB_CDC_PutChar(char c);

/**
 * @brief Non-blocking pump that flushes the boot log and live TX ring buffer over USB CDC.
 *        Call periodically from the main loop / comms::tasks().
 */
void USB_CDC_Poll(void);

/**
 * @brief Freeze boot log recording (after the initialization phase).
 */
void USB_CDC_EndBootLog(void);

#ifdef __cplusplus
}
#endif

#endif /* USB_CDC_LOG_H */
