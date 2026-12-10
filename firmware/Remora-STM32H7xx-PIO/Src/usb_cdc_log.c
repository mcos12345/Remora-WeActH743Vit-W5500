#ifdef USE_USB_CDC

#include "usb_cdc_log.h"
#include "usbd_cdc_if.h"
#include <stdbool.h>
#include <stddef.h>

/* Taille du journal de démarrage rejoué à l'ouverture du terminal (/dev/ttyACM0) */
#define USB_BOOT_LOG_SIZE   4096U

/* Tampon circulaire non bloquant (puissance de 2) pour les logs live */
#define USB_TX_RING_SIZE    2048U
#define USB_TX_RING_MASK    (USB_TX_RING_SIZE - 1U)

/* Envoi strictement inférieur à 64 octets (EP Full Speed MPS) pour éviter tout ZLP */
#define USB_CDC_MAX_CHUNK   63U

static uint8_t  s_boot_log[USB_BOOT_LOG_SIZE];
static uint16_t s_boot_len        = 0U;
static uint16_t s_boot_replay_end = 0U;
static uint16_t s_boot_replay_idx = 0U;
static bool     s_boot_rec        = true;
static bool     s_boot_replaying  = false;

static uint8_t  s_tx_ring[USB_TX_RING_SIZE];
static uint16_t s_ring_head       = 0U;
static uint16_t s_ring_tail       = 0U;

static uint8_t  s_tx_pkt[CDC_DATA_FS_MAX_PACKET_SIZE];
static bool     s_was_ready       = false;
static char     s_prev_char       = '\0';

static void ring_push_byte(uint8_t b)
{
  uint16_t next = (uint16_t)((s_ring_head + 1U) & USB_TX_RING_MASK);
  if (next == s_ring_tail) {
    /* Non bloquant : si plein, on abandonne l'octet le plus ancien */
    s_ring_tail = (uint16_t)((s_ring_tail + 1U) & USB_TX_RING_MASK);
  }
  s_tx_ring[s_ring_head] = b;
  s_ring_head = next;
}

static void enqueue_raw_char(uint8_t b)
{
  if (s_boot_rec && (s_boot_len < USB_BOOT_LOG_SIZE)) {
    s_boot_log[s_boot_len++] = b;
  }
  if (s_was_ready) {
    ring_push_byte(b);
  }
}

void USB_CDC_Init(void)
{
  s_boot_len        = 0U;
  s_boot_replay_end = 0U;
  s_boot_replay_idx = 0U;
  s_boot_rec        = true;
  s_boot_replaying  = false;
  s_ring_head       = 0U;
  s_ring_tail       = 0U;
  s_was_ready       = false;
  s_prev_char       = '\0';

  USB_Device_Init();
}

void USB_CDC_EndBootLog(void)
{
  s_boot_rec = false;
}

void USB_CDC_PutChar(char c)
{
  if ((c == '\n') && (s_prev_char != '\r')) {
    enqueue_raw_char((uint8_t)'\r');
  }
  enqueue_raw_char((uint8_t)c);
  s_prev_char = c;
}

void USB_CDC_Poll(void)
{
  bool ready = (CDC_IsHostReady() != 0U);

  if (ready && !s_was_ready) {
    /* Le PC vient d'ouvrir le port série virtuel (DTR actif) :
     * on rejoue le journal de démarrage capturé sans jamais bloquer. */
    s_was_ready       = true;
    s_ring_head       = 0U;
    s_ring_tail       = 0U;
    s_boot_replay_idx = 0U;
    s_boot_replay_end = s_boot_len;
    s_boot_replaying  = (s_boot_replay_end > 0U);
  } else if (!ready && s_was_ready) {
    s_was_ready      = false;
    s_boot_replaying = false;
  }

  if (!s_was_ready || (CDC_TxBusy() != 0U)) {
    return;
  }

  if (s_boot_replaying) {
    uint16_t avail = (uint16_t)(s_boot_replay_end - s_boot_replay_idx);
    uint16_t chunk = (avail > USB_CDC_MAX_CHUNK) ? USB_CDC_MAX_CHUNK : avail;
    if (chunk > 0U) {
      memcpy(s_tx_pkt, &s_boot_log[s_boot_replay_idx], chunk);
      if (CDC_Transmit_FS(s_tx_pkt, chunk) == (uint8_t)USBD_OK) {
        s_boot_replay_idx = (uint16_t)(s_boot_replay_idx + chunk);
        if (s_boot_replay_idx >= s_boot_replay_end) {
          s_boot_replaying = false;
        }
      }
      return;
    }
    s_boot_replaying = false;
  }

  if (s_ring_head != s_ring_tail) {
    uint16_t chunk = 0U;
    uint16_t tail  = s_ring_tail;
    while ((tail != s_ring_head) && (chunk < USB_CDC_MAX_CHUNK)) {
      s_tx_pkt[chunk++] = s_tx_ring[tail];
      tail = (uint16_t)((tail + 1U) & USB_TX_RING_MASK);
    }
    if (chunk > 0U) {
      if (CDC_Transmit_FS(s_tx_pkt, chunk) == (uint8_t)USBD_OK) {
        s_ring_tail = tail;
      }
    }
  }
}

#else
typedef int remora_usb_cdc_log_unused_t;
#endif /* USE_USB_CDC */
