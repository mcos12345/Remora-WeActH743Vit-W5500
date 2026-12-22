#include "STM32H7_EthComms.h"
#ifdef USE_USB_CDC
#include "usb_cdc_log.h"
#endif
#include <cstdio>

#ifdef ETH_CTRL

STM32H7_EthComms::STM32H7_EthComms(volatile rxData_t* _ptrRxData,
                                   volatile txData_t* _ptrTxData,
                                   std::string _mosiPortAndPin,
                                   std::string _misoPortAndPin,
                                   std::string _clkPortAndPin,
                                   std::string _csPortAndPin,
                                   std::string _rstPortAndPin,
                                   std::string _intPortAndPin) :
    mosiPortAndPin(_mosiPortAndPin),
    misoPortAndPin(_misoPortAndPin),
    clkPortAndPin(_clkPortAndPin),
    csPortAndPin(_csPortAndPin),
    rstPortAndPin(_rstPortAndPin),
    intPortAndPin(_intPortAndPin)
{
    this->ptrRxData = _ptrRxData;
    this->ptrTxData = _ptrTxData;
    mosiPinName = portAndPinToPinName(mosiPortAndPin.c_str());
    misoPinName = portAndPinToPinName(misoPortAndPin.c_str());
    clkPinName  = portAndPinToPinName(clkPortAndPin.c_str());

    SPIName spiPer = getSPIPeripheralName(mosiPinName, misoPinName, clkPinName);
    spiHandle.Instance = reinterpret_cast<SPI_TypeDef*>(spiPer);

    if (spiHandle.Instance == SPI1)      irqSPI = SPI1_IRQn;
    else if (spiHandle.Instance == SPI2) irqSPI = SPI2_IRQn;
    else if (spiHandle.Instance == SPI3) irqSPI = SPI3_IRQn;
}

STM32H7_EthComms::~STM32H7_EthComms()
{
}

void STM32H7_EthComms::configureDualPadSwitches()
{
    __HAL_RCC_SYSCFG_CLK_ENABLE();
#if defined(SYSCFG_SWITCH_PC2) && defined(SYSCFG_SWITCH_PC2_CLOSE)
    if (misoPinName == PC_2 || misoPinName == PC_2C ||
        mosiPinName == PC_2 || mosiPinName == PC_2C) {
        HAL_SYSCFG_AnalogSwitchConfig(SYSCFG_SWITCH_PC2, SYSCFG_SWITCH_PC2_CLOSE);
    }
#endif
#if defined(SYSCFG_SWITCH_PC3) && defined(SYSCFG_SWITCH_PC3_CLOSE)
    if (misoPinName == PC_3 || misoPinName == PC_3C ||
        mosiPinName == PC_3 || mosiPinName == PC_3C) {
        HAL_SYSCFG_AnalogSwitchConfig(SYSCFG_SWITCH_PC3, SYSCFG_SWITCH_PC3_CLOSE);
    }
#endif
}

