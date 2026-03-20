#include "main.h"
#include "colour.h"

color_t detect_color(const uint8_t* sensor_data, uint32_t data_len) {
    // 查找数据类型0x15的帧
    for (uint32_t i = 0; i + 12 <= data_len; i++) {
        // 检查帧头和数据类型
        if (sensor_data[i] == 0x5A &&
            sensor_data[i+1] == 0x5A &&
            sensor_data[i+2] == 0x15 &&
            sensor_data[i+3] == 0x08) {

            // 提取RGB值（16位，高字节在前）
            uint16_t r = (sensor_data[i+4] << 8) | sensor_data[i+5];
            uint16_t g = (sensor_data[i+6] << 8) | sensor_data[i+7];
            uint16_t b = (sensor_data[i+8] << 8) | sensor_data[i+9];
            uint16_t clear = (sensor_data[i+10] << 8) | sensor_data[i+11];

            // 颜色判断逻辑
            // 1. 先判断黑色（所有通道值都很低）
            if (r < 100 && g < 100 && b < 100) {
                return COLOR_BLACK;
            }

            // 2. 判断白色（所有通道值都高且接近）
            if (r > 500 && g > 500 && b > 500) {
                // 检查三个通道是否接近（差值小于30%）
                uint16_t max_val = (r > g) ? ((r > b) ? r : b) : ((g > b) ? g : b);
                uint16_t min_val = (r < g) ? ((r < b) ? r : b) : ((g < b) ? g : b);

                if ((max_val - min_val) * 3 < max_val) {
                    return COLOR_WHITE;
                }
            }

            // 3. 计算RGB比例判断彩色
            // 避免除零，使用乘法比较
            if (g > 0 && b > 0) {
                // 红色判断：R显著大于G和B
                if (r * 3 > g * 4 && r * 3 > b * 4) {
                    return COLOR_RED;
                }

                // 绿色判断：G显著大于R和B
                if (g * 3 > r * 4 && g * 3 > b * 4) {
                    return COLOR_GREEN;
                }

                // 蓝色判断：B显著大于R和G
                if (b * 3 > r * 4 && b * 3 > g * 4) {
                    return COLOR_BLUE;
                }
            }

            break; // 找到颜色帧后退出循环
            }
    }

    return COLOR_UNKNOWN;
}