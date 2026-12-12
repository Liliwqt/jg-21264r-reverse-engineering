#include "car_state.h"
#include "four_motor_state.h"
#include <stdio.h>
#include <string.h>
#include "driver/gpio.h"
#include "driver/ledc.h"
#include "esp_event.h"
#include "esp_http_server.h"
#include "esp_netif.h"
#include "esp_random.h"
#include "esp_timer.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "nvs.h"
#include "nvs_flash.h"
#include "sdkconfig.h"
#include "soc/soc_caps.h"

_Static_assert(CONFIG_IDF_TARGET_ESP32S3, "Requires ESP32-S3.");
_Static_assert(SOC_LEDC_CHANNEL_NUM >= CAR_LANES, "Requires eight LEDC channels.");
_Static_assert(10 < SOC_LEDC_TIMER_BIT_WIDTH, "Full duty needs spare resolution.");
static const int gpios[CAR_LANES] = FOUR_MOTOR_GPIO_MAP;
static QueueHandle_t commands;
static TaskHandle_t output_handle;
static portMUX_TYPE shared_lock = portMUX_INITIALIZER_UNLOCKED;
static car_state_t shared_state;
static bool connected;
static bool stop_latched = true;
static uint32_t highest_sequence;
static char token[33];
extern const unsigned char page_start[] asm("_binary_car_html_start");
extern const unsigned char page_end[] asm("_binary_car_html_end");

