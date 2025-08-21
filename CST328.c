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

#define CST328_ADDRESS 0x34          /*!< CST328 I2C address / CST328 I2C地址 */
#define CST328_CHECKSUM_VALID 0xCACA /*!< Valid checksum value / 有效校验值 */
#define CST328_FINGER_DETECTED 0x06  /*!< Finger detected value / 检测到手指的值 */
#define CST328_SINGLE_FINGER 0x01    /*!< Single finger value / 单手指值 */

// I2C从机控制句柄 / I2C slave device handle
static i2c_master_dev_handle_t cst328_handle = NULL;
static const char *TAG = "CST328";

/**
 * @brief Hardware reset CST328 / 硬件复位CST328
 *
 * This function performs hardware reset sequence on the CST328 chip
 * 此函数对CST328芯片执行硬件复位序列
 *
 * @param CST328_cfg Pointer to configuration structure / 配置结构体指针
 * @return esp_err_t ESP_OK on success, other values on failure / ESP_OK表示成功，其他值表示失败
 */
static esp_err_t CST328_RST(CST328_cfg_t *CST328_cfg)
{
    if (CST328_cfg == NULL)
    {
        ESP_LOGE(TAG, "Invalid configuration parameter / 无效的配置参数");
        return ESP_ERR_INVALID_ARG;
    }

    ESP_LOGI(TAG, "Hardware initialization / 硬件初始化");
    vTaskDelay(pdMS_TO_TICKS(50));

    gpio_config_t io_conf = {
        .intr_type = GPIO_INTR_DISABLE,
        .mode = GPIO_MODE_OUTPUT_OD,
        .pin_bit_mask = (1ULL << CST328_cfg->tp_int),
        .pull_down_en = 0,
        .pull_up_en = 0
    };
    err = gpio_config(&io_conf);
    if (err != ESP_OK)
    {
        ESP_LOGE(TAG, "Failed to configure INT pin / 配置INT引脚失败");
        return err;
    }

    io_conf.mode = GPIO_MODE_OUTPUT;
    io_conf.pin_bit_mask = (1ULL << CST328_cfg->tp_rst);
    err = gpio_config(&io_conf);
    if (err != ESP_OK)
    {
        ESP_LOGE(TAG, "Failed to configure RST pin / 配置RST引脚失败");
GE(TAG, "Failed to set RST pin direction / 设置RST引脚方向失败");
        return err;
    }

    err = gpio_set_level(CST328_cfg->tp_int, 1);
    if (err != ESP_OK)
    {
        ESP_LOGE(TAG, "Failed to set INT pin level / 设置INT引脚电平失败");
        return err;
    }

    err = gpio_set_level(CST328_cfg->tp_rst, 1);
    if (err != ESP_OK)
    {
        ESP_LOGE(TAG, "Failed to set RST pin level / 设置RST引脚电平失败");
        return err;
    }

    vTaskDelay(pdMS_TO_TICKS(50));
    err = gpio_set_level(CST328_cfg->tp_rst, 0);
    if (err != ESP_OK)
    {
        ESP_LOGE(TAG, "Failed to set RST pin level to 0 / 设置RST引脚电平为0失败");
        return err;
    }

    vTaskDelay(pdMS_TO_TICKS(5));
    err = gpio_set_level(CST328_cfg->tp_rst, 1);
    if (err != ESP_OK)
    {
        ESP_LOGE(TAG, "Failed to set RST pin level to 1 / 设置RST引脚电平为1失败");
        return err;
    }

    vTaskDelay(pdMS_TO_TICKS(200));
    err = gpio_set_level(CST328_cfg->tp_int, 0);
    if (err != ESP_OK)
    {
        ESP_LOGE(TAG, "Failed to set INT pin level to 0 / 设置INT引脚电平为0失败");
        return err;
    }

    return ESP_OK;
}

