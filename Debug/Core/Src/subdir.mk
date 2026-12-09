################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (14.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Core/Src/Motors.c \
../Core/Src/TDOA.c \
../Core/Src/Time.c \
../Core/Src/Ultrasonic.c \
../Core/Src/main.c 

OBJS += \
./Core/Src/Motors.o \
./Core/Src/TDOA.o \
./Core/Src/Time.o \
./Core/Src/Ultrasonic.o \
./Core/Src/main.o 

C_DEPS += \
./Core/Src/Motors.d \
./Core/Src/TDOA.d \
./Core/Src/Time.d \
./Core/Src/Ultrasonic.d \
./Core/Src/main.d 


# Each subdirectory must supply rules for building sources it contributes
Core/Src/%.o Core/Src/%.su Core/Src/%.cyclo: ../Core/Src/%.c Core/Src/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m4 -std=gnu11 -g3 -DDEBUG -DSTM32L4 -DSTM32 -DSTM32L476xx -DSTM32L476RGTx -c -I"C:/Users/tyoli/OneDrive/Documents/STM32CubeIDE/TODA/Core/Inc" -I"C:/Users/tyoli/OneDrive/Documents/STM32CubeIDE/TODA/Drivers/CMSIS/Include" -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -ftls-model=local-exec -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfpu=fpv4-sp-d16 -mfloat-abi=hard -mthumb -o "$@"

clean: clean-Core-2f-Src

clean-Core-2f-Src:
	-$(RM) ./Core/Src/Motors.cyclo ./Core/Src/Motors.d ./Core/Src/Motors.o ./Core/Src/Motors.su ./Core/Src/TDOA.cyclo ./Core/Src/TDOA.d ./Core/Src/TDOA.o ./Core/Src/TDOA.su ./Core/Src/Time.cyclo ./Core/Src/Time.d ./Core/Src/Time.o ./Core/Src/Time.su ./Core/Src/Ultrasonic.cyclo ./Core/Src/Ultrasonic.d ./Core/Src/Ultrasonic.o ./Core/Src/Ultrasonic.su ./Core/Src/main.cyclo ./Core/Src/main.d ./Core/Src/main.o ./Core/Src/main.su

.PHONY: clean-Core-2f-Src

