#include <stdint.h>
#include "Motors.h"
#include "stm32l476xx.h"
#include "Time.h"
#include "GlobalVariables.h"

#define SERVO_MIN 1000U
#define SERVO_MAX 2000U

#define STEP_PIN    (1U << 8)  //PA8
#define DIR_PIN     (1U << 9)  //PA9
#define ENABLE_PIN  (1U << 6)  //PB6

#define STEPS_PER_REV 200U

volatile unsigned int ServoAngle;

void Stepper_Init(void)
{
	//GPIOA and GPIOB clocks
	RCC->AHB2ENR |= RCC_AHB2ENR_GPIOAEN;
	RCC->AHB2ENR |= RCC_AHB2ENR_GPIOBEN;

    //initial output states
    GPIOA->BSRR = (STEP_PIN | DIR_PIN) << 16;
    GPIOB->BSRR = ENABLE_PIN;

    //PA8 and PA9 as output
    GPIOA->MODER &= ~((3U << 16) | (3U << 18));
    GPIOA->MODER |=  ((1U << 16) | (1U << 18));

    //PB6 as output
    GPIOB->MODER &= ~(3U << 12);
    GPIOB->MODER |=  (1U << 12);

    //outputs push-pull
    GPIOA->OTYPER &= ~(STEP_PIN | DIR_PIN);
    GPIOB->OTYPER &= ~ENABLE_PIN;

    //disable pupdr
    GPIOA->PUPDR &= ~((3U << 16) | (3U << 18));
    GPIOB->PUPDR &= ~(3U << 12);
}

void Stepper_Enable(void)
{
    //active low
    GPIOB->BSRR = ENABLE_PIN << 16;
}

void Stepper_Disable(void)
{
	 //active low
    GPIOB->BSRR = ENABLE_PIN;
}

static void Stepper_Move(uint32_t steps, uint8_t IsClockwise)
{
	if (IsClockwise)
    {
        GPIOA->BSRR = DIR_PIN;
    }
    else
    {
        GPIOA->BSRR = DIR_PIN << 16;
    }

    delay_ms(10);

    for (uint32_t i = 0; i < steps; i++)
    {
        GPIOA->BSRR = STEP_PIN;
        delay_ms(15);

        GPIOA->BSRR = STEP_PIN << 16;
        delay_ms(15);
    }
}

void Stepper_Rotate(uint32_t degrees, uint8_t IsClockwise)
{
    uint32_t steps = (degrees * STEPS_PER_REV + 180U) / 360U;

    Stepper_Move(steps, IsClockwise);
}


void Servo_Init(void)
{

    RCC->AHB2ENR |= RCC_AHB2ENR_GPIOAEN;      // Enable GPIOA and TIM3 clocks
    RCC->APB1ENR1 |= RCC_APB1ENR1_TIM3EN;

    GPIOA->MODER &= ~(3U << (6 * 2));
    GPIOA->MODER |=  (2U << (6 * 2));


    GPIOA->AFR[0] &= ~(0xFU << (6 * 4));      // Select AF2 (TIM3_CH1)
    GPIOA->AFR[0] |=  (2U << (6 * 4));

    GPIOA->OTYPER &= ~(1U << 6);              // PA6 as push-pull
    GPIOA->PUPDR &= ~(3U << (6 * 2));         // Disable pupd
    TIM3->CR1 = 0;                            // Disable timer during configuration
    TIM3->PSC = 3;                            // Set timer counting frequency to 1 MHz
    TIM3->ARR = 19999;                        // Set PWM period to 20 ms (50 Hz)
    TIM3->CCR1 = SERVO_MAX;                   // SERVO_BACKWARDS_ANGLE (0°) = 1000 us
    ServoAngle = SERVO_BACKWARDS_ANGLE;
    TIM3->CCMR1 = (6U << 4);                  // channel 1 for PWM mode 1
    TIM3->CCMR1 |= TIM_CCMR1_OC1PE;           // Enable ccr preload
    TIM3->CCER = TIM_CCER_CC1E;               // Enable channel 1 output, active high
    TIM3->CR1 |= TIM_CR1_ARPE;                // Enable auto-reload preload
    TIM3->EGR = TIM_EGR_UG;                   // Generate update event to load registers


    TIM3->CR1 |= TIM_CR1_CEN;                 // Start timer
}

static void Servo_SetAngle(uint32_t angle)
{
    if (ServoAngle == angle) return;

	// no more than 180
    if (angle > 180)
    {
        angle = 180;
    }
    ServoAngle = angle;

    // angle to pulse width in microseconds
    TIM3->CCR1 = SERVO_MIN + ((SERVO_MAX - SERVO_MIN) * angle) / 180;
}

void Servo_SetForward()
{
	Servo_SetAngle(SERVO_FORWARDS_ANGLE);
}

void Servo_SetBackward()
{
	Servo_SetAngle(SERVO_BACKWARDS_ANGLE);
}

void Servo_Toggle()
{
	(ServoAngle == SERVO_BACKWARDS_ANGLE) ? Servo_SetForward(): Servo_SetBackward();
}
