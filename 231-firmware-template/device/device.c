#include "device/device.h"

#include "hardware/regs/addressmap.h"
#include "hardware/regs/sysinfo.h"
#include "pico/unique_id.h"
#include "pico/version.h"

#ifndef DEVICE_BOARD
#define DEVICE_BOARD "unknown"
#endif

void device_get_info(device_info_t *info)
{
    const volatile uint32_t *chip_id = (const volatile uint32_t *)(SYSINFO_BASE + SYSINFO_CHIP_ID_OFFSET);
    uint32_t id = *chip_id;
    info->board = DEVICE_BOARD;
    info->sdk_version = PICO_SDK_VERSION_STRING;
    pico_get_unique_board_id_string(info->serial, sizeof(info->serial));
    info->manufacturer = (id & SYSINFO_CHIP_ID_MANUFACTURER_BITS) >> SYSINFO_CHIP_ID_MANUFACTURER_LSB;
    info->part = (id & SYSINFO_CHIP_ID_PART_BITS) >> SYSINFO_CHIP_ID_PART_LSB;
    info->revision = (id & SYSINFO_CHIP_ID_REVISION_BITS) >> SYSINFO_CHIP_ID_REVISION_LSB;
}
