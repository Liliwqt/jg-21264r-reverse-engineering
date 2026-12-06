#ifndef PHONE_GUARD_H
#define PHONE_GUARD_H
#include <stdbool.h>
#include <stdint.h>
#define PHONE_TIMEOUT_US INT64_C(1500000)
#define PHONE_COMMAND_AGE_US INT64_C(250000)
bool phone_guard_present(bool connected, int64_t last_poll_us, int64_t now_us);
bool phone_guard_fresh(int64_t received_us, int64_t now_us);
#endif