void STM32H7_EthComms::configureSPIAndDMA()
{
    enableSPIClocks(spiHandle.Instance);
    initDMAClocks(spiHandle.Instance);

    spiHandle.Init.Mode                       = SPI_MODE_MASTER;
    spiHandle.Init.Direction                  = SPI_DIRECTION_2LINES;
    spiHandle.Init.DataSize                   = SPI_DATASIZE_8BIT;
    spiHandle.Init.CLKPolarity                = SPI_POLARITY_LOW;
    spiHandle.Init.CLKPhase                   = SPI_PHASE_1EDGE;
    spiHandle.Init.NSS                        = SPI_NSS_SOFT;
#ifndef ETH_SPI_PRESCALER
#define ETH_SPI_PRESCALER SPI_BAUDRATEPRESCALER_8
#endif
    spiHandle.Init.BaudRatePrescaler          = ETH_SPI_PRESCALER; // PLL2P 150 MHz / 8 = 18.75 MHz
    spiHandle.Init.FirstBit                   = SPI_FIRSTBIT_MSB;
    spiHandle.Init.TIMode                     = SPI_TIMODE_DISABLE;
    spiHandle.Init.CRCCalculation             = SPI_CRCCALCULATION_DISABLE;
    spiHandle.Init.CRCPolynomial              = 7;
    spiHandle.Init.CRCLength                  = SPI_CRC_LENGTH_DATASIZE;
    spiHandle.Init.NSSPMode                   = SPI_NSS_PULSE_DISABLE;
    spiHandle.Init.NSSPolarity                = SPI_NSS_POLARITY_LOW;
    spiHandle.Init.FifoThreshold              = SPI_FIFO_THRESHOLD_01DATA;
    spiHandle.Init.TxCRCInitializationPattern = SPI_CRC_INITIALIZATION_ALL_ZERO_PATTERN;
    spiHandle.Init.RxCRCInitializationPattern = SPI_CRC_INITIALIZATION_ALL_ZERO_PATTERN;
    spiHandle.Init.MasterSSIdleness           = SPI_MASTER_SS_IDLENESS_00CYCLE;
    spiHandle.Init.MasterInterDataIdleness    = SPI_MASTER_INTERDATA_IDLENESS_00CYCLE;
    spiHandle.Init.MasterReceiverAutoSusp     = SPI_MASTER_RX_AUTOSUSP_DISABLE;
    spiHandle.Init.MasterKeepIOState          = SPI_MASTER_KEEP_IO_STATE_ENABLE;
    spiHandle.Init.IOSwap                     = SPI_IO_SWAP_DISABLE;

    if (HAL_SPI_Init(&spiHandle) != HAL_OK) {
        Error_Handler();
    }

    uint32_t txReq = DMA_REQUEST_SPI2_TX;
    uint32_t rxReq = DMA_REQUEST_SPI2_RX;
    if (spiHandle.Instance == SPI1) {
        txReq = DMA_REQUEST_SPI1_TX;
        rxReq = DMA_REQUEST_SPI1_RX;
    } else if (spiHandle.Instance == SPI3) {
        txReq = DMA_REQUEST_SPI3_TX;
        rxReq = DMA_REQUEST_SPI3_RX;
    }

    hdma_spi_tx.Instance                 = DMA1_Stream0;
    hdma_spi_tx.Init.Request             = txReq;
    hdma_spi_tx.Init.Direction           = DMA_MEMORY_TO_PERIPH;
    hdma_spi_tx.Init.PeriphInc           = DMA_PINC_DISABLE;
    hdma_spi_tx.Init.MemInc              = DMA_MINC_ENABLE;
    hdma_spi_tx.Init.PeriphDataAlignment = DMA_PDATAALIGN_BYTE;
    hdma_spi_tx.Init.MemDataAlignment    = DMA_MDATAALIGN_BYTE;
    hdma_spi_tx.Init.Mode                = DMA_NORMAL;
    hdma_spi_tx.Init.Priority            = DMA_PRIORITY_MEDIUM;
    hdma_spi_tx.Init.FIFOMode            = DMA_FIFOMODE_DISABLE;
    if (HAL_DMA_Init(&hdma_spi_tx) != HAL_OK) {
        Error_Handler();
    }
    __HAL_LINKDMA(&spiHandle, hdmatx, hdma_spi_tx);

    hdma_spi_rx.Instance                 = DMA1_Stream1;
    hdma_spi_rx.Init.Request             = rxReq;
    hdma_spi_rx.Init.Direction           = DMA_PERIPH_TO_MEMORY;
    hdma_spi_rx.Init.PeriphInc           = DMA_PINC_DISABLE;
    hdma_spi_rx.Init.MemInc              = DMA_MINC_ENABLE;
    hdma_spi_rx.Init.PeriphDataAlignment = DMA_PDATAALIGN_BYTE;
    hdma_spi_rx.Init.MemDataAlignment    = DMA_MDATAALIGN_BYTE;
    hdma_spi_rx.Init.Mode                = DMA_NORMAL;
    hdma_spi_rx.Init.Priority            = DMA_PRIORITY_MEDIUM;
    hdma_spi_rx.Init.FIFOMode            = DMA_FIFOMODE_DISABLE;
    if (HAL_DMA_Init(&hdma_spi_rx) != HAL_OK) {
        Error_Handler();
    }
    __HAL_LINKDMA(&spiHandle, hdmarx, hdma_spi_rx);
}

