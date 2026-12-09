#ifndef SRC_MOTORS_H_
#define SRC_MOTORS_H_

#include <stdint.h>

#define SERVO_BACKWARDS_ANGLE 	0U
#define SERVO_FORWARDS_ANGLE 	180U

void Stepper_Init(void);
void Stepper_Enable(void);
void Stepper_Disable(void);
void Stepper_Rotate(uint32_t degrees, uint8_t IsClockwise);

void Servo_Init(void);
void Servo_SetForward();
void Servo_SetBackward();
void Servo_Toggle();

#endif /* SRC_MOTORS_H_ */
