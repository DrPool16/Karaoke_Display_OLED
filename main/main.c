/*
 * Karaoke OLED - "Coqueta" de Grupo Frontera
 * Display: SH1106 128x64 OLED 1.3" I2C
 * Platform: ESP-IDF
 * Efecto: fondo blanco, letras en negro (pixel-off)
 */

#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/i2c.h"
#include "esp_log.h"
#include "font_custom.h"
#include "sh1106.h"
#include "karaoke.h"

static const char *TAG = "KARAOKE";

#define I2C_MASTER_SCL_IO    22
#define I2C_MASTER_SDA_IO    21
#define I2C_MASTER_NUM       I2C_NUM_0
#define I2C_MASTER_FREQ_HZ   400000

static void i2c_master_init(void) {
    i2c_config_t conf = {
        .mode             = I2C_MODE_MASTER,
        .sda_io_num       = I2C_MASTER_SDA_IO,
        .scl_io_num       = I2C_MASTER_SCL_IO,
        .sda_pullup_en    = GPIO_PULLUP_ENABLE,
        .scl_pullup_en    = GPIO_PULLUP_ENABLE,
        .master.clk_speed = I2C_MASTER_FREQ_HZ,
    };
    i2c_param_config(I2C_MASTER_NUM, &conf);
    i2c_driver_install(I2C_MASTER_NUM, conf.mode, 0, 0, 0);
    ESP_LOGI(TAG, "I2C inicializado: SDA=%d, SCL=%d", I2C_MASTER_SDA_IO, I2C_MASTER_SCL_IO);
}

void app_main(void) {
    ESP_LOGI(TAG, "Iniciando Karaoke OLED - Coqueta (Grupo Frontera)");
    i2c_master_init();
    sh1106_init();

    // Pantalla completa encendida = fondo blanco
    sh1106_fill(0xFF);
    vTaskDelay(pdMS_TO_TICKS(500));

    // Lanzar tarea karaoke
    xTaskCreate(karaoke_task, "karaoke", 8192, NULL, 5, NULL);
}