void STM32H7_EthComms::init(void)
{
    printf("Initializing STM32H7 Ethernet SPI (W5500)\n");

    csPin  = new Pin(csPortAndPin, OUTPUT);
    csPin->set(true);

    rstPin = new Pin(rstPortAndPin, OUTPUT);
    rstPin->set(true);

    /* W5500 INT pin configured as input pull-up (reserved for future EXTI mode; polling active) */
    if (!intPortAndPin.empty()) {
        intPin = new Pin(intPortAndPin, INPUT, PULLUP);
    }

    configureDualPadSwitches();

    mosiPin = createPinFromPinMap(mosiPortAndPin, mosiPinName, PinMap_SPI_MOSI,
                                  GPIO_MODE_AF_PP, GPIO_NOPULL, GPIO_SPEED_FREQ_VERY_HIGH);
    misoPin = createPinFromPinMap(misoPortAndPin, misoPinName, PinMap_SPI_MISO,
                                  GPIO_MODE_AF_PP, GPIO_NOPULL, GPIO_SPEED_FREQ_VERY_HIGH);
    clkPin  = createPinFromPinMap(clkPortAndPin, clkPinName, PinMap_SPI_SCLK,
                                  GPIO_MODE_AF_PP, GPIO_NOPULL, GPIO_SPEED_FREQ_VERY_HIGH);

    configureSPIAndDMA();
}

void STM32H7_EthComms::start(void)
{
    dmaTxInterrupt = new ModuleInterrupt<STM32H7_EthComms>(
        irqDMAtx, this, &STM32H7_EthComms::handleTxDmaInterrupt);
    HAL_NVIC_SetPriority(irqDMAtx, Config::spiDmaTxIrqPriority, 0);
    HAL_NVIC_EnableIRQ(irqDMAtx);

    dmaRxInterrupt = new ModuleInterrupt<STM32H7_EthComms>(
        irqDMArx, this, &STM32H7_EthComms::handleRxDmaInterrupt);
    HAL_NVIC_SetPriority(irqDMArx, Config::spiDmaRxIrqPriority, 0);
    HAL_NVIC_EnableIRQ(irqDMArx);

    spiInterrupt = new ModuleInterrupt<STM32H7_EthComms>(
        irqSPI, this, &STM32H7_EthComms::handleSpiInterrupt);
    HAL_NVIC_SetPriority(irqSPI, Config::spiNssIrqPriority, 0);
    HAL_NVIC_EnableIRQ(irqSPI);

    network::EthernetInit(this, csPin, rstPin);
}

void STM32H7_EthComms::tasks(void)
{
    network::EthernetTasks();
#ifdef USE_USB_CDC
    USB_CDC_Poll();
#endif
}

static inline bool waitSpiReadyWithTimeout(SPI_HandleTypeDef* hspi, uint32_t timeoutMs)
{
    uint32_t start = DWT->CYCCNT;
    uint32_t limit = (SystemCoreClock / 1000UL) * timeoutMs;
    while (HAL_SPI_GetState(hspi) != HAL_SPI_STATE_READY) {
        if ((uint32_t)(DWT->CYCCNT - start) >= limit) {
            HAL_SPI_Abort(hspi);
            return false;
        }
    }
    return true;
}

