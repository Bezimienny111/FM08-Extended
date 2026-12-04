#include "DecisionCollector.h"
#include <stdio.h>
#include <string.h>
static fm08_ai_collector s;
static unsigned checks;
#define CHECK(x) do{++checks;if(!(x)){printf("FAIL:%u:%s\n",__LINE__,#x);return 1;}}while(0)
int main(void)
{
    fm08_ai_context c={1,10,0x07D70100,100,200,0x100000,0x200000,1},other;
    uint32_t a,b,i,ids[FM08_AI_ATTEMPTS];
    fm08_ai_initialize(&s,1);a=fm08_ai_begin(&s,FM08_AI_SCREEN,&c);
    CHECK(a==1 && s.count==1);
    b=fm08_ai_begin(&s,FM08_AI_SCREEN,&c);CHECK(b==2);
    CHECK(fm08_ai_return(&s,b,FM08_AI_SCREEN,&c,0x12AB00FC));
    CHECK(s.events[2].raw_result==0x12AB00FC && s.events[2].attempt==b);
    other=c;other.thread=11;CHECK(!fm08_ai_return(&s,a,FM08_AI_SCREEN,&other,100));
    other=c;other.context_pointer++;CHECK(!fm08_ai_return(&s,a,FM08_AI_SCREEN,&other,100));
    other=c;other.person_uid++;CHECK(!fm08_ai_return(&s,a,FM08_AI_SCREEN,&other,100));
    other=c;other.club_uid++;CHECK(!fm08_ai_return(&s,a,FM08_AI_SCREEN,&other,100));
    other=c;other.generation=2;CHECK(!fm08_ai_return(&s,a,FM08_AI_SCREEN,&other,100));
    CHECK(!fm08_ai_return(&s,a,FM08_AI_PENDING,&c,1));
    CHECK(fm08_ai_return(&s,a,FM08_AI_SCREEN,&c,100));
    CHECK(!fm08_ai_return(&s,a,FM08_AI_SCREEN,&c,100));
    other=c;other.verified_uids=0;CHECK(!fm08_ai_begin(&s,FM08_AI_SCREEN,&other));
    other=c;other.club_uid=UINT32_MAX;CHECK(!fm08_ai_begin(&s,FM08_AI_SCREEN,&other));
    s.lock=1;CHECK(!fm08_ai_begin(&s,FM08_AI_SCREEN,&c) && s.busy_drops==1);s.lock=0;
    for(i=0;i<FM08_AI_ATTEMPTS;++i)ids[i]=fm08_ai_begin(&s,FM08_AI_PENDING,&c);
    CHECK(ids[FM08_AI_ATTEMPTS-1]!=0 && !fm08_ai_begin(&s,FM08_AI_PENDING,&c));
    CHECK(fm08_ai_return(&s,ids[0],FM08_AI_PENDING,&c,0));
    CHECK(!fm08_ai_return(&s,ids[0],FM08_AI_PENDING,&c,1));
    fm08_ai_initialize(&s,1);
    for(i=0;i<FM08_AI_EVENTS+3;++i){a=fm08_ai_begin(&s,FM08_AI_SCREEN,&c);CHECK(a);CHECK(fm08_ai_return(&s,a,FM08_AI_SCREEN,&c,100));}
    CHECK(s.count==2*(FM08_AI_EVENTS+3) && s.overwritten==(LONG)(s.count-FM08_AI_EVENTS));
    s.next_attempt=UINT32_MAX;CHECK(!fm08_ai_begin(&s,FM08_AI_SCREEN,&c));
    s.enabled=0;CHECK(!fm08_ai_begin(&s,FM08_AI_SCREEN,&c));
    printf("PASS %u owned correlation/bounds assertions; no installed hook or AI-decision runtime proof\n",checks);return 0;
}
