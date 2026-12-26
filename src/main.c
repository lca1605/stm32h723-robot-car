#include <stdint.h>

/* STM32H723 bare-metal, six HW-039 motors with hardware PWM and encoder probe. */
#define RCC_AHB4ENR (*(volatile uint32_t *)0x580244E0UL)
#define RCC_APB1LENR (*(volatile uint32_t *)0x580244E8UL)
#define RCC_APB2ENR (*(volatile uint32_t *)0x580244F0UL)
#define GPIOA_BASE 0x58020000UL
#define GPIOB_BASE 0x58020400UL
#define GPIOC_BASE 0x58020800UL
#define GPIOD_BASE 0x58020C00UL
#define GPIOE_BASE 0x58021000UL
#define GPIOG_BASE 0x58021800UL
#define GPIO_MODER(base) (*(volatile uint32_t *)((base) + 0x00UL))
#define GPIO_PUPDR(base) (*(volatile uint32_t *)((base) + 0x0CUL))
#define GPIO_IDR(base) (*(volatile uint32_t *)((base) + 0x10UL))
#define GPIO_BSRR(base) (*(volatile uint32_t *)((base) + 0x18UL))
#define GPIO_AFRL(base) (*(volatile uint32_t *)((base) + 0x20UL))
#define GPIO_AFRH(base) (*(volatile uint32_t *)((base) + 0x24UL))
#define TIM1_BASE 0x40010000UL
#define TIM3_BASE 0x40000400UL
#define TIM4_BASE 0x40000800UL
#define TIM8_BASE 0x40010400UL
#define TIM15_BASE 0x40014000UL
#define TIM_CR1(base) (*(volatile uint32_t *)((base) + 0x00UL))
#define TIM_EGR(base) (*(volatile uint32_t *)((base) + 0x14UL))
#define TIM_CCMR1(base) (*(volatile uint32_t *)((base) + 0x18UL))
#define TIM_CCMR2(base) (*(volatile uint32_t *)((base) + 0x1CUL))
#define TIM_CCER(base) (*(volatile uint32_t *)((base) + 0x20UL))
#define TIM_PSC(base) (*(volatile uint32_t *)((base) + 0x28UL))
#define TIM_ARR(base) (*(volatile uint32_t *)((base) + 0x2CUL))
#define TIM_CCR1(base) (*(volatile uint32_t *)((base) + 0x34UL))
#define TIM_CCR2(base) (*(volatile uint32_t *)((base) + 0x38UL))
#define TIM_CCR3(base) (*(volatile uint32_t *)((base) + 0x3CUL))
#define TIM_BDTR(base) (*(volatile uint32_t *)((base) + 0x44UL))
#define RCC_AHB4ENR_GPIOAEN (1UL << 0)
#define RCC_AHB4ENR_GPIOBEN (1UL << 1)
#define RCC_AHB4ENR_GPIOCEN (1UL << 2)
#define RCC_AHB4ENR_GPIODEN (1UL << 3)
#define RCC_AHB4ENR_GPIOEEN (1UL << 4)
#define RCC_AHB4ENR_GPIOGEN (1UL << 6)

#define R_EN_ALL_PIN 0U
#define L_EN_ALL_PIN 1U
#define USER_LED_PIN 7U
#define M1_RPWM_MASK (1UL << 10)
#define M2_RPWM_MASK (1UL << 14)
#define M3_RPWM_MASK (1UL << 6)
#define M4_RPWM_MASK (1UL << 6)
#define M5_RPWM_MASK (1UL << 5)
#define M6_RPWM_MASK (1UL << 12)
#define M1_LPWM_MASK (1UL << 11)
#define M2_LPWM_MASK (1UL << 13)
#define M3_LPWM_MASK (1UL << 7)
#define M4_LPWM_MASK (1UL << 7)
#define M5_LPWM_MASK (1UL << 6)
#define MOTOR_E_MASK ((1UL << 5) | (1UL << 6) | (1UL << 10) | (1UL << 11) | (1UL << 13) | (1UL << 14))
#define MOTOR_A_MASK ((1UL << 6) | (1UL << 7))
#define MOTOR_C_MASK ((1UL << 6) | (1UL << 7))
#define MOTOR_D_MASK ((1UL << 12) | (1UL << 13) | (1UL << 14) | (1UL << 15))
#define PWM_PERIOD_TICKS 3200U
#define PWM_DUTY_TICKS 1280U

/* Read through SWD: signed quadrature count and valid A/B state transitions. */
volatile int32_t encoderCounts[6];
volatile uint32_t encoderTransitions[6];
volatile uint32_t encoderPeakCounts[6];
static uint8_t encoderStates[6];

static void configureOutput(uintptr_t base, uint32_t pin)
{
    GPIO_MODER(base) &= ~(3UL << (pin * 2U));
    GPIO_MODER(base) |= 1UL << (pin * 2U);
}

