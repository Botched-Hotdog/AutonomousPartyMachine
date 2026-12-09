#include "Time.h"
#include "stm32l476xx.h"
#include "GlobalVariables.h"

#define SYSTICK_HZ  (1000000U / SYSTICK_PERIOD_US)

volatile unsigned int Ticks;

void SysTick_Enable(void)
{
	Ticks = 0;
	SysTick->CTRL = 0;
	SysTick->LOAD = (HCLK_HZ / SYSTICK_HZ) - 1U;   /* 4 MHz / 100 kHz - 1 = 39 */
	SysTick->VAL  = 0;
	SysTick->CTRL = SysTick_CTRL_CLKSOURCE_Msk
	              | SysTick_CTRL_TICKINT_Msk
	              | SysTick_CTRL_ENABLE_Msk;
}

void SysTick_Disable(void)
{
	SysTick->CTRL = 0;
}

void SysTick_Handler(void)
{
	Ticks++;
}

void delay_us(uint32_t us)
{
	uint32_t ticks_needed = (us + SYSTICK_PERIOD_US - 1U) / SYSTICK_PERIOD_US;
	uint32_t start = Ticks;

	while ((Ticks - start) < ticks_needed) {
	}
}

void delay_ms(uint32_t ms)
{
	delay_us(ms * 1000U);
}
