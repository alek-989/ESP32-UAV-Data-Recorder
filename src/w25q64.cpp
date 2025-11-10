#include "w25q64.h"
#include "app_config.h"
#include <SPI.h>

// W25Q64 指令集 (仅内部使用，不需要暴露给外部)
#define CMD_WRITE_ENABLE  0x06
#define CMD_READ_STATUS1  0x05
#define CMD_PAGE_PROGRAM  0x02
#define CMD_SECTOR_ERASE  0x20
#define CMD_READ_DATA     0x03
#define CMD_JEDEC_ID      0x9F

void w25q_init() {
    pinMode(FLASH_CS, OUTPUT);
    digitalWrite(FLASH_CS, HIGH);
    SPI.begin(FLASH_CLK, FLASH_MISO, FLASH_MOSI, FLASH_CS);
    SPI.beginTransaction(SPISettings(10000000, MSBFIRST, SPI_MODE0));
}

// 内部辅助函数：等待忙碌
static void _wait_busy() {
    uint8_t status;
    do {
        digitalWrite(FLASH_CS, LOW);
        SPI.transfer(CMD_READ_STATUS1);
        status = SPI.transfer(0xFF);
        digitalWrite(FLASH_CS, HIGH);
    } while ((status & 0x01) == 0x01);
}

// 内部辅助函数：写使能
static void _write_enable() {
    digitalWrite(FLASH_CS, LOW);
    SPI.transfer(CMD_WRITE_ENABLE);
    digitalWrite(FLASH_CS, HIGH);
}

uint32_t w25q_read_id() {
    digitalWrite(FLASH_CS, LOW);
    SPI.transfer(CMD_JEDEC_ID);
    uint32_t id = (SPI.transfer(0x00) << 16);
    id |= (SPI.transfer(0x00) << 8);
    id |= SPI.transfer(0x00);
    digitalWrite(FLASH_CS, HIGH);
    return id;
}

void w25q_erase_sector(uint32_t addr) {
    _write_enable();
    _wait_busy();
    digitalWrite(FLASH_CS, LOW);
    SPI.transfer(CMD_SECTOR_ERASE);
    SPI.transfer((uint8_t)((addr >> 16) & 0xFF));
    SPI.transfer((uint8_t)((addr >> 8) & 0xFF));
    SPI.transfer((uint8_t)(addr & 0xFF));
    digitalWrite(FLASH_CS, HIGH);
    _wait_busy();
}

void w25q_write_page(uint32_t addr, uint8_t* data, uint16_t len) {
    _write_enable();
    digitalWrite(FLASH_CS, LOW);
    SPI.transfer(CMD_PAGE_PROGRAM);
    SPI.transfer((uint8_t)((addr >> 16) & 0xFF));
    SPI.transfer((uint8_t)((addr >> 8) & 0xFF));
    SPI.transfer((uint8_t)(addr & 0xFF));
    for (uint16_t i = 0; i < len; i++) {
        SPI.transfer(data[i]);
    }
    digitalWrite(FLASH_CS, HIGH);
    _wait_busy();
}

void w25q_read_data(uint32_t addr, uint8_t* buffer, uint32_t len) {
    digitalWrite(FLASH_CS, LOW);
    SPI.transfer(CMD_READ_DATA);
    SPI.transfer((uint8_t)((addr >> 16) & 0xFF));
    SPI.transfer((uint8_t)((addr >> 8) & 0xFF));
    SPI.transfer((uint8_t)(addr & 0xFF));
    for (uint32_t i = 0; i < len; i++) {
        buffer[i] = SPI.transfer(0x00);
    }
    digitalWrite(FLASH_CS, HIGH);
}

void w25q_erase_chip() {
    _write_enable();
    _wait_busy();
    digitalWrite(FLASH_CS, LOW);
    SPI.transfer(0xC7); // Chip Erase
    digitalWrite(FLASH_CS, HIGH);
    // 注意：这里没有等待忙碌结束，因为全片擦除耗时太长。
    // 实际应用中应在外部轮询或使用非阻塞方式。
}