#include <initializer_list>
#include <cassert>
#include <cstring>
#include <cstdio>
#define static_assert(...)
#include "field.cpp"
static int pcm[256];
static B2 fire(int n,int velocity,int blocks=2,int *capture=nullptr){
 B2 v{};Op1fDrumVoiceBlock x{};
 x.bytes=sizeof(x);x.frames=128;x.rate=88200;x.out=pcm;x.state=&v;
 x.key=n;x.velocity=unsigned(velocity)<<24;x.events=OP1F_VOICE_BEGINS;
 while(blocks--){runVoice(&x);if(capture){memcpy(capture,pcm,sizeof pcm);capture+=256;}x.events=0;}return v;
}
static void turn(int page,int knob,int shift,int amount){
 bank[0]=page;Op1fInput i{};i.mode=1;i.mine=1;i.what=OP1F_TURN;
 i.key=knob;i.turn=amount*1024;i.shift=shift;assert(binghi_input(&i));
}
static void press(int key,int shift=0){
 Op1fInput i{};i.mode=1;i.mine=1;i.what=shift?OP1F_DOWN_SHIFT:OP1F_DOWN;i.key=key;i.shift=shift;assert(binghi_input(&i));
}
static int shown321(int k, FieldControl c){
 if(c.id==ToneCurve||c.id==NoiseCurve)return decayModePosition(0,k,c.id);
 if(c.id==NotePitch)return pitchPosition(0,k);
 return panelValue(0,k,c);
}
static void visible321(){
 unsigned checked=0;
 for(unsigned g=0;g<26;g++){
  load320(0,g);
  for(unsigned k=0;k<24;k++){
   unsigned b=(k+1)%24;
   lastPad[0]=b;
   for(int page=0;page<4;page++)for(int sh=0;sh<2;sh++)for(int knob=0;knob<4;knob++){
    auto c=pages[page][sh][knob];
    if(c.id<0||!controlAvailable(0,k,c.id))continue;
    int target=shown321(k,c);
    if(c.id==ClickType && target<0)target=0;
    for(int count=0;count<64;count++){
     int diff=target-shown321(b,c);
     if(!diff)break;
     turn(page,knob,sh,diff);
    }
    assert(shown321(b,c)==target);
   }
   for(int vel:{1,30,31,64,100,127}){
    static int old[208*256],copy[208*256];auto x=fire(k,vel,208,old);auto y=fire(b,vel,208,copy);
    if(memcmp(old,copy,sizeof old)){
     printf("visible mismatch %u %u %d\n",g,k,vel);
     for(int j=0;j<ControlCount;j++)if(x.p[j]!=y.p[j])printf("%d %d %d\n",j,x.p[j],y.p[j]);
     assert(false);
    }
    checked++;
   }
   resetKey320(0,b);
  }
 }
 printf("%u visible panel matches passed\n",checked);
}
int main(){
 binghi_shown(8,1);
 visible321();
 for(int n=0;n<26;n++){press(55);turn(0,1,0,n-int(groupNo[0]));press(55);assert(groupNo[0]==unsigned(n));}
 for(int key:{45,46,47,16,17,18,19,20}){press(key,1);assert(picking[0]);press(54);}
 for(int j=0;j<4;j++)for(int s=0;s<2;s++)for(int i=0;i<4;i++){
  auto c=pages[j][s][i];if(c.id<0)continue;
  for(int n=c.id==NordWave?1:0;n<=c.maximum;n++){
   int r=storedFieldValue(c,n);assert(r>=0&&r<=maxSetting(c.id));int f=fieldValue(c,r);
   if(f!=n){printf("roundtrip %s %d => %d => %d\n",c.name,n,r,f);return 1;}
  }
 }
 for(unsigned i=0;i<8;i++){assert(interval320(44100,7,i+1)+interval320(44100,7,i+2)==44100);}
 assert(interval320(44100,8,1)==44100 && interval320(44100,0,1)==22050 && interval320(44100,4,1)==14700);
 for(int i=0;i<128;i++)for(int j=0;j<127;j++){
  assert(rateAt(j,0,i,64)>=rateAt(j+1,0,i,64));
  assert(rateAt(i,0,100,j)>=rateAt(i,0,100,j+1));
  assert(rateAt(i,97,j,64)>=rateAt(i,97,j+1,64));
 }
 unsigned hits=0,turns=0;
 for(unsigned g=0;g<26;g++){
  load320(0,g);
  for(unsigned key=0;key<24;key++){
   lastPad[0]=key;auto &row=padEdits[0][kitBank[0]][key];
   for(int page=0;page<4;page++)for(int sh=0;sh<2;sh++)for(int knob=0;knob<4;knob++){
    auto c=pages[page][sh][knob];if(c.id<0||!controlAvailable(0,key,c.id))continue;
    int orig[ControlCount];for(int j=0;j<ControlCount;j++)orig[j]=value(0,key,j);
    turn(page,knob,sh,1);turn(page,knob,sh,-1);turns+=2;
    for(int j=0;j<ControlCount;j++){
     if(j==c.id||(j==ToneSoft&&c.id==ToneCurve)||(j==NoiseSoft&&c.id==NoiseCurve)||((c.id==Transient||c.id==ClickType)&&(j==ClickType||j==Transient)))continue;
     assert(value(0,key,j)==orig[j]);
    }
    resetKey320(0,key);
   }
   for(int vel:{1,30,31,64,96,127}){
    B2 a=fire(key,vel,4);int old[256];memcpy(old,pcm,sizeof old);
    unsigned other=(key+1)%24;auto& alt=padEdits[0][kitBank[0]][other];
    for(int j=0;j<ControlCount;j++)alt[j]=1+a.p[j];
    B2 b=fire(other,vel,4);
    if(memcmp(old,pcm,sizeof old)){printf("mismatch %u %u %d\n",g,key,vel);return 2;}
    resetKey320(0,other);hits++;
    lastPad[0]=key;turn(0,0,0,1);B2 t=fire(key,vel,4);
    assert(a.noise==t.noise&&a.click==t.click&&a.nl==t.nl&&a.rng==t.rng&&a.shift==t.shift);
    resetKey320(0,key);
   }
  }
 }
 turn(3,3,0,75);assert(fire(23,1).vel==75);turn(3,3,1,1);
 turn(2,1,0,-1);press(54);for(int i=0;i<24;i++){
  assert(!fixedVelocity[0][i]);for(auto& x:padEdits[0][kitBank[0]][i])assert(!x);}
 turn(3,3,1,-1);auto v=fire(0,100);press(37);assert(fire(0,100).inc==2*v.inc);press(36);
 turn(2,2,0,35);assert(fire(0,100).attackGain<32768);
 printf("%u independent strikes and %u knob turns passed\n",hits,turns);
}
