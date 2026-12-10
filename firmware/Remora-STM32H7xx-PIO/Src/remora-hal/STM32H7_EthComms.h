#ifndef STM32H7_ETHCOMMS_H
#define STM32H7_ETHCOMMS_H

#include "stm32h7xx_hal.h"
#include "remora-core/configuration.h"
#include "remora-core/comms/commsInterface.h"
#include "remora-core/interrupt/interrupt.h"
#include "remora-core/modules/moduleInterrupt.h"
#include "remora-core/drivers/W5500_Networking/W5500_Networking.h"
#include "remora-hal/hal_utils.h"
#include "remora-hal/pin/pin.h"
#include "remora-hal/peripheralPins.h"
#include "remora-hal/pinNames.h"

#include <cstdint>
#include <string>

class STM32H7_EthComms : public CommsInterface
{
private:
    std::string mosiPortAndPin;
    std::string misoPortAndPin;
    std::string clkPortAndPin;
    std::string csPortAndPin;
    std::string rstPortAndPin;
    std::string intPortAndPin;

    PinName mosiPinName;
    PinName misoPinName;
    PinName clkPinName;

    Pin* mosiPin = nullptr;
    Pin* misoPin = nullptr;
    Pin* clkPin  = nullptr;
    Pin* csPin   = nullptr;
    Pin* rstPin  = nullptr;
    Pin* intPin  = nullptr;

    SPI_HandleTypeDef spiHandle{};
    DMA_HandleTypeDef hdma_spi_tx{};
    DMA_HandleTypeDef hdma_spi_rx{};

    IRQn_Type irqDMAtx = DMA1_Stream0_IRQn;
    IRQn_Type irqDMArx = DMA1_Stream1_IRQn;
    IRQn_Type irqSPI   = SPI2_IRQn;

    ModuleInterrupt<STM32H7_EthComms>* dmaTxInterrupt = nullptr;
    ModuleInterrupt<STM32H7_EthComms>* dmaRxInterrupt = nullptr;
    ModuleInterrupt<STM32H7_EthComms>* spiInterrupt   = nullptr;

    bool newData = false;

    void configureSPIAndDMA();
    void configureDualPadSwitches();
    uint8_t spiTransferByte(uint8_t txByte);

public:
    STM32H7_EthComms(volatile rxData_t* _ptrRxData,
                     volatile txData_t* _ptrTxData,
                     std::string _mosiPortAndPin,
                     std::string _misoPortAndPin,
                     std::string _clkPortAndPin,
                     std::string _csPortAndPin,
                     std::string _rstPortAndPin,
                     std::string _intPortAndPin = "");
    virtual ~STM32H7_EthComms();

    void init(void) override;
    void start(void) override;
    void tasks(void) override;

    uint8_t read_byte(void) override;
    uint8_t write_byte(uint8_t byte) override;
    void DMA_write(uint8_t* data, uint16_t len) override;
    void DMA_read(uint8_t* data, uint16_t len) override;
    void flag_new_data(void) override;

    void handleTxDmaInterrupt(void);
    void handleRxDmaInterrupt(void);
    void handleSpiInterrupt(void);
};

#endif // STM32H7_ETHCOMMS_H
