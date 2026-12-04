#ifndef DEVICE_H
#define DEVICE_H

#define DEVICE_NAME "es-led-module"
#define FIRMWARE_VERSION "1.0.0"
#define DEVICE_PROJECT "134-led-module"
#define DEVICE_REPO "https://github.com/chakubash/es-student"

#ifndef DEVICE_BOARD
#define DEVICE_BOARD "unknown"
#endif

void device_info(void);

#endif
