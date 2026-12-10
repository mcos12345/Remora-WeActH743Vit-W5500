#include "STM32H7_PWM.h"
#include "../remora-core/remora.h"
#include <cmath>
#include <cstdio>
#include <cstring>

static ModuleFactory::Registrar<STM32H7_PWM> pwmRegistrar("PWM");

std::shared_ptr<Module> STM32H7_PWM::create(const JsonObject& config, Remora* instance)
{
    const char* comment = config["Comment"] | "Spindle PWM";
    printf("%s\n", comment);

    int spIndex = config["SP[i]"] | 0;
    int pwmMax  = config["PWM Max"] | PWM_MAX_SCALE;
    const char* pin = config["PWM Pin"] | "PA_8";
    const char* variable = config["Variable Freq"] | "False";
    int periodSp = config["Period SP[i]"] | 1;
    uint32_t periodUs = static_cast<uint32_t>(config["Period us"] | static_cast<int>(DEFAULT_PWM_PERIOD_US));

    bool varFreq = (std::strcmp(variable, "True") == 0);

    volatile float* dutyPtr   = &instance->getRxData()->setPoint[spIndex];
    volatile float* periodPtr = &instance->getRxData()->setPoint[periodSp];

    printf("Creating STM32H7 Hardware PWM: Pin=%s, SP[%d], Period=%lu us\n",
           pin, spIndex, static_cast<unsigned long>(periodUs));

    return std::make_shared<STM32H7_PWM>(periodPtr, dutyPtr, varFreq, periodUs, pwmMax, pin);
}

uint32_t STM32H7_PWM::getTimerClockHz(TIM_TypeDef* timInstance)
{
    bool isApb2 = (timInstance == TIM1 || timInstance == TIM8
#if defined(TIM15)
                   || timInstance == TIM15
#endif
#if defined(TIM16)
                   || timInstance == TIM16
#endif
#if defined(TIM17)
                   || timInstance == TIM17
#endif
    );

    uint32_t pclk = isApb2 ? HAL_RCC_GetPCLK2Freq() : HAL_RCC_GetPCLK1Freq();
    uint32_t ppre = isApb2 ? ((RCC->D2CFGR & RCC_D2CFGR_D2PPRE2_Msk) >> RCC_D2CFGR_D2PPRE2_Pos)
                           : ((RCC->D2CFGR & RCC_D2CFGR_D2PPRE1_Msk) >> RCC_D2CFGR_D2PPRE1_Pos);

    if (ppre == 0U) {
        return pclk;
    }

    if ((RCC->CFGR & RCC_CFGR_TIMPRE) != 0U) {
        // TIMPRE=1 multiplies APB clock by 4 unless D2PPRE==DIV2 (which becomes SYSCLK)
        return (ppre == 4U) ? (pclk * 2U) : (pclk * 4U);
    }

    return pclk * 2U;
}

void STM32H7_PWM::enableTimerClock(TIM_TypeDef* timInstance)
{
    if (timInstance == TIM1)      __HAL_RCC_TIM1_CLK_ENABLE();
    else if (timInstance == TIM2) __HAL_RCC_TIM2_CLK_ENABLE();
    else if (timInstance == TIM3) __HAL_RCC_TIM3_CLK_ENABLE();
    else if (timInstance == TIM4) __HAL_RCC_TIM4_CLK_ENABLE();
    else if (timInstance == TIM5) __HAL_RCC_TIM5_CLK_ENABLE();
    else if (timInstance == TIM8) __HAL_RCC_TIM8_CLK_ENABLE();
#if defined(TIM12)
    else if (timInstance == TIM12) __HAL_RCC_TIM12_CLK_ENABLE();
#endif
#if defined(TIM15)
    else if (timInstance == TIM15) __HAL_RCC_TIM15_CLK_ENABLE();
#endif
}

