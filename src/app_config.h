#ifndef APP_CONFIG_H
#define APP_CONFIG_H

// =================== 硬件引脚 ===================ESP32-S3-DevKitC-1 就是按照引脚序号来的
#define FLASH_CS   10   
#define FLASH_CLK  36
#define FLASH_MOSI 35
#define FLASH_MISO 37

// ================= Flash 参数 =================
#define FLASH_TOTAL_SIZE (8 * 1024 * 1024) // 8MB
#define ZONE_COUNT       4
#define ZONE_SIZE        (FLASH_TOTAL_SIZE / ZONE_COUNT) // 2MB
#define SECTOR_SIZE      4096

// ================= 存储参数 =================
// 定义每个存储槽位的固定大小
#define STORAGE_SLOT_SIZE 40

#endif