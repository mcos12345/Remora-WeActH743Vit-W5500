#ifndef USBD_CDC_IF_H
#define USBD_CDC_IF_H

#ifdef __cplusplus
extern "C" {
#endif

#include "usbd_cdc.h"

extern USBD_HandleTypeDef hUsbDeviceFS;

/* Initialize the USB stack and start enumeration (virtual COM port) */
void USB_Device_Init(void);

/* Returns 1 if the host has opened the serial port (DTR asserted) and USB is configured */
uint8_t CDC_IsHostReady(void);

/* Returns 1 if a USB transmission is currently in progress */
uint8_t CDC_TxBusy(void);

/* Non-blocking transmit: returns USBD_OK (0) or USBD_BUSY (1).
 * The buffer must remain valid until transmission completes. */
uint8_t CDC_Transmit_FS(uint8_t *Buf, uint16_t Len);

#ifdef __cplusplus
}
#endif

#endif /* USBD_CDC_IF_H */