STM32H7_PWM::STM32H7_PWM(volatile float* _ptrPeriodUs,
                         volatile float* _ptrDutyPct,
                         bool _variableFreq,
                         uint32_t _fixedPeriodUs,
                         int _pwmMax,
                         const std::string& _pinStr) :
    pinStr(_pinStr),
    ptrPeriodUs(_ptrPeriodUs),
    ptrDutyPct(_ptrDutyPct),
    variableFreq(_variableFreq),
    periodUs(_fixedPeriodUs > 0U ? _fixedPeriodUs : DEFAULT_PWM_PERIOD_US),
    pwmMax((_pwmMax > 0 && _pwmMax <= PWM_MAX_SCALE) ? _pwmMax : PWM_MAX_SCALE)
{
    PinName pinName = portAndPinToPinName(pinStr.c_str());
    uint32_t pwmFunc = pinmap_function(pinName, PinMap_PWM);
    if (pwmFunc == static_cast<uint32_t>(NC)) {
        printf("Error: Pin %s is not in PinMap_PWM\n", pinStr.c_str());
        return;
    }

    TIM_TypeDef* timInstance = reinterpret_cast<TIM_TypeDef*>(getPWMName(pinName));
    if (timInstance == nullptr) {
        printf("Error: No PWM timer found for pin %s\n", pinStr.c_str());
        return;
    }

    if (timInstance == TIM2 || timInstance == TIM3) {
        printf("Error: PWM timer clashes with Remora TIM2/TIM3 thread timer!\n");
        return;
    }

    uint32_t channelIdx = STM_PIN_CHANNEL(pwmFunc);
    switch (channelIdx) {
        case 1: timChannel = TIM_CHANNEL_1; break;
        case 2: timChannel = TIM_CHANNEL_2; break;
        case 3: timChannel = TIM_CHANNEL_3; break;
        case 4: timChannel = TIM_CHANNEL_4; break;
        default:
            printf("Error: Unsupported PWM channel %lu\n", static_cast<unsigned long>(channelIdx));
            return;
    }
    invertedOutput = (STM_PIN_INVERTED(pwmFunc) != 0U);

    enableTimerClock(timInstance);
    timerClkHz = getTimerClockHz(timInstance);

    htim.Instance               = timInstance;
    htim.Init.Prescaler         = 0;
    htim.Init.CounterMode       = TIM_COUNTERMODE_UP;
    htim.Init.Period            = 1000;
    htim.Init.ClockDivision     = TIM_CLOCKDIVISION_DIV1;
    htim.Init.RepetitionCounter = 0;
    htim.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_ENABLE;

    if (HAL_TIM_PWM_Init(&htim) != HAL_OK) {
        Error_Handler();
    }

    TIM_OC_InitTypeDef sConfigOC{};
    sConfigOC.OCMode       = TIM_OCMODE_PWM1;
    sConfigOC.Pulse        = 0;
    sConfigOC.OCPolarity   = TIM_OCPOLARITY_HIGH;
    sConfigOC.OCNPolarity  = TIM_OCNPOLARITY_HIGH;
    sConfigOC.OCFastMode   = TIM_OCFAST_DISABLE;
    sConfigOC.OCIdleState  = TIM_OCIDLESTATE_RESET;
    sConfigOC.OCNIdleState = TIM_OCNIDLESTATE_RESET;
    if (HAL_TIM_PWM_ConfigChannel(&htim, &sConfigOC, timChannel) != HAL_OK) {
        Error_Handler();
    }

    if (IS_TIM_BREAK_INSTANCE(timInstance)) {
        TIM_BreakDeadTimeConfigTypeDef sBreakDeadTimeConfig{};
        sBreakDeadTimeConfig.OffStateRunMode  = TIM_OSSR_DISABLE;
        sBreakDeadTimeConfig.OffStateIDLEMode = TIM_OSSI_DISABLE;
        sBreakDeadTimeConfig.LockLevel        = TIM_LOCKLEVEL_OFF;
        sBreakDeadTimeConfig.DeadTime         = 0;
        sBreakDeadTimeConfig.BreakState       = TIM_BREAK_DISABLE;
        sBreakDeadTimeConfig.BreakPolarity    = TIM_BREAKPOLARITY_HIGH;
        sBreakDeadTimeConfig.AutomaticOutput  = TIM_AUTOMATICOUTPUT_DISABLE;
        if (HAL_TIMEx_ConfigBreakDeadTime(&htim, &sBreakDeadTimeConfig) != HAL_OK) {
            Error_Handler();
        }
    }

    pwmPin = createPinFromPinMap(pinStr, pinName, PinMap_PWM, GPIO_MODE_AF_PP, GPIO_NOPULL, GPIO_SPEED_FREQ_HIGH);

    configurePeriod(periodUs);
    setDutyPercent(0.0f);

    HAL_StatusTypeDef startRes = invertedOutput
        ? HAL_TIMEx_PWMN_Start(&htim, timChannel)
        : HAL_TIM_PWM_Start(&htim, timChannel);
    if (startRes != HAL_OK) {
        Error_Handler();
    }

    initialized = true;
}

