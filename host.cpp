#include <cassert>
#include <cstring>
#include <cstdio>
#define static_assert(...)
#include "field.cpp"
int main(){for(unsigned s=0;s<8;s++){
binghi_shown(s+8,1);Op1fInput i{};i.mine=1;i.mode=1;i.shift=1;i.what=OP1F_DOWN_SHIFT;i.key=55;
for(int g=1;g<=26;g++){
assert(binghi_input(&i));assert(groupNo[s]==g%26);
bank[s]=mixPage;
for(int n=0;n<24;n++){lastPad[s]=n;fixedVelocity[s][n]=0;auto t=i;t.shift=0;t.what=OP1F_TURN;t.key=3;t.turn=(75+n)*1024;assert(binghi_input(&t));padEdits[s][kitBank[s]][n][NotePitch]=n+5;}
encodeKit(s);int size=strlen(kitText);assert(!decodeKit(s,size-1));assert(decodeKit(s,size));
for(int n=0;n<24;n++){assert(fixedVelocity[s][n]==75+n);assert(padEdits[s][kitBank[s]][n][NotePitch]==n+5);}
}}puts("passed");}
