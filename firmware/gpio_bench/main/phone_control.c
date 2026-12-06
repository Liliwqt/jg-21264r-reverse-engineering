#include "phone_control.h"
#include "phone_guard.h"

#include <stdio.h>
#include <string.h>
#include "esp_event.h"
#include "esp_http_server.h"
#include "esp_netif.h"
#include "esp_random.h"
#include "esp_timer.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "nvs.h"
#include "nvs_flash.h"


static phone_callbacks_t control;
static portMUX_TYPE presence_lock = portMUX_INITIALIZER_UNLOCKED;
static int64_t last_poll_us;
static bool connected;
static char token[33];
extern const unsigned char page_start[] asm("_binary_index_html_start");
extern const unsigned char page_end[] asm("_binary_index_html_end");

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

bool phone_control_present(int64_t now_us)
{
    portENTER_CRITICAL(&presence_lock);
    const bool present = phone_guard_present(connected, last_poll_us, now_us);
    portEXIT_CRITICAL(&presence_lock);
    return present;
}

static void wifi_event(void *arg, esp_event_base_t base, int32_t id, void *data)
{
    (void)arg;
    (void)base;
    (void)data;
    if (id == WIFI_EVENT_AP_STACONNECTED || id == WIFI_EVENT_AP_STADISCONNECTED) {
        portENTER_CRITICAL(&presence_lock);
        connected = id == WIFI_EVENT_AP_STACONNECTED;
        last_poll_us = 0;
        portEXIT_CRITICAL(&presence_lock);
        control.stop(); /* Reconnecting never preserves a prior arm. */
    }
}

static void response_headers(httpd_req_t *request)
{
    httpd_resp_set_hdr(request, "Cache-Control", "no-store");
    httpd_resp_set_hdr(request, "X-Content-Type-Options", "nosniff");
    httpd_resp_set_hdr(request, "X-Frame-Options", "DENY");
}

static esp_err_t page_get(httpd_req_t *request)
{
    response_headers(request);
    httpd_resp_set_type(request, "text/html; charset=utf-8");
    httpd_resp_set_hdr(request, "Content-Security-Policy",
        "default-src 'self'; script-src 'unsafe-inline'; style-src 'unsafe-inline'; "
        "connect-src 'self'; frame-ancestors 'none'; base-uri 'none'");
    return httpd_resp_send(request, (const char *)page_start, page_end - page_start - 1);
}

static esp_err_t status_get(httpd_req_t *request)
{
    portENTER_CRITICAL(&presence_lock);
    last_poll_us = esp_timer_get_time();
    portEXIT_CRITICAL(&presence_lock);
    phone_status_t status;
    control.read_status(&status);
    const char *const phases[] = {"DISARMED", "ARMED", "PULSE", "COOLDOWN"};
    char json[220];
    snprintf(json, sizeof(json),
             "{\"phase\":\"%s\",\"motor\":%u,\"duty\":%u,\"direction\":%u,"
             "\"ticket\":%lu,\"token\":\"%s\"}",
             phases[status.state.pulse.phase], status.state.motor + 1,
             status.state.duty_percent, status.state.pulse.output,
             (unsigned long)status.processed_ticket, token);
    response_headers(request);
    httpd_resp_set_type(request, "application/json");
    return httpd_resp_sendstr(request, json);
}

static esp_err_t command_post(httpd_req_t *request)
{
    char supplied[sizeof(token)] = {0};
    if (httpd_req_get_hdr_value_len(request, "X-Control-Token") != strlen(token) ||
        httpd_req_get_hdr_value_str(request, "X-Control-Token", supplied,
                                    sizeof(supplied)) != ESP_OK ||
        strcmp(supplied, token) != 0) {
        return httpd_resp_send_err(request, HTTPD_403_FORBIDDEN, "Reload the controls page.");
    }
    if (request->content_len != 1) {
        control.stop();
        return httpd_resp_send_err(request, HTTPD_400_BAD_REQUEST, "One command required.");
    }
    char command;
    if (httpd_req_recv(request, &command, 1) != 1) {
        control.stop();
        return httpd_resp_send_err(request, HTTPD_400_BAD_REQUEST, "Missing command.");
    }
    if (!four_motor_command_valid(command) || command == '?') {
        control.stop();
        return httpd_resp_send_err(request, HTTPD_400_BAD_REQUEST, "Invalid command.");
    }
    if (command != '0' && command != 's' &&
        !phone_control_present(esp_timer_get_time())) {
        control.stop();
        return httpd_resp_send_err(request, HTTPD_403_FORBIDDEN, "Reconnect to the controls.");
    }
    uint32_t ticket = 0;
    if (!control.submit(command, &ticket)) {
        control.stop();
        httpd_resp_set_status(request, "503 Service Unavailable");
        return httpd_resp_sendstr(request, "Command queue full; stopped.");
    }
    char reply[48];
    snprintf(reply, sizeof(reply), "{\"ticket\":%lu}", (unsigned long)ticket);
    response_headers(request);
    httpd_resp_set_type(request, "application/json");
    httpd_resp_set_status(request, "202 Accepted");
    return httpd_resp_sendstr(request, reply);
}

esp_err_t phone_control_start(const phone_callbacks_t *callbacks)
{
    if (!callbacks || !callbacks->read_status || !callbacks->submit || !callbacks->stop) {
        return ESP_ERR_INVALID_ARG;
    }
    control = *callbacks;
    esp_err_t result = nvs_flash_init();
    if (result == ESP_ERR_NVS_NO_FREE_PAGES || result == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        result = nvs_flash_init();
    }
    ESP_ERROR_CHECK(result);
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    if (esp_netif_create_default_wifi_ap() == NULL) {
        return ESP_ERR_NO_MEM;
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
        {.uri = "/", .method = HTTP_GET, .handler = page_get},
        {.uri = "/api/status", .method = HTTP_GET, .handler = status_get},
        {.uri = "/api/command", .method = HTTP_POST, .handler = command_post},
    };
    for (unsigned i = 0; i < sizeof(routes) / sizeof(routes[0]); ++i) {
        ESP_ERROR_CHECK(httpd_register_uri_handler(server, &routes[i]));
    }
    printf("\nPHONE CONTROL READY\nWi-Fi: %s\nPassword: %s\nOpen http://192.168.4.1\n",
           ssid, password);
    return ESP_OK;
}
