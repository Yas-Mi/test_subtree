################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (12.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Core/Src/drv/can_drv.c \
../Core/Src/drv/usart_drv.c 

OBJS += \
./Core/Src/drv/can_drv.o \
./Core/Src/drv/usart_drv.o 

C_DEPS += \
./Core/Src/drv/can_drv.d \
./Core/Src/drv/usart_drv.d 


# Each subdirectory must supply rules for building sources it contributes
Core/Src/drv/%.o Core/Src/drv/%.su Core/Src/drv/%.cyclo: ../Core/Src/drv/%.c Core/Src/drv/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m4 -std=gnu11 -g3 -DDEBUG -DUSE_HAL_DRIVER -DSTM32F446xx -DTX_INCLUDE_USER_DEFINE_FILE -c -I../Core/Inc -I"C:/Users/User/STM32CubeIDE/workspace_1.17.0/CAN_LCD_SYSTEM/Core/Src/mng" -I../Core/Src/app -I../Core/Src/dev -I../Core/Src/drv -I../Core/Src/peri -I../Drivers/STM32F4xx_HAL_Driver/Inc -I../Drivers/STM32F4xx_HAL_Driver/Inc/Legacy -I../Drivers/CMSIS/Device/ST/STM32F4xx/Include -I../Drivers/CMSIS/Include -I../AZURE_RTOS/App -I../Middlewares/ST/threadx/common/inc/ -I../Middlewares/ST/threadx/ports/cortex_m4/gnu/inc/ -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfpu=fpv4-sp-d16 -mfloat-abi=hard -mthumb -o "$@"

clean: clean-Core-2f-Src-2f-drv

clean-Core-2f-Src-2f-drv:
	-$(RM) ./Core/Src/drv/can_drv.cyclo ./Core/Src/drv/can_drv.d ./Core/Src/drv/can_drv.o ./Core/Src/drv/can_drv.su ./Core/Src/drv/usart_drv.cyclo ./Core/Src/drv/usart_drv.d ./Core/Src/drv/usart_drv.o ./Core/Src/drv/usart_drv.su

.PHONY: clean-Core-2f-Src-2f-drv

