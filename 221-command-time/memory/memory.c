#include "memory.h"

#include <stdio.h>
#include <stdlib.h>
#include "command.h"
#include "device.h"
#include "pico/stdlib.h"
#include "hardware/regs/addressmap.h"
#include "hardware/regs/sio.h"
#include "hardware/gpio.h"
#include "led.h"

extern char __flash_binary_start;
extern char __flash_binary_end;
extern char __boot2_start__;
extern char __boot2_end__;
extern char __etext;
extern char __data_start__;
extern char __data_end__;
extern char __bss_start__;
extern char __bss_end__;
extern char __HeapLimit;
extern char __StackBottom;
extern char __StackTop;

static void row(const char *name, uintptr_t start, uintptr_t end)
{
    printf("%-10s 0x%08x 0x%08x %8u\n",
           name, (unsigned)start, (unsigned)end, (unsigned)(end - start));
}

void mem_info(void)
{
    const uintptr_t flash_end = XIP_BASE + PICO_FLASH_SIZE_BYTES;
    const unsigned image_size = (uintptr_t)&__flash_binary_end - (uintptr_t)&__flash_binary_start;
    const unsigned boot_size = (uintptr_t)&__boot2_end__ - (uintptr_t)&__boot2_start__;
    const unsigned text_size = (uintptr_t)&__etext - (uintptr_t)&__boot2_end__;
    const unsigned data_size = (uintptr_t)&__data_end__ - (uintptr_t)&__data_start__;
    const unsigned bss_size = (uintptr_t)&__bss_end__ - (uintptr_t)&__bss_start__;
    const unsigned heap_size = (uintptr_t)&__HeapLimit - (uintptr_t)&__bss_end__;
    const unsigned stack_size = (uintptr_t)&__StackTop - (uintptr_t)&__StackBottom;

    puts("area       start      end        size");
    row("flash", XIP_BASE, flash_end);
    row("sram", SRAM_BASE, SRAM_END);
    row("rom", ROM_BASE, ROM_BASE + 16 * 1024);
    row("image", (uintptr_t)&__flash_binary_start, (uintptr_t)&__flash_binary_end);
    row("free", (uintptr_t)&__flash_binary_end, flash_end);
    row("boot2", (uintptr_t)&__boot2_start__, (uintptr_t)&__boot2_end__);
    row("text", (uintptr_t)&__boot2_end__, (uintptr_t)&__etext);
    row("data flash", (uintptr_t)&__etext, (uintptr_t)&__etext + data_size);
    row("data ram", (uintptr_t)&__data_start__, (uintptr_t)&__data_end__);
    row("bss", (uintptr_t)&__bss_start__, (uintptr_t)&__bss_end__);
    row("heap", (uintptr_t)&__bss_end__, (uintptr_t)&__HeapLimit);
    row("stack", (uintptr_t)&__StackBottom, (uintptr_t)&__StackTop);

    puts("total");
    printf("  flash image %8u = boot2 %u + text %u + data %u\n", image_size, boot_size, text_size, data_size);
    printf("  flash free  %8u of %u\n", (unsigned)(flash_end - (uintptr_t)&__flash_binary_end), (unsigned)PICO_FLASH_SIZE_BYTES);
    printf("  ram used    %8u = data %u + bss %u\n", data_size + bss_size, data_size, bss_size);
    printf("  ram free    %8u for heap and %u for stack\n", heap_size, stack_size);
}

int main(void);

uint32_t data_variable = 100;
uint32_t bss_variable;

void fw_info(void)
{
    data_variable++;
    bss_variable++;

    const uint16_t *main_code = (const uint16_t *)((uintptr_t)main & ~1u);
    const uint16_t *fw_code = (const uint16_t *)((uintptr_t)fw_info & ~1u);
    uint32_t stack_variable = 1946;
    uint32_t *heap_variable = malloc(sizeof(uint32_t));

    puts("object          address     value");
    printf("main            0x%08x  0x%04x\n", (unsigned)(uintptr_t)main, (unsigned)*main_code);
    printf("fw_info         0x%08x  0x%04x\n", (unsigned)(uintptr_t)fw_info, (unsigned)*fw_code);
    printf("commands        0x%08x\n", (unsigned)(uintptr_t)commands);
    for (uint i = 0; i < command_count; i++)
    {
        printf("- %-13s 0x%08x\n", commands[i].name, (unsigned)(uintptr_t)commands[i].handler);
    }
    printf("DEVICE_PROJECT  0x%08x  %s\n", (unsigned)(uintptr_t)DEVICE_PROJECT, DEVICE_PROJECT);
    printf("DEVICE_BOARD    0x%08x  %s\n", (unsigned)(uintptr_t)DEVICE_BOARD, DEVICE_BOARD);
    printf("data_variable   0x%08x  %u\n", (unsigned)(uintptr_t)&data_variable, (unsigned)data_variable);
    printf("bss_variable    0x%08x  %u\n", (unsigned)(uintptr_t)&bss_variable, (unsigned)bss_variable);
    printf("stack_variable  0x%08x  %u\n", (unsigned)(uintptr_t)&stack_variable, (unsigned)stack_variable);
    if (heap_variable != NULL)
    {
        *heap_variable = 1951;
        printf("heap_variable   0x%08x  %u\n", (unsigned)(uintptr_t)heap_variable, (unsigned)*heap_variable);
    }
    else
    {
        puts("heap_variable   allocation failed");
    }
    free(heap_variable);
}

#define VECTOR_TABLE 0x10000100u

void boot_info(void)
{
    const uint32_t *vectors = (const uint32_t *)VECTOR_TABLE;
    uint32_t stack_top = vectors[0];
    uint32_t reset_handler = vectors[1];

    const volatile uint32_t *gpio_in = (const volatile uint32_t *)(SIO_BASE + SIO_GPIO_IN_OFFSET);
    uint32_t level = (*gpio_in >> led_pin()) & 1u;

    printf("vector table   0x%08x\n", (unsigned)VECTOR_TABLE);
    printf("  stack top    0x%08x\n", (unsigned)stack_top);
    printf("  reset        0x%08x\n", (unsigned)reset_handler);
    printf("  reset (even) 0x%08x\n", (unsigned)(reset_handler & ~1u));
    printf("gpio in        0x%08x\n", (unsigned)(uintptr_t)gpio_in);
    printf("  led bit      %u\n", (unsigned)level);
    printf("  gpio_get     %u\n", (unsigned)gpio_get(led_pin()));
}
