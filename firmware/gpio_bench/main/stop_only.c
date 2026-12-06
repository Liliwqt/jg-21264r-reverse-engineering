// Diagnostic only: no command can request HIGH, Wi-Fi, or PWM.
#include <stdint.h>
#include <stdio.h>
#include "driver/gpio.h"
#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "four_motor_state.h"
#include "sdkconfig.h"

_Static_assert(CONFIG_IDF_TARGET_ESP32S3, "Soldered map requires ESP32-S3.");
static const int pins[FOUR_MOTOR_LANES] = FOUR_MOTOR_GPIO_MAP;

static void write_all_low(void)
{
    esp_err_t first_error = ESP_OK;
    for (unsigned i = 0; i < FOUR_MOTOR_LANES; ++i) {
        const esp_err_t result = gpio_set_level((gpio_num_t)pins[i], 0);
        if (result != ESP_OK && first_error == ESP_OK) first_error = result;
    }
    ESP_ERROR_CHECK(first_error);
}

void app_main(void)
{
    uint64_t mask = 0;
    for (unsigned i = 0; i < FOUR_MOTOR_LANES; ++i) {
        ESP_ERROR_CHECK(GPIO_IS_VALID_OUTPUT_GPIO(pins[i]) ? ESP_OK : ESP_ERR_INVALID_ARG);
        for (unsigned j = 0; j < i; ++j) {
            ESP_ERROR_CHECK(pins[i] != pins[j] ? ESP_OK : ESP_ERR_INVALID_ARG);
        }
        mask |= UINT64_C(1) << pins[i];
    }
    write_all_low(); // Load zero into output latches before enabling drivers.
    const gpio_config_t config = {
        .pin_bit_mask = mask,
        .mode = GPIO_MODE_INPUT_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_ENABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    ESP_ERROR_CHECK(gpio_config(&config));
    write_all_low();
    puts("\nSTOP-ONLY DIAGNOSTIC: all 8 motor inputs LOW");
    puts("M1=10/9 M2=46/3 M3=8/18 M4=17/16");
    puts("Wi-Fi/PWM/motion commands disabled. RC battery stays unplugged for measurements.");
    puts("GPIO3/46 reset/boot behavior precedes this application; no boot-state guarantee.");
    printf("Logic readback: ");
    for (unsigned i = 0; i < FOUR_MOTOR_LANES; ++i) {
        printf("GPIO%d=%d%s", pins[i], gpio_get_level((gpio_num_t)pins[i]),
               i + 1 == FOUR_MOTOR_LANES ? "\n" : " ");
    }
    for (;;) {
        write_all_low();
        vTaskDelay(pdMS_TO_TICKS(20));
    }
}
