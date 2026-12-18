// SPDX-License-Identifier: MPL-2.0
// Drive the game-side clocks with synthetic guest memory. Expected progress
// counts calls on live steps independently of the production pause counter.
#include "d/actor/d_a_bl.h"
#include "d/actor/d_a_bmd_btd_hybrid.h"
#include "d/actor/d_a_tower_hybrid.h"
#include "d/actor/d_a_bwd_bpw_step.h"
#include "d/actor/d_a_phantom_hybrid.h"
#include "d/actor/d_a_gnd_step.h"
#include "d/actor/d_a_mini_hybrid.h"
#include "d/actor/d_a_player_cut_hybrid.h"
#include "d/actor/d_a_bk_hybrid.h"
#include "hybrid_checks.h"
#include <unordered_map>
#include <cassert>
#include <cstdlib>
extern "C" __declspec(dllimport) void* __stdcall VirtualAlloc(void*,size_t,unsigned long,unsigned long);
extern "C" __declspec(dllimport) unsigned __stdcall SetErrorMode(unsigned);
unsigned wwhd_fork_hit_stop_steps=0, wwhd_t60_steps=2, wwhd_t60_tick30=0,
         wwhd_t60_first=1, wwhd_t60_step_counter=12;
float wwhd_t60_dt=.5f;
static unsigned mode=1;
extern "C" unsigned wwhd_fork_hybrid(){ return mode; }
static std::unordered_map<unsigned,unsigned> tags;
extern "C" void wwhd_t60_latch_set(unsigned key,unsigned value){ tags[key]=value; }
extern "C" int wwhd_t60_latch_pending(unsigned key,unsigned value){
    auto it=tags.find(key);
    if (it==tags.end()) return 0;
    if (it->second==value) return 1;
    tags.erase(it);
    return 0;
}
void ppc_trap(Cpu*,uint32_t){ std::abort(); }
namespace clock60=fork60::hit_clock;
enum class Gap { None, Stop, Menu, Overlap, MissedTurn, Reused };
static const char* fault="";
static void next(bool stop=false,bool menu=false) {
    if(menu) {clock60::noteActorPause();clock60::noteActorPause();}
    clock60::finishStep(stop);
    ++wwhd_t60_step_counter;
    wwhd_t60_first^=1; wwhd_t60_tick30^=1;
}
static void gap(Gap kind,int length) {
    // No elapsed gameplay on a render traversal. Both pause sources
    // may report the same step. An omitted live turn still ages time.
    const auto start=clock60::stamp();
    mode=2; clock60::noteActorPause(); clock60::finishStep(true); mode=1;
    for (int i=0;i<length;++i) {
        bool missed=kind==Gap::MissedTurn && i==length/2;
        next(!missed && kind!=Gap::Menu, !missed && (kind==Gap::Menu || kind==Gap::Overlap));
    }
    if (length && !std::strcmp(fault,"age-pause")) --wwhd_fork_hit_stop_steps;
    hybridCheck("pause-clock", clock60::stamp()-start==unsigned(kind==Gap::MissedTurn),
                "gap %d length %d",int(kind),length);
}
struct Player {
    unsigned mBsPcId=101;
    int mCurProc=0x41;
    struct { float mFrame=1,mRate=1; } mFrameCtrlUnder[1];
};
static void handoff(fopAc_ac_c* a,Gap kind,int length) {
    if(wwhd_t60_tick30) next();
    const unsigned id=++a->mBsPcId;
    fork60::forest::Pair forest{};
    fork60::tower::Sample tower{};
    phantom60::Span phantom{};
    kingStep::Owner king{};
    Player link;
    hybridLink::cut::Impulse thrust{};
    forest.begin(id); tower.mark(a); phantom.begin(a); king.start(a);
    assert(sandStep::Pair::take<sandStep::Pair>(a));
    unsigned command=37;
    hybridMini::pair(a,command,true);
    assert(thrust.due(&link));
    next();
    gap(kind,length);
    if(kind==Gap::Reused && std::strcmp(fault,"reuse")!=0) {++a->mBsPcId; ++link.mBsPcId;}
    const bool carry=kind!=Gap::MissedTurn && kind!=Gap::Reused;
    auto check=[&](const char* owner,bool resumed){
        hybridCheck("actor-resume",resumed==carry,"%s gap %d length %d",owner,int(kind),length);
    };
    check("forest",forest.finish(a->mBsPcId));
    check("tower",tower.follows(a));
    check("phantom",phantom.follows(a));
    check("king",king.adjacent(a));
    check("sand",sandStep::Pair::take<sandStep::Pair>(a)!=nullptr);
    command=0;
    check("mini",hybridMini::pair(a,command) && command==37);
    check("thrust",!thrust.due(&link));
    assert(!forest.finish(a->mBsPcId) && !hybridMini::pair(a,command));
}
static void duration(fopAc_ac_c* a,Gap kind,int length,bool closing){
    if(bool(wwhd_t60_tick30)!=closing) next();
    const unsigned id=++a->mBsPcId;
    kingStep::Timer king{};
    int guard=5, volley=5;
    king.write(a,guard); phantom60::started(volley,id);
    auto& wait=*gabi::at<be<short>>(0x50000);
    fork60::enemy::attackWait(wait,id);
    for(int turn=1;turn<=12;++turn){
        next();
        if (turn==1 || turn==6 || turn==10) gap(kind,length);
        king.count(a,guard);
        phantom60::count(volley,id);
        fork60::enemy::countAttackWait(wait,id,bool(wwhd_t60_first));
        const int reference=turn>=10?0:5-turn/2;
        hybridCheck("pause-duration",guard==reference && volley==reference && wait==reference,
            "gap %d length %d closing %d live %d expected %d king %d phantom %d enemy %d",
            int(kind),length,int(closing),turn,reference,guard,volley,int(wait));
    }
}
// A closing hit moves the first decrement to a close. That exception
// belongs to this uninterrupted attack only, even at a reused address.
static void expiredAttack(fopAc_ac_c* a, Gap kind) {
    if (!wwhd_t60_tick30) next();
    auto& wait=*gabi::at<be<short>>(0x50000);
    const unsigned id=++a->mBsPcId;
    fork60::enemy::attackWait(wait,id);
    next();
    gap(kind,2);
    if (kind==Gap::Reused) ++a->mBsPcId;
    fork60::enemy::countAttackWait(wait,a->mBsPcId,true);
    hybridCheck("pause-duration",wait==4,"stale enemy cooldown after gap %d",int(kind));
}
int main(int argc,char** argv){
    SetErrorMode(3);
    if(argc>1) fault=argv[1];
    assert(VirtualAlloc(PPC_MEM_BASE,0x100000,0x3000,4)==PPC_MEM_BASE);
    auto* a=gabi::at<fopAc_ac_c>(0x20000);
    for(auto kind:{Gap::None,Gap::Stop,Gap::Menu,Gap::Overlap,Gap::MissedTurn,Gap::Reused}){
        for(int length:{0,2,6,36}){
            if ((length==0)!=(kind==Gap::None)) continue;
            handoff(a,kind,length);
            if(kind!=Gap::MissedTurn && kind!=Gap::Reused)
                for(bool late:{false,true}) duration(a,kind,length,late);
        }
    }
    expiredAttack(a,Gap::MissedTurn);
    expiredAttack(a,Gap::Reused);
    return hybridResults();
}
