#include "car_state.h"
#include <stddef.h>
#include <string.h>

void car_init(car_state_t *state)
{
    *state = (car_state_t){.config = {{'L','R','X','X'}, {'A','A','A','A'}}, .duty = 50};
}

bool car_config_valid(const car_config_t *config)
{
    unsigned left = 0, right = 0;
    for (unsigned i = 0; i < CAR_MOTORS; ++i) {
        if (config->side[i] == 'L') ++left;
        else if (config->side[i] == 'R') ++right;
        else if (config->side[i] != 'X') return false;
        if (config->forward[i] != 'A' && config->forward[i] != 'B') return false;
    }
    return left && right;
}

static bool number(const char **cursor, uint32_t maximum, uint32_t *value)
{
    const char *p = *cursor;
    if (*p < '0' || *p > '9') return false;
    uint32_t result = 0;
    do {
        unsigned digit = (unsigned)(*p++ - '0');
        if (result > maximum / 10 ||
            (result == maximum / 10 && digit > maximum % 10)) return false;
        result = result * 10 + digit;
    } while (*p >= '0' && *p <= '9');
    *cursor = p;
    *value = result;
    return true;
}

/* Drive: sequence,F/B/L/R/H/J/S,duty (H/J: reverse left/right). Setup: sequence,C,0,LA,RA,LA,RA. */
bool car_parse_command(const char *body, car_command_t *command)
{
    car_command_t parsed = {0};
    const char *p = body;
    uint32_t duty;
    if (!number(&p, UINT32_MAX, &parsed.sequence) || parsed.sequence == 0 || *p++ != ',') return false;
    parsed.kind = *p;
    if (!*p || !strchr("FBLRHJSC", *p++) || *p++ != ',') return false;
    if (!number(&p, 100, &duty)) return false;
    parsed.duty = duty;
    if (parsed.kind == 'C') {
        if (duty != 0) return false;
        for (unsigned i = 0; i < CAR_MOTORS; ++i) {
            if (*p++ != ',') return false;
            if (!*p) return false;
            parsed.config.side[i] = *p++;
            if (!*p) return false;
            parsed.config.forward[i] = *p++;
        }
        if (!car_config_valid(&parsed.config)) return false;
    } else if (parsed.kind != 'S' && (duty < 25 || duty % 25)) {
        return false;
    }
    if (*p) return false;
    *command = parsed;
    return true;
}

static void plan(const car_state_t *state, car_direction_t direction,
                 uint16_t targets[CAR_LANES])
{
    memset(targets, 0, sizeof(*targets) * CAR_LANES);
    if (direction == CAR_STOP) return;
    for (unsigned i = 0; i < CAR_MOTORS; ++i) {
        const char side = state->config.side[i];
        if (side == 'X' ||
            ((direction == CAR_LEFT || direction == CAR_BACK_LEFT) && side != 'R') ||
            ((direction == CAR_RIGHT || direction == CAR_BACK_RIGHT) && side != 'L')) continue;
        unsigned input = state->config.forward[i] == 'B';
        if (direction == CAR_BACK || direction == CAR_BACK_LEFT || direction == CAR_BACK_RIGHT) input ^= 1;
        targets[i * 2 + input] = (uint16_t)(CAR_PWM_FULL * state->duty / 100);
    }
}

void car_stop(car_state_t *state, int64_t now_us)
{
    (void)now_us;
    memset(state->outputs, 0, sizeof(state->outputs));
    state->direction = CAR_STOP;
    state->deadline_us = 0;
}

void car_tick(car_state_t *state, int64_t now_us)
{
    if (state->deadline_us && now_us >= state->deadline_us) {
        car_stop(state, now_us);
        state->requires_release = true;
    }
}

bool car_accept(car_state_t *state, const car_command_t *command, int64_t now_us)
{
    car_tick(state, now_us);
    if (command->sequence <= state->sequence) return false;
    state->sequence = command->sequence;
    if (command->received_us <= 0 || command->received_us > now_us ||
        now_us - command->received_us > CAR_COMMAND_AGE_US) {
        car_stop(state, now_us);
        return false;
    }
    if (command->kind == 'C') {
        car_stop(state, now_us);
        if (!car_config_valid(&command->config)) return false;
        state->config = command->config;
        return true;
    }
    if (command->kind == 'S') {
        state->requires_release = false;
        car_stop(state, now_us);
        return true;
    }
    if (state->requires_release) return false;
    car_direction_t direction;
    switch (command->kind) {
    case 'F': direction = CAR_FORWARD; break;
    case 'B': direction = CAR_BACK; break;
    case 'L': direction = CAR_LEFT; break;
    case 'R': direction = CAR_RIGHT; break;
    case 'H': direction = CAR_BACK_LEFT; break;
    case 'J': direction = CAR_BACK_RIGHT; break;
    default: car_stop(state, now_us); return false;
    }
    if (command->duty < 25 || command->duty > 100 || command->duty % 25 ||
        !car_config_valid(&state->config)) {
        car_stop(state, now_us);
        return false;
    }
    state->duty = command->duty;
    state->direction = direction;
    /* Apply the selected duty without a ramp or timed reversal pause.
     * The output task disables inactive lanes before enabling new lanes. */
    plan(state, direction, state->outputs);
    state->deadline_us = now_us + CAR_WATCHDOG_US;
    return true;
}

void car_duties(const car_state_t *state, uint16_t duties[CAR_LANES])
{
    memcpy(duties, state->outputs, sizeof(state->outputs));
}

const char *car_phase(const car_state_t *state)
{
    bool active = false;
    for (unsigned lane = 0; lane < CAR_LANES; ++lane) {
        if (state->outputs[lane]) active = true;
    }
    return active ? "RUNNING" : "STOPPED";
}
