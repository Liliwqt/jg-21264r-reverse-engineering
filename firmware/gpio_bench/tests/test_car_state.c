#include "car_state.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static void low(const car_state_t *state)
{
    uint16_t duties[CAR_LANES]; car_duties(state, duties);
    for (unsigned i=0; i<CAR_LANES; ++i) assert(duties[i]==0);
}
static car_command_t command(const char *text, int64_t now)
{
    car_command_t result; assert(car_parse_command(text,&result)); result.received_us=now; return result;
}
int main(void)
{
    car_state_t state;
    car_init(&state); low(&state);
    assert(state.duty==50 && !memcmp(state.config.side,"LRLR",4));
    const char kinds[]="FBLR";
    for (unsigned d=25; d<=100; d+=25) for(unsigned k=0;k<4;++k) {
        car_init(&state);
        car_command_t c={.sequence=1,.kind=kinds[k],.duty=d,.received_us=1000000};
        assert(car_accept(&state,&c,1000000));
        uint16_t duties[8]; car_duties(&state,duties);
        for(unsigned m=0;m<4;++m) {
            bool active=k<2 || (k==2 && m%2==1) || (k==3 && m%2==0);
            for(unsigned input=0;input<2;++input) assert(duties[m*2+input]==(active && input==(k==1) ? 1024*d/100 : 0));
        }
        car_tick(&state,1349999); assert(state.direction!=CAR_STOP);
        car_tick(&state,1350000); low(&state); assert(state.requires_release);
        c.sequence=2; c.received_us=1360000;
        assert(!car_accept(&state,&c,1360000)); low(&state);
        c.sequence=3; c.kind='S'; assert(car_accept(&state,&c,1360000));
        c.sequence=4; c.kind=kinds[k]; c.received_us=1410000;
        assert(car_accept(&state,&c,1410000)); assert(state.direction!=CAR_STOP);
    }
    car_init(&state);
    car_command_t c=command("1,F,50",1000000); assert(car_accept(&state,&c,1000000));
    c=command("2,B,50",1100000); assert(car_accept(&state,&c,1100000)); low(&state);
    car_tick(&state,1149999); low(&state);
    car_tick(&state,1150000); assert(state.direction==CAR_BACK);
    c=command("3,S,0",1160000); assert(car_accept(&state,&c,1160000)); low(&state);
    c=command("2,F,50",1160001); assert(!car_accept(&state,&c,1160001)); low(&state);
    c=command("4,F,50",1160001); assert(car_accept(&state,&c,1160001)); low(&state);
    car_tick(&state,1210000); assert(state.direction==CAR_FORWARD);
    c=command("5,F,75",1250000); assert(car_accept(&state,&c,1250000));
    car_tick(&state,1500000); assert(state.direction==CAR_FORWARD); /* Heartbeats extend the lease. */
    c=command("6,F,50",1200000); assert(!car_accept(&state,&c,1500001)); low(&state);
    c=command("7,F,50",1600000); assert(!car_accept(&state,&c,1500002)); low(&state); /* Future. */
    c=command("8,C,0,LB,RA,XA,RB",1600000); assert(car_accept(&state,&c,1600000)); low(&state);
    c=command("9,F,100",1700000); assert(car_accept(&state,&c,1700000));
    uint16_t duties[8]; car_duties(&state,duties);
    for(unsigned i=0;i<8;++i) assert(duties[i]==((i==1||i==2||i==7)?1024:0));
    c=command("10,C,0,LA,RA,LA,RA",1800000); assert(car_accept(&state,&c,1800000)); low(&state);
    assert(!memcmp(state.config.side,"LRLR",4));
    const char *invalid[]={"","0,F,50","-1,F,50","4294967296,F,50","1","1,","1,F","1,F,","1,F,0","1,F,26","1,F,101","1,F,99999999999999999999","1,Q,50","1,F,50x","1,C,0","1,C,0,LA,LA,LA,LA","1,C,0,LA,RA,LA,RZ","1,C,0,LA,RA,LA,R","1,C,0,LA,RA,LA,","1,C,0,LA,RA,LA,RA,junk"};
    for(unsigned i=0;i<sizeof(invalid)/sizeof(invalid[0]);++i) assert(!car_parse_command(invalid[i],&c));
    assert(car_parse_command("4294967295,S,0",&c));
    puts("PASS: car mixing, all duties, exclusive A/B, hold lease, timeout/release interlock, heartbeat, direction delay, ordered stop, stale/future commands, configurable sides/inversion/unused motors, parser limits.");
    return 0;
}
