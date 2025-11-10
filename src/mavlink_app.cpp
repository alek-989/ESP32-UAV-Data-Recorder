#include "mavlink_app.h"
#include "app_config.h"
#include "storage.h"
#include "w25q64.h"
#include <mavlink.h>

static uint8_t _packet_seq = 0;

// 辅助：打印原始 Hex
static void _print_raw_hex(const uint8_t* data, size_t len) {
    Serial.println("--- 原始 Hex 数据  ---");
    size_t print_len = (len > 64) ? 64 : len;
    for (size_t i = 0; i < print_len; i++) {
        Serial.printf("%02X ", data[i]);
        if ((i + 1) % 16 == 0) Serial.println();
    }
    if (len > 64) Serial.println("...");
    Serial.println("\n--------------------------------");
}

void app_cmd_record() {
    mavlink_message_t msg;
    uint8_t buf[STORAGE_SLOT_SIZE] = {0};

    // 1. 模拟数据
    uint32_t time_boot_ms = millis();
    int32_t lat = 391300000 + random(-50000, 50000);
    int32_t lon = 117200000 + random(-50000, 50000);
    int32_t alt = 100000 + random(0, 50000);       // 海拔高度 (100m + 随机)
    int32_t relative_alt = 50000 + random(0, 10000); //  相对高度 (50m + 随机)
    int16_t vx = random(-500, 500); // 速度 cm/s
    int16_t vy = random(-500, 500);
    int16_t vz = random(-200, 200);
    uint16_t hdg = random(0, 36000);

    // 2. 打包 (注意第8个参数现在传了 relative_alt)
    mavlink_msg_global_position_int_pack(1, 1, &msg, time_boot_ms, lat, lon, alt, relative_alt, vx, vy, vz, hdg);//打包好数据
    uint16_t len = mavlink_msg_to_send_buffer(buf, &msg);//将数据转化为字节流

    Serial.println("\n>>> [记录] 准备写入新 MAVLink 包 <<<");
    _print_raw_hex(buf, len);// 打印原始数据

    // 3. 存储
    if (storage_save_packet(buf, STORAGE_SLOT_SIZE)) {
        Serial.printf(" 记录成功: 区域 %d, 偏移 %u\n", 
            storage_get_current_zone(), storage_get_zone_offset());
    }
}

void app_cmd_read(uint8_t z, uint16_t i) {
    if (z >= ZONE_COUNT) { Serial.println(" 区域号错误"); return; }
    
    uint8_t buf[STORAGE_SLOT_SIZE];
    uint32_t addr = (z * ZONE_SIZE) + (i * STORAGE_SLOT_SIZE);
    
    // 1. 读取原始数据
    w25q_read_data(addr, buf, STORAGE_SLOT_SIZE);
    Serial.printf("\n<<< [回放] 读取数据 (区%d, 索%d) <<<\n", z, i);
    _print_raw_hex(buf, STORAGE_SLOT_SIZE);

    // 2. 解析
    mavlink_message_t msg;
    mavlink_status_t status;
    bool msg_found = false;

    for (int j = 0; j < STORAGE_SLOT_SIZE; j++) {
        if (mavlink_parse_char(MAVLINK_COMM_0, buf[j], &msg, &status)) {
            msg_found = true;
            break;
        }
    }

    if (msg_found) {
        Serial.printf(" 解析成功! 消息 ID: #%d\n", msg.msgid);
        if (msg.msgid == MAVLINK_MSG_ID_GLOBAL_POSITION_INT) {
            mavlink_global_position_int_t gpi;
            mavlink_msg_global_position_int_decode(&msg, &gpi);
            
            Serial.println("---  飞行数据解码内容 ---");
            Serial.printf("系统时间 : %.3f s\n", gpi.time_boot_ms / 1000.0);
            Serial.printf("当前经纬 : Lat %.7f, Lon %.7f\n", gpi.lat/1E7, gpi.lon/1E7);
            // 打印高度信息
            Serial.printf("海拔高度 : %.2f m\n", gpi.alt / 1000.0);
            Serial.printf("相对高度 : %.2f m\n", gpi.relative_alt / 1000.0);
            // [修复2] 修正速度打印格式，转为浮点数 m/s 显示
            Serial.printf("地速向量 : Vx:%.2f, Vy:%.2f, Vz:%.2f (m/s)\n", 
                          gpi.vx / 100.0f, gpi.vy / 100.0f, gpi.vz / 100.0f);
            Serial.printf("机头航向 : %.1f 度\n", gpi.hdg / 100.0);
            Serial.println("---------------------------");
        } else {
            Serial.println(" 有效消息，但不是预期的 #33 号消息。");
        }
    } else {
        Serial.println(" 解析失败: 数据无效。");
    }
}

void app_cmd_erase() {
    Serial.println("\n 正在全片擦除 (约20-40秒)...");
    unsigned long start = millis();
    w25q_erase_chip(); 
    
    // 简单轮询等待
    while(1) {
        delay(500);
        Serial.print(".");
        if (millis() - start > 40000) break; // 超时保护
        // 实际应调用 w25q_wait_busy()，此处简化处理
    }

    Serial.printf("\n 擦除完成! (或超时)\n");
    storage_reset();
}

void app_print_status() {
    Serial.printf("\n[状态] 当前区域: %d | 偏移量: %u | 已存包数: %u\n", 
        storage_get_current_zone(), 
        storage_get_zone_offset(), 
        storage_get_zone_offset() / STORAGE_SLOT_SIZE);
}

void app_print_menu() {
    Serial.println("\n[命令菜单]");
    Serial.println("  record      - 记录数据");
    Serial.println("  read <z> <i> - 读取回放 (如: read 0 0)");
    Serial.println("  status      - 查看进度");
    Serial.println("  erase       - 全片擦除");
}