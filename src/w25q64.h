#ifndef W25Q64_H
#define W25Q64_H

#include <Arduino.h>

// 初始化 SPI
void w25q_init();
// 读取芯片 ID
uint32_t w25q_read_id();
// 擦除一个扇区 (4KB)
void w25q_erase_sector(uint32_t addr);
// 全片擦除
void w25q_erase_chip();
// 写入一页数据 (最大256字节，不可跨页)
void w25q_write_page(uint32_t addr, uint8_t* data, uint16_t len);
// 读取数据
void w25q_read_data(uint32_t addr, uint8_t* buffer, uint32_t len);

#endif