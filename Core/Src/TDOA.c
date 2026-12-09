#include <math.h>
#include "stm32l476xx.h"
#include "GlobalVariables.h"
#include "Time.h"
#include "TDOA.h"

/*
 * Mic1: PB0 = ADC1_IN15
 * Mic2: PB1 = ADC2_IN16
 * Mic3: PC0 = ADC3_IN1   (PB2 has no ADC on STM32L476 — use PC0 instead)
 *
 * Analog watchdog 1 fires when a conversion is outside [baseline ± margin].
 *
 * Array geometry (equilateral, side 220 mm), centroid at origin:
 *   +Y = forward (0°), +X = right
 *   Mic1 is opposite the front (180°). Mic2 is 60° left, Mic3 is 60° right.
 */
#define MIC1_ADC_CHANNEL     15U
#define MIC2_ADC_CHANNEL     16U
#define MIC3_ADC_CHANNEL      1U

#define BASELINE_SAMPLES     64U
#define BASELINE_DISCARD     8U

#define SOUND_SPEED_MPS      343.0f
#define MIC_SIDE_M           0.220f
/* Distance centroid → vertex for equilateral triangle: side / √3 */
#define MIC_RADIUS_M         (MIC_SIDE_M * 0.57735026919f)
#define TICK_PERIOD_S        0.00001f   /* must match SysTick 10 us ticks */
#define RAD_TO_DEG           (180.0f / 3.14159265f)

/* Definitions for globals declared in GlobalVariables.h */
volatile char IgnoreSound_Microphone1;
volatile char IgnoreSound_Microphone2;
volatile char IgnoreSound_Microphone3;
volatile unsigned int TimeOfLastSound_Microphone1;
volatile unsigned int TimeOfLastSound_Microphone2;
volatile unsigned int TimeOfLastSound_Microphone3;

static void ADC_CommonClock_Init(void)
{
	static uint8_t done;

	if (done) {
		return;
	}

	RCC->AHB2ENR |= RCC_AHB2ENR_ADCEN;
	(void)RCC->AHB2ENR;
	ADC123_COMMON->CCR = (ADC123_COMMON->CCR & ~ADC_CCR_CKMODE)
	                   | ADC_CCR_CKMODE_0;   /* HCLK/1 */
	done = 1U;
}

static void ADC_PowerUpAndCalibrate(ADC_TypeDef *adc)
{
	adc->CR &= ~ADC_CR_DEEPPWD;
	adc->CR |=  ADC_CR_ADVREGEN;
	delay_us(20U);   /* tADCVREG_STUP */

	adc->CR &= ~ADC_CR_ADCALDIF;   /* single-ended */
	adc->CR |=  ADC_CR_ADCAL;
	while (adc->CR & ADC_CR_ADCAL) {
		/* wait */
	}
}

static uint16_t Mic_MeasureBaseline(ADC_TypeDef *adc)
{
	uint32_t sum = 0U;
	uint32_t i;

	adc->ISR = ADC_ISR_EOC | ADC_ISR_OVR;
	adc->CR |= ADC_CR_ADSTART;

	/* Discard a few samples while the input settles */
	for (i = 0U; i < BASELINE_DISCARD; i++) {
		while (!(adc->ISR & ADC_ISR_EOC)) {
			/* wait */
		}
		adc->ISR = ADC_ISR_EOC;
		(void)adc->DR;
	}

	for (i = 0U; i < BASELINE_SAMPLES; i++) {
		while (!(adc->ISR & ADC_ISR_EOC)) {
			/* wait */
		}
		adc->ISR = ADC_ISR_EOC;
		sum += adc->DR & 0xFFFFU;
	}

	adc->CR |= ADC_CR_ADSTP;
	while (adc->CR & ADC_CR_ADSTP) {
		/* wait */
	}

	return (uint16_t)(sum / BASELINE_SAMPLES);
}

