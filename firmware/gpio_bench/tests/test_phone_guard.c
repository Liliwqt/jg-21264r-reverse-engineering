#include <assert.h>
#include <stdio.h>
#include "four_motor_state.h"
#include "phone_guard.h"
int main(void)
{
    assert(!phone_guard_present(false, 100, 101));
    assert(!phone_guard_present(true, 0, 101));
    assert(!phone_guard_present(true, 100, 99));
    assert(phone_guard_present(true, 100, 100));
    assert(phone_guard_present(true, 100, 100 + PHONE_TIMEOUT_US - 1));
    assert(!phone_guard_present(true, 100, 100 + PHONE_TIMEOUT_US));
    assert(!phone_guard_fresh(0, 1));
    assert(!phone_guard_fresh(100, 99));
    assert(phone_guard_fresh(100, 100 + PHONE_COMMAND_AGE_US));
    assert(!phone_guard_fresh(100, 101 + PHONE_COMMAND_AGE_US));
    four_motor_state_t s;
    four_motor_init(&s);
    four_motor_step(&s, 100, 'a');
    four_motor_step(&s, 101, '1');
    /* Runtime feeds a stop for disconnected clients instead of queued motion. */
    if (!phone_guard_present(false, 100, 102)) four_motor_step(&s, 102, '0');
    uint16_t duties[FOUR_MOTOR_LANES];
    four_motor_duties(&s, duties);
    for (unsigned i = 0; i < FOUR_MOTOR_LANES; ++i) assert(duties[i] == 0);
    assert(s.pulse.phase == MOTOR_BENCH_COOLDOWN);
    puts("PASS: presence/disconnect/poll deadline, stale/future commands, and disconnect stop state.");
    return 0;
}
