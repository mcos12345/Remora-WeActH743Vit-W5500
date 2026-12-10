#ifndef HAL_UTILS_H
#define HAL_UTILS_H

#include "main.h"
#include "remora-hal/platform_configuration.h"
#include "pin/pin.h"
#include "peripheralPins.h"
#include "pinNames.h"
#include "PinNamesTypes.h"
#include <cstdint>
#include <string>

#define lock_flash          HAL_FLASH_Lock
#define unlock_flash        HAL_FLASH_Unlock
#define mass_erase_flash    HAL_FLASHEx_Erase
#define pru_reboot          HAL_NVIC_SystemReset

PWMName getPWMName(PinName pwm_pin);
SPIName getSPIPeripheralName(PinName mosi, PinName miso, PinName sclk);
void enableSPIClocks(SPI_TypeDef* spi_instance);
void initDMAClocks(SPI_TypeDef* spi_instance);

Pin* createPinFromPinMap(const std::string& portAndPin, PinName pinName, const PinMap* map,
                         uint32_t gpio_mode = GPIO_MODE_AF_PP,
                         uint32_t gpio_pull = GPIO_NOPULL,
                         uint32_t gpio_speed = GPIO_SPEED_FREQ_VERY_HIGH);

void delay_ms(uint32_t ms);

void mass_erase_config_storage(void);
void mass_erase_upload_storage(void);
void mass_erase_flash_sector(uint32_t Sector, uint32_t Bank = FLASH_BANK_2);

HAL_StatusTypeDef write_to_flash_buffer(uint32_t dst_addr, const uint8_t* data, uint32_t length);

#endif // HAL_UTILS_H
