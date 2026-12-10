#include "hal_utils.h"
#include <cstdio>
#include <cstring>

#ifndef ETH_CTRL
extern "C" {
    const uint8_t _ls_json_upload_start   = 0;
    const uint8_t _ls_json_upload_end     = 0;
    const uint8_t _ls_json_storage_start  = 0;
    const uint8_t _ls_json_storage_end    = 0;
    const uint8_t _ls_json_upload_sector  = 0;
    const uint8_t _ls_json_storage_sector = 0;
    const uint8_t _ls_json_upload_bank    = 2;
    const uint8_t _ls_json_storage_bank   = 2;
}
#endif

PWMName getPWMName(PinName pwm_pin)
{
    return (PWMName)pinmap_peripheral(pwm_pin, PinMap_PWM);
}

SPIName getSPIPeripheralName(PinName mosi, PinName miso, PinName sclk)
{
    SPIName spi_mosi = (SPIName)pinmap_peripheral(mosi, PinMap_SPI_MOSI);
    SPIName spi_miso = (SPIName)pinmap_peripheral(miso, PinMap_SPI_MISO);
    SPIName spi_sclk = (SPIName)pinmap_peripheral(sclk, PinMap_SPI_SCLK);

    SPIName spi_per;

    if (miso == NC) {
        spi_per = (SPIName)pinmap_merge(spi_mosi, spi_sclk);
    } else if (mosi == NC) {
        spi_per = (SPIName)pinmap_merge(spi_miso, spi_sclk);
    } else {
        SPIName spi_data = (SPIName)pinmap_merge(spi_mosi, spi_miso);
        spi_per = (SPIName)pinmap_merge(spi_data, spi_sclk);
    }

    return spi_per;
}

void enableSPIClocks(SPI_TypeDef* spi_instance)
{
    if (spi_instance == SPI1)      __HAL_RCC_SPI1_CLK_ENABLE();
    else if (spi_instance == SPI2) __HAL_RCC_SPI2_CLK_ENABLE();
    else if (spi_instance == SPI3) __HAL_RCC_SPI3_CLK_ENABLE();
    else if (spi_instance == SPI4) __HAL_RCC_SPI4_CLK_ENABLE();
    else if (spi_instance == SPI5) __HAL_RCC_SPI5_CLK_ENABLE();
    else if (spi_instance == SPI6) __HAL_RCC_SPI6_CLK_ENABLE();
}

void initDMAClocks(SPI_TypeDef* spi_instance)
{
    if (spi_instance == SPI1 || spi_instance == SPI2 || spi_instance == SPI3 ||
        spi_instance == SPI4 || spi_instance == SPI5) {
        __HAL_RCC_DMA1_CLK_ENABLE();
        __HAL_RCC_DMA2_CLK_ENABLE();
    } else {
        printf("Invalid SPI bus selected\n");
    }
}

Pin* createPinFromPinMap(const std::string& portAndPin, PinName pinName, const PinMap* map,
                         uint32_t gpio_mode, uint32_t gpio_pull, uint32_t gpio_speed)
{
    uint32_t function = STM_PIN_AFNUM(pinmap_function(pinName, map));
    return new Pin(portAndPin, gpio_mode, gpio_pull, gpio_speed, function);
}

void delay_ms(uint32_t ms)
{
    HAL_Delay(ms);
}

void mass_erase_config_storage(void)
{
    mass_erase_flash_sector(Platform_Config::JSON_Config_Storage_Sector,
                            Platform_Config::JSON_Config_Storage_Bank);
}

void mass_erase_upload_storage(void)
{
    mass_erase_flash_sector(Platform_Config::JSON_Config_Upload_Sector,
                            Platform_Config::JSON_Config_Upload_Bank);
}

void mass_erase_flash_sector(uint32_t Sector, uint32_t Bank)
{
    FLASH_EraseInitTypeDef FLASH_EraseInitStruct = {0};
    uint32_t sectorError = 0;

    if (Bank == FLASH_BANK_2) {
        __HAL_FLASH_CLEAR_FLAG_BANK2(FLASH_FLAG_ALL_BANK2);
    } else {
        __HAL_FLASH_CLEAR_FLAG_BANK1(FLASH_FLAG_ALL_BANK1);
    }

    FLASH_EraseInitStruct.TypeErase    = FLASH_TYPEERASE_SECTORS;
    FLASH_EraseInitStruct.Banks        = Bank;
    FLASH_EraseInitStruct.Sector       = Sector;
    FLASH_EraseInitStruct.NbSectors    = 1;
    FLASH_EraseInitStruct.VoltageRange = FLASH_VOLTAGE_RANGE_3;

    if (HAL_FLASHEx_Erase(&FLASH_EraseInitStruct, &sectorError) != HAL_OK) {
        Error_Handler();
    }

#if defined(__DCACHE_PRESENT) && (__DCACHE_PRESENT == 1U)
    if (SCB->CCR & SCB_CCR_DC_Msk) {
        uint32_t base = (Bank == FLASH_BANK_2) ? FLASH_BANK2_BASE : FLASH_BANK1_BASE;
        SCB_InvalidateDCache_by_Addr(reinterpret_cast<uint32_t*>(base + (Sector * FLASH_SECTOR_SIZE)),
                                     static_cast<int32_t>(FLASH_SECTOR_SIZE));
    }
#endif
}

HAL_StatusTypeDef write_to_flash_buffer(uint32_t dst_addr, const uint8_t* data, uint32_t length)
{
    if ((dst_addr & 0x1FU) != 0U || data == nullptr) {
        return HAL_ERROR;
    }

    if (dst_addr >= FLASH_BANK2_BASE) {
        __HAL_FLASH_CLEAR_FLAG_BANK2(FLASH_FLAG_ALL_BANK2);
    } else {
        __HAL_FLASH_CLEAR_FLAG_BANK1(FLASH_FLAG_ALL_BANK1);
    }

    HAL_StatusTypeDef status = HAL_OK;
    static uint8_t flashword[32] __attribute__((aligned(32)));

    for (uint32_t offset = 0; offset < length; offset += 32U) {
        std::memset(flashword, 0xFF, sizeof(flashword));
        uint32_t chunk = length - offset;
        if (chunk > 32U) {
            chunk = 32U;
        }
        std::memcpy(flashword, data + offset, chunk);

        __DSB();
        status = HAL_FLASH_Program(FLASH_TYPEPROGRAM_FLASHWORD,
                                   dst_addr + offset,
                                   reinterpret_cast<uint32_t>(flashword));
        __DSB();
        if (status != HAL_OK) {
            break;
        }
    }

#if defined(__DCACHE_PRESENT) && (__DCACHE_PRESENT == 1U)
    if (SCB->CCR & SCB_CCR_DC_Msk) {
        SCB_InvalidateDCache_by_Addr(reinterpret_cast<uint32_t*>(dst_addr),
                                     static_cast<int32_t>((length + 31U) & ~31U));
    }
#endif

    return status;
}
