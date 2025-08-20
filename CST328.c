/**
 * @file CST328.c
 * @brief CST328 touch chip driver implementation / CST328触摸芯片驱动实现
 *
 * This file contains the implementation of the CST328 capacitive touch chip driver
 * 包含CST328电容式触摸芯片驱动的实现
 */

#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "driver/i2c_master.h"

#include "CST328.h"

#define CST328_ADDRESS 0x34 /*!< CST328 I2C address / CST328 I2C地址 */

// i2c从机控制句柄 / i2c slave device handle
i2c_master_dev_handle_t cst328_handle;

/**
 * @brief Hardware reset CST328 / 硬件复位CST328
 *
 * This function performs hardware reset sequence on the CST328 chip
 * 此函数对CST328芯片执行硬件复位序列
 *
 * @param CST328_cfg Pointer to configuration structure / 配置结构体指针
 */
void CST328_RST(CST328_cfg_t *CST328_cfg)
{
    const char *TAG = "CST328_RST";
    ESP_LOGI(TAG, "Hardware initialization / 硬件初始化");
    vTaskDelay(pdMS_TO_TICKS(50));

    // 端口初始化 / Port initialization
    gpio_set_direction(CST328_cfg->tp_int, GPIO_MODE_OUTPUT_OD);
    gpio_set_direction(CST328_cfg->tp_rst, GPIO_MODE_OUTPUT);
    gpio_set_level(CST328_cfg->tp_int, 1);
    gpio_set_level(CST328_cfg->tp_rst, 1);

    vTaskDelay(pdMS_TO_TICKS(50));
    gpio_set_level(CST328_cfg->tp_rst, 0);
    vTaskDelay(pdMS_TO_TICKS(5));
    gpio_set_level(CST328_cfg->tp_rst, 1);
    vTaskDelay(pdMS_TO_TICKS(200));
    gpio_set_level(CST328_cfg->tp_int, 0);
}

/**
 * @brief Initialize I2C bus for CST328 / 初始化CST328的I2C总线
 *
 * This function initializes the I2C master bus and registers the CST328 device
 * 此函数初始化I2C主机总线并注册CST328设备
 *
 * @param CST328_cfg Pointer to configuration structure / 配置结构体指针
 */
void CST328_I2C_Init(CST328_cfg_t *CST328_cfg)
{
    // I2C主机总线cfg / I2C master bus configuration
    i2c_master_bus_config_t i2c_mst_config = {
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .i2c_port = -1,
        .scl_io_num = CST328_cfg->tp_scl,
        .sda_io_num = CST328_cfg->tp_sda,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };

    // i2c总线控制句柄 / i2c bus handle
    i2c_master_bus_handle_t bus_handle;

    // 注册I2C主机总线 / Register I2C master bus
    ESP_ERROR_CHECK(i2c_new_master_bus(&i2c_mst_config, &bus_handle));

    // i2c从机cfg / i2c slave device configuration
    i2c_device_config_t dev_cfg = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = CST328_ADDRESS >> 1,
        .scl_speed_hz = CST328_cfg->fre,
        .flags.disable_ack_check = false,
    };

    // 注册从机设备 / Register slave device
    ESP_ERROR_CHECK(i2c_master_bus_add_device(bus_handle, &dev_cfg, &cst328_handle));
}

/**
 * @brief Send data to CST328 / 向CST328发送数据
 *
 * This function sends data to the CST328 chip via I2C
 * 此函数通过I2C向CST328芯片发送数据
 *
 * @param Data Pointer to data buffer / 数据缓冲区指针
 * @param Len Length of data to send / 要发送的数据长度
 * @return esp_err_t I2C transmission result / I2C传输结果
 */
esp_err_t CST328_SendData(uint8_t *Data, size_t Len)
{
    return i2c_master_transmit(cst328_handle, Data, Len, -1);
}

/**
 * @brief Receive data from CST328 / 从CST328接收数据
 *
 * This function receives data from the CST328 chip via I2C
 * 此函数通过I2C从CST328芯片接收数据
 *
 * @param Buffer Pointer to receive buffer / 接收缓冲区指针
 * @param Len Length of data to receive / 要接收的数据长度
 * @return esp_err_t I2C reception result / I2C接收结果
 */
esp_err_t CST328_ReceiveData(uint8_t *Buffer, size_t Len)
{
    return i2c_master_receive(cst328_handle, Buffer, Len, -1);
}

