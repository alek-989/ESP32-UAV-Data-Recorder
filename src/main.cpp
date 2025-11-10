#include <Arduino.h>
#include "app_config.h"
#include "w25q64.h"
#include "storage.h"
#include "mavlink_app.h"

void setup() {
    Serial.begin(115200);
    delay(2000);
    Serial.println("\n=== 无人机记录器  ===");

    // 1. 初始化底层驱动
    w25q_init();

    // 2. 自检
    Serial.print("连接 Flash...");
    if (w25q_read_id() == 0x000000) {
        Serial.println(" 失败! 请检查接线。");
        while (1) delay(100);
    }
    Serial.println(" 成功!");

    // 3. 初始化业务逻辑
    storage_init();

    // 4. 显示菜单
    app_print_menu();
}

void loop() {
    if (Serial.available()) {
        String cmd_str = Serial.readStringUntil('\n');
        cmd_str.trim();
        if (cmd_str.length() == 0) return;

        // 命令解析路由
        if (cmd_str == "record") {
            app_cmd_record();
        } else if (cmd_str.startsWith("read")) {
            int sp1 = cmd_str.indexOf(' ');
            int sp2 = cmd_str.indexOf(' ', sp1 + 1);
            if (sp1 > 0 && sp2 > 0) {
                uint8_t z = cmd_str.substring(sp1 + 1, sp2).toInt();
                uint16_t i = cmd_str.substring(sp2 + 1).toInt();
                app_cmd_read(z, i);
            } else {
                Serial.println(" 格式错: read <区号> <索引号>");
            }
        } else if (cmd_str == "erase") {
            app_cmd_erase();
        } else if (cmd_str == "status") {
            app_print_status();
        } else if (cmd_str == "help") {
            app_print_menu();
        } else {
            Serial.println("未知命令, 输入 help 查看菜单");
        }
    }
}