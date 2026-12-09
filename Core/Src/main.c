/**
 ******************************************************************************
 * @file           : main.c
 * @brief          : TODA state machine
 ******************************************************************************
 */

#include <stdint.h>
#include "stm32l476xx.h"
#include "Time.h"
#include "TDOA.h"
#include "Ultrasonic.h"
#include "Motors.h"
#include "GlobalVariables.h"

#define TDOA_COLLECT_TIMEOUT_TICKS   500U
#define TDOA_BLANK_MS                50U
#define ULTRASONIC_TRIGGER_DISTANCE_CM  350U
#define DISTANCE_CHECK_TIMEOUT_MS    5000U
#define BUTTON_DEBOUNCE_MS           50U
#define BUTTON_DOUBLE_MS             400U
#define DEVICE_ARMING_TIME_S		 15U
#define DEVICE_MUSIC_TIME_MS		 10000U

volatile char DeviceState;

static volatile unsigned int LastButtonTick;
static volatile uint8_t ButtonPressCount;
static volatile uint8_t ButtonSingleEvent;
static volatile uint8_t ButtonDoubleEvent;
static volatile uint32_t distance_cm;
static volatile float LastSoundAngleDeg;


static void UserLED_Toggle(void)
{
	GPIOA->ODR ^= GPIO_ODR_OD5;
}
static void UserLED_Set(uint8_t IsLEDOn)
{
	if (IsLEDOn){
		GPIOA->ODR |= GPIO_ODR_OD5;
	}
	else
	{
		GPIOA->ODR &= ~GPIO_ODR_OD5;
	}
}

static void UserLED_Init(void)
{
	RCC->AHB2ENR |= RCC_AHB2ENR_GPIOAEN;
	(void)RCC->AHB2ENR;

	GPIOA->MODER &= ~(GPIO_MODER_MODE5);
	GPIOA->MODER |=  GPIO_MODER_MODE5_0;

	GPIOA->OTYPER  &= ~(GPIO_OTYPER_OT5);
	GPIOA->PUPDR   &= ~(GPIO_PUPDR_PUPD5);
	GPIOA->OSPEEDR &= ~(GPIO_OSPEEDR_OSPEED5);
}

static void Buzzer_Set(uint8_t IsBuzzerOn)
{
	if (IsBuzzerOn){
		GPIOA->ODR |= GPIO_ODR_OD4;
	}
	else
	{
		GPIOA->ODR &= ~GPIO_ODR_OD4;
	}
}
static void Buzzer_Init(void)
{
	RCC->AHB2ENR |= RCC_AHB2ENR_GPIOAEN;
	(void)RCC->APB2ENR;

	GPIOA->MODER &= ~(GPIO_MODER_MODE4);
	GPIOA->MODER |= (GPIO_MODER_MODE4_0);

	GPIOA->OTYPER  &= ~(GPIO_OTYPER_OT4);
	GPIOA->PUPDR   &= ~(GPIO_PUPDR_PUPD4);
	GPIOA->OSPEEDR &= ~(GPIO_OSPEEDR_OSPEED4);
}

static void UserButton_Init(void)
{
	RCC->AHB2ENR |= RCC_AHB2ENR_GPIOCEN;
	RCC->APB2ENR |= RCC_APB2ENR_SYSCFGEN;
	(void)RCC->APB2ENR;

	GPIOC->MODER &= ~(3U << (13U * 2U));
	GPIOC->PUPDR &= ~(3U << (13U * 2U));

	SYSCFG->EXTICR[3] = (SYSCFG->EXTICR[3] & ~SYSCFG_EXTICR4_EXTI13)
	                  | SYSCFG_EXTICR4_EXTI13_PC;

	EXTI->IMR1  |=  EXTI_IMR1_IM13;
	EXTI->FTSR1 |=  EXTI_FTSR1_FT13;
	EXTI->RTSR1 &= ~EXTI_RTSR1_RT13;
	EXTI->PR1 = EXTI_PR1_PIF13;

	NVIC_EnableIRQ(EXTI15_10_IRQn);
}

void EXTI15_10_IRQHandler(void)
{
	if (EXTI->PR1 & EXTI_PR1_PIF13) {
		EXTI->PR1 = EXTI_PR1_PIF13;

		if (LastButtonTick != 0U
		    && (Ticks - LastButtonTick) < (BUTTON_DEBOUNCE_MS * 1000U / SYSTICK_PERIOD_US)) {
			return;
		}
		LastButtonTick = Ticks;

		if (ButtonPressCount < 2U) {
			ButtonPressCount++;
		}
	}
}

