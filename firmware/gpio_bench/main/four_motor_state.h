#ifndef FOUR_MOTOR_STATE_H
#define FOUR_MOTOR_STATE_H

#include <stdbool.h>
#include <stdint.h>
#include "motor_bench_state.h"

#define FOUR_MOTOR_COUNT 4
#define FOUR_MOTOR_LANES (FOUR_MOTOR_COUNT * 2)
#define FOUR_MOTOR_PWM_BITS 10
#define FOUR_MOTOR_PWM_FULL (1U << FOUR_MOTOR_PWM_BITS)

/* Owner-soldered ESP32-S3 GPIOs: M1 A/B, M2 A/B, M3 A/B, M4 A/B. */
#define FOUR_MOTOR_GPIO_MAP {10, 9, 46, 3, 8, 18, 17, 16}

typedef struct {
    motor_bench_state_t pulse;
    unsigned motor; /* zero based */
    unsigned duty_percent;
} four_motor_state_t;

void four_motor_init(four_motor_state_t *state);
bool four_motor_command_valid(char command);
void four_motor_step(four_motor_state_t *state, int64_t now_us, char command);
/* Zero or one active lane; all other motor/direction inputs are LOW. */
void four_motor_duties(const four_motor_state_t *state,
                       uint16_t duties[FOUR_MOTOR_LANES]);

#endif
