# CST328 触摸芯片驱动

这是一个用于 CST328 电容式触摸芯片的 ESP-IDF 驱动程序。

## 功能特性

- 初始化 CST328 触摸芯片
- 读取触摸数据（手指状态、坐标、压力值）

## API 说明

### 数据结构

```c
typedef struct {
    bool State;       // 手指状态（按下/抬起）
    uint16_t X;       // X轴坐标
    uint16_t Y;       // Y轴坐标
    uint8_t Pressure; // 手指压力
} CST328_Data_Struct;

typedef struct {
    gpio_num_t tp_scl; // SCL管脚
    gpio_num_t tp_sda; // SDA管脚
    gpio_num_t tp_rst; // 复位管脚
    gpio_num_t tp_int; // 中断管脚
    uint32_t fre;      // I2C频率
} CST328_cfg_t;
```

### 函数接口

#### 初始化函数

```c
esp_err_t CST328_Init(CST328_cfg_t *CST328_cfg);
```

初始化 CST328 触摸芯片，包括 I2C 总线、硬件复位和软件初始化。

#### 读取数据函数

```c
esp_err_t CST328_Read(CST328_Data_Struct *CST328_Data);
```

从 CST328 读取触摸数据，包括手指状态、坐标和压力值。

## 使用示例

```c
#include "CST328.h"

// 配置结构体
CST328_cfg_t cfg = {
    .tp_scl = GPIO_NUM_19,
    .tp_sda = GPIO_NUM_18,
    .tp_rst = GPIO_NUM_17,
    .tp_int = GPIO_NUM_16,
    .fre = 400000
};

// 初始化
if (CST328_Init(&cfg) != ESP_OK) {
    printf("CST328 initialization failed\n");
}

// 数据结构
CST328_Data_Struct data;

// 读取数据
if (CST328_Read(&data) == ESP_OK) {
    if (data.State) {
        printf("Touch at X: %d, Y: %d, Pressure: %d\n", data.X, data.Y, data.Pressure);
    } else {
        printf("No touch detected\n");
    }
}
```