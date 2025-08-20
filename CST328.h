// CST328.h
#ifndef CST328_H
#define CST328_H

#include "driver/gpio.h"
#include "esp_err.h"

#ifdef __cplusplus
extern "C"
{
#endif

    /**
     * @brief CST328 Data Structure / CST328数据结构
     *
     * Structure to hold touch data including state, coordinates and pressure
     * 包含触摸状态、坐标和压力值的数据结构
     */
    typedef struct
    {
        bool State;       /*!< Finger state (pressed/released) / 手指状态（按下/抬起） */
        uint16_t X;       /*!< X-axis coordinate / X轴坐标 */
        uint16_t Y;       /*!< Y-axis coordinate / Y轴坐标 */
        uint8_t Pressure; /*!< Finger pressure / 手指压力 */
    } CST328_Data_Struct;

    /**
     * @brief CST328 Configuration Structure / CST328配置结构
     *
     * Structure to hold configuration parameters for CST328 initialization
     * 包含CST328初始化配置参数的结构体
     */
    typedef struct
    {
        gpio_num_t tp_scl; /*!< SCL pin / SCL管脚 */
        gpio_num_t tp_sda; /*!< SDA pin / SDA管脚 */
        gpio_num_t tp_rst; /*!< Reset pin / 复位管脚 */
        gpio_num_t tp_int; /*!< Interrupt pin / 中断管脚 */
        uint32_t fre;      /*!< I2C frequency / I2C频率 */
    } CST328_cfg_t;

    /**
     * @brief Initialize CST328 touch chip / 初始化CST328触摸芯片
     *
     * This function initializes the CST328 touch chip including I2C bus, hardware reset and software initialization
     * 此函数初始化CST328触摸芯片，包括I2C总线、硬件复位和软件初始化
     *
     * @param CST328_cfg Pointer to configuration structure / 配置结构体指针
     * @return esp_err_t ESP_OK on success, other values on failure / ESP_OK表示成功，其他值表示失败
     */
    esp_err_t CST328_Init(CST328_cfg_t *CST328_cfg);

    /**
     * @brief Read touch data from CST328 / 从CST328读取触摸数据
     *
     * This function reads touch data including finger state, coordinates and pressure
     * 此函数读取触摸数据，包括手指状态、坐标和压力值
     *
     * @param CST328_Data Pointer to data structure to store touch data / 存储触摸数据的结构体指针
     * @return esp_err_t ESP_OK on success, other values on failure / ESP_OK表示成功，其他值表示失败
     */
    esp_err_t CST328_Read(CST328_Data_Struct *CST328_Data);

#ifdef __cplusplus
}
#endif

#endif // CST328_H
