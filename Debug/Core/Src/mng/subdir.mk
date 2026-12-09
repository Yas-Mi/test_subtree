################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (12.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Core/Src/mng/can_mng.c 

OBJS += \
./Core/Src/mng/can_mng.o 

C_DEPS += \
./Core/Src/mng/can_mng.d 


# Each subdirectory must supply rules for building sources it contributes
Core/Src/mng/%.o Core/Src/mng/%.su Core/Src/mng/%.cyclo: ../Core/Src/mng/%.c Core/Src/mng/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m4 -std=gnu11 -g3 -DDEBUG -DUSE_HAL_DRIVER -DSTM32F446xx -DTX_INCLUDE_USER_DEFINE_FILE -c -I../Core/Inc -I"C:/Users/User/STM32CubeIDE/workspace_1.17.0/CAN_LCD_SYSTEM/Core/Src/mng" -I../Core/Src/app -I../Core/Src/dev -I../Core/Src/drv -I../Core/Src/peri -I../Drivers/STM32F4xx_HAL_Driver/Inc -I../Drivers/STM32F4xx_HAL_Driver/Inc/Legacy -I../Drivers/CMSIS/Device/ST/STM32F4xx/Include -I../Drivers/CMSIS/Include -I../AZURE_RTOS/App -I../Middlewares/ST/threadx/common/inc/ -I../Middlewares/ST/threadx/ports/cortex_m4/gnu/inc/ -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfpu=fpv4-sp-d16 -mfloat-abi=hard -mthumb -o "$@"

clean: clean-Core-2f-Src-2f-mng

clean-Core-2f-Src-2f-mng:
	-$(RM) ./Core/Src/mng/can_mng.cyclo ./Core/Src/mng/can_mng.d ./Core/Src/mng/can_mng.o ./Core/Src/mng/can_mng.su

.PHONY: clean-Core-2f-Src-2f-mng

