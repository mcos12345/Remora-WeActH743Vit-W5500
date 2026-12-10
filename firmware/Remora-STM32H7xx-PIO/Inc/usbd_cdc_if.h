#ifndef USBD_CDC_IF_H
#define USBD_CDC_IF_H

#ifdef __cplusplus
extern "C" {
#endif

#include "usbd_cdc.h"

extern USBD_HandleTypeDef hUsbDeviceFS;

/* Initialise la pile USB et démarre l'énumération (port série virtuel) */
void USB_Device_Init(void);

/* 1 si le PC a ouvert le port série (DTR actif) et que l'USB est configuré */
uint8_t CDC_IsHostReady(void);

/* 1 si une émission est encore en cours */
uint8_t CDC_TxBusy(void);

/* Émission non bloquante : USBD_OK (0) ou USBD_BUSY (1).
 * Le tampon doit rester valide jusqu'à la fin de l'émission. */
uint8_t CDC_Transmit_FS(uint8_t *Buf, uint16_t Len);

#ifdef __cplusplus
}
#endif

#endif /* USBD_CDC_IF_H */
