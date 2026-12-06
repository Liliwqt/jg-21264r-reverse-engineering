# Dependencies must be visible during ESP-IDF's early component discovery,
# before CONFIG_* is available for source selection.
if(CONFIG_GPIO_BENCH_STOP_ONLY)
    set(bench_sources "stop_only.c")
elseif(CONFIG_GPIO_BENCH_CAR_CONTROL)
    set(bench_sources "car_control.c" "car_state.c")
elseif(CONFIG_GPIO_BENCH_FOUR_MOTOR_PWM)
    set(bench_sources "four_motor_bench.c" "four_motor_state.c" "motor_bench_state.c" "phone_guard.c")
    if(CONFIG_GPIO_BENCH_PHONE_CONTROL)
        list(APPEND bench_sources "phone_control.c")
    endif()
else()
    set(bench_sources "gpio_bench.c" "motor_bench_state.c")
endif()

idf_component_register(SRCS ${bench_sources}
                       INCLUDE_DIRS "."
                       PRIV_REQUIRES esp_driver_gpio esp_driver_ledc esp_timer esp_wifi esp_event esp_netif nvs_flash esp_http_server
                       EMBED_TXTFILES "web/index.html" "web/car.html")