/**
 * @brief Initialize I2C bus for CST328 / 初始化CST328的I2C总线
 *
 * This function initializes the I2C master bus and registers the CST328 device
 * 此函数初始化I2C主机总线并注册CST328设备
 *
 * @param CST328_cfg Pointer to configuration structure / 配置结构体指针
 * @return esp_err_t ESP_OK on success, other values on failure / ESP_OK表示成功，其他值表示失败
 */
static esp_err_t CST328_I2C_Init(CST328_cfg_t *CST328_cfg)
{
    if (CST328_cfg == NULL)
    {
        ESP_LOGE(TAG, "Invalid configuration parameter / 无效的配置参数");
        return ESP_ERR_INVALID_ARG;
    }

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
    esp_err_t err = i2c_new_master_bus(&i2c_mst_config, &bus_handle);
    if (err != ESP_OK)
    {
        ESP_LOGE(TAG, "Failed to create I2C master bus / 创建I2C主机总线失败");
        return err;
    }

    // i2c从机cfg / i2c slave device configuration
    i2c_device_config_t dev_cfg = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = CST328_ADDRESS >> 1,
        .scl_speed_hz = CST328_cfg->fre,
        .flags.disable_ack_check = false,
    };

    // 注册从机设备 / Register slave device
    err = i2c_master_bus_add_device(bus_handle, &dev_cfg, &cst328_handle);
    if (err != ESP_OK)
    {
        ESP_LOGE(TAG, "Failed to add I2C device / 添加I2C设备失败");
        return err;
    }

    return ESP_OK;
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
static esp_err_t CST328_SendData(uint8_t *Data, size_t Len)
{
    if (cst328_handle == NULL)
    {
        ESP_LOGE(TAG, "Device handle not initialized / 设备句柄未初始化");
        return ESP_ERR_INVALID_STATE;
    }

    if (Data == NULL)
    {
        ESP_LOGE(TAG, "Invalid data buffer / 无效的数据缓冲区");
        return ESP_ERR_INVALID_ARG;
    }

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
static esp_err_t CST328_ReceiveData(uint8_t *Buffer, size_t Len)
{
    if (cst328_handle == NULL)
    {
        ESP_LOGE(TAG, "Device handle not initialized / 设备句柄未初始化");
        return ESP_ERR_INVALID_STATE;
    }

    if (Buffer == NULL)
    {
        ESP_LOGE(TAG, "Invalid receive buffer / 无效的接收缓冲区");
        return ESP_ERR_INVALID_ARG;
    }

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
    if (CST328_cfg == NULL)
    {
        ESP_LOGE(TAG, "Invalid configuration parameter / 无效的配置参数");
        return ESP_ERR_INVALID_ARG;
    }

    // 初始化I2C / Initialize I2C
    ESP_LOGI(TAG, "Initializing I2C / 初始化I2C");
    esp_err_t err = CST328_I2C_Init(CST328_cfg);
    if (err != ESP_OK)
    {
        ESP_LOGE(TAG, "I2C initialization failed / I2C初始化失败");
        return err;
    }

    // 硬件初始化 / Hardware initialization
    err = CST328_RST(CST328_cfg);
    if (err != ESP_OK)
    {
        ESP_LOGE(TAG, "Hardware reset failed / 硬件复位失败");
        return err;
    }

    // 软件初始化 / Software initialization
    ESP_LOGI(TAG, "Software initialization / 软件初始化");
    // 进入ENUM_MODE_DEBUG_INFO模式 / Enter ENUM_MODE_DEBUG_INFO mode
    err = CST328_SendData((uint8_t[]){0xD1, 0x01}, 2);
    if (err != ESP_OK)
    {
        ESP_LOGE(TAG, "Failed to enter debug mode: %s / 进入调试模式失败:%s", esp_err_to_name(err));
        return ESP_FAIL;
    }

    // 获取校码 / Get checksum
    ESP_LOGI(TAG, "Getting checksum / 获取校码");
    err = CST328_SendData((uint8_t[]){0xD1, 0xFC}, 2);
    if (err != ESP_OK)
    {
        ESP_LOGE(TAG, "Failed to send checksum request / 发送校验码请求失败");
        return err;
    }

    uint8_t buffer[4] = {0x00};
    err = CST328_ReceiveData(buffer, 4);
    if (err != ESP_OK)
    {
        ESP_LOGE(TAG, "Failed to receive checksum / 接收校验码失败");
        return err;
    }

    // 切换回默认模式 / Switch back to default mode
    err = CST328_SendData((uint8_t[]){0xD1, 0x09}, 2);
    if (err != ESP_OK)
    {
        ESP_LOGE(TAG, "Failed to switch back to default mode / 切换回默认模式失败");
        return err;
    }

    uint16_t checksum = ((uint16_t)buffer[3] << 8) | buffer[2];
    if (checksum == CST328_CHECKSUM_VALID)
    {
        ESP_LOGI(TAG, "Checksum correct / 校验码正确");
        return ESP_OK;
    }
    else
    {
        ESP_LOGE(TAG, "Checksum error: 0x%04X / 校验码错误:0x%04X", checksum, checksum);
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
    if (CST328_Data == NULL)
    {
        ESP_LOGE(TAG, "Invalid data structure pointer / 无效的数据结构指针");
        return ESP_ERR_INVALID_ARG;
    }

    uint8_t buffer[4] = {0x00};

    // 读取手指数量 / Read finger count
    esp_err_t err = CST328_SendData((uint8_t[]){0xD0, 0x05}, 2);
    if (err != ESP_OK)
    {
        ESP_LOGE(TAG, "Failed to send finger count request / 发送手指数量请求失败");
        return err;
    }

    err = CST328_ReceiveData(buffer, 1);
    if (err != ESP_OK)
    {
        ESP_LOGE(TAG, "Failed to receive finger count / 接收手指数量失败");
        return err;
    }

    if ((buffer[0] & 0x0F) != CST328_SINGLE_FINGER)
    {
        CST328_Data->State = false;
        CST328_Data->X = 0;
        CST328_Data->Y = 0;
        CST328_Data->Pressure = 0;
        return ESP_OK; // 没有手指或多个手指，返回成功但State为false
    }

    // 读取手指状态 / Read finger state
    err = CST328_SendData((uint8_t[]){0xD0, 0x00}, 2);
    if (err != ESP_OK)
    {
        ESP_LOGE(TAG, "Failed to send finger state request / 发送手指状态请求失败");
        return err;
    }

    err = CST328_ReceiveData(buffer, 1);
    if (err != ESP_OK)
    {
        ESP_LOGE(TAG, "Failed to receive finger state / 接收手指状态失败");
        return err;
    }

    CST328_Data->State = ((buffer[0] & 0x0F) == CST328_FINGER_DETECTED);

    // 读取手指坐标和压力值 / Read finger coordinates and pressure
    for (uint8_t i = 0; i < 4; i++)
    {
        err = CST328_SendData((uint8_t[]){0xD0, 0x01 + i}, 2);
        if (err != ESP_OK)
        {
            ESP_LOGE(TAG, "Failed to send data request for byte %d / 发送第%d字节数据请求失败", i, i);
            return err;
        }

        err = CST328_ReceiveData(buffer + i, 1);
        if (err != ESP_OK)
        {
            ESP_LOGE(TAG, "Failed to receive data for byte %d / 接收第%d字节数据失败", i, i);
            return err;
        }
    }

    CST328_Data->X = ((uint16_t)buffer[0] << 4) | ((buffer[2] & 0xF0) >> 4);
    CST328_Data->Y = ((uint16_t)buffer[1] << 4) | (buffer[2] & 0x0F);
    CST328_Data->Pressure = buffer[3];

    return ESP_OK;
}
