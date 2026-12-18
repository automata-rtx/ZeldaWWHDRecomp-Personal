// Run the actual BL dispatch, half turn and closing motion with a cardinal
// launch and a flat floor. The full action, RNG and model services are omitted.
#include "d/actor/d_a_bl.h"
#include "d/actor/d_a_bl_boss.h"
#include "d/actor/d_a_tower_hybrid.h"
#include "d/actor/d_a_bwd_bpw_step.h"
#include "d/actor/d_a_phantom_hybrid.h"
#include "d/actor/d_a_mini_hybrid.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>
extern "C" __declspec(dllimport) void* __stdcall VirtualAlloc(void*,size_t,unsigned long,unsigned long);
extern "C" __declspec(dllimport) unsigned __stdcall SetErrorMode(unsigned);
unsigned wwhd_fork_hit_stop_steps=0,wwhd_t60_steps=2,wwhd_t60_tick30=1,
    wwhd_t60_first=0,wwhd_t60_step_counter=90;
float wwhd_t60_dt=.5f;
static unsigned mode=1, stamp, sets, floors, hits;
static float cy;
static bool pending;
extern "C" unsigned wwhd_fork_hybrid(){return mode;}
extern "C" void wwhd_t60_latch_set(unsigned key,unsigned value){stamp=value;}
extern "C" int wwhd_t60_latch_pending(unsigned key,unsigned value){return value==stamp;}
void gmem_stack_fresh(unsigned p,unsigned n,unsigned){std::memset(PPC_MEM_BASE+p,0,n);}
void ppc_trap(Cpu*,uint32_t){std::abort();}
unsigned bl_getGameInfo(){return 0x30000;}
int bl_dCcD_GObjInf_ChkTgHit(u8*){return pending;}
void bl_dCcD_GObjInf_ClrTgHit(u8*){pending=false;}
BOOL skull_atari_check(bl_class*){++hits;return TRUE;}
Mtx34* matrixStack(){return gabi::at<Mtx34>(0x50000);}
void bl_mDoMtx_YrotS(u8*,short){}
void bl_MtxPosition(cXyz* v,cXyz* out){out->copy(*v);}
void bl_fopAcM_posMove(bl_class* a,u8*){
    a->current.pos.y=float(a->current.pos.y)+float(a->speed.y)*t60::dt();
    a->current.pos.z=float(a->current.pos.z)+float(a->speed.z)*t60::dt();
}
void bl_cLib_addCalc2(gabi::be<float>*,float,float,float){}
void BG_check(bl_class* a){
    ++floors;
    if(a->current.pos.y<0){a->current.pos.y=0;a->speed.y=0;}
}
void bl_cM3dGSph_SetC(u8*,cXyz* v){cy=v->y;}
void bl_cM3dGSph_SetR(u8*,float){}
void bl_cCcS_Set(u8*,u8*){++sets;}
int bl_dComIfGp_getReverb(s8){return 0;}
void bl_mDoExt_McaMorf_play(u8*,u8*,unsigned,int){}
void draw_SUB(bl_class*){}
#include "skull.inc"
static void phase(bool close) {
    ++wwhd_t60_step_counter;
    wwhd_t60_first=!close;
    wwhd_t60_tick30=close;
    t60_set_dt(.5f);
}
// The scene advances while actors are stopped. Resume a suspended
// command, but never lend its remainder to a missing or replaced actor.
static void interruption(bl_class* a) {
    for (int variant=0;variant<3;++variant) {
        phase(false);
        fork60::tower::Sample tower{};
        phantom60::Span phantom{};
        tower.mark(a);
        phantom.begin(a);
        assert(sandStep::Pair::take<sandStep::Pair>(a));
        unsigned command=78;
        hybridMini::pair(a,command,true);
        wwhd_t60_step_counter+=2;
        if (variant!=1) wwhd_fork_hit_stop_steps+=2;
        if (variant==2) ++a->mBsPcId;
        phase(true);
        const bool resume=variant==0;
        assert(tower.follows(a)==resume && phantom.follows(a)==resume);
        assert(bool(sandStep::Pair::take<sandStep::Pair>(a))==resume);
        command=0;
        assert(hybridMini::pair(a,command)==resume && command==(resume?78:0));
    }
}
int main() {
    SetErrorMode(3);
    assert(VirtualAlloc(PPC_MEM_BASE,0x100000,0x3000,4)==PPC_MEM_BASE);
    Cpu cpu{}; gabi::cpu=&cpu; cpu.r[1]=0xfff00;
    auto* a=gabi::at<bl_class>(0x20000);
    a->mBsPcId=78; a->action=BL_ACTION_SKULL; a->actionStep=100;
    a->speedF=12; a->speed.y=20; a->current.pos.y=2000;
    phase(false);
    assert(!daBL_Execute(a) && !sets);
    for (int frame=0;frame<29;++frame) {
        phase(true);fork60::skull::arena();phase(false);
        if(frame==0){pending=true; mode=0;assert(!daBL_Execute(a));mode=1;}
        const float y=a->current.pos.y,v=a->speed.y,end=v-3<-55?-55:v-3;
        assert(daBL_Execute(a));
        assert(a->current.pos.y==y+.5f*v+.375f*(end-v));
        assert(a->speed.y==(v+end)/2 && a->current.pos.z==12*frame+6);
        phase(true);
        ++a->mBsPcId;assert(!fork60::skull::close(a));--a->mBsPcId;
        assert(daBL_Execute(a) && cy==y+20 && t60::dt()==.5f);
        assert(a->current.pos.y==y+end && a->speed.y==end && a->current.pos.z==12*(frame+1));
        assert(hits==1 && !pending && sets==2*(frame+1) && floors==sets);
    }
    fork60::skull::arena();phase(false);
    a->current.pos.y=1; a->speed.y=-10;
    assert(daBL_Execute(a) && a->current.pos.y==0 && a->speed.y==0);
    phase(true);assert(daBL_Execute(a) && a->current.pos.y==0 && a->speed.y==0);
    fork60::skull::arena();phase(false);a->actor_status=0x2000;
    assert(!daBL_Execute(a));a->actor_status=0;
    assert(daBL_Execute(a));phase(true);phase(false);phase(true);
    assert(!fork60::skull::close(a));
    interruption(a);
    std::puts("PASS Jalhalla skull movement, gravity cap, floor, contact, cancellation and dispatch");
}