static void request_stop(void)
{
    portENTER_CRITICAL(&shared_lock);
    stop_latched = true;
    portEXIT_CRITICAL(&shared_lock);
    xTaskNotifyGive(output_handle);
}
static bool stop_blocked(void)
{
    portENTER_CRITICAL(&shared_lock);
    const bool result = stop_latched;
    portEXIT_CRITICAL(&shared_lock);
    return result;
}
static bool phone_connected(void)
{
    portENTER_CRITICAL(&shared_lock);
    const bool result = connected;
    portEXIT_CRITICAL(&shared_lock);
    return result;
}
static void read_state(car_state_t *state)
{
    portENTER_CRITICAL(&shared_lock);
    *state = shared_state;
    portEXIT_CRITICAL(&shared_lock);
}
static void wifi_event(void *arg, esp_event_base_t base, int32_t id, void *data)
{
    (void)arg; (void)base; (void)data;
    if (id == WIFI_EVENT_AP_STACONNECTED || id == WIFI_EVENT_AP_STADISCONNECTED) {
        portENTER_CRITICAL(&shared_lock);
        connected = id == WIFI_EVENT_AP_STACONNECTED;
        portEXIT_CRITICAL(&shared_lock);
        request_stop();
    }
}
static esp_err_t all_low(void)
{
    esp_err_t first = ESP_OK;
    for (unsigned i = 0; i < CAR_LANES; ++i) {
        const esp_err_t error = ledc_stop(LEDC_LOW_SPEED_MODE, (ledc_channel_t)i, 0);
        if (first == ESP_OK && error != ESP_OK) first = error;
    }
    return first;
}
static void output_task(void *unused)
{
    (void)unused;
    car_state_t state;
    car_init(&state);
    uint16_t applied[CAR_LANES] = {0};
    for (;;) {
        car_command_t command = {0};
        const bool received = xQueueReceive(commands, &command, pdMS_TO_TICKS(10)) == pdTRUE;
        const int64_t now = esp_timer_get_time();
        if (ulTaskNotifyTake(pdTRUE, 0) || !phone_connected()) {
            (void)xQueueReset(commands);
            car_stop(&state, now);
        } else if (received) {
            (void)car_accept(&state, &command, now);
        }
        car_tick(&state, now);
        uint16_t requested[CAR_LANES];
        car_duties(&state, requested);
        if (memcmp(requested, applied, sizeof(applied))) {
            /* Remove inactive lanes before any new lane is enabled. Duty-only
             * changes keep the running PWM channel enabled. */
            for (unsigned i = 0; i < CAR_LANES; ++i) {
                if (applied[i] && !requested[i]) {
                    const esp_err_t result = ledc_stop(LEDC_LOW_SPEED_MODE, (ledc_channel_t)i, 0);
                    if (result != ESP_OK) { (void)all_low(); ESP_ERROR_CHECK(result); }
                }
            }
            for (unsigned i = 0; i < CAR_LANES; ++i) {
                if (!requested[i] || requested[i] == applied[i]) continue;
                esp_err_t result = ledc_set_duty(LEDC_LOW_SPEED_MODE, (ledc_channel_t)i, requested[i]);
                if (result == ESP_OK) result = ledc_update_duty(LEDC_LOW_SPEED_MODE, (ledc_channel_t)i);
                if (result != ESP_OK) { (void)all_low(); ESP_ERROR_CHECK(result); }
            }
            memcpy(applied, requested, sizeof(applied));
        }
        portENTER_CRITICAL(&shared_lock);
        shared_state = state;
        portEXIT_CRITICAL(&shared_lock);
    }
}
static void headers(httpd_req_t *request)
{
    httpd_resp_set_hdr(request, "Cache-Control", "no-store");
    httpd_resp_set_hdr(request, "X-Content-Type-Options", "nosniff");
    httpd_resp_set_hdr(request, "X-Frame-Options", "DENY");
}
static esp_err_t page_get(httpd_req_t *request)
{
    headers(request);
    httpd_resp_set_type(request, "text/html; charset=utf-8");
    httpd_resp_set_hdr(request, "Content-Security-Policy", "default-src 'self'; script-src 'unsafe-inline'; style-src 'unsafe-inline'; connect-src 'self'; frame-ancestors 'none'; base-uri 'none'");
    return httpd_resp_send(request, (const char *)page_start, page_end - page_start - 1);
}
static esp_err_t status_get(httpd_req_t *request)
{
    car_state_t state;
    read_state(&state);
    static const char directions[] = "SFBLRHJ";
    char json[384];
    snprintf(json, sizeof(json), "{\"direction\":\"%c\",\"phase\":\"%s\",\"duty\":%u,\"sequence\":%lu,\"processed\":%lu,\"blocked\":%s,\"mapping\":[\"%c%c\",\"%c%c\",\"%c%c\",\"%c%c\"],\"token\":\"%s\"}",
        directions[state.direction], car_phase(&state), state.duty, (unsigned long)highest_sequence,
        (unsigned long)state.sequence, (state.requires_release || stop_blocked()) ? "true" : "false",
        state.config.side[0], state.config.forward[0], state.config.side[1], state.config.forward[1],
        state.config.side[2], state.config.forward[2], state.config.side[3], state.config.forward[3], token);
    headers(request);
    httpd_resp_set_type(request, "application/json");
    return httpd_resp_sendstr(request, json);
}
static esp_err_t drive_post(httpd_req_t *request)
{
    const int64_t received_us = esp_timer_get_time();
    char supplied[sizeof(token)] = {0};
    if (httpd_req_get_hdr_value_len(request, "X-Control-Token") != strlen(token) ||
        httpd_req_get_hdr_value_str(request, "X-Control-Token", supplied, sizeof(supplied)) != ESP_OK || strcmp(supplied, token)) {
        return httpd_resp_send_err(request, HTTPD_403_FORBIDDEN, "Reload the remote.");
    }
    char body[96];
    if (request->content_len == 0 || request->content_len >= sizeof(body)) {
        request_stop();
        return httpd_resp_send_err(request, HTTPD_400_BAD_REQUEST, "Invalid command length.");
    }
    size_t length = 0;
    while (length < request->content_len) {
        const int count = httpd_req_recv(request, body + length, request->content_len - length);
        if (count <= 0) { request_stop(); return ESP_FAIL; }
        length += (size_t)count;
    }
    body[length] = '\0';
    car_command_t command;
    if (memchr(body, '\0', length) || !car_parse_command(body, &command) ||
        esp_timer_get_time() - received_us > CAR_COMMAND_AGE_US) {
        request_stop();
        return httpd_resp_send_err(request, HTTPD_400_BAD_REQUEST, "Invalid or expired command.");
    }
    if (!phone_connected()) {
        request_stop();
        return httpd_resp_send_err(request, HTTPD_403_FORBIDDEN, "Reconnect to the car.");
    }
    if (command.kind != 'S' && stop_blocked()) {
        return httpd_resp_send_err(request, HTTPD_403_FORBIDDEN, "Release the controls before driving again.");
    }
    /* HTTP handlers are serialized. Old packets cannot overwrite a newer stop. */
    if (command.sequence > highest_sequence) {
        if (command.kind == 'S') {
            portENTER_CRITICAL(&shared_lock);
            stop_latched = false;
            portEXIT_CRITICAL(&shared_lock);
        }
        command.received_us = received_us;
        highest_sequence = command.sequence;
        if (xQueueOverwrite(commands, &command) != pdPASS) {
            request_stop();
            httpd_resp_set_status(request, "503 Service Unavailable");
            return httpd_resp_sendstr(request, "Stopped: command unavailable.");
        }
    }
    headers(request);
    httpd_resp_set_type(request, "application/json");
    httpd_resp_set_status(request, "202 Accepted");
    return httpd_resp_sendstr(request, "{}");
}
static void random_hex(char *destination, size_t bytes)
{
    static const char hex[] = "0123456789abcdef";
    unsigned char random[16];
    esp_fill_random(random, bytes);
    for (size_t i = 0; i < bytes; ++i) {
        destination[i * 2] = hex[random[i] >> 4];
        destination[i * 2 + 1] = hex[random[i] & 15];
    }
    destination[bytes * 2] = '\0';
}

