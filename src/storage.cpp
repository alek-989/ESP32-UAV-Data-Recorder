#include "storage.h"
#include "app_config.h"
#include "w25q64.h"

// 内部状态变量
static uint8_t _current_zone = 0;
static uint32_t _zone_offset = 0;

void storage_init() {
    _current_zone = 0;
    _zone_offset = 0;
}

bool storage_save_packet(uint8_t* data, size_t len) {
    uint32_t phys_addr = (_current_zone * ZONE_SIZE) + _zone_offset;

    // 1. 智能擦除
    if ((phys_addr % SECTOR_SIZE) == 0) {
        w25q_erase_sector(phys_addr);
    } else if ((phys_addr / SECTOR_SIZE) != ((phys_addr + len - 1) / SECTOR_SIZE)) {
        w25q_erase_sector((phys_addr + len - 1) & ~(SECTOR_SIZE - 1));
    }

    // 2. 写入数据 (处理跨页)
    uint16_t page_remain = 256 - (phys_addr % 256);
    if (len <= page_remain) {
        w25q_write_page(phys_addr, data, len);
    } else {
        w25q_write_page(phys_addr, data, page_remain);
        w25q_write_page(phys_addr + page_remain, data + page_remain, len - page_remain);
    }

    // 3. 更新状态
    _zone_offset += len;
    if (_zone_offset + len > ZONE_SIZE) {
        Serial.printf("\n[系统] 区域 %d 已满 -> 切换下一区域\n", _current_zone);
        _current_zone = (_current_zone + 1) % ZONE_COUNT;
        _zone_offset = 0;
        if (_current_zone == 0) {
            Serial.println("[系统] ⚠️ 存储回绕! 开始覆盖区域 0 ***");
        }
    }
    return true;
}

uint8_t storage_get_current_zone() { return _current_zone; }
uint32_t storage_get_zone_offset() { return _zone_offset; }
void storage_reset() { _current_zone = 0; _zone_offset = 0; }