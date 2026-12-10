#ifndef USB_CDC_LOG_H
#define USB_CDC_LOG_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

/**
 * @brief Initialise USB OTG_FS CDC (PA11/PA12, HSI48+CRS) et le journal non bloquant.
 */
void USB_CDC_Init(void);

/**
 * @brief Ajoute un caractère au buffer circulaire non bloquant et au journal de boot.
 *        Ne bloque jamais le thread temps réel même si le port série PC est fermé.
 */
void USB_CDC_PutChar(char c);

/**
 * @brief Pompe de façon non bloquante le journal de boot puis le buffer TX vers USB CDC.
 *        À appeler périodiquement depuis la boucle principale / comms::tasks().
 */
void USB_CDC_Poll(void);

/**
 * @brief Fige l'enregistrement du journal de démarrage (après la phase d'init).
 */
void USB_CDC_EndBootLog(void);

#ifdef __cplusplus
}
#endif

#endif /* USB_CDC_LOG_H */