STM32H7_PWM::~STM32H7_PWM()
{
    if (initialized) {
        if (invertedOutput) {
            HAL_TIMEx_PWMN_Stop(&htim, timChannel);
        } else {
            HAL_TIM_PWM_Stop(&htim, timChannel);
        }
    }
    delete pwmPin;
    pwmPin = nullptr;
}

void STM32H7_PWM::configurePeriod(uint32_t newPeriodUs)
{
    if (newPeriodUs < 1U) {
        newPeriodUs = DEFAULT_PWM_PERIOD_US;
    }
    periodUs = newPeriodUs;

    uint64_t totalTicks = (static_cast<uint64_t>(timerClkHz) * periodUs) / 1000000ULL;
    if (totalTicks < 2ULL) {
        totalTicks = 2ULL;
    }

    uint32_t psc = static_cast<uint32_t>(totalTicks / 65536ULL);
    uint32_t arr = static_cast<uint32_t>(totalTicks / (psc + 1U));
    if (arr > 0U) {
        arr -= 1U;
    }
    if (arr < 1U) {
        arr = 1U;
    }

    currentArr = arr;
    __HAL_TIM_SET_PRESCALER(&htim, psc);
    __HAL_TIM_SET_AUTORELOAD(&htim, arr);
    HAL_TIM_GenerateEvent(&htim, TIM_EVENTSOURCE_UPDATE);
}

void STM32H7_PWM::setDutyPercent(float dutyPct)
{
    if (dutyPct <= 0.0f) {
        dutyPct = 0.0f;
    } else if (dutyPct > 100.0f) {
        dutyPct = 100.0f;
    }

    float maxDuty = (static_cast<float>(pwmMax) / static_cast<float>(PWM_MAX_SCALE)) * 100.0f;
    if (dutyPct > maxDuty) {
        dutyPct = maxDuty;
    }

    uint32_t pulse = static_cast<uint32_t>(std::lround((dutyPct / 100.0f) * static_cast<float>(currentArr + 1U)));
    if (pulse > (currentArr + 1U)) {
        pulse = currentArr + 1U;
    }

    __HAL_TIM_SET_COMPARE(&htim, timChannel, pulse);
}

void STM32H7_PWM::update(void)
{
    if (!initialized) {
        return;
    }

    bool periodChanged = false;
    if (variableFreq && ptrPeriodUs != nullptr) {
        float rawPeriod = *ptrPeriodUs;
        if (rawPeriod >= 1.0f && rawPeriod != lastRawPeriodUs) {
            lastRawPeriodUs = rawPeriod;
            configurePeriod(static_cast<uint32_t>(rawPeriod));
            periodChanged = true;
        }
    }

    if (ptrDutyPct != nullptr) {
        float rawDuty = *ptrDutyPct;
        if (periodChanged || rawDuty != lastRawDutyPct) {
            lastRawDutyPct = rawDuty;
            setDutyPercent(rawDuty);
        }
    }
}

void STM32H7_PWM::slowUpdate(void)
{
}