uint8_t STM32H7_EthComms::spiTransferByte(uint8_t txByte)
{
    SPI_TypeDef* spi = spiHandle.Instance;
    if (!waitSpiReadyWithTimeout(&spiHandle, 5UL)) {
        return 0xFFU;
    }

    if (spi->CR1 & SPI_CR1_SPE) {
        CLEAR_BIT(spi->CR1, SPI_CR1_SPE);
    }

    spi->IER = 0UL;
    spi->IFCR = SPI_IFCR_EOTC | SPI_IFCR_TXTFC | SPI_IFCR_OVRC | SPI_IFCR_UDRC | SPI_IFCR_MODFC | SPI_IFCR_TIFREC;
    CLEAR_BIT(spi->CFG2, SPI_CFG2_COMM);
    CLEAR_BIT(spi->CFG1, SPI_CFG1_TXDMAEN | SPI_CFG1_RXDMAEN);
    MODIFY_REG(spi->CR2, SPI_CR2_TSIZE, 1UL);

    SET_BIT(spi->CR1, SPI_CR1_SPE);
    SET_BIT(spi->CR1, SPI_CR1_CSTART);

    const uint32_t timeoutCycles = (SystemCoreClock / 1000UL) * 2UL; /* 2 ms max for 1 SPI byte */
    uint32_t start = DWT->CYCCNT;
    while ((spi->SR & SPI_SR_TXP) == 0UL) {
        if ((uint32_t)(DWT->CYCCNT - start) >= timeoutCycles) {
            CLEAR_BIT(spi->CR1, SPI_CR1_SPE);
            return 0xFFU;
        }
    }
    *(__IO uint8_t*)&spi->TXDR = txByte;

    start = DWT->CYCCNT;
    while ((spi->SR & SPI_SR_EOT) == 0UL) {
        if ((uint32_t)(DWT->CYCCNT - start) >= timeoutCycles) {
            CLEAR_BIT(spi->CR1, SPI_CR1_SPE);
            return 0xFFU;
        }
    }
    uint8_t rxByte = *(__IO uint8_t*)&spi->RXDR;

    spi->IFCR = SPI_IFCR_EOTC | SPI_IFCR_TXTFC;
    CLEAR_BIT(spi->CR1, SPI_CR1_SPE);

    return rxByte;
}

uint8_t STM32H7_EthComms::read_byte(void)
{
    return spiTransferByte(0x00U);
}

uint8_t STM32H7_EthComms::write_byte(uint8_t byte)
{
    return spiTransferByte(byte);
}

void STM32H7_EthComms::DMA_write(uint8_t* data, uint16_t len)
{
    if (data == nullptr || len == 0U) {
        return;
    }
    if (len == 1U) {
        (void)write_byte(data[0]);
        return;
    }

    if (!waitSpiReadyWithTimeout(&spiHandle, 5UL)) {
        return;
    }
    if (HAL_SPI_Transmit_DMA(&spiHandle, data, len) != HAL_OK) {
        HAL_SPI_Abort(&spiHandle);
        return;
    }
    (void)waitSpiReadyWithTimeout(&spiHandle, 5UL);
}

void STM32H7_EthComms::DMA_read(uint8_t* data, uint16_t len)
{
    if (data == nullptr || len == 0U) {
        return;
    }
    if (len == 1U) {
        data[0] = read_byte();
        return;
    }

    if (!waitSpiReadyWithTimeout(&spiHandle, 5UL)) {
        return;
    }
    if (HAL_SPI_Receive_DMA(&spiHandle, data, len) != HAL_OK) {
        HAL_SPI_Abort(&spiHandle);
        return;
    }
    (void)waitSpiReadyWithTimeout(&spiHandle, 5UL);
}

void STM32H7_EthComms::flag_new_data(void)
{
    if (dataCallback) {
        dataCallback(true);
    }
}

void STM32H7_EthComms::handleTxDmaInterrupt(void)
{
    HAL_DMA_IRQHandler(&hdma_spi_tx);
}

void STM32H7_EthComms::handleRxDmaInterrupt(void)
{
    HAL_DMA_IRQHandler(&hdma_spi_rx);
}

void STM32H7_EthComms::handleSpiInterrupt(void)
{
    HAL_SPI_IRQHandler(&spiHandle);
}

#endif // ETH_CTRL
