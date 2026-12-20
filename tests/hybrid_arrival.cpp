// SPDX-License-Identifier: MPL-2.0
// Offline. Drive the actual door initialization and ground-exit decision.
// The scheduler, polygon lookup and event queue are controlled here.
#include "gabi.h"
#include "d/fork_hybrid.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <unordered_map>
extern "C" __declspec(dllimport) void* __stdcall VirtualAlloc(void*,size_t,unsigned long,unsigned long);
extern "C" __declspec(dllimport) unsigned __stdcall SetErrorMode(unsigned);
unsigned wwhd_t60_steps=2,wwhd_t60_tick30,wwhd_t60_first;
float wwhd_t60_dt=.5f;
static unsigned mode=1;
extern "C" unsigned wwhd_fork_hybrid(){return mode;}
static std::unordered_map<unsigned,unsigned> tags;
extern "C" void wwhd_t60_latch_set(unsigned key,unsigned value){tags[key]=value;}
extern "C" int wwhd_t60_latch_pending(unsigned key,unsigned value){
    auto it=tags.find(key);
    if(it==tags.end())return 0;
    if(it->second==value)return 1;
    tags.erase(it);
    return 0;
}
void ppc_trap(Cpu*,uint32_t){std::abort();}
static unsigned dComIfGp_ea(){return 0x10000;}
static bool running,fade;
struct LinkActionApi { static int isOverlapPeek(){return fade;} };
static bool dComIfGp_event_runCheck(){return running;}
#include "d/actor/d_a_player_arrival_hybrid.h"
static int room,polygon,orders,trips,allowOrder=1;
struct Game {int mFwaterTimer;} game;
static Game& LinkActionPlay(){return game;}
static unsigned dComIfG_Bgsp(){return 0;}
static bool dComIfGp_checkPlayerStatus0(int,int){return false;}
struct LinkMotionShip { struct{u32 v;}mTornadoActor,mWhirlActor;u32 mStateFlg; };
static LinkMotionShip* dComIfGp_getShipActor(){return nullptr;}
static bool linkOrderCompulsoryEvent(void*){++orders;return allowOrder;}
static float linkFloatSelect(float t,float a,float b){return t>=0?a:b;}
struct LinkMotionApi {
    static int getExitId(unsigned,unsigned){return polygon;}
    static int getRoomId(unsigned,unsigned){return room;}
    static bool changeSceneExitId(unsigned,float,int,int){++trips;return true;}
};
struct LinkMotionConstants {enum{ daPyProc_FAN_GLIDE_e=0x93,ModeFlg_CRAWL=0x80000 };};
struct dBgS_Acch {enum {GROUND_HIT=0x20};};
struct daPy_lk_c {
    unsigned mBsPcId,mParameters,mNoResetFlg0,mModeFlg,mCurProc,mGroundCode;
    int mEventIdx;
    struct{unsigned m_flags;} mAcch;
    struct{unsigned mDemoType;}mDemo;
    struct{unsigned mCommand;}eventInfo;
    struct{float mRate;}mFrameCtrlUnder[1];
    struct{struct{float y;}pos;}current;
    float speedF,m35F4;
    void checkFallCode();
};
static void exceptionIndex(unsigned event){gabi::store<unsigned>(dComIfGp_ea()+0x52E8,event);}
static unsigned player04bSetStartDemo(unsigned slot,unsigned event){
    assert(slot==dComIfGp_ea()+0x52E8);exceptionIndex(event);return event;
}
#include "door.inc"

int main(int argc,char**){
    SetErrorMode(3);
    assert(VirtualAlloc(PPC_MEM_BASE,0x40000,0x3000,4)==PPC_MEM_BASE);
    auto* p=gabi::at<daPy_lk_c>(0x20000);
    // The start selector reads the previous transition from this global.
    void* globals=VirtualAlloc(PPC_MEM_BASE+0x101f0000,0x10000,0x3000,4);
    assert(globals==PPC_MEM_BASE+0x101f0000);
    gabi::store<unsigned>(0x101F84DC,0x30000);
    unsigned id=0, samples=0;
    auto enter=[&](int r,unsigned start=6){
        *p={};room=r;p->mBsPcId=++id;p->mParameters=0xffff0000u|(start<<12)|r;
        running=false;p->mAcch.m_flags=0x20;orders=trips=game.mFwaterTimer=0;
        startPlayer(gabi::ea(p),p->mParameters);
        if(argc>1) tags.clear(); // negative control: omit the arrival handoff
    };
    auto step=[&](int exit){
        polygon=exit;wwhd_t60_tick30^=1;wwhd_t60_first=!wwhd_t60_tick30;
        p->checkFallCode();++samples;
    };
    auto safe=[&]{return !orders && !trips && !game.mFwaterTimer;};
    for(int r:{7,10}) for(int leg:{0,1}) for(int held:{0,1,30,240}){
        enter(r);wwhd_t60_tick30=leg;
        // Independently evaluate the entrance along the direction of travel.
        // M_NewD2 room 7 uses X, room 10 uses Z. Both face decreasing values.
        const float edge=r==7?5650.f:4450.f;
        const float spawn=r==7?5650.072265625f:4450.f;
        auto ground=[&](float pos){step(pos>=edge && pos<=edge+(r==7?650.f:850.f) ? 0:63);};
        wwhd_t60_steps=1;
        ground(edge-1); // stage order pending, no live event yet
        ground(spawn);
        if(!safe()){std::puts("premature return");return 1;}
        running=true;p->eventInfo.mCommand=2;p->mDemo.mDemoType=2;p->mCurProc=0xc1;
        wwhd_t60_steps=2;
        ground(edge+100);ground(edge-250);
        for(int i=0;i<held;++i) ground(i%3?spawn:edge-2);
        exceptionIndex(~0u);
        ground(edge-2);running=false;ground(edge-2);
        p->mDemo.mDemoType=0;ground(edge-2);p->mCurProc=0;p->eventInfo.mCommand=0;
        fade=true;ground(edge-1);ground(spawn);fade=false;assert(safe());
        p->mAcch.m_flags=0;ground(edge-2);p->mAcch.m_flags=0x20;
        for(int i=0;i<=held;++i)ground(spawn);
        assert(safe());
        ground(edge-1);assert(safe());
        allowOrder=0;ground(edge+1);assert(orders==1 && !trips);
        allowOrder=1;ground(edge+1);assert(orders==2 && trips==1);
        // An explicit door order can return even without a prior clear frame.
        enter(r);exceptionIndex(~0u);p->eventInfo.mCommand=3;ground(spawn);
        assert(!orders && trips==1);
    }
    // A cancelled script can release on normal ground without a door command.
    enter(7);exceptionIndex(~0u);step(0);assert(safe());
    room=-1;step(63);room=7;step(0);assert(safe());
    step(63);step(0);assert(orders==1 && trips==1);
    enter(7);room=10;step(1);assert(trips==1);
    enter(7);p->mBsPcId++;step(0);assert(trips==1);
    enter(7);p->mGroundCode=5;step(0);assert(trips==1);
    enter(7);p->mModeFlg=0x40000;step(0);assert(trips==1);
    enter(7);p->mCurProc=0x93;step(0);assert(trips==1);
    enter(7);step(0x3e);assert(trips==1);
    for(int start:{1,2,9,10,11,12,14,15}){enter(7,start);step(0);assert(trips==1);}
    enter(7);mode=0;step(0);assert(trips==1);
    for(int steps:{1,4}){wwhd_t60_steps=steps;enter(7);step(0);assert(trips==1);}
    std::printf("PASS shutter arrivals, handoff and intentional return (%u floor checks)\n",samples);
}
