#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
extern int32_t blood_main(void);
enum { BASE=0x3c000000, SIZE=0x800000, WORDS=SIZE/4 };
static uint32_t memory[WORDS];
static int scenario, calls, writes, reads, done, row, field;
int32_t esp32s3_psram_probe(int32_t p) { assert(p==65535); return scenario==1?-5:SIZE; }
int32_t esp32s3_psram_map(int32_t bytes, int32_t p) {
    assert(p==65535 && bytes==SIZE && scenario!=1);
    ++calls;
    return scenario==2?-6:BASE;
}
uint32_t esp_blood_load32(uint32_t a) {
    assert(calls==1 && a==BASE+4u*(reads%WORDS));
    assert(writes==(1+reads/WORDS)*WORDS);
    ++reads;
    uint32_t v=memory[(a-BASE)/4];
    if (scenario==4 && reads==WORDS*2) v^=1;
    return v;
}
void esp_blood_store32(uint32_t a, uint32_t v) {
    assert(calls==1 && a==BASE+4u*(writes%WORDS));
    assert(reads==(writes/WORDS)*WORDS);
    unsigned i=(a-BASE)/4;
    if (scenario==3) i%=WORDS/2;
    if (writes>=WORDS) assert(v==~memory[i]);
    memory[i]=v;
    ++writes;
}
int32_t esp_println_decimal(int32_t value,int32_t polls) {
    assert(polls==65535);
    if (field++==0) row=value;
    else if (row==97) {assert(value==WORDS); ++done;}
    return 0;
}
int32_t esp_println_word(uint32_t v, int32_t size, int32_t polls) {
    (void)v; (void)size; assert(polls==65535); return 0;
}
int32_t esp_println_end(int32_t polls) {
    assert(field==2 && polls==65535); field=0; return 0;
}
int main(void){
    for(scenario=0;scenario<=4;++scenario){
        calls=writes=reads=done=0;
        int32_t r=blood_main();
        assert((r==0)==(scenario==0));
        assert(done==(scenario==0));
        if(scenario==0) assert(reads==2*WORDS && writes==2*WORDS);
        if(scenario==1) assert(calls==0 && !reads && !writes);
        if(scenario==2) assert(calls==1 && !reads && !writes);
        if(scenario==3) assert(reads==1 && writes==WORDS);
        if(scenario==4) assert(reads==2*WORDS && writes==2*WORDS);
    }
    puts("Full PSRAM checker passed host coverage, probe and map failures, 4MiB alias and final bit flip");
}
