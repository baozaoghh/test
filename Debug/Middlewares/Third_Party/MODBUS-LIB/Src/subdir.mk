################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (13.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
C:/Users/Huan/Desktop/stm32f103-freertos-main/rtos/rtos/MODBUS-LIB/Src/Modbus.c \
C:/Users/Huan/Desktop/stm32f103-freertos-main/rtos/rtos/MODBUS-LIB/Src/UARTCallback.c 

OBJS += \
./Middlewares/Third_Party/MODBUS-LIB/Src/Modbus.o \
./Middlewares/Third_Party/MODBUS-LIB/Src/UARTCallback.o 

C_DEPS += \
./Middlewares/Third_Party/MODBUS-LIB/Src/Modbus.d \
./Middlewares/Third_Party/MODBUS-LIB/Src/UARTCallback.d 


# Each subdirectory must supply rules for building sources it contributes
Middlewares/Third_Party/MODBUS-LIB/Src/Modbus.o: C:/Users/Huan/Desktop/stm32f103-freertos-main/rtos/rtos/MODBUS-LIB/Src/Modbus.c Middlewares/Third_Party/MODBUS-LIB/Src/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m3 -std=gnu11 -g3 -DUSE_HAL_DRIVER -DSTM32F103xB -DDEBUG -c -I../Core/Inc -I../Drivers/STM32F1xx_HAL_Driver/Inc -I../Drivers/STM32F1xx_HAL_Driver/Inc/Legacy -I../Drivers/CMSIS/Device/ST/STM32F1xx/Include -I../Drivers/CMSIS/Include -I../Middlewares/Third_Party/FreeRTOS/Source/include -I../Middlewares/Third_Party/FreeRTOS/Source/CMSIS_RTOS_V2 -I../Middlewares/Third_Party/FreeRTOS/Source/portable/GCC/ARM_CM3 -I"C:/Users/Huan/Desktop/stm32f103-freertos-main/rtos/rtos/MODBUS-LIB/Inc" -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfloat-abi=soft -mthumb -o "$@"
Middlewares/Third_Party/MODBUS-LIB/Src/UARTCallback.o: C:/Users/Huan/Desktop/stm32f103-freertos-main/rtos/rtos/MODBUS-LIB/Src/UARTCallback.c Middlewares/Third_Party/MODBUS-LIB/Src/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m3 -std=gnu11 -g3 -DUSE_HAL_DRIVER -DSTM32F103xB -DDEBUG -c -I../Core/Inc -I../Drivers/STM32F1xx_HAL_Driver/Inc -I../Drivers/STM32F1xx_HAL_Driver/Inc/Legacy -I../Drivers/CMSIS/Device/ST/STM32F1xx/Include -I../Drivers/CMSIS/Include -I../Middlewares/Third_Party/FreeRTOS/Source/include -I../Middlewares/Third_Party/FreeRTOS/Source/CMSIS_RTOS_V2 -I../Middlewares/Third_Party/FreeRTOS/Source/portable/GCC/ARM_CM3 -I"C:/Users/Huan/Desktop/stm32f103-freertos-main/rtos/rtos/MODBUS-LIB/Inc" -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfloat-abi=soft -mthumb -o "$@"

clean: clean-Middlewares-2f-Third_Party-2f-MODBUS-2d-LIB-2f-Src

clean-Middlewares-2f-Third_Party-2f-MODBUS-2d-LIB-2f-Src:
	-$(RM) ./Middlewares/Third_Party/MODBUS-LIB/Src/Modbus.cyclo ./Middlewares/Third_Party/MODBUS-LIB/Src/Modbus.d ./Middlewares/Third_Party/MODBUS-LIB/Src/Modbus.o ./Middlewares/Third_Party/MODBUS-LIB/Src/Modbus.su ./Middlewares/Third_Party/MODBUS-LIB/Src/UARTCallback.cyclo ./Middlewares/Third_Party/MODBUS-LIB/Src/UARTCallback.d ./Middlewares/Third_Party/MODBUS-LIB/Src/UARTCallback.o ./Middlewares/Third_Party/MODBUS-LIB/Src/UARTCallback.su

.PHONY: clean-Middlewares-2f-Third_Party-2f-MODBUS-2d-LIB-2f-Src