static void start_network(void)
{
    esp_err_t result = nvs_flash_init();
    if (result == ESP_ERR_NVS_NO_FREE_PAGES || result == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        result = nvs_flash_init();
    }
    ESP_ERROR_CHECK(result);
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    if (esp_netif_create_default_wifi_ap() == NULL) {
        ESP_ERROR_CHECK(ESP_ERR_NO_MEM);
    }
    wifi_init_config_t init = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&init));
    ESP_ERROR_CHECK(esp_wifi_set_storage(WIFI_STORAGE_RAM));
    ESP_ERROR_CHECK(esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID,
                                               wifi_event, NULL));
    unsigned char mac[6];
    ESP_ERROR_CHECK(esp_wifi_get_mac(WIFI_IF_AP, mac));
    char ssid[32];
    snprintf(ssid, sizeof(ssid), "JG-21264R-%02X%02X", mac[4], mac[5]);
    char password[17] = {0};
    nvs_handle_t storage;
    ESP_ERROR_CHECK(nvs_open("phone_wifi", NVS_READWRITE, &storage));
    size_t length = sizeof(password);
    result = nvs_get_str(storage, "password", password, &length);
    if (result == ESP_ERR_NVS_NOT_FOUND ||
        (result == ESP_OK && strlen(password) != 16)) {
        random_hex(password, 8);
        ESP_ERROR_CHECK(nvs_set_str(storage, "password", password));
        ESP_ERROR_CHECK(nvs_commit(storage));
    } else {
        ESP_ERROR_CHECK(result);
    }
    nvs_close(storage);
    wifi_config_t config = {0};
    memcpy(config.ap.ssid, ssid, strlen(ssid));
    memcpy(config.ap.password, password, strlen(password));
    config.ap.ssid_len = strlen(ssid);
    config.ap.channel = 1;
    config.ap.max_connection = 1;
    config.ap.authmode = WIFI_AUTH_WPA2_PSK;
    config.ap.pmf_cfg.required = false;
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_AP));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_AP, &config));
    ESP_ERROR_CHECK(esp_wifi_start());
    random_hex(token, 16);
    httpd_config_t http = HTTPD_DEFAULT_CONFIG();
    http.stack_size = 6144;
    http.max_open_sockets = 4;
    http.lru_purge_enable = true;
    http.recv_wait_timeout = 1;
    http.send_wait_timeout = 1;
    httpd_handle_t server;
    ESP_ERROR_CHECK(httpd_start(&server, &http));
    const httpd_uri_t routes[] = {
        {.uri="/", .method=HTTP_GET, .handler=page_get},
        {.uri="/api/status", .method=HTTP_GET, .handler=status_get},
        {.uri="/api/drive", .method=HTTP_POST, .handler=drive_post},
    };
    for (unsigned i = 0; i < sizeof(routes) / sizeof(routes[0]); ++i) ESP_ERROR_CHECK(httpd_register_uri_handler(server, &routes[i]));
    printf("\nRC CAR REMOTE READY\nWi-Fi: %s\nPassword: %s\nOpen http://192.168.4.1\n", ssid, password);
}

