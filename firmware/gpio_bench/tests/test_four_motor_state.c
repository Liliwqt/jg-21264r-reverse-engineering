#include <assert.h>
#include <stdio.h>
#include "four_motor_state.h"

static void all_low(const four_motor_state_t *s)
{
    uint16_t duties[FOUR_MOTOR_LANES];
    four_motor_duties(s, duties);
    for (unsigned i = 0; i < FOUR_MOTOR_LANES; ++i) {
        assert(duties[i] == 0);
    }
}

int main(void)
{
    const unsigned gpios[] = FOUR_MOTOR_GPIO_MAP;
    const unsigned expected[] = {10, 9, 46, 3, 8, 18, 17, 16};
    for (unsigned i = 0; i < FOUR_MOTOR_LANES; ++i) {
        assert(gpios[i] == expected[i]);
        for (unsigned j = 0; j < i; ++j) {
            assert(gpios[i] != gpios[j]);
        }
    }
    const char selections[] = "qwer";
    for (unsigned motor = 0; motor < FOUR_MOTOR_COUNT; ++motor) {
        for (unsigned speed = 25; speed <= 100; speed += 25) {
            for (char direction = '1'; direction <= '2'; ++direction) {
                four_motor_state_t s;
                four_motor_init(&s);
                assert(s.duty_percent == 50);
                all_low(&s);
                four_motor_step(&s, 0, '-');
                four_motor_step(&s, 0, selections[motor]);
                for (unsigned d = 25; d < speed; d += 25) {
                    four_motor_step(&s, 0, '+');
                }
                four_motor_step(&s, 0, direction);
                all_low(&s); /* No unarmed motion at any motor or duty. */
                four_motor_step(&s, 0, 'a');
                four_motor_step(&s, 1, direction);
                uint16_t duties[FOUR_MOTOR_LANES];
                four_motor_duties(&s, duties);
                for (unsigned i = 0; i < FOUR_MOTOR_LANES; ++i) {
                    assert(duties[i] == (i == motor * 2 + (unsigned)(direction - '1')
                           ? FOUR_MOTOR_PWM_FULL * speed / 100 : 0));
                }
                /* Motor/duty edits, reversal, and repeated arming cannot alter a jog. */
                const char ignored[] = "qwer+-a12?";
                for (unsigned i = 0; ignored[i]; ++i) {
                    four_motor_step(&s, 100 + i, ignored[i]);
                    assert(s.motor == motor && s.duty_percent == speed);
                    assert(s.pulse.output == (unsigned)(direction - '0'));
                    assert(s.pulse.deadline_us == MOTOR_BENCH_PULSE_US + 1);
                }
                four_motor_step(&s, MOTOR_BENCH_PULSE_US + 1, direction);
                all_low(&s);
                assert(s.pulse.phase == MOTOR_BENCH_COOLDOWN);
                four_motor_step(&s, MOTOR_BENCH_PULSE_US + 2, 'q');
                assert(s.motor == motor); /* Cooldown cannot retarget. */
                four_motor_step(&s, MOTOR_BENCH_PULSE_US + MOTOR_BENCH_COOLDOWN_US + 1, direction);
                all_low(&s); /* Fresh arming still required after cooldown. */
            }
        }
    }
    four_motor_state_t s;
    four_motor_init(&s);
    four_motor_step(&s, 0, 'a');
    four_motor_step(&s, 1, 'w');
    assert(s.motor == 1 && s.pulse.phase == MOTOR_BENCH_IDLE);
    four_motor_step(&s, 2, '1');
    all_low(&s); /* Editing motor cancels arm. */
    four_motor_step(&s, 3, 'a');
    four_motor_step(&s, 4, '+');
    assert(s.duty_percent == 75 && s.pulse.phase == MOTOR_BENCH_IDLE);
    four_motor_step(&s, 5, '2');
    all_low(&s); /* Editing duty cancels arm. */
    four_motor_step(&s, 6, 'a');
    four_motor_step(&s, MOTOR_BENCH_ARM_US + 6, '1');
    all_low(&s); /* Expired arm at exact deadline. */
    for (unsigned i = 0; i < 20; ++i) four_motor_step(&s, 6000000, '+');
    assert(s.duty_percent == 100);
    for (unsigned i = 0; i < 20; ++i) four_motor_step(&s, 6000000, '-');
    assert(s.duty_percent == 25);
    four_motor_step(&s, 6000000, 'a');
    four_motor_step(&s, 6000001, '1');
    four_motor_step(&s, 6000002, 's');
    all_low(&s);
    assert(s.pulse.phase == MOTOR_BENCH_COOLDOWN);
    four_motor_step(&s, 9000000, 'a');
    four_motor_step(&s, 9000001, '2');
    four_motor_step(&s, 9000002, 'x');
    all_low(&s); /* Invalid input stops. */
    four_motor_step(&s, 12000000, 'a');
    four_motor_step(&s, 12000001, '1');
    four_motor_step(&s, 20000000, 'a');
    all_low(&s);
    assert(s.pulse.phase == MOTOR_BENCH_COOLDOWN);
    assert(s.pulse.deadline_us == 20000000 + MOTOR_BENCH_COOLDOWN_US);
    four_motor_init(&s);
    all_low(&s);
    assert(s.motor == 0 && s.duty_percent == 50);
    assert(!four_motor_command_valid('x') && four_motor_command_valid('?'));
    puts("PASS: eight GPIOs, all four motors/both directions/four duties, single active lane, "
         "no unarmed motion, locked jog, expiry, cooldown, edit disarming, stop, invalid command, reset.");
    return 0;
}
