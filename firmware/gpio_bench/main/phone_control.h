#ifndef PHONE_CONTROL_H
#define PHONE_CONTROL_H

#include <stdbool.h>
#include <stdint.h>
#include "four_motor_state.h"
#include "esp_err.h"

typedef struct {
    four_motor_state_t state;
    uint32_t processed_ticket;
} phone_status_t;

typedef struct {
    void (*read_status)(phone_status_t *status);
    bool (*submit)(char command, uint32_t *ticket);
    void (*stop)(void);
} phone_callbacks_t;

esp_err_t phone_control_start(const phone_callbacks_t *callbacks);
/* False after the browser has stopped polling or the Wi-Fi client leaves. */
bool phone_control_present(int64_t now_us);

#endif