static void configureInput(uintptr_t base, uint32_t pin)
{
    GPIO_MODER(base) &= ~(3UL << (pin * 2U));
}

static void configureInputPullup(uintptr_t base, uint32_t pin)
{
    configureInput(base, pin);
    GPIO_PUPDR(base) &= ~(3UL << (pin * 2U));
    GPIO_PUPDR(base) |= 1UL << (pin * 2U);
}

static void configurePwmPin(uintptr_t base, uint32_t pin, uint32_t alternateFunction)
{
    GPIO_MODER(base) &= ~(3UL << (pin * 2U));
    GPIO_MODER(base) |= 2UL << (pin * 2U);
    if (pin < 8U) {
        GPIO_AFRL(base) &= ~(15UL << (pin * 4U));
        GPIO_AFRL(base) |= alternateFunction << (pin * 4U);
    } else {
        const uint32_t shift = (pin - 8U) * 4U;
        GPIO_AFRH(base) &= ~(15UL << shift);
        GPIO_AFRH(base) |= alternateFunction << shift;
    }
}

static void configurePwmTimer(uintptr_t base, uint32_t ccmr1, uint32_t ccmr2,
                              uint32_t ccer, uint32_t ccr1, uint32_t ccr2, uint32_t ccr3,
                              uint32_t requiresMainOutputEnable)
{
    TIM_CR1(base) = 0U;
    TIM_PSC(base) = 0U;
    TIM_ARR(base) = PWM_PERIOD_TICKS - 1U;
    TIM_CCR1(base) = ccr1;
    TIM_CCR2(base) = ccr2;
    TIM_CCR3(base) = ccr3;
    TIM_CCMR1(base) = ccmr1;
    TIM_CCMR2(base) = ccmr2;
    TIM_CCER(base) = ccer;
    if (requiresMainOutputEnable != 0U) {
        TIM_BDTR(base) = 1UL << 15U;
    }
    TIM_EGR(base) = 1UL;
    TIM_CR1(base) = (1UL << 7U) | 1UL;
}

static void updateEncoder(uint32_t index, uint8_t state)
{
    const uint8_t transition = (uint8_t)((encoderStates[index] << 2U) | state);

    if (transition == 1U || transition == 7U || transition == 14U || transition == 8U) {
        ++encoderCounts[index];
        ++encoderTransitions[index];
    } else if (transition == 2U || transition == 11U || transition == 13U || transition == 4U) {
        --encoderCounts[index];
        ++encoderTransitions[index];
    }
    encoderStates[index] = state;

    const int32_t count = encoderCounts[index];
    const uint32_t magnitude = (count < 0) ? (uint32_t)(-count) : (uint32_t)count;
    if (magnitude > encoderPeakCounts[index]) {
        encoderPeakCounts[index] = magnitude;
    }
}

static void sampleEncoders(void)
{
    const uint32_t idrA = GPIO_IDR(GPIOA_BASE);
    const uint32_t idrC = GPIO_IDR(GPIOC_BASE);
    const uint32_t idrD = GPIO_IDR(GPIOD_BASE);
    const uint32_t idrE = GPIO_IDR(GPIOE_BASE);

    updateEncoder(0U, (uint8_t)(((idrE >> 8U) & 1UL) | (((idrE >> 9U) & 1UL) << 1U)));
    updateEncoder(1U, (uint8_t)(((idrE >> 12U) & 1UL) | (((idrE >> 15U) & 1UL) << 1U)));
    updateEncoder(2U, (uint8_t)(((idrA >> 4U) & 1UL) | (((idrA >> 5U) & 1UL) << 1U)));
    updateEncoder(3U, (uint8_t)(((idrC >> 10U) & 1UL) | (((idrC >> 11U) & 1UL) << 1U)));
    updateEncoder(4U, (uint8_t)(((idrE >> 2U) & 1UL) | (((idrE >> 3U) & 1UL) << 1U)));
    updateEncoder(5U, (uint8_t)(((idrD >> 14U) & 1UL) | (((idrD >> 15U) & 1UL) << 1U)));
}

static void stopAllMotors(void)
{
    GPIO_BSRR(GPIOD_BASE) = 1UL << (R_EN_ALL_PIN + 16U);
    GPIO_BSRR(GPIOD_BASE) = 1UL << (L_EN_ALL_PIN + 16U);
    GPIO_BSRR(GPIOE_BASE) = MOTOR_E_MASK << 16U;
    GPIO_BSRR(GPIOA_BASE) = MOTOR_A_MASK << 16U;
    GPIO_BSRR(GPIOC_BASE) = MOTOR_C_MASK << 16U;
    GPIO_BSRR(GPIOD_BASE) = MOTOR_D_MASK << 16U;
}

