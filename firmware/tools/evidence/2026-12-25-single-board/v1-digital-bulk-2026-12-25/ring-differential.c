#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "capture_ring.h"
extern ErrorCode reference_capture_ring_init(CaptureRing*,uint16_t*,uint32_t,uint32_t,uint8_t,uint8_t,uint8_t,uint16_t,uint16_t);
extern uint8_t reference_capture_ring_push(CaptureRing*,uint16_t);
extern void reference_capture_ring_trigger(CaptureRing*);
static uint32_t seed=0x5bb2026;
static uint32_t rnd(void){seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;return seed;}
int main(void){
 unsigned cases=0,blocks=0;
 for(unsigned iter=0;iter<12000;++iter){
  uint16_t a[1024],b[1024],input[512];memset(a,0x33,sizeof a);memset(b,0x33,sizeof b);
  uint32_t capacity=1+rnd()%1024,window=1+rnd()%capacity;unsigned percentages[]={0,1,20,50,99,100};
  uint8_t pre=percentages[iter%6],kind=iter%5,analog=(iter/5)%2;CaptureRing x,y;
  assert(reference_capture_ring_init(&x,a,capacity,window,pre,analog,kind,4,1500)==0);
  assert(capture_ring_init(&y,b,capacity,window,pre,analog,kind,4,1500)==0);
  for(unsigned turn=0;turn<40;++turn){
   uint16_t count=(uint16_t)(rnd()%513);
   for(unsigned i=0;i<count;++i)input[i]=(uint16_t)rnd();
   if(turn==iter%20){reference_capture_ring_trigger(&x);capture_ring_trigger(&y);}
   for(unsigned i=0;i<count&&!x.complete;++i)reference_capture_ring_push(&x,input[i]);
   capture_ring_push_block(&y,input,count);CaptureRing p=x,q=y;p.data=q.data=NULL;
   assert(memcmp(&p,&q,sizeof p)==0);assert(memcmp(a,b,sizeof a)==0);++blocks;
  }++cases;
 }
 printf("cases=%u blocks=%u all_fields_and_storage_equal=1\n",cases,blocks);return 0;
}
