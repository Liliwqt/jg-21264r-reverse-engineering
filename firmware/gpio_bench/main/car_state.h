#ifndef JG_CAR_STATE_H
#define JG_CAR_STATE_H
#include <stdbool.h>
#include <stdint.h>
#define CAR_MOTORS 4
#define CAR_LANES 8
#define CAR_WATCHDOG_US INT64_C(350000)
#define CAR_PWM_FULL UINT16_C(1024)
#define CAR_COMMAND_AGE_US INT64_C(200000)
typedef enum { CAR_STOP, CAR_FORWARD, CAR_BACK, CAR_LEFT, CAR_RIGHT, CAR_BACK_LEFT, CAR_BACK_RIGHT } car_direction_t;
typedef struct { char side[CAR_MOTORS]; char forward[CAR_MOTORS]; } car_config_t;
typedef struct {
    uint32_t sequence;
    char kind;
    unsigned duty;
    car_config_t config;
    int64_t received_us;
} car_command_t;
typedef struct {
    car_config_t config;
    uint32_t sequence;
    unsigned duty;
    bool requires_release;
    car_direction_t direction;
    int64_t deadline_us;
    uint16_t outputs[CAR_LANES];
} car_state_t;
void car_init(car_state_t *state);
bool car_config_valid(const car_config_t *config);
bool car_parse_command(const char *body, car_command_t *command);
void car_stop(car_state_t *state, int64_t now_us);
void car_tick(car_state_t *state, int64_t now_us);
bool car_accept(car_state_t *state, const car_command_t *command, int64_t now_us);
void car_duties(const car_state_t *state, uint16_t duties[CAR_LANES]);
const char *car_phase(const car_state_t *state);
#endif