/**
 * @brief Initialize CST328 touch chip / 初始化CST328触摸芯片
 *
 * This function initializes the CST328 touch chip including I2C bus, hardware reset and software initialization
 * 此函数初始化CST328触摸芯片，包括I2C总线、硬件复位和软件初始化
 *
 * @param CST328_cfg Pointer to configuration structure / 配置结构体指针
 * @return esp_err_t ESP_OK on success, other values on failure / ESP_OK表示成功，其他值表示失败
 */
esp_err_t CST328_Init(CST328_cfg_t *CST328_cfg)
{
    const char *TAG = "CST328_Init";
    esp_err_t ert;

    // 初始化I2C / Initialize I2C
    ESP_LOGI(TAG, "Initializing I2C / 初始化I2C");
    CST328_I2C_Init(CST328_cfg);

    // 硬件初始化 / Hardware initialization
    CST328_RST(CST328_cfg);

    // 软件初始化 / Software initialization
    ESP_LOGI(TAG, "Software initialization / 软件初始化");
    // 进入ENUM_MODE_DEBUG_INFO模式 / Enter ENUM_MODE_DEBUG_INFO mode
    if ((ert = CST328_SendData((uint8_t[]){0xD1, 0x01}, 2)) != ESP_OK)
    {
        ESP_LOGE(TAG, "I2C transmission failed: %s / I2C发送失败:%s", esp_err_to_name(ert));
        return ESP_FAIL;
    }
    // 获取校码 / Get checksum
    ESP_LOGI(TAG, "Getting checksum / 获取校码");
    CST328_SendData((uint8_t[]){0xD1, 0xFC}, 2);
    uint8_t Buffer[4] = {0x00};
    CST328_ReceiveData(Buffer, 4);
    // 切换回默认模式 / Switch back to default mode
    CST328_SendData((uint8_t[]){0xD1, 0x09}, 2);
    uint16_t Check = ((uint16_t)Buffer[3] << 8) | Buffer[2];
    if (Check == 0xCACA)
    {
        ESP_LOGI(TAG, "Checksum correct / 校验码正确");
        return ESP_OK;
    }
    else
    {
        ESP_LOGE(TAG, "Checksum error: 0x%X%X / 校验码错误:0x%X%X", Buffer[3], Buffer[2], Buffer[3], Buffer[2]);
        return ESP_FAIL;
    }
}

/**
 * @brief Read touch data from CST328 / 从CST328读取触摸数据
 *
 * This function reads touch data including finger state, coordinates and pressure
 * 此函数读取触摸数据，包括手指状态、坐标和压力值
 *
 * @param CST328_Data Pointer to data structure to store touch data / 存储触摸数据的结构体指针
 * @return esp_err_t ESP_OK on success, other values on failure / ESP_OK表示成功，其他值表示失败
 */
esp_err_t CST328_Read(CST328_Data_Struct *CST328_Data)
{
    uint8_t Buffer[4] = {0x00};

    // 读取手指数量 / Read finger count
    CST328_SendData((uint8_t[]){0xD0, 0x05}, 2);
    CST328_ReceiveData(Buffer, 1);
    if ((Buffer[0] & 0x0F) != 1)
    {
        CST328_Data->State = 0;
        CST328_Data->X = 0;
        CST328_Data->Y = 0;
        CST328_Data->Pressure = 0;
        return ESP_FAIL;
    }
    // 读取手指状态 / Read finger state
    CST328_SendData((uint8_t[]){0xD0, 0x00}, 2);
    CST328_ReceiveData(Buffer, 1);
    if ((Buffer[0] & 0x0F) == 0x06)
        CST328_Data->State = 1;
    else
        CST328_Data->State = 0;

    // 读取手指坐标和压力值 / Read finger coordinates and pressure
    for (uint8_t i = 0; i < 4; i++)
    {
        CST328_SendData((uint8_t[]){0xD0, 0x01 + i}, 2);
        CST328_ReceiveData(Buffer + i, 1);
    }
    CST328_Data->X = ((uint16_t)Buffer[0] << 4) | ((Buffer[2] & 0xF0) >> 4);
    CST328_Data->Y = ((uint16_t)Buffer[1] << 4) | (Buffer[2] & 0x0F);
    CST328_Data->Pressure = Buffer[3];
    return ESP_OK;
}
