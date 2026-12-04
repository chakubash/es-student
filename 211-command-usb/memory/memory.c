#include "memory.h"

#include <stdio.h>
#include "pico/stdlib.h"
#include "hardware/regs/addressmap.h"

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
