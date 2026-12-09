################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (14.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Core/Inc/syscalls.c \
../Core/Inc/sysmem.c \
../Core/Inc/system_stm32l4xx.c 

OBJS += \
./Core/Inc/syscalls.o \
./Core/Inc/sysmem.o \
./Core/Inc/system_stm32l4xx.o 

C_DEPS += \
./Core/Inc/syscalls.d \
./Core/Inc/sysmem.d \
./Core/Inc/system_stm32l4xx.d 


# Each subdirectory must supply rules for building sources it contributes
Core/Inc/%.o Core/Inc/%.su Core/Inc/%.cyclo: ../Core/Inc/%.c Core/Inc/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m4 -std=gnu11 -g3 -DDEBUG -DSTM32L4 -DSTM32 -DSTM32L476xx -DSTM32L476RGTx -c -I"C:/Users/tyoli/OneDrive/Documents/STM32CubeIDE/TODA/Core/Inc" -I"C:/Users/tyoli/OneDrive/Documents/STM32CubeIDE/TODA/Drivers/CMSIS/Include" -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -ftls-model=local-exec -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfpu=fpv4-sp-d16 -mfloat-abi=hard -mthumb -o "$@"

clean: clean-Core-2f-Inc

clean-Core-2f-Inc:
	-$(RM) ./Core/Inc/syscalls.cyclo ./Core/Inc/syscalls.d ./Core/Inc/syscalls.o ./Core/Inc/syscalls.su ./Core/Inc/sysmem.cyclo ./Core/Inc/sysmem.d ./Core/Inc/sysmem.o ./Core/Inc/sysmem.su ./Core/Inc/system_stm32l4xx.cyclo ./Core/Inc/system_stm32l4xx.d ./Core/Inc/system_stm32l4xx.o ./Core/Inc/system_stm32l4xx.su

.PHONY: clean-Core-2f-Inc

