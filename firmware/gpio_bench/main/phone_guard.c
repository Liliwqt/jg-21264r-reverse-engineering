#include "phone_guard.h"
bool phone_guard_present(bool connected, int64_t last_poll_us, int64_t now_us)
{
    return connected && last_poll_us > 0 && now_us >= last_poll_us &&
           now_us - last_poll_us < PHONE_TIMEOUT_US;
}
bool phone_guard_fresh(int64_t received_us, int64_t now_us)
{
    return received_us > 0 && now_us >= received_us &&
           now_us - received_us <= PHONE_COMMAND_AGE_US;
}
