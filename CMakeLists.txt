cmake_minimum_required(VERSION 3.22)
project(fk723m1_blink C ASM)

set(CMAKE_EXECUTABLE_SUFFIX ".elf")
set(FIRMWARE_TARGET fk723m1_blink)

add_executable(${FIRMWARE_TARGET}
    src/main.c
    src/startup_stm32h723xx.c
)

target_compile_definitions(${FIRMWARE_TARGET} PRIVATE STM32H723xx)
target_compile_options(${FIRMWARE_TARGET} PRIVATE
    -mcpu=cortex-m7 -mthumb -mfloat-abi=hard -mfpu=fpv5-d16
    -ffreestanding -fdata-sections -ffunction-sections
    -Wall -Wextra -Werror
)
target_link_options(${FIRMWARE_TARGET} PRIVATE
    -mcpu=cortex-m7 -mthumb -mfloat-abi=hard -mfpu=fpv5-d16
    -nostdlib
    -T${CMAKE_SOURCE_DIR}/linker/STM32H723ZGTX_FLASH.ld
    -Wl,--gc-sections,--cref,-Map=${CMAKE_BINARY_DIR}/${FIRMWARE_TARGET}.map
)

add_custom_command(TARGET ${FIRMWARE_TARGET} POST_BUILD
    COMMAND ${CMAKE_OBJCOPY} -O ihex $<TARGET_FILE:${FIRMWARE_TARGET}> ${CMAKE_BINARY_DIR}/${FIRMWARE_TARGET}.hex
    COMMAND ${CMAKE_OBJCOPY} -O binary $<TARGET_FILE:${FIRMWARE_TARGET}> ${CMAKE_BINARY_DIR}/${FIRMWARE_TARGET}.bin
    COMMAND ${CMAKE_SIZE} $<TARGET_FILE:${FIRMWARE_TARGET}>
    BYPRODUCTS ${CMAKE_BINARY_DIR}/${FIRMWARE_TARGET}.hex ${CMAKE_BINARY_DIR}/${FIRMWARE_TARGET}.bin
    COMMENT "Creating HEX/BIN firmware images"
)
