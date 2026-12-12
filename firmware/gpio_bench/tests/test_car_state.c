#include "car_state.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static void all_low(const car_state_t *state)
{
    uint16_t duties[CAR_LANES]; car_duties(state,duties);
    for(unsigned i=0;i<CAR_LANES;++i) assert(!duties[i]);
}
static void drive(car_state_t *state, uint32_t sequence, int64_t now, char kind, unsigned duty)
{
    car_command_t c={.sequence=sequence,.kind=kind,.duty=duty,.received_us=now};
    assert(car_accept(state,&c,now));
}
static void reach_target(car_state_t *state, uint32_t *sequence, int64_t start, char kind, unsigned duty)
{
    drive(state,++*sequence,start,kind,duty);
    for(int64_t t=start+100000;t<=start+500000;t+=100000) drive(state,++*sequence,t,kind,duty);
}
int main(void)
{
    car_state_t state;
    car_init(&state); all_low(&state);
    assert(state.duty==50&&!memcmp(state.config.side,"LRXX",4));
    assert(!strcmp(car_phase(&state),"STOPPED"));
    const char kinds[]="FBLRHJ";
    for(unsigned duty=25;duty<=100;duty+=25) for(unsigned k=0;k<6;++k) {
        uint32_t sequence=0; car_init(&state);
        reach_target(&state,&sequence,1000000,kinds[k],duty);
        uint16_t duties[8]; car_duties(&state,duties);
        for(unsigned motor=0;motor<4;++motor) {
            bool active=motor<2&&(k<2||((k==2||k==4)&&motor==1)||((k==3||k==5)&&motor==0));
            bool reverse=k==1||k>=4;
            for(unsigned input=0;input<2;++input) assert(duties[motor*2+input]==(active&&input==reverse?1024*duty/100:0));
        }
        assert(!strcmp(car_phase(&state),"RUNNING"));
        car_tick(&state,1849999); assert(state.direction!=CAR_STOP);
        car_tick(&state,1850000); all_low(&state); assert(state.requires_release);
        car_command_t c={.sequence=++sequence,.kind=kinds[k],.duty=duty,.received_us=1900000};
        assert(!car_accept(&state,&c,1900000)); all_low(&state);
        drive(&state,++sequence,1900001,'S',0);
        drive(&state,++sequence,2400001,kinds[k],duty);
        assert(!strcmp(car_phase(&state),"RUNNING"));
    }
    car_init(&state); uint32_t sequence=0;
    reach_target(&state,&sequence,1000000,'F',100);
    drive(&state,++sequence,1600000,'S',0); all_low(&state);
    car_command_t old={.sequence=sequence-1,.kind='B',.duty=100,.received_us=1600001};
    assert(!car_accept(&state,&old,1600001)); all_low(&state);
    car_command_t stale={.sequence=++sequence,.kind='F',.duty=50,.received_us=1200000};
    assert(!car_accept(&state,&stale,1700000)); all_low(&state);
    car_command_t future={.sequence=++sequence,.kind='F',.duty=50,.received_us=1800000};
    assert(!car_accept(&state,&future,1700001)); all_low(&state);

    car_command_t setup={.sequence=++sequence,.kind='C',.config={{'L','R','X','R'},{'B','A','A','B'}},.received_us=2500000};
    assert(car_accept(&state,&setup,2500000)); all_low(&state);
    reach_target(&state,&sequence,2600000,'F',100);
    uint16_t duties[8];car_duties(&state,duties);
    for(unsigned i=0;i<8;++i) assert(duties[i]==((i==1||i==2||i==7)?1024:0));

    /* Configuration stops outputs; the next drive uses the new mapping immediately. */
    setup=(car_command_t){.sequence=++sequence,.kind='C',.config={{'L','R','L','R'},{'A','A','A','A'}},.received_us=3200000};
    assert(car_accept(&state,&setup,3200000)); all_low(&state);
    drive(&state,++sequence,3200001,'F',100);
    assert(!strcmp(car_phase(&state),"RUNNING"));
    car_tick(&state,3210001);car_duties(&state,duties);
    assert(duties[0]==1024&&!duties[1]);
    assert(duties[4]>0&&duties[6]>0); /* Temporary disable can be reversed in setup. */

    const char *invalid[]={"","0,F,50","-1,F,50","4294967296,F,50","1","1,","1,F","1,F,","1,F,0","1,F,26","1,F,101","1,F,99999999999999999999","1,Q,50","1,F,50x","1,C,0","1,C,0,LA,LA,LA,LA","1,C,0,LA,RA,LA,RZ","1,C,0,LA,RA,LA,R","1,C,0,LA,RA,LA,","1,C,0,LA,RA,LA,RA,junk"};
    car_command_t parsed;
    for(unsigned i=0;i<sizeof(invalid)/sizeof(invalid[0]);++i) assert(!car_parse_command(invalid[i],&parsed));
    assert(car_parse_command("4294967295,S,0",&parsed));
    assert(car_parse_command("1,H,50",&parsed)&&parsed.kind=='H');
    assert(car_parse_command("2,J,50",&parsed)&&parsed.kind=='J');
    puts("PASS: two-motor defaults, forward/reverse turns, unused outputs/all duties, lease expiry/release, ordered stop, stale/future rejection, immediate configuration changes, inversion/unused motor, phase reporting, parser boundaries.");
    return 0;
}
