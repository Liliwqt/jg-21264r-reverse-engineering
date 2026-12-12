#include "car_state.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static uint32_t sequence;
static void send(car_state_t *s,int64_t now,char kind,unsigned duty)
{
    car_command_t c={.sequence=++sequence,.kind=kind,.duty=duty,.received_us=now};
    assert(car_accept(s,&c,now));
}
static void expect(const car_state_t *s,unsigned left,unsigned right,bool reverse)
{
    uint16_t d[8];car_duties(s,d);
    assert(d[reverse]==left&&d[reverse^1]==0);
    assert(d[2+reverse]==right&&d[2+(reverse^1)]==0);
    for(unsigned i=4;i<8;++i)assert(!d[i]);
}
int main(void)
{
    car_state_t s;
    for(unsigned duty=25;duty<=100;duty+=25)for(unsigned reverse=0;reverse<2;++reverse)for(unsigned release=0;release<2;++release){
        car_init(&s);unsigned level=CAR_PWM_FULL*duty/100;
        send(&s,1000000,reverse?'B':'F',duty);
        expect(&s,level,level,reverse); /* Selected duty in the accepting call. */
        if(release)send(&s,1000001,'S',0);
        send(&s,1000002,reverse?'F':'B',duty);
        expect(&s,level,level,!reverse); /* No ramp or pending reversal. */
        assert(!strcmp(car_phase(&s),"RUNNING"));
        send(&s,1000003,'S',0);expect(&s,0,0,false);
        car_tick(&s,2000000);expect(&s,0,0,false);
    }
    car_init(&s);send(&s,1000000,'F',100);expect(&s,1024,1024,false);
    send(&s,1000001,'L',100);expect(&s,0,1024,false);
    send(&s,1000002,'F',25);expect(&s,256,256,false); /* Immediate return to straight and reduction. */
    send(&s,1000003,'R',75);expect(&s,768,0,false); /* Immediate power increase. */
    send(&s,1000004,'H',50);expect(&s,0,512,true);
    send(&s,1000005,'J',50);expect(&s,512,0,true);
    car_tick(&s,1350004);expect(&s,512,0,true);
    car_tick(&s,1350005);expect(&s,0,0,false);assert(s.requires_release);
    car_command_t blocked={.sequence=++sequence,.kind='F',.duty=100,.received_us=1400000};
    assert(!car_accept(&s,&blocked,1400000));expect(&s,0,0,false);
    send(&s,1400001,'S',0);send(&s,1400002,'F',100);expect(&s,1024,1024,false);
    puts("PASS: immediate duty at all powers, direct/release reversals both ways, steering transitions, power changes, unused lanes, stop without restart and lease/release interlock.");
}
