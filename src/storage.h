#ifndef STORAGE_H
#define STORAGE_H

#include <Arduino.h>

// 初始化存储系统
void storage_init();
// 核心：保存一个数据包 (自动处理擦除、跨页、分区切换)
bool storage_save_packet(uint8_t* data, size_t len);
// 获取当前区域
uint8_t storage_get_current_zone();
// 获取当前偏移量
uint32_t storage_get_zone_offset();
// 重置存储状态 (例如擦除后)
void storage_reset();

#endif