# CST328 Touch Chip Driver

This is an ESP-IDF driver for the CST328 capacitive touch chip.

## Features

- Initialize the CST328 touch chip
- Read touch data (finger state, coordinates, pressure value)

## API Description

### Data Structures

```c
typedef struct {
    bool State;       // Finger state (pressed/released)
    uint16_t X;       // X-axis coordinate
    uint16_t Y;       // Y-axis coordinate
    uint8_t Pressure; // Finger pressure
} CST328_Data_Struct;

typedef struct {
    gpio_num_t tp_scl; // SCL pin
    gpio_num_t tp_sda; // SDA pin
    gpio_num_t tp_rst; // Reset pin
    gpio_num_t tp_int; // Interrupt pin
    uint32_t fre;      // I2C frequency
} CST328_cfg_t;
```

### Function Interfaces

#### Initialization Function

```c
esp_err_t CST328_Init(CST328_cfg_t *CST328_cfg);
```

Initializes the CST328 touch chip, including I2C bus, hardware reset, and software initialization.

#### Data Reading Function

```c
esp_err_t CST328_Read(CST328_Data_Struct *CST328_Data);
```

Reads touch data from the CST328, including finger state, coordinates, and pressure value.

## Usage Example

```c
#include "CST328.h"

// Configuration structure
CST328_cfg_t cfg = {
    .tp_scl = GPIO_NUM_19,
    .tp_sda = GPIO_NUM_18,
    .tp_rst = GPIO_NUM_17,
    .tp_int = GPIO_NUM_16,
    .fre = 400000
};

// Initialization
if (CST328_Init(&cfg) != ESP_OK) {
    printf("CST328 initialization failed\n");
}

// Data structure
CST328_Data_Struct data;

// Reading data
if (CST328_Read(&data) == ESP_OK) {
    if (data.State) {
        printf("Touch at X: %d, Y: %d, Pressure: %d\n", data.X, data.Y, data.Pressure);
    } else {
        printf("No touch detected\n");
    }
}
```