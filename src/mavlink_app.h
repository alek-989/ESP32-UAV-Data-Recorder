#ifndef MAVLINK_APP_H
#define MAVLINK_APP_H

#include <Arduino.h>

// 执行记录命令
void app_cmd_record();
// 执行读取命令
void app_cmd_read(uint8_t zone, uint16_t index);
// 执行全片擦除命令
void app_cmd_erase();
// 打印状态
void app_print_status();
// 打印菜单
void app_print_menu();

#endif