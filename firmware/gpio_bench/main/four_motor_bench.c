// Serial PWM bench for the owner's permanent eight-signal wiring.
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "driver/gpio.h"
#include "driver/ledc.h"
#include "esp_err.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "four_motor_state.h"
#include "phone_control.h"
#include "phone_guard.h"
#include "sdkconfig.h"
#include "soc/soc_caps.h"

_Static_assert(CONFIG_IDF_TARGET_ESP32S3, "This map requires ESP32-S3.");
_Static_assert(SOC_LEDC_CHANNEL_NUM >= FOUR_MOTOR_LANES, "Need eight LEDC channels.");
/* 2^10 is valid for 100% duty because 10 is below S3's maximum resolution. */
_Static_assert(FOUR_MOTOR_PWM_BITS < SOC_LEDC_TIMER_BIT_WIDTH,
               "Full duty requires a resolution below the hardware maximum.");

static const int gpios[FOUR_MOTOR_LANES] = FOUR_MOTOR_GPIO_MAP;
static QueueHandle_t commands;
static QueueHandle_t notices;
static TaskHandle_t output_handle;
static portMUX_TYPE status_lock = portMUX_INITIALIZER_UNLOCKED;
static phone_status_t shared_status;
static uint32_t next_ticket;

typedef struct {
    char command;
    uint32_t ticket;
    int64_t received_us;
} command_t;

static void request_stop(void)
{
    xTaskNotifyGive(output_handle);
}

#if CONFIG_GPIO_BENCH_PHONE_CONTROL
static void read_status(phone_status_t *status)
{
    portENTER_CRITICAL(&status_lock);
    *status = shared_status;
    portEXIT_CRITICAL(&status_lock);
}
#endif

static bool submit_command(char command, uint32_t *ticket)
{
    if (command == '0' || command == 's' || !four_motor_command_valid(command)) {
        *ticket = 0;
        request_stop();
        return true;
    }
    portENTER_CRITICAL(&status_lock);
    const uint32_t id = ++next_ticket;
    portEXIT_CRITICAL(&status_lock);
    const command_t queued = {.command = command, .ticket = id,
                               .received_us = esp_timer_get_time()};
    if (xQueueSend(commands, &queued, 0) != pdTRUE) {
        request_stop();
        return false;
    }
    *ticket = id;
    return true;
}

typedef struct {
    four_motor_state_t state;
    bool help;
} notice_t;

static void print_help(void)
{
    puts("q=M1 | w=M2 | e=M3 | r=M4 (selection disarms)");
    puts("+/-: duty 25/50/75/100 percent (change disarms)");
    puts("a: arm, wait for ARMED, then 1=A or 2=B for 500 ms");
    puts("0 or s: stop all | ?: status/help | unknown characters stop all");
    puts("Wait for DISARMED after each jog. Selection/duty changes during a jog or cooldown are ignored.");
}

// Printing is confined to this lower-priority task after the startup banner.
static void log_task(void *unused)
{
    (void)unused;
    const char *const phases[] = {"DISARMED", "ARMED", "PULSE", "COOLDOWN"};
    notice_t notice;
    for (;;) {
        if (xQueueReceive(notices, &notice, portMAX_DELAY) != pdTRUE) {
            continue;
        }
        const four_motor_state_t *s = &notice.state;
        printf("%s | M%u | duty %u%% | direction %u\n",
               phases[s->pulse.phase], s->motor + 1, s->duty_percent,
               s->pulse.output);
        if (notice.help) {
            print_help();
        }
    }
}

// Attempt every LOW operation even if a channel reports an error.
static esp_err_t stop_all(void)
{
    esp_err_t first_error = ESP_OK;
    for (unsigned lane = 0; lane < FOUR_MOTOR_LANES; ++lane) {
        const esp_err_t result = ledc_stop(LEDC_LOW_SPEED_MODE,
                                         (ledc_channel_t)lane, 0);
        if (first_error == ESP_OK && result != ESP_OK) {
            first_error = result;
        }
    }
    return first_error;
}

static void output_task(void *unused)
{
    (void)unused;
    four_motor_state_t state;
    four_motor_init(&state);
    uint16_t applied[FOUR_MOTOR_LANES] = {0};
    notice_t initial = {.state = state};
    (void)xQueueSend(notices, &initial, 0);
    for (;;) {
        command_t queued = {0};
        (void)xQueueReceive(commands, &queued, pdMS_TO_TICKS(10));
        char command = queued.command;
        const int64_t now_us = esp_timer_get_time();
        /* Network loss and stops discard queued motion before it can run. */
        if (ulTaskNotifyTake(pdTRUE, 0) != 0 ||
            (queued.command && !phone_guard_fresh(queued.received_us, now_us))
#if CONFIG_GPIO_BENCH_PHONE_CONTROL
            || ((state.pulse.phase == MOTOR_BENCH_ARMED ||
                 state.pulse.phase == MOTOR_BENCH_PULSE) &&
                !phone_control_present(now_us))
#endif
            ) {
            (void)xQueueReset(commands);
            command = '0';
        }
        const four_motor_state_t previous = state;
        four_motor_step(&state, now_us, command);
        uint16_t requested[FOUR_MOTOR_LANES];
        four_motor_duties(&state, requested);
        if (memcmp(applied, requested, sizeof(applied)) != 0) {
            ESP_ERROR_CHECK(stop_all());
            for (unsigned lane = 0; lane < FOUR_MOTOR_LANES; ++lane) {
                if (requested[lane] == 0) {
                    continue;
                }
                // This task owns LEDC; no fade service or cross-task lock is needed.
                esp_err_t result = ledc_set_duty(LEDC_LOW_SPEED_MODE,
                                                (ledc_channel_t)lane,
                                                requested[lane]);
                if (result == ESP_OK) {
                    result = ledc_update_duty(LEDC_LOW_SPEED_MODE,
                                               (ledc_channel_t)lane);
                }
                if (result != ESP_OK) {
                    (void)stop_all();
                    ESP_ERROR_CHECK(result);
                }
            }
            memcpy(applied, requested, sizeof(applied));
        }
        portENTER_CRITICAL(&status_lock);
        shared_status.state = state;
        if (queued.ticket) shared_status.processed_ticket = queued.ticket;
        portEXIT_CRITICAL(&status_lock);
        if (previous.pulse.phase != state.pulse.phase ||
            previous.motor != state.motor ||
            previous.duty_percent != state.duty_percent || command == '?' ||
            ((command == 'q' || command == 'w' || command == 'e' ||
              command == 'r' || command == '+' || command == '-') &&
             (previous.pulse.phase == MOTOR_BENCH_IDLE ||
              previous.pulse.phase == MOTOR_BENCH_ARMED))) {
            const notice_t notice = {.state = state, .help = command == '?'};
            (void)xQueueSend(notices, &notice, 0);
        }
    }
}

void app_main(void)
{
    uint64_t mask = 0;
    for (unsigned lane = 0; lane < FOUR_MOTOR_LANES; ++lane) {
        ESP_ERROR_CHECK(GPIO_IS_VALID_OUTPUT_GPIO(gpios[lane]) ? ESP_OK : ESP_ERR_INVALID_ARG);
        for (unsigned previous = 0; previous < lane; ++previous) {
            ESP_ERROR_CHECK(gpios[previous] != gpios[lane] ? ESP_OK : ESP_ERR_INVALID_ARG);
        }
        mask |= UINT64_C(1) << gpios[lane];
        ESP_ERROR_CHECK(gpio_set_level((gpio_num_t)gpios[lane], 0));
    }
    const gpio_config_t config = {
        .pin_bit_mask = mask,
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_ENABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    ESP_ERROR_CHECK(gpio_config(&config));
    const ledc_timer_config_t timer = {
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .duty_resolution = LEDC_TIMER_10_BIT,
        .timer_num = LEDC_TIMER_0,
        .freq_hz = CONFIG_GPIO_BENCH_PWM_HZ,
        .clk_cfg = LEDC_AUTO_CLK,
    };
    ESP_ERROR_CHECK(ledc_timer_config(&timer));
    for (unsigned lane = 0; lane < FOUR_MOTOR_LANES; ++lane) {
        const ledc_channel_config_t channel = {
            .gpio_num = (int)gpios[lane],
            .speed_mode = LEDC_LOW_SPEED_MODE,
            .channel = (ledc_channel_t)lane,
            .intr_type = LEDC_INTR_DISABLE,
            .timer_sel = LEDC_TIMER_0,
            .duty = 0,
            .hpoint = 0,
        };
        ESP_ERROR_CHECK(ledc_channel_config(&channel));
    }
    ESP_ERROR_CHECK(stop_all());
    commands = xQueueCreate(16, sizeof(command_t));
    notices = xQueueCreate(16, sizeof(notice_t));
    ESP_ERROR_CHECK(commands && notices ? ESP_OK : ESP_ERR_NO_MEM);
    setvbuf(stdin, NULL, _IONBF, 0);
    setvbuf(stdout, NULL, _IONBF, 0);
    printf("\nFOUR-MOTOR PWM BENCH: 500 ms | PWM %d Hz | default duty 50%%\n",
           CONFIG_GPIO_BENCH_PWM_HZ);
    puts("M1=10/9 M2=46/3 M3=8/18 M4=17/16 | all outputs LOW");
    puts("GPIO3/46 are strapping pins; reset behavior and driver PWM response are untested.");
    print_help();
    ESP_ERROR_CHECK(xTaskCreate(log_task, "pwm_log", 3072, NULL, 3, NULL) == pdPASS
                    ? ESP_OK : ESP_ERR_NO_MEM);
    ESP_ERROR_CHECK(xTaskCreate(output_task, "pwm_output", 4096, NULL, 5,
                                &output_handle) == pdPASS ? ESP_OK : ESP_ERR_NO_MEM);
    portENTER_CRITICAL(&status_lock);
    four_motor_init(&shared_status.state);
    portEXIT_CRITICAL(&status_lock);
#if CONFIG_GPIO_BENCH_PHONE_CONTROL
    const phone_callbacks_t callbacks = {
        .read_status = read_status, .submit = submit_command, .stop = request_stop,
    };
    ESP_ERROR_CHECK(phone_control_start(&callbacks));
#else
    puts("SERIAL RETEST READY: q=M1 w=M2 e=M3 r=M4 | a then 1/2 | 0=stop");
    puts("One motor at a time. Wi-Fi disabled for this retest.");
#endif
    for (;;) {
        const int input = getchar();
        if (input == EOF) {
            clearerr(stdin);
            vTaskDelay(pdMS_TO_TICKS(10));
            continue;
        }
        if (input == '\r' || input == '\n') {
            continue;
        }
        const char command = (char)input;
#if CONFIG_GPIO_BENCH_PHONE_CONTROL
        // With phone mode active, serial remains a stop/status path only.
        if (command == '?') {
            const command_t status = {.command = '?',
                                       .received_us = esp_timer_get_time()};
            if (xQueueSend(commands, &status, 0) != pdTRUE) request_stop();
        } else {
            request_stop();
        }
#else
        uint32_t ticket;
        (void)submit_command(command, &ticket);
#endif
    }
}