static void Mic_ApplyAwdWindow(ADC_TypeDef *adc, uint16_t channel, uint16_t awd_margin)
{
	uint16_t baseline = Mic_MeasureBaseline(adc);
	uint16_t low_thresh  = (baseline > awd_margin) ? (uint16_t)(baseline - awd_margin) : 0U;
	uint16_t high_thresh = (uint16_t)(((uint32_t)baseline + awd_margin > 4095U)
	                       ? 4095U
	                       : (baseline + awd_margin));

	adc->TR1 = ((uint32_t)high_thresh << 16) | ((uint32_t)low_thresh & 0xFFFU);
	adc->CFGR |= ADC_CFGR_AWD1EN
	          |  ADC_CFGR_AWD1SGL
	          |  ((uint32_t)channel << 26);   /* AWD1CH */
	adc->ISR = ADC_ISR_AWD1;
	adc->IER = ADC_IER_AWD1IE;
}

static void Mic1_ADC1_AWD_Init(uint16_t awd_margin)
{
	/* --- GPIO: PB0 analog --- */
	RCC->AHB2ENR |= RCC_AHB2ENR_GPIOBEN;
	(void)RCC->AHB2ENR;

	GPIOB->MODER |=  (3U << (0U * 2U));
	GPIOB->PUPDR &= ~(3U << (0U * 2U));
	GPIOB->ASCR  |=  (1U << 0U);

	ADC_CommonClock_Init();
	ADC_PowerUpAndCalibrate(ADC1);

	/* Baseline pass: continuous + overrun overwrite; AWD off */
	ADC1->CFGR = ADC_CFGR_CONT | ADC_CFGR_OVRMOD;

	/* Sampling time IN15: 47.5 ADC cycles */
	ADC1->SMPR2 = (ADC1->SMPR2 & ~ADC_SMPR2_SMP15) | ADC_SMPR2_SMP15_2;

	ADC1->SQR1 = (0U << 0) | (MIC1_ADC_CHANNEL << 6);

	ADC1->ISR = ADC_ISR_ADRDY;
	ADC1->CR |= ADC_CR_ADEN;
	while (!(ADC1->ISR & ADC_ISR_ADRDY)) {
		/* wait */
	}

	Mic_ApplyAwdWindow(ADC1, MIC1_ADC_CHANNEL, awd_margin);
	NVIC_EnableIRQ(ADC1_2_IRQn);
}

static void Mic2_ADC2_AWD_Init(uint16_t awd_margin)
{
	/* --- GPIO: PB1 analog --- */
	RCC->AHB2ENR |= RCC_AHB2ENR_GPIOBEN;
	(void)RCC->AHB2ENR;

	GPIOB->MODER |=  (3U << (1U * 2U));
	GPIOB->PUPDR &= ~(3U << (1U * 2U));
	GPIOB->ASCR  |=  (1U << 1U);

	ADC_CommonClock_Init();
	ADC_PowerUpAndCalibrate(ADC2);

	ADC2->CFGR = ADC_CFGR_CONT | ADC_CFGR_OVRMOD;

	/* Sampling time IN16: 47.5 ADC cycles */
	ADC2->SMPR2 = (ADC2->SMPR2 & ~ADC_SMPR2_SMP16) | ADC_SMPR2_SMP16_2;

	ADC2->SQR1 = (0U << 0) | (MIC2_ADC_CHANNEL << 6);

	ADC2->ISR = ADC_ISR_ADRDY;
	ADC2->CR |= ADC_CR_ADEN;
	while (!(ADC2->ISR & ADC_ISR_ADRDY)) {
		/* wait */
	}

	Mic_ApplyAwdWindow(ADC2, MIC2_ADC_CHANNEL, awd_margin);
	NVIC_EnableIRQ(ADC1_2_IRQn);   /* shared vector for ADC1 and ADC2 */
}

