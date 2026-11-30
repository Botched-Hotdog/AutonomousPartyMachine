#include "Time.h"
#include "stm32l476xx.h"
#include "GlobalVariables.h"

/*
 * Wall-clock length of one SysTick interrupt.
 * 0.01 ms = 10 us -> 100000 ticks/second.
 *
 * LOAD is always recomputed from SystemCoreClock so one tick stays 10 us of
 * real time even when you change HCLK. Call SysTick_UpdateForNewClock() after
 * every clock change (see that function).
 *
 * Note: at 100 kHz HCLK, 10 us is only 1 CPU cycle — the handler cannot run.
 * Use a coarser SYSTICK_PERIOD_US in low-power modes, or keep SysTick off
 * (your asleep state) and only use 10 us ticks when awake at 4 MHz+.
 */
#define SYSTICK_PERIOD_US  10U
#define SYSTICK_HZ         (1000000U / SYSTICK_PERIOD_US)

/* Definitions for globals declared in GlobalVariables.h */
volatile unsigned int Ticks;


/*
 * Reprogram SysTick so interrupts still fire every SYSTICK_PERIOD_US of
 * wall time at the *current* SystemCoreClock.
 *
 * Call this whenever the system clock changes:
 *   1) write RCC clock registers
 *   2) SystemCoreClockUpdate();
 *   3) SysTick_UpdateForNewClock();
 *   4) optionally Ticks = 0;  (matches your GlobalVariables comment)
 */
void SysTick_UpdateForNewClock(void)
{
	/* Remember whether SysTick was running so a clock change doesn't turn it on/off */
	uint32_t was_enabled = SysTick->CTRL & SysTick_CTRL_ENABLE_Msk;
	uint32_t cycles_per_tick = SystemCoreClock / SYSTICK_HZ;

	/* Floor of 1: LOAD+1 counts per interrupt; never program zero period */
	if (cycles_per_tick == 0U) {
		cycles_per_tick = 1U;
	}

	SysTick->CTRL = 0;
	SysTick->LOAD = cycles_per_tick - 1U;
	SysTick->VAL  = 0;
	SysTick->CTRL = SysTick_CTRL_CLKSOURCE_Msk
	              | SysTick_CTRL_TICKINT_Msk
	              | was_enabled;
}

void SysTick_Enable(void)
{
	Ticks = 0;
	SysTick_UpdateForNewClock();          /* programs LOAD; keeps prior enable state */
	SysTick->CTRL |= SysTick_CTRL_ENABLE_Msk;
}

void SysTick_Disable(void)
{
	SysTick->CTRL = 0;
}


void SysTick_Handler(void)
{
	Ticks++;
}


/* Wait approximately `us` microseconds (multiple of SYSTICK_PERIOD_US). */
void delay_us(uint32_t us)
{
	uint32_t ticks_needed = (us + SYSTICK_PERIOD_US - 1U) / SYSTICK_PERIOD_US;
	uint32_t start = Ticks;

	while ((Ticks - start) < ticks_needed);
}

/* Wait approximately `ms` milliseconds. */
void delay_ms(uint32_t ms)
{
	delay_us(ms * 1000U);
}


