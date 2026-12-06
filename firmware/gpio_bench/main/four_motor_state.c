#include "four_motor_state.h"

void four_motor_init(four_motor_state_t *state)
{
    *state = (four_motor_state_t){.motor = 0, .duty_percent = 50};
    motor_bench_init(&state->pulse);
}

bool four_motor_command_valid(char command)
{
    return command == 'q' || command == 'w' || command == 'e' || command == 'r' ||
           command == '+' || command == '-' || command == 'a' ||
           command == '1' || command == '2' || command == '0' ||
           command == 's' || command == '?';
}

void four_motor_step(four_motor_state_t *state, int64_t now_us, char command)
{
    /* Expire motion/arming before interpreting the next character. */
    motor_bench_step(&state->pulse, now_us, '\0');
    if (command == '\0' || command == '?') {
        return;
    }
    const bool select = command == 'q' || command == 'w' ||
                        command == 'e' || command == 'r';
    if (select || command == '+' || command == '-') {
        if (state->pulse.phase != MOTOR_BENCH_IDLE &&
            state->pulse.phase != MOTOR_BENCH_ARMED) {
            return; /* No retargeting, duty changes, or extension during a jog. */
        }
        motor_bench_step(&state->pulse, now_us, '0'); /* Disarm on any edit. */
        if (select) {
            state->motor = command == 'q' ? 0U : command == 'w' ? 1U :
                           command == 'e' ? 2U : 3U;
        } else if (command == '+' && state->duty_percent < 100) {
            state->duty_percent += 25;
        } else if (command == '-' && state->duty_percent > 25) {
            state->duty_percent -= 25;
        }
        return;
    }
    motor_bench_step(&state->pulse, now_us, command);
}

void four_motor_duties(const four_motor_state_t *state,
                       uint16_t duties[FOUR_MOTOR_LANES])
{
    for (unsigned lane = 0; lane < FOUR_MOTOR_LANES; ++lane) {
        duties[lane] = 0;
    }
    if (state->pulse.phase != MOTOR_BENCH_PULSE ||
        state->motor >= FOUR_MOTOR_COUNT ||
        state->pulse.output < 1 || state->pulse.output > 2 ||
        state->duty_percent < 25 || state->duty_percent > 100) {
        return;
    }
    const unsigned lane = state->motor * 2 + state->pulse.output - 1;
    duties[lane] = (uint16_t)(FOUR_MOTOR_PWM_FULL * state->duty_percent / 100);
}