static void Mic3_ADC3_AWD_Init(uint16_t awd_margin)
{
	/* --- GPIO: PC0 analog (ADC3_IN1) --- */
	RCC->AHB2ENR |= RCC_AHB2ENR_GPIOCEN;
	(void)RCC->AHB2ENR;

	GPIOC->MODER |=  (3U << (0U * 2U));
	GPIOC->PUPDR &= ~(3U << (0U * 2U));
	GPIOC->ASCR  |=  (1U << 0U);

	ADC_CommonClock_Init();
	ADC_PowerUpAndCalibrate(ADC3);

	ADC3->CFGR = ADC_CFGR_CONT | ADC_CFGR_OVRMOD;

	/* Sampling time IN1: 47.5 ADC cycles */
	ADC3->SMPR1 = (ADC3->SMPR1 & ~ADC_SMPR1_SMP1) | ADC_SMPR1_SMP1_2;

	ADC3->SQR1 = (0U << 0) | (MIC3_ADC_CHANNEL << 6);

	ADC3->ISR = ADC_ISR_ADRDY;
	ADC3->CR |= ADC_CR_ADEN;
	while (!(ADC3->ISR & ADC_ISR_ADRDY)) {
		/* wait */
	}

	Mic_ApplyAwdWindow(ADC3, MIC3_ADC_CHANNEL, awd_margin);
	NVIC_EnableIRQ(ADC3_IRQn);
}

void TDOA_Init(uint16_t awd_margin)
{
	IgnoreSound_Microphone1 = 1U;
	IgnoreSound_Microphone2 = 1U;
	IgnoreSound_Microphone3 = 1U;
	TimeOfLastSound_Microphone1 = 0U;
	TimeOfLastSound_Microphone2 = 0U;
	TimeOfLastSound_Microphone3 = 0U;

	Mic1_ADC1_AWD_Init(awd_margin);
	Mic2_ADC2_AWD_Init(awd_margin);
	Mic3_ADC3_AWD_Init(awd_margin);
}

void TDOA_Enable(void)
{
	TimeOfLastSound_Microphone1 = 0U;
	TimeOfLastSound_Microphone2 = 0U;
	TimeOfLastSound_Microphone3 = 0U;

	ADC1->ISR = ADC_ISR_AWD1;
	ADC2->ISR = ADC_ISR_AWD1;
	ADC3->ISR = ADC_ISR_AWD1;

	ADC1->IER |= ADC_IER_AWD1IE;
	ADC2->IER |= ADC_IER_AWD1IE;
	ADC3->IER |= ADC_IER_AWD1IE;

	ADC1->CR |= ADC_CR_ADSTART;
	ADC2->CR |= ADC_CR_ADSTART;
	ADC3->CR |= ADC_CR_ADSTART;

	IgnoreSound_Microphone1 = 0U;
	IgnoreSound_Microphone2 = 0U;
	IgnoreSound_Microphone3 = 0U;
}

void TDOA_Disable(void)
{
	IgnoreSound_Microphone1 = 1U;
	IgnoreSound_Microphone2 = 1U;
	IgnoreSound_Microphone3 = 1U;

	ADC1->IER &= ~ADC_IER_AWD1IE;
	ADC2->IER &= ~ADC_IER_AWD1IE;
	ADC3->IER &= ~ADC_IER_AWD1IE;

	if (ADC1->CR & ADC_CR_ADSTART) {
		ADC1->CR |= ADC_CR_ADSTP;
		while (ADC1->CR & ADC_CR_ADSTP) { }
	}
	if (ADC2->CR & ADC_CR_ADSTART) {
		ADC2->CR |= ADC_CR_ADSTP;
		while (ADC2->CR & ADC_CR_ADSTP) { }
	}
	if (ADC3->CR & ADC_CR_ADSTART) {
		ADC3->CR |= ADC_CR_ADSTP;
		while (ADC3->CR & ADC_CR_ADSTP) { }
	}
}

