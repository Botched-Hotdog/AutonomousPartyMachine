#include <stdint.h>
#include "Ultrasonic.h"
#include "stm32l476xx.h"
#include "Time.h"

/*
 * HC-SR04 on PA1 (TRIG) and PA0 (ECHO).
 * ECHO is divided down to 3.3 V before the pin, so PA0 is a normal input.
 * TIM2 is a 1 us counter only while HCLK is 4 MHz (PSC = 3).
 * HC-SR04 wants ~60 ms between triggers. Echo timing out means no target.
 */
#define ECHO_PIN                 (1U << 0)   /* PA0 */
#define TRIG_PIN                 (1U << 1)   /* PA1 */
#define TRIG_PULSE_US            15U      /* HC-SR04 requires at least 10 us */
#define MIN_GAP_US               60000U      /* 60 ms between chirps */
#define ECHO_RISE_TIMEOUT_US     30000U      /* wait for echo to start */
#define ECHO_FALL_TIMEOUT_US     38000U      /* ~4 m round trip */

static uint32_t last_chirp_cnt;
static uint8_t sensor_enabled;

static void WaitGap(void)
{
	while ((TIM2->CNT - last_chirp_cnt) < MIN_GAP_US) {
		/* HC-SR04 needs this quiet time before the next trigger */
	}
}

static void Chirp(void)
{
	uint32_t t0;

	/* delay_us() is one SysTick (10 us) and can return early, so the
	 * trigger is timed from TIM2 and is always a full 15 us. */
	GPIOA->BSRR = TRIG_PIN;
	t0 = TIM2->CNT;
	while ((TIM2->CNT - t0) < TRIG_PULSE_US) {
	}
	GPIOA->BSRR = TRIG_PIN << 16;
	last_chirp_cnt = TIM2->CNT;
}

void Ultrasonic_Init(void)
{
	RCC->APB1ENR1 |= RCC_APB1ENR1_TIM2EN;
	RCC->AHB2ENR |= RCC_AHB2ENR_GPIOAEN;

	/* PA0 input (echo), PA1 output (trig). Leave every other pin alone. */
	GPIOA->MODER &= ~((3U << 0) | (3U << 2));
	GPIOA->MODER |=  (1U << 2);
	GPIOA->PUPDR &= ~((3U << 0) | (3U << 2));
	GPIOA->OTYPER &= ~TRIG_PIN;
	GPIOA->BSRR = TRIG_PIN << 16;

	TIM2->PSC = 3;                 /* 4 MHz / 4 = 1 MHz -> 1 us per tick */
	TIM2->ARR = 0xFFFFFFFFU;
	TIM2->CR1 &= ~TIM_CR1_DIR;     /* count up */
	TIM2->CR1 &= ~TIM_CR1_CEN;     /* stays off until Ultrasonic_Enable() */
	sensor_enabled = 0U;
}

void Ultrasonic_Enable(void)
{
	TIM2->CR1 |= TIM_CR1_CEN;
	/* First reading after enable should not wait a full gap. */
	last_chirp_cnt = TIM2->CNT - MIN_GAP_US;
	sensor_enabled = 1U;
}

void Ultrasonic_Disable(void)
{
	sensor_enabled = 0U;
	TIM2->CR1 &= ~TIM_CR1_CEN;
}

uint32_t Ultrasonic_GetDistance(void)
{
	uint32_t t0;
	uint32_t duration_us;

	if (!sensor_enabled) {
		return ULTRASONIC_NO_ECHO;
	}

	WaitGap();

	/* Don't start a new ping while the previous echo is still high. */
	t0 = TIM2->CNT;
	while ((GPIOA->IDR & ECHO_PIN) != 0U) {
		if ((TIM2->CNT - t0) > ECHO_FALL_TIMEOUT_US) {
			return ULTRASONIC_NO_ECHO;
		}
	}

	Chirp();

	/* TIM2 keeps free-running so the 60 ms gap stays valid. */
	t0 = TIM2->CNT;
	while ((GPIOA->IDR & ECHO_PIN) == 0U) {
		if ((TIM2->CNT - t0) > ECHO_RISE_TIMEOUT_US) {
			return ULTRASONIC_NO_ECHO;
		}
	}

	t0 = TIM2->CNT;
	while ((GPIOA->IDR & ECHO_PIN) != 0U) {
		if ((TIM2->CNT - t0) > ECHO_FALL_TIMEOUT_US) {
			return ULTRASONIC_NO_ECHO;
		}
	}
	duration_us = TIM2->CNT - t0;

	/* cm = us * (343 m/s) / 2 / 10000 */
	return (duration_us * 343U) / 20000U;
}
