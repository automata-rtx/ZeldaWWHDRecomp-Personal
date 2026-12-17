// Offline fixture. Targets, cursor, guest services and arithmetic use host stand-ins.
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstdio>
using u32=uint32_t; using s32=int; using u8=uint8_t; using s8=int8_t;
using f32=float; using BOOL=int;
template<class T> using be=T;
#define GABI_GAME_BUILD 1
#include "d/fork_hybrid.h"
float wwhd_t60_dt;
u32 wwhd_t60_steps=2,wwhd_t60_first,wwhd_t60_tick30,wwhd_t60_step_counter;
unsigned mode=1;
extern "C" unsigned wwhd_fork_hybrid(){return mode;}
static void step(bool first){
    ++wwhd_t60_step_counter;
    wwhd_t60_first=first;
    wwhd_t60_tick30=!first;
    t60_set_dt(.5f);
}
constexpr int TRUE=1,FALSE=0,A_DRAW=1,A_HINT=2,A_CATCH=3,A_LOOK0=4,A_LOOK1=5;
namespace AttentionHD {
struct Attention {
    u32 mFlags{},mpPlayer=120,mPadNo{},mLockonTargetID{},mLockonCount{};
    u8 mLockOnState{},mLockOnStateCopy{},mLockButtonState{},field_0x01b{};
    s8 mCursorDrawState{};
} a;
template<class T> T* view(u32 p){assert(p==33); return &a;}
}
using AttentionHD::a;
static u32 id=70,camera=6;
static bool toggle,cut,held,busy,valid=true;
static int sounds[4096],anim,bgm,plays,scans;
static u32 play(){return 0;}
namespace AttentionMemory3 {
u32 ld(u32 p){return p==0x5B2C?120:p==124?id:p==0x5B00?camera:0;}
u8 ld8(u32 p){return p==0x5292?cut:toggle;}
void st(u32 p,u32 v){assert(p==0x5B00);camera=v;}
}
bool player_busy(){return busy;}
bool att3_mDoCPd_L_LOCK_BUTTON(u32){return held;}
#define att2_mDoCPd_L_LOCK_BUTTON att3_mDoCPd_L_LOCK_BUTTON
bool dAttention_c_chaseAttention(u32){return valid && a.mLockonCount;}
void dAttention_c_freeAttention(u32){a.mLockonCount=0;}
u32 dAttention_c_LockonTarget(u32,int){return valid && a.mLockonCount?92:0;}
u32 dAttention_c_LockonTargetPId(u32,int){return 99;}
void dAttention_c_stockAttention(u32,u32 mask){assert(mask==123); ++scans; a.mLockonCount=valid;}
bool dAttention_c_nextAttention(u32,u32){return valid;}
float att2_CPad_GET_STICK_POS_Y(u32){return 0;}
#define att3_freeAttention dAttention_c_freeAttention
#define att3_LockonTarget dAttention_c_LockonTarget
#define att3_judgementButton dAttention_c_judgementButton
#define att3_judgementStatusSw dAttention_c_judgementStatusSw
#define att3_judgementStatusHd dAttention_c_judgementStatusHd
void att3_mDoAud_seStart(u32 s){++sounds[s];}
void att3_setAnm(u32,int,int,int){++anim;}
bool se_allowed(){return true;}
void att3_runSoundProc(u32){++bgm;}
static inline void forkLockCursor(u32);
void att3_runDrawProc(u32 p){++plays;forkLockCursor(p);}
void att3_dAttHint_c_proc(u32){}
void att3_dAttCatch_c_proc(u32){}
void att3_dAttLook_c_proc(u32){}
u32 att3_dComIfGs_getOptAttentionType(u32){return 3;}
float wind[5];
namespace gabi { template<class T> T* at(u32 addr){assert(addr>=1 && addr<=4);return &wind[addr];} }
float fsubs_ppc(float a,float b){return a-b;}
float fadds_ppc(float a,float b){return a+b;}
float fmuls_ppc(float a,float b){return a*b;}
constexpr float zeroValueHD=0;
float cLib_addCalc(float*,float,float,float,float);
void weatherAddCalc(u32 addr,float t,float s,float hi,float lo){cLib_addCalc(&wind[addr],t,s,hi,lo);}
#include "calls.inc"

