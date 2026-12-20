// Offline Gohma intro. Use the production actor and guest layouts with
// controlled command grants, camera services and dungeon flags.
#include "d/actor/d_a_btd.h"
#include "d/fork_hybrid.h"
#include "d/d_event_manager.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
extern "C" __declspec(dllimport) void* __stdcall VirtualAlloc(void*,size_t,unsigned long,unsigned long);
extern "C" __declspec(dllimport) unsigned __stdcall SetErrorMode(unsigned);
void ppc_trap(Cpu*,u32) { std::abort(); }
static unsigned hybrid=1;
extern "C" unsigned wwhd_fork_hybrid(){return hybrid;}
unsigned wwhd_t60_steps=2, wwhd_t60_tick30=1, wwhd_t60_first=0;
float wwhd_t60_dt=1.f; // closing Decision or single-step creation
constexpr u32 game=0x10000, linkAddr=0x70000, bossAddr=0x80000;
static auto* play(){return gabi::at<dComIfG_inf_c>(game);}
#undef assert
#define assert(ok) do { if (!(ok)) { std::fprintf(stderr,"line %d: %s\n",__LINE__,#ok); std::exit(1); } } while(0)
static auto* linkActor=btdPlayer(linkAddr);
static auto* boss=gabi::at<btd_class>(bossAddr);
static auto& l_debugRegisters=*gabi::at<BtdDebugRegisters>(0x90000);
static int requests, starts, resumes;
static bool watched;
#define btdPlay() (&play()->play)
#define btdExecPlay() game
#define dComIfGp_ea() game
#define dComIfGs_ea() 0u
#define cM_rndF(x) 0.f
#define PSVECSquareMag(v) square(v)
static float square(Vec3f* v){ return v->x*v->x+v->y*v->y+v->z*v->z; }
void btdGuest_cXyz_op_sub(u32 a,void* dst,void* src){
    auto& x=*gabi::at<cXyz>(a);
    auto& y=*static_cast<Vec3f*>(src);
    auto& d=*static_cast<Vec3f*>(dst);
    d.x=x.x-y.x; d.y=x.y-y.y; d.z=x.z-y.z;
}
s16 btdGuest_fopAcM_searchActorAngleY(u32,u32){return 0;}
float btdGuest_sqrtf(float x){return std::sqrt(x);}
s32 btdGuest_dSv_memBit_c_isDungeonItem(u32,s32 id){assert(id==5);return watched;}
void btdGuest_dSv_event_c_offEventBit(u32,s32){}
void btdGuest_bgmStart(u32){}
void btdGuest_subBgmStop(){++starts;}
void btdGuest_dCamera_c_Start(u32){++resumes;}
void btdGuest_dCamera_c_SetTrimSize(u32,s32 trim){assert(!trim);}
void btdGuest_fopAcM_orderPotentialEvent(u32 p,s32 flag,s32 hind,s32 prio){
    assert(p==bossAddr && flag==2 && hind==0xffff && prio==0);
    ++requests;
}
// Local vectors normally moved into guest memory by autoglue.
#define cXyz Vec3f
#include "intro.inc"
#undef cXyz

// dEvent_exception_c is at manager + 0x24. Use the typed manager view
// independently of the guest address used in the actor.
static auto& exception=gabi::at<event_manager::dEvent_manager_c>(game+PLAY_EVTMANAGER)->mException;
static void enter(bool seen=false,char stage='M'){
    std::memset(PPC_MEM_BASE+game,0,0x80000);
    play()->play.mPlayerInfo[0].mpPlayer.v=linkAddr;
    play()->play.mCurStage.mName[0]=stage;
    linkActor->mParameters=0xffff6000u;
    linkActor->mInitState=1;
    // Mode-6 stage spawn. Y=0 minimizes distance to (-1534,0,909).
    linkActor->current.pos.x=-1744.13f;
    linkActor->current.pos.z=1029.94f;
    exception.mEventInfoIdx=-1;
    requests=starts=resumes=0;
    watched=seen;
    selectIntro(boss);
}
static void decide(){
    assert(boss->mAction==ACT_START_DEMO);
    boss->eventInfo.mCondition=0;
    startdemo(boss);
}
static void pending(){
    decide();
    assert(!requests && !starts && !boss->mDemoCamMode && !boss->eventInfo.mCondition);
    assert(boss->current.pos.y==-10000.f && !boss->mMagmaRiseCenter);
}
int main(){
    SetErrorMode(3);
    assert(VirtualAlloc(PPC_MEM_BASE,0x100000,0x3000,4)==PPC_MEM_BASE);
    // The native decision can request the intro on the initial spawn.
    hybrid=0;
    enter(); exception.mEventInfoIdx=207; decide();
    assert(requests==1 && !starts);

    hybrid=1;
    for (unsigned steps : {1u,2u}) {
        wwhd_t60_steps=steps;
        enter();
        pending(); // Link is published before playerInit selects a start
        linkActor->mInitState=2;
        exception.mEventInfoIdx=207;
        for (unsigned state : {event_manager::EXCEPTION_ORDER, event_manager::EXCEPTION_WAIT_START,
                               event_manager::EXCEPTION_WAIT_END}) {
            exception.mState=state;
            play()->play.mEvtCtrl.mMode=state==event_manager::EXCEPTION_WAIT_END ? 2 : 0;
            for (int i=0;i<4;++i) pending();
        }
        // Re-evaluate the current position on release. No queued replay
        // of the outside spawn when Link has moved inside or to the edge.
        exception.mEventInfoIdx=-1;
        play()->play.mEvtCtrl.mMode=0;
        linkActor->current.pos.x=-1534; linkActor->current.pos.z=909; pending();
        linkActor->current.pos.x=-1734; pending();
        linkActor->current.pos.x=-1735; decide();
        assert(requests==1 && boss->eventInfo.mCondition==2 && !starts);
        decide(); // refused order can retry
        assert(requests==2 && !starts);
        boss->eventInfo.mCommand=2;
        decide(); decide();
        assert(requests==2 && starts==1 && boss->mDemoCamMode==1);
        btdExecCameraResume(boss,1);
        assert(resumes==1 && !boss->mDemoCamMode && play()->play.mEvtCtrl.mEventFlag==8);
    }
    // Do not strand an already granted command behind a late exception.
    enter(); exception.mEventInfoIdx=207; boss->eventInfo.mCommand=2; decide(); decide();
    assert(!requests && starts==1 && boss->mDemoCamMode==1);
    // Missing or cancelled entry can proceed immediately at the spawn.
    enter(); linkActor->mInitState=2; exception.mEventInfoIdx=207; pending();
    exception.mEventInfoIdx=-1; decide(); assert(requests==1);
    enter(); linkActor->mParameters=0; decide(); assert(requests==1);
    enter(); linkActor->mInitState=2; exception.mEventInfoIdx=206; decide(); assert(requests==1);
    enter(true); assert(boss->mAction==ACT_WAIT);
    enter(false,'X'); assert(boss->mAction==ACT_WAIT);
    std::puts("HYBRID_CHECK Gohma intro, shutter wait, release and bypass passed");
}
