#include <stdint.h>
#include <assert.h>
#include <string.h>
#include <stdio.h>
#define BLOCK_SAMPLES 2016u
#define NATIVE_HZ 1000000u
#define SBB_EXPERIMENT_SAMPLER_NATIVE_BLOCK 1
typedef struct {uint16_t offset,count;uint32_t phase;} Result;
Result original(uint16_t *input,uint16_t *samples,uint16_t max,uint16_t off,uint16_t mask,uint32_t rate,uint32_t ph){ uint16_t *buffers[1]={input};unsigned reading=0;uint16_t offset=off,rows=mask,n=0,*count=&n;uint32_t phase=ph;
    while(offset<BLOCK_SAMPLES && *count<max) {
        uint16_t value=buffers[reading][offset++];phase+=rate;
        if(phase>=NATIVE_HZ) {phase-=NATIVE_HZ;samples[(*count)++]=value&rows;}
    }

return (Result){offset,*count,phase};}
Result candidate(uint16_t *input,uint16_t *samples,uint16_t max,uint16_t off,uint16_t mask,uint32_t rate,uint32_t ph){ uint16_t *buffers[1]={input};unsigned reading=0;uint16_t offset=off,rows=mask,n=0,*count=&n;uint32_t phase=ph;
#if defined(SBB_EXPERIMENT_SAMPLER_NATIVE_BLOCK) && SBB_EXPERIMENT_SAMPLER_NATIVE_BLOCK
    if(rate==NATIVE_HZ) {
        /* Native rate never discards a sample. Keep phase unchanged, exactly
         * as adding then subtracting NATIVE_HZ in the scalar loop. */
        uint16_t n=(uint16_t)(BLOCK_SAMPLES-offset);if(n>max)n=max;
        const uint16_t *source=buffers[reading]+offset;
        uint16_t mask=rows;
        for(unsigned i=0;i<n;++i)samples[i]=source[i]&mask;
        offset+=n;*count=n;
    } else
#endif
    while(offset<BLOCK_SAMPLES && *count<max) {
        uint16_t value=buffers[reading][offset++];phase+=rate;
        if(phase>=NATIVE_HZ) {phase-=NATIVE_HZ;samples[(*count)++]=value&rows;}
    }

return (Result){offset,*count,phase};}
static uint32_t x=0x5bb2512;static uint32_t rnd(void){x^=x<<13;x^=x>>17;x^=x<<5;return x;}
int main(void){uint16_t input[2016],a[512],b[512];unsigned rates[]={1,1000,123456,500000,999999,1000000};for(unsigned k=0;k<20000;k++){for(unsigned i=0;i<2016;i++)input[i]=rnd();memset(a,0x55,sizeof a);memset(b,0x55,sizeof b);uint16_t off=rnd()%2017,max=rnd()%513,mask=rnd();unsigned rate=rates[k%6],phase=rnd()%1000000;Result p=original(input,a,max,off,mask,rate,phase),q=candidate(input,b,max,off,mask,rate,phase);assert(p.offset==q.offset&&p.count==q.count&&p.phase==q.phase);assert(memcmp(a,b,sizeof a)==0);}puts("20000 kernels equal, offset/max/mask/phase and six rates including1MHz");return 0;}
