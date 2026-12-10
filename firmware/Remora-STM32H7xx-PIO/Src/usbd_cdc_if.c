#ifdef USE_USB_CDC

#include "usbd_cdc_if.h"
#include "usbd_desc.h"
#include "usbd_conf.h"

USBD_HandleTypeDef hUsbDeviceFS;

/* Tampon de réception (USB CDC uniquement utilisé pour le diagnostic TX) */
static uint8_t UserRxBufferFS[CDC_DATA_FS_MAX_PACKET_SIZE];

/* État DTR du port série virtuel côté PC */
static volatile uint8_t s_dtr = 0;

/* Paramètres de ligne virtuels */
static uint8_t s_linecoding[7] = { 0x00, 0xC2, 0x01, 0x00,   /* 115200 bauds */
                                   0x00,                     /* 1 bit de stop */
                                   0x00,                     /* pas de parité */
                                   0x08 };                   /* 8 bits */

static int8_t CDC_Init_FS(void)
{
  s_dtr = 0;
  USBD_CDC_SetTxBuffer(&hUsbDeviceFS, NULL, 0);
  USBD_CDC_SetRxBuffer(&hUsbDeviceFS, UserRxBufferFS);
  return (int8_t)USBD_OK;
}

static int8_t CDC_DeInit_FS(void)
{
  s_dtr = 0;
  return (int8_t)USBD_OK;
}

static int8_t CDC_Control_FS(uint8_t cmd, uint8_t *pbuf, uint16_t length)
{
  switch (cmd)
  {
    case CDC_SET_LINE_CODING:
      if (length >= 7U) {
        memcpy(s_linecoding, pbuf, 7);
      }
      break;

    case CDC_GET_LINE_CODING:
      memcpy(pbuf, s_linecoding, 7);
      break;

    case CDC_SET_CONTROL_LINE_STATE:
      /* wValue bit 0 = DTR (terminal ouvert côté PC) */
      if (pbuf != NULL) {
        s_dtr = (uint8_t)(((USBD_SetupReqTypedef *)(void *)pbuf)->wValue & 0x0001U);
      }
      break;

    default:
      break;
  }
  return (int8_t)USBD_OK;
}

static int8_t CDC_Receive_FS(uint8_t *Buf, uint32_t *Len)
{
  (void)Len;
  USBD_CDC_SetRxBuffer(&hUsbDeviceFS, Buf);
  USBD_CDC_ReceivePacket(&hUsbDeviceFS);
  return (int8_t)USBD_OK;
}

static int8_t CDC_TransmitCplt_FS(uint8_t *Buf, uint32_t *Len, uint8_t epnum)
{
  (void)Buf;
  (void)Len;
  (void)epnum;
  return (int8_t)USBD_OK;
}

static USBD_CDC_ItfTypeDef USBD_Interface_fops_FS =
{
  CDC_Init_FS,
  CDC_DeInit_FS,
  CDC_Control_FS,
  CDC_Receive_FS,
  CDC_TransmitCplt_FS
};

/* ------------------------------------------------------------------ */

void USB_Device_Init(void)
{
  /* SysTick (7) > OTG_FS (8), tout en restant sous baseThread(1)..SPI2(6) */
  HAL_NVIC_SetPriority(SysTick_IRQn, 7U, 0U);

  (void)USBD_Init(&hUsbDeviceFS, &FS_Desc, DEVICE_FS);
  (void)USBD_RegisterClass(&hUsbDeviceFS, &USBD_CDC);
  (void)USBD_CDC_RegisterInterface(&hUsbDeviceFS, &USBD_Interface_fops_FS);
  (void)USBD_Start(&hUsbDeviceFS);
}

uint8_t CDC_IsHostReady(void)
{
  return (uint8_t)((hUsbDeviceFS.dev_state == USBD_STATE_CONFIGURED) && (s_dtr != 0U));
}

uint8_t CDC_TxBusy(void)
{
  USBD_CDC_HandleTypeDef *hcdc =
      (USBD_CDC_HandleTypeDef *)hUsbDeviceFS.pClassDataCmsit[hUsbDeviceFS.classId];
  if (hcdc == NULL) {
    return 0U;
  }
  return (uint8_t)(hcdc->TxState != 0U);
}

uint8_t CDC_Transmit_FS(uint8_t *Buf, uint16_t Len)
{
  USBD_CDC_HandleTypeDef *hcdc =
      (USBD_CDC_HandleTypeDef *)hUsbDeviceFS.pClassDataCmsit[hUsbDeviceFS.classId];

  if (hcdc == NULL) {
    return (uint8_t)USBD_FAIL;
  }
  if (hcdc->TxState != 0U) {
    return (uint8_t)USBD_BUSY;
  }
  (void)USBD_CDC_SetTxBuffer(&hUsbDeviceFS, Buf, Len);
  return USBD_CDC_TransmitPacket(&hUsbDeviceFS);
}

#else
typedef int remora_usbd_cdc_if_unused_t;
#endif /* USE_USB_CDC */