/* Call from the main loop. The IRQ only counts debounced presses. */
static void UserButton_Update(void)
{
	if (ButtonPressCount >= 2U) {
		ButtonPressCount = 0U;
		ButtonDoubleEvent = 1U;
		return;
	}

	if (ButtonPressCount == 1U
	    && (Ticks - LastButtonTick) >= (BUTTON_DOUBLE_MS * 1000U / SYSTICK_PERIOD_US)) {
		ButtonPressCount = 0U;
		ButtonSingleEvent = 1U;
	}
}

int main(void)
{
	uint8_t Capturing = 0U;
	uint32_t Capture_Start_Time = 0U;
	uint32_t DistanceCheckStart = 0U;
	LastSoundAngleDeg = 0.0f;

	SysTick_Enable();
	UserLED_Init();
	Buzzer_Init();
	UserButton_Init();
	Ultrasonic_Init();
	Stepper_Init();
	Servo_Init();
	TDOA_Init(200);

	DeviceState = 0;

	while (1) {
		UserButton_Update();

		switch (DeviceState) {
		case 0: /* Asleep */
			if (ButtonDoubleEvent) {
				ButtonDoubleEvent = 0U;
				ButtonSingleEvent = 0U;

				/* Servo arm is in the incorrect position*/
				if (ServoAngle == SERVO_BACKWARDS_ANGLE) break;

				/*Grace period to step away from device as its arming*/
				for (int i = 0; i < DEVICE_ARMING_TIME_S; i++)
				{
					delay_ms(1000);
					UserLED_Toggle();
				}
				UserLED_Set(1U);

				TDOA_Enable();
				Capturing = 0U;
				DeviceState = 1;
			} else if (ButtonSingleEvent) {
				ButtonSingleEvent = 0U;
				Servo_Toggle();
			}
			break;

		case 1: /* Listening */
		{
			uint8_t Num_MicrophonesTriggered = (uint8_t)(IgnoreSound_Microphone1
			                                + IgnoreSound_Microphone2
			                                + IgnoreSound_Microphone3);

			if (Num_MicrophonesTriggered == 0U) {
				Capturing = 0U;
				break;
			}

			if (!Capturing) {
				Capturing = 1U;
				Capture_Start_Time = TDOA_EarliestCaptureTick();
			}

			if (Num_MicrophonesTriggered == 3U) {
				LastSoundAngleDeg = TDOA_ComputeDirectionDegrees();
				TDOA_Disable();
				Capturing = 0U;
				DeviceState = 2;
			} else if ((Ticks - Capture_Start_Time) > TDOA_COLLECT_TIMEOUT_TICKS) {
				TDOA_Disable();
				delay_ms(TDOA_BLANK_MS);
				TDOA_Enable();
				Capturing = 0U;
			}
			break;
		}

		case 2: /* Turn toward the sound, then range-find */
		{
			float angle = LastSoundAngleDeg;
			uint32_t degrees = (uint32_t)((angle < 0.0f) ? -angle : angle);

			Stepper_Enable();
			Stepper_Rotate(degrees, angle > 0.0f);
			Stepper_Disable();

			Ultrasonic_Enable();
			DistanceCheckStart = Ticks;
			DeviceState = 3;
			break;
		}

		case 3: /* Distance checking */
		{
			distance_cm = Ultrasonic_GetDistance();

			if (distance_cm != ULTRASONIC_NO_ECHO
			    && distance_cm < ULTRASONIC_TRIGGER_DISTANCE_CM) {
				Ultrasonic_Disable();
				DeviceState = 4;
			} else if ((Ticks - DistanceCheckStart) > (DISTANCE_CHECK_TIMEOUT_MS * 1000U / SYSTICK_PERIOD_US)) {
				Ultrasonic_Disable();
				TDOA_Enable();
				Capturing = 0U;
				DeviceState = 1;
			}
			break;
		}

		case 4: /* Firing */
		{
			Servo_SetBackward();

			Buzzer_Set(1U);
			delay_ms(DEVICE_MUSIC_TIME_MS);
			Buzzer_Set(0U);

			UserLED_Set(0U);
			DeviceState = 0;
			break;
		}
		default:
			DeviceState = 0;
			break;
		}
	}
}