void app_main(void)
{
    car_init(&shared_state);
    uint64_t mask = 0;
    for (unsigned i = 0; i < CAR_LANES; ++i) {
        ESP_ERROR_CHECK(GPIO_IS_VALID_OUTPUT_GPIO(gpios[i]) ? ESP_OK : ESP_ERR_INVALID_ARG);
        for (unsigned j = 0; j < i; ++j) ESP_ERROR_CHECK(gpios[i] != gpios[j] ? ESP_OK : ESP_ERR_INVALID_ARG);
        mask |= UINT64_C(1) << gpios[i];
        ESP_ERROR_CHECK(gpio_set_level((gpio_num_t)gpios[i], 0));
    }
    const gpio_config_t pins = {.pin_bit_mask=mask, .mode=GPIO_MODE_OUTPUT, .pull_down_en=GPIO_PULLDOWN_ENABLE, .pull_up_en=GPIO_PULLUP_DISABLE, .intr_type=GPIO_INTR_DISABLE};
    ESP_ERROR_CHECK(gpio_config(&pins));
    const ledc_timer_config_t timer = {.speed_mode=LEDC_LOW_SPEED_MODE, .duty_resolution=LEDC_TIMER_10_BIT, .timer_num=LEDC_TIMER_0, .freq_hz=CONFIG_GPIO_BENCH_PWM_HZ, .clk_cfg=LEDC_AUTO_CLK};
    ESP_ERROR_CHECK(ledc_timer_config(&timer));
    for (unsigned i = 0; i < CAR_LANES; ++i) {
        const ledc_channel_config_t lane = {.gpio_num=gpios[i], .speed_mode=LEDC_LOW_SPEED_MODE, .channel=(ledc_channel_t)i, .intr_type=LEDC_INTR_DISABLE, .timer_sel=LEDC_TIMER_0, .duty=0, .hpoint=0};
        ESP_ERROR_CHECK(ledc_channel_config(&lane));
    }
    ESP_ERROR_CHECK(all_low());
    commands = xQueueCreate(1, sizeof(car_command_t));
    ESP_ERROR_CHECK(commands ? ESP_OK : ESP_ERR_NO_MEM);
    ESP_ERROR_CHECK(xTaskCreate(output_task, "car_output", 4096, NULL, 5, &output_handle) == pdPASS ? ESP_OK : ESP_ERR_NO_MEM);
    puts("JG-21264R RC CAR | M1=10/9 M2=46/3 M3=8/18 M4=17/16 | outputs LOW");
    puts("Wheel setup: M1 left, M2 right, M3/M4 unused, A forward | default power 50%");
    puts("Hold Forward + Left/Right to steer; release all/350 ms command timeout stops. Serial: any character stops.");
    puts("DIRECT POWER: selected duty immediately | no ramp or fixed reversal delay");
    start_network();
    setvbuf(stdin, NULL, _IONBF, 0);
    for (;;) {
        const int input = getchar();
        if (input == EOF) { clearerr(stdin); vTaskDelay(pdMS_TO_TICKS(10)); }
        else if (input != '\r' && input != '\n') request_stop();
    }
}
