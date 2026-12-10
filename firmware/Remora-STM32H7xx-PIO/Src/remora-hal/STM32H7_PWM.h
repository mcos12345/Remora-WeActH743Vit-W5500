#ifndef STM32H7_PWM_H
#define STM32H7_PWM_H

#include "stm32h7xx_hal.h"
#include "remora-core/modules/module.h"
#include "remora-core/modules/moduleFactory.h"
#include "remora-hal/hal_utils.h"
#include "remora-hal/peripheralPins.h"
#include "remora-hal/pin/pin.h"

#include <cstdint>
#include <memory>
#include <string>

#define DEFAULT_PWM_PERIOD_US 50U
#define PWM_MAX_SCALE         256

class STM32H7_PWM : public Module
{
private:
    std::string pinStr;
    volatile float* ptrPeriodUs = nullptr;
    volatile float* ptrDutyPct  = nullptr;

    bool variableFreq = false;
    uint32_t periodUs = DEFAULT_PWM_PERIOD_US;
    int pwmMax = PWM_MAX_SCALE;

    float lastRawPeriodUs = -1.0f;
    float lastRawDutyPct  = -1.0f;

    Pin* pwmPin = nullptr;
    TIM_HandleTypeDef htim{};
    uint32_t timChannel = TIM_CHANNEL_1;
    bool invertedOutput = false;
    uint32_t timerClkHz = 0U;
    uint32_t currentArr = 1U;
    bool initialized = false;

    static uint32_t getTimerClockHz(TIM_TypeDef* timInstance);
    static void enableTimerClock(TIM_TypeDef* timInstance);

    void configurePeriod(uint32_t newPeriodUs);
    void setDutyPercent(float dutyPct);

public:
    STM32H7_PWM(volatile float* _ptrPeriodUs,
                volatile float* _ptrDutyPct,
                bool _variableFreq,
                uint32_t _fixedPeriodUs,
                int _pwmMax,
                const std::string& _pinStr);
    virtual ~STM32H7_PWM();

    static std::shared_ptr<Module> create(const JsonObject& config, Remora* instance);

    void update(void) override;
    void slowUpdate(void) override;
};

#endif // STM32H7_PWM_H
