#ifndef SRC_GLOBALVARIABLES_H_
#define SRC_GLOBALVARIABLES_H_
/*
Track current state of device and dictate how device responds to interrupts.
State 0: Device is Asleep. 100KHz clock; Only buttons are enabled.
State 1: Device is Listening. 4MHz clock; Systick and Microphones are enabled.
State 2: Device is Moving. 4MHz clock; Systick and Motors are enabled.
State 3: Device is Distance Checking. 4MHz clock; Systick and ultrasonic sensor are enabled.
State 4: Device is Firing. 100KHz clock; Buzzer and firing mechanism are enabled.

Transitions:
s0 → s1; Button for arming device was pressed, delay for activating the device has finished.
s1 → s2; Device collected valid input from microphones and produced a direction.
s2 → s3; Device finished rotating.
s3 → s1; Device could not detect target with distance sensor after a specified amount of time.
s3 → s4; Device found target and target moved within range.
s4 → s0; Device fired and played music for alloted time.
*/
extern volatile char DeviceState;

/*
Track elapsed time.
This value reset when DeviceState changes.
Used to track time between sending and receiving sound from the ultrasonic sensor.
Used to track time between sounds arriving at microphones (TDOA).
Used to track delay after device has been armed.
*/
extern volatile unsigned int Ticks;

/*
Track the time (current number of ticks) of the last chirp sent from the ultrasonic sensor.
Compare this against Ticks to get the total elapsed time.
*/
extern volatile unsigned int TimeOfLastChirp;

/*
After a mic latches a first arrival, IgnoreSound=1 so later AWD hits don't overwrite the stamp.
Cleared again when TDOA_Enable() re-arms for the next event.
*/
extern volatile char IgnoreSound_Microphone1;
extern volatile char IgnoreSound_Microphone2;
extern volatile char IgnoreSound_Microphone3;

/*
Track the time (current number of ticks) of the first sound picked up by each microphone.
0 means that mic has not latched in the current capture window.
*/
extern volatile unsigned int TimeOfLastSound_Microphone1;
extern volatile unsigned int TimeOfLastSound_Microphone2;
extern volatile unsigned int TimeOfLastSound_Microphone3;

#endif /* SRC_GLOBALVARIABLES_H_ */