static void runAllMotors(void)
{
    stopAllMotors();

    /* PWM starts while both HW-039 enables are LOW. */
    configurePwmTimer(TIM1_BASE, (6UL << 12U) | (1UL << 11U),
                      (6UL << 4U) | (1UL << 3U),
                      (1UL << 4U) | (1UL << 8U),
                      0U, PWM_DUTY_TICKS, PWM_DUTY_TICKS, 1U);
    configurePwmTimer(TIM3_BASE, (6UL << 12U) | (1UL << 11U),
                      (6UL << 4U) | (1UL << 3U),
                      (1UL << 4U) | (1UL << 8U),
                      0U, PWM_DUTY_TICKS, PWM_DUTY_TICKS, 0U);
    configurePwmTimer(TIM4_BASE, (6UL << 4U) | (1UL << 3U), 0U,
                      1UL, PWM_DUTY_TICKS, 0U, 0U, 0U);
    configurePwmTimer(TIM8_BASE, (6UL << 12U) | (1UL << 11U), 0U,
                      1UL << 4U, 0U, PWM_DUTY_TICKS, 0U, 1U);
    configurePwmTimer(TIM15_BASE, (6UL << 12U) | (1UL << 11U), 0U,
                      1UL << 4U, 0U, PWM_DUTY_TICKS, 0U, 1U);

    GPIO_BSRR(GPIOD_BASE) = 1UL << R_EN_ALL_PIN;
    GPIO_BSRR(GPIOD_BASE) = 1UL << L_EN_ALL_PIN;

    for (;;) {
        sampleEncoders();
    }
}

int main(void)
{
    RCC_AHB4ENR |= RCC_AHB4ENR_GPIOAEN | RCC_AHB4ENR_GPIOBEN |
                   RCC_AHB4ENR_GPIOCEN | RCC_AHB4ENR_GPIODEN |
                   RCC_AHB4ENR_GPIOEEN | RCC_AHB4ENR_GPIOGEN;
    RCC_APB1LENR |= (1UL << 1U) | (1UL << 2U);  /* TIM3, TIM4 */
    RCC_APB2ENR |= (1UL << 0U) | (1UL << 1U) | (1UL << 16U);  /* TIM1, TIM8, TIM15 */
    (void)RCC_AHB4ENR;
    (void)RCC_APB1LENR;
    (void)RCC_APB2ENR;

    configureOutput(GPIOD_BASE, R_EN_ALL_PIN);
    configureOutput(GPIOD_BASE, L_EN_ALL_PIN);
    configureOutput(GPIOE_BASE, 10U); configureOutput(GPIOE_BASE, 11U);
    configureOutput(GPIOE_BASE, 13U); configureOutput(GPIOE_BASE, 14U);
    configureOutput(GPIOE_BASE, 5U); configureOutput(GPIOE_BASE, 6U);
    configureOutput(GPIOA_BASE, 6U); configureOutput(GPIOA_BASE, 7U);
    configureOutput(GPIOC_BASE, 6U); configureOutput(GPIOC_BASE, 7U);
    configureOutput(GPIOD_BASE, 12U); configureOutput(GPIOD_BASE, 13U);
    configureOutput(GPIOD_BASE, 14U); configureOutput(GPIOD_BASE, 15U);
    configureOutput(GPIOG_BASE, USER_LED_PIN);
    configureInputPullup(GPIOE_BASE, 8U); configureInputPullup(GPIOE_BASE, 9U);
    configureInputPullup(GPIOE_BASE, 12U); configureInputPullup(GPIOE_BASE, 15U);
    configureInputPullup(GPIOA_BASE, 4U); configureInputPullup(GPIOA_BASE, 5U);
    configureInputPullup(GPIOC_BASE, 10U); configureInputPullup(GPIOC_BASE, 11U);
    configureInputPullup(GPIOE_BASE, 2U); configureInputPullup(GPIOE_BASE, 3U);
    configureInputPullup(GPIOD_BASE, 14U); configureInputPullup(GPIOD_BASE, 15U);
    GPIO_BSRR(GPIOG_BASE) = 1UL << USER_LED_PIN;
    stopAllMotors();

    /* Active forward-direction PWM pins; each opposite PWM remains GPIO LOW. */
    configurePwmPin(GPIOE_BASE, 11U, 1U); /* M1 LPWM, TIM1_CH2 */
    configurePwmPin(GPIOE_BASE, 13U, 1U); /* M2 LPWM, TIM1_CH3 */
    configurePwmPin(GPIOA_BASE, 7U, 2U);  /* M3 LPWM, TIM3_CH2 */
    configurePwmPin(GPIOC_BASE, 7U, 3U);  /* M4 LPWM, TIM8_CH2 */
    configurePwmPin(GPIOE_BASE, 6U, 4U);  /* M5 LPWM, TIM15_CH2 */
    configurePwmPin(GPIOD_BASE, 12U, 2U); /* M6 RPWM, TIM4_CH1 */
    sampleEncoders();

    runAllMotors();
}