void opening(bool button){
    held=button;step(true);assert(dAttention_c_Run(33,123));
}
void closing(bool button){
    held=button;step(false);wwhd_fork_lock_step();
}
static void lockChecks(){
    opening(false);closing(true);
    assert(camera==7 && a.mLockOnState==1 && sounds[0x804]==1 && anim==1 && plays==1 && bgm==1);
    wwhd_fork_lock_step();
    opening(true);closing(true);
    assert(anim==1 && scans==2 && plays==2 && bgm==2 && a.mLockOnState==1);
    opening(true);closing(false);
    assert(camera==6 && a.mLockOnState==2 && sounds[0x805]==1 && anim==2);
    a={};toggle=true;
    opening(true);closing(false);
    assert(camera==7 && anim==3);
    opening(false);closing(true);
    assert(camera==6 && anim==4);
    a={};toggle=false;
    opening(true);valid=false;closing(true);
    assert(camera==6 && a.mLockOnState==0 && !a.mLockonCount && anim==6);
    opening(false);closing(true);opening(false);closing(false);
    assert(sounds[0x81C]==1 && sounds[0x81D]==1);
    valid=true;
    for(int fail=0; fail<6; ++fail){
        a={}; mode=fail==0?0:1; busy=fail==1;
        opening(false);
        if(fail==2) ++id;
        if(fail==3) cut=true;
        if(fail==4) ++wwhd_t60_step_counter;
        if(fail==5) a.mpPlayer=15;
        closing(true);cut=busy=false;
        assert(camera==6 && anim==6 && !a.mLockOnState);
    }
}

static float expected(float v,float target,float rate,float hi,float lo){
    float delta=target-v;
    return v+std::copysign(std::min(std::abs(delta),std::clamp(std::abs(delta)*rate,lo,hi)),delta);
}
static void windChecks(){
    // Include sign changes, saturation, both clamp crossings and arrival.
    for(float target : {-1.f,1.f,0.f,.006f,-.10001f}){
        for(float v : {0.f,.001f,-.25f,.1001f,.0999f,.01001f,.01f}){
            wind[1]=v;
            for(int n=0;n<160;++n){
                step(true);
                forkWindChase(0,1,target,.1f,.01f,.001f);
                float mid=expected(v,target,float(1-std::sqrt(1-double(.1f))),.005f,.0005f);
                assert(std::abs(wind[1]-mid)<=1.2e-7f && t60::dt()==.5f);
                step(false);
                forkWindChase(0,1,target,.1f,.01f,.001f);
                v=expected(v,target,.1f,.01f,.001f);
                assert(std::abs(wind[1]-v)<=1.2e-7f);
            }
        }
    }
    for(int k=0;k<3;++k){
        wind[2]=0;step(true);forkWindChase(1,2,1,.1f,.01f,.001f);
        assert(wind[2]==.005f);
        if(k==0) wind[2]=-.1f;
        if(k==1) ++wwhd_t60_step_counter;
        step(false);forkWindChase(1,2,k==2?-1:1,.1f,.01f,.001f);
        assert(wind[2]==(k==0?-.1f+.005f:k==1?.01f:0.f));
    }
    // All four components can have different slopes. An interrupted
    // direction must not inherit the forecast of the previous command.
    step(true);
    for(unsigned axis=0;axis<4;++axis) {
        wind[axis+1]=0;
        const float cap=.01f*(axis+1);
        forkWindChase(axis,axis+1,1,.1f,cap,.001f);
        assert(wwhd_fork_sail_wind(axis,wind[axis+1])==cap);
        assert(wwhd_fork_sail_wind(axis,.7f)==.7f);
    }
    step(false);
    for(unsigned axis=0;axis<4;++axis) {
        assert(wwhd_fork_sail_wind(axis,wind[axis+1])==0);
        forkWindChase(axis,axis+1,-1,.1f,.01f*(axis+1),.001f);
        assert(wind[axis+1]==0 && wwhd_fork_sail_wind(axis,0)==0);
    }
}
int main(){lockChecks();windChecks();std::puts("PASS Hybrid scene lock decisions and wind");}