void ADC1_2_IRQHandler(void)
{
	if (ADC1->ISR & ADC_ISR_AWD1) {
		ADC1->ISR = ADC_ISR_AWD1;
		if (!IgnoreSound_Microphone1) {
			TimeOfLastSound_Microphone1 = Ticks;
			IgnoreSound_Microphone1 = 1;
			ADC1->IER &= ~ADC_IER_AWD1IE;   /* one-shot until TDOA_Enable */
		}
	}
	if (ADC2->ISR & ADC_ISR_AWD1) {
		ADC2->ISR = ADC_ISR_AWD1;
		if (!IgnoreSound_Microphone2) {
			TimeOfLastSound_Microphone2 = Ticks;
			IgnoreSound_Microphone2 = 1;
			ADC2->IER &= ~ADC_IER_AWD1IE;
		}
	}
}

void ADC3_IRQHandler(void)
{
	if (ADC3->ISR & ADC_ISR_AWD1) {
		ADC3->ISR = ADC_ISR_AWD1;
		if (!IgnoreSound_Microphone3) {
			TimeOfLastSound_Microphone3 = Ticks;
			IgnoreSound_Microphone3 = 1;
			ADC3->IER &= ~ADC_IER_AWD1IE;
		}
	}
}

/*
 * Far-field plane-wave TDOA:
 *   t_i = t0 - (r_i · û) / c     (û = unit vector toward the source)
 *   (r_j - r_i) · û = c * (t_i - t_j)
 *
 * With mic1 as reference, solve 2x2 for û from (t1-t2) and (t1-t3),
 * then angle = atan2(ûx, ûy): 0° forward, + toward mic3/right.
 */
float TDOA_ComputeDirectionDegrees(void)
{
	/* From +X, CCW: mic1 rear (270°), mic2 60° left of front (150°), mic3 60° right (30°). */
	const float r1x =  0.0f;
	const float r1y = -MIC_RADIUS_M;
	const float r2x = -0.5f * 1.73205078f * MIC_RADIUS_M; /* -R*√3/2 */
	const float r2y =  0.5f * MIC_RADIUS_M;
	const float r3x =  0.5f * 1.73205078f * MIC_RADIUS_M; /* +R*√3/2 */
	const float r3y =  0.5f * MIC_RADIUS_M;

	/* Signed tick deltas (mic1 relative to others) */
	const float dt12 = (float)((int)TimeOfLastSound_Microphone1
	                         - (int)TimeOfLastSound_Microphone2) * TICK_PERIOD_S;
	const float dt13 = (float)((int)TimeOfLastSound_Microphone1
	                         - (int)TimeOfLastSound_Microphone3) * TICK_PERIOD_S;

	/* (r2-r1)·û = c*dt12 , (r3-r1)·û = c*dt13 */
	const float a11 = r2x - r1x;
	const float a12 = r2y - r1y;
	const float a21 = r3x - r1x;
	const float a22 = r3y - r1y;
	const float b1  = SOUND_SPEED_MPS * dt12;
	const float b2  = SOUND_SPEED_MPS * dt13;

	const float det = a11 * a22 - a12 * a21;
	float ux = (a22 * b1 - a12 * b2) / det;
	float uy = (-a21 * b1 + a11 * b2) / det;

	const float norm = sqrtf(ux * ux + uy * uy);
	if (norm > 1e-6f) {
		ux /= norm;
		uy /= norm;
	}

	return atan2f(ux, uy) * RAD_TO_DEG;
}

uint32_t TDOA_EarliestCaptureTick(void)
{
	unsigned int start = 0xFFFFFFFFU;

	if (IgnoreSound_Microphone1 && TimeOfLastSound_Microphone1 < start) {
		start = TimeOfLastSound_Microphone1;
	}
	if (IgnoreSound_Microphone2 && TimeOfLastSound_Microphone2 < start) {
		start = TimeOfLastSound_Microphone2;
	}
	if (IgnoreSound_Microphone3 && TimeOfLastSound_Microphone3 < start) {
		start = TimeOfLastSound_Microphone3;
	}

	return start;
}
