// Real Ganondorf search, process snapshots, decision, clocks and parry publication.
// Synthetic process queues, attack intents and engine services in guest memory.
#define WWHD_T60_FRAME_START_IMPL
#include "d/actor/d_a_gnd_main.h"
#include "d/actor/d_a_gnd_move.h"
#include "d/actor/d_a_gnd_t60.h"
#include "d/actor/d_a_gnd_hybrid.h"
#include "d/actor/d_a_arrow.h"
#include "d/actor/d_a_arrow_hybrid.h"
#include "f_pc/f_pc_layer_iter.h"
#include "hybrid_checks.h"
#include "d/actor/d_a_gnd_step.h"
#include <cmath>
#include <cstdlib>
#include <initializer_list>

extern "C" __declspec(dllimport) void* __stdcall VirtualAlloc(void*, size_t, unsigned long, unsigned long);
extern "C" void ppc_trap(Cpu*, u32) { std::abort(); }
void gmem_stack_fresh(u32 ea,u32 n,u32) { std::memset(PPC_MEM_BASE+ea,0,n); }
unsigned mode = 1;
u32 wwhd_t60_steps = 2, wwhd_t60_first, wwhd_t60_tick30, wwhd_t60_step_counter, wwhd_t60_stepk;
float wwhd_t60_dt;
extern "C" unsigned wwhd_fork_hybrid() { return mode; }
extern "C" void wwhd_t60py_swap_begin() {}
extern "C" void wwhd_t60py_swap_end() {}
extern "C" void wwhd_t60_whole_picture(u32) {}
u32 wwhd_fork_hit_stop_steps;
static u32 commandStep;
extern "C" void wwhd_t60_latch_set(u32 key,u32 stamp) {
    if (key == kingStep::commandKey) commandStep = stamp;
}
extern "C" int wwhd_t60_latch_pending(u32 key,u32 stamp) {
    if (key == kingStep::commandKey && stamp == commandStep) return 1;
    commandStep = ~0u;
    return 0;
}
extern "C" int wwhd_t60_pic_on() { return 0; }
extern "C" void wwhd_t60_pic_record(u32,const void*,int,const float*,
    void (*)(u32,const void*,const float*,int),void (*)(u32,const void*,float*)) { std::abort(); }

static auto* boss = gabi::at<gnd_class>(0x10000);
static auto* linkActor = gabi::at<fopAc_ac_c>(0x14000);
static auto* tool = gabi::at<fopAc_ac_c>(0x16000);
static auto* arrow = gabi::at<daArrow_c>(0x1a000);
static auto* layer = gabi::at<layer_class>(0x20000);
static auto* lists = gabi::at<node_list_class>(0x21000);
static auto& l_moveHio = *gabi::at<GndMoveHioHD>(0x22000);
static void* selected;
static int searches, reads, decisions, damageReads, defenceCalls;
static int launches, bodyHits;
static dCcD_GObjInf* chest;

// Fixed archer hand, cardinal launch straight toward the boss.
void daArrow_c::setKeepMatrix() {}
void daArrow_c::arrowUseMp() { std::abort(); }
#define checkRestMp() std::abort()
#define PSMTXCopy(...) ((void)0)
#define cM_scos(x) ((x)==0 ? 1.f : -1.f)
#define cM_ssin(x) 0.f
#define A_procMove 0x02054040
#include "king_arrow.inc"
#undef A_procMove
#undef cM_ssin
#undef cM_scos
#undef PSMTXCopy
#undef checkRestMp

#define fopAc_IsActor(a) ((a) != nullptr)
#include "king_predicate.inc"
#undef fopAc_IsActor

// Bridge the two guest callback addresses. The original iteration code
// owns the order, early exit, tag lookup and forwarding of the user data.
layer_class* fpcLy_RootLayer() { return layer; }
void* kingFilter(create_tag_class*,judge_filter*);
namespace gabi {
template<class T> T kingCall(u32 fn, node_class* p, void* data) {
    if (fn == cTgIt_JudgeFilter)
        return kingFilter(reinterpret_cast<create_tag_class*>(p), static_cast<judge_filter*>(data));
    if (fn != 0x02154E4C || data != boss) std::abort();
    ++reads;
    return shot_s_sub(p,data);
}
}
void* cNdIt_Judge(node_class*,void*,void*);
void* cNdIt_Judge(node_class* p,u32 fn,void* data) {
    return cNdIt_Judge(p,gabi::at<void>(fn),data);
}
void* cTrIt_Judge(node_lists_tree_class* tree,u32 fn,judge_filter* data);
#define cNdIt_JudgeFunc void*
#define call_ptr kingCall
#define cTgIt_JudgeFilter(...) kingFilter(__VA_ARGS__)
#include "king_search.inc"
#undef cTgIt_JudgeFilter
#undef call_ptr
#undef cNdIt_JudgeFunc
void* cTrIt_Judge(node_lists_tree_class* tree,u32 fn,judge_filter* data) {
    return cTrIt_Judge(tree,fn,static_cast<void*>(data));
}
static void* search(u32 fn,void* data) {
    ++searches;
    return selected = fpcEx_Search(fn,data);
}
static void subtract(const cXyz* a,cXyz* out,const cXyz* b) {
    out->set(a->x-b->x,a->y-b->y,a->z-b->z);
}
static float square(const cXyz* v) { return v->x*v->x+v->y*v->y+v->z*v->z; }
static void move0(gnd_class*) { ++decisions; }
static void attack0(gnd_class*) { std::abort(); }
static void attack1(gnd_class*) { std::abort(); }
static void attack2(gnd_class*) { std::abort(); }
static void attackPZ(gnd_class*) { std::abort(); }
void defence0(gnd_class*) { ++defenceCalls; }
void attack_last(gnd_class*) { std::abort(); }
void damage(gnd_class*) { std::abort(); }
void finish(gnd_class*) { std::abort(); }
void demowait(gnd_class*) { std::abort(); }
void yawait(gnd_class*) { std::abort(); }
void damage_check(gnd_class* i_this) {
    ++damageReads;
#include "king_chest.inc"
}
#define fpcM_Search search
#define dComIfGp_getPlayer(i) linkActor
#define fopAcM_searchActorDistance(a,b) 200.f
#define cXyz_mi subtract
#define std_sqrtf std::sqrt
#define PSVECSquareMag square
#undef REG_S
#undef REG0_F
#define REG_S(a,b) 0
#define REG0_F(a) 0.f
#define gndExec_move gnd_move
#define fopAcM_searchActorAngleY(...) 0
#define cLib_addCalcAngleS2(...) std::abort()
#define cLib_addCalc2(...) std::abort()
void pos_move(gnd_class*,s8) {}
#include "king_move.inc"
#include "king_execute.inc"

static void enqueue(fopAc_ac_c* a,int index) {
    auto& tag = a->mLyTg.mCreateTag;
    tag.mpTagData = gabi::ea(a);
    auto* node = reinterpret_cast<node_class*>(&tag);
    auto& list = lists[index];
    if (list.mSize) list.mpTail->mpNextNode = node;
    else list.mpHead = node;
    list.mpTail = node;
    list.mSize = list.mSize+1;
}
static void setup(int name = 0x1be, bool toolFirst = false) {
    std::memset(PPC_MEM_BASE+0x10000,0,0x13000);
    layer->mNodeListTree.mpLists = lists;
    layer->mNodeListTree.mNumLists = 10;
    l_moveHio.mDefenceDistance = 400;
    boss->mBsPcId = 14;
    moveState(boss).mCheckLightArrows = 1;
    arrow->mProcName = 0x1d8;
    arrow->speedF = 100;
    arrow->current.pos.set(0,0,800);
    arrow->current.angle.y = -32768;
    arrow->mbSetByZelda = true;
    tool->mProcName = name;
    tool->current.pos.set(0,0,200);
    // A tool on an earlier list precedes even an older Zelda arrow.
    // Two arrows share list 9, so their insertion order breaks the tie.
    const int index = name==0xa9 ? 6 : name==0x1b0 ? 7 : name==0x1d8 ? 9 : 8;
    if (toolFirst) enqueue(tool,index);
    enqueue(arrow,9);
    if (!toolFirst) enqueue(tool,index);
    selected = nullptr;
    searches = reads = decisions = damageReads = defenceCalls = 0;
    chest = nullptr;
    launches = bodyHits = 0;
    mode = 1;
    wwhd_t60_steps = 2;
}
static void step(bool close) {
    ++wwhd_t60_step_counter;
    wwhd_t60_first = !close || wwhd_t60_steps==1;
    wwhd_t60_tick30 = close;
    wwhd_t60_stepk = close ? wwhd_t60_steps : 1;
    wwhd_t60_dt = 1.f/wwhd_t60_steps;
    if (wwhd_t60_first) gabi::store<u32>(0x101ff558,wwhd_t60_step_counter);
    wwhd_t60_fs_exec(gabi::ea(boss),1,1);
}
static void midpoint(bool recordTool=true) {
    step(false);
    daGnd_Execute(boss);
    for (auto* a : {tool,static_cast<fopAc_ac_c*>(arrow)}) {
        wwhd_t60_fs_exec(gabi::ea(a),a!=tool || recordTool,1);
        a->old.pos.copy(a->current.pos);
        a->old.angle.y = a->current.angle.y;
    }
}
static void closeStep(bool earlier=false) {
    step(true);
    if (earlier) wwhd_t60_fs_exec(gabi::ea(tool),1,0);
    daGnd_Execute(boss);
}
static void chestContact() {
    chest = &arrow->mAtCps;
    auto* status = gabi::at<dCcD_Stts>(0x24000);
    status->mp_actor = arrow;
    chest->mStts.v = gabi::ea(status);
}
bool kingHold(fopAc_ac_c*,int);
static void zeldaTiming() {
    setup();
    arrow->speedF = 0;
    arrow->mArrowType = daArrow_c::TYPE_LIGHT;
    for (int half=0;half<60;++half) {
        step(half%2);
        bool ready = kingHold(arrow,half);
        daGnd_Execute(boss);
        wwhd_t60_fs_exec(gabi::ea(arrow),1,1);
        arrow->procWait();
        hybridCheck("king-zelda",ready && launches==(half==59) && !selected &&
            arrow->speedF==0 && decisions==half/2+1,"charge half=%d",half);
    }
}
static void arrowTiming() {
    for (int phase : {0,1}) {
        setup();
        arrow->speedF = 0;
        arrow->current.pos.z = 1000;
        arrow->mArrowType = daArrow_c::TYPE_LIGHT;
        arrow->mParameters = phase ? 0 : 1;
        midpoint();
        arrow->procWait();
        hybridCheck("king-launch",!launches && !searches,"early launch phase=%d",phase);
        arrow->mParameters = 1;
        closeStep();
        arrow->procWait();
        hybridCheck("king-launch",launches==1 && arrow->speedF==0 &&
            arrow->speed.z==-200 && arrow->current.pos.z==1000 && !selected,
            "release phase=%d",phase);
        // Each half is exactly representable. A zero-speed frame start
        // cannot become an eligible shot until the following decision.
        for (int tick : {1,2}) {
            midpoint();
            arrow->procMove();
            if (tick==2) tool->speedF = 50;
            hybridCheck("king-launch",arrow->current.pos.z==1100-200*tick &&
                decisions==tick+1 && arrow->speedF==100 && !mainFields(boss)->mDamageTimer,
                "midpoint phase=%d tick=%d",phase,tick);
            closeStep();
            hybridCheck("king-launch",selected==(tick==1 ? nullptr : arrow) &&
                mainFields(boss)->mDamageTimer==(tick==1 ? 0 : 30) &&
                arrow->current.pos.z==1100-200*tick && arrow->speed.z==-200 &&
                tool->speedF==(tick==1 ? 0 : 50),"defence phase=%d tick=%d",phase,tick);
            arrow->procMove();
            hybridCheck("king-launch",arrow->current.pos.z==1000-200*tick &&
                launches==1 && damageReads==2*(tick+1),"end phase=%d tick=%d",phase,tick);
        }
    }
}
static void selection() {
    for (int name : {0x1be,0x1b0,0xa9}) {
        for (bool wasFast : {false,true}) {
            setup(name);
            tool->speedF = wasFast ? 10 : 9;
            tool->current.pos.z = 99;
            midpoint();
            tool->speedF = wasFast ? -50 : 50;
            tool->current.pos.z = 900;
            // Hookshot has executed on the closing step. Both other
            // tools run later in this queue. Only their old state counts.
            closeStep(name==0xa9);
            bool chooseTool = name==0xa9 ? !wasFast : wasFast;
            hybridCheck("king-order",selected==(chooseTool ? tool : arrow) &&
                reads==(chooseTool ? 1 : 2) && searches==1 &&
                moveState(boss).mActionTimer==(chooseTool && name!=0xa9 ? 2 : 0) &&
                mainFields(boss)->mDamageTimer==(chooseTool ? 0 : 30),
                "tool=%x savedFast=%d",name,wasFast);
        }
    }
    setup();
    tool->speedF = 50;
    tool->current.pos.z = 500;
    midpoint();
    tool->current.pos.z = 499;
    closeStep();
    hybridCheck("king-order",selected==tool && reads==1 && !moveState(boss).mAction,
        "range rejection must not resume search");
    for (bool toolFirst : {false,true}) {
        setup(0x1d8,toolFirst);
        tool->speedF = 100;
        midpoint();
        closeStep();
        hybridCheck("king-order",selected==(toolFirst ? tool : arrow) && reads==1 &&
            moveState(boss).mAction==(toolFirst ? 0 : 10),
            "same-list first-match priority toolFirst=%d",toolFirst);
    }
    setup();
    midpoint(false);
    tool->speedF = 50;
    closeStep();
    hybridCheck("king-order",selected==tool && moveState(boss).mActionTimer==2,
        "absent snapshot must use live pose");
}
static void guardCases() {
    for (int phase : {0,1,2}) for (int cut : {0,5,15})
    for (int angle : {0x3fff,0x4000}) for (int distance : {999,1000,1001}) {
        setup();
        auto& b = moveState(boss);
        b.mFightPhase = phase;
        mainPlayer(linkActor)->mCutType = cut;
        arrow->current.pos.z = distance;
        arrow->current.angle.y = angle;
        midpoint();
        arrow->current.pos.z = 850;
        arrow->current.angle.y = 0;
        arrow->shape_angle.y = -32768;
        arrow->speedF = 0;
        closeStep();
        const bool suppressed = phase<2 && cut;
        const bool dodge = phase<2 && !cut && angle==0x4000 && distance<1000;
        const bool melee = phase==2 && cut;
        hybridCheck("king-guard",searches==!suppressed && b.mCheckLightArrows==1 &&
            b.mAction==((dodge || melee) ? 10 : 0) && b.mMode==(dodge ? 15 : 0) &&
            mainFields(boss)->mDamageTimer==(dodge ? 30 : 0) &&
            mainFields(boss)->mHitTimer==(phase==2 ? 3 : 0) &&
            arrow->speedF==0 && arrow->current.pos.z==850 && arrow->current.angle.y==0,
            "phase=%d cut=%d angle=%x distance=%d",phase,cut,angle,distance);
    }
}
static void contactAndTimers() {
    // Inject a confirmed chest result separately from a range prediction.
    // A reflected hit or a phase-zero back hit reaches the body branch.
    for (int phase : {0,2}) for (bool front : {false,true}) for (bool reflected : {false,true}) {
        setup();
        arrow->speedF = 0;
        arrow->current.angle.y = front ? -32768 : 0;
        arrow->mbLinkReflect = reflected;
        moveState(boss).mFightPhase = phase;
        midpoint();
        chestContact();
        closeStep();
        bool through = reflected || (!front && phase==0);
        hybridCheck("king-chest",!selected && bodyHits==int(through) &&
            moveState(boss).mAction==(through ? 0 : 10) && moveState(boss).mMode==(through ? 0 : 15),
            "phase=%d front=%d reflected=%d",phase,front,reflected);
    }

    setup();
    auto* e = execFields(boss);
    // Both timers can override a pending opening. Type 2 wins until
    // its last count, then type 1. Neither counts a second time at midpoint.
    e->mGuardTimer = 13;
    e->mGuardTimerAlt = 2;
    e->mGuardAttackType = 4;
    midpoint();
    tool->speedF = 50;
    closeStep();
    hybridCheck("king-search",selected==arrow && reads==2 && searches==1 &&
        decisions==1 && damageReads==2 && defenceCalls==0 &&
        moveState(boss).mAction==10 && moveState(boss).mMode==15 &&
        mainFields(boss)->mDamageTimer==30 && boss->mBtAttackType==2,
        "grapple masked arrow or wrong response");
    // No ongoing threat to refresh protection. Supply a fresh reflected
    // contact on either side of expiry and count only accepted body reads.
    tool->speedF = arrow->speedF = 0;
    arrow->mbLinkReflect = 1;
    for (int elapsed=1; elapsed<=30; ++elapsed) {
        midpoint();
        hybridCheck("king-clock",e->mDamageTimer==31-elapsed && damageReads==2*elapsed+1 &&
            defenceCalls==elapsed && boss->mBtAttackType==(elapsed<2 ? 2 : elapsed<13 ? 1 : 0),
            "midpoint elapsed=%d",elapsed);
        if (elapsed>=29) chestContact();
        closeStep();
        hybridCheck("king-clock",e->mDamageTimer==30-elapsed && defenceCalls==elapsed &&
            damageReads==2*(elapsed+1) && bodyHits==(elapsed==30) && !e->mGuardAttackType &&
            boss->mBtAttackType==(elapsed<2 ? 2 : elapsed<13 ? 1 : 0) &&
            boss->mBtNowFrame==15 && boss->mBtStartFrame==10 && boss->mBtEndFrame==20 &&
            boss->mBtMaxDis==600,"close elapsed=%d",elapsed);
        chest = nullptr;
    }
}
static void snapshots() {
    // A process can reach the rate gate but skip the actor update. Neither
    // a stale old placement nor a cosmetic turn should supply the decision yaw.
    for (bool skipped : {false,true}) {
        setup();
        arrow->mBsPcId = 0x12345678;
        arrow->current.angle.y = s16(0x9234);
        arrow->shape_angle.y = 0;
        midpoint();
        if (skipped) arrow->actor_condition = fopAcCnd_NOEXEC_e;
        else arrow->old.pos.z = 900;
        arrow->old.angle.y = 0;
        arrow->current.angle.y = 0;
        closeStep();
        const gndHybrid::Shot sample(arrow);
        hybridCheck("king-snapshot",selected==arrow && moveState(boss).mMode==15 &&
            sample.previous && sample.yaw==s16(0x9234) && arrow->current.angle.y==0,
            "snapshot must supply current yaw skipped=%d",skipped);
    }
    // Same address and profile, different process. Exercise both directions
    // of eligibility and make the predecessor's range and angle disagree.
    for (u32 change : {0x01000000u,1u}) for (bool fast : {false,true}) {
        setup();
        arrow->mBsPcId = 0x12345678;
        arrow->current.pos.z = 2000;
        arrow->current.angle.y = 0;
        arrow->speedF = fast ? 0 : 100;
        midpoint();
        arrow->mBsPcId = 0x12345678 ^ change;
        arrow->current.pos.z = 500;
        arrow->current.angle.y = -32768;
        arrow->speedF = fast ? 100 : 0;
        closeStep();
        const gndHybrid::Shot sample(arrow);
        hybridCheck("king-snapshot",!sample.previous && sample.yaw==-32768 &&
            selected==(fast ? arrow : nullptr) && moveState(boss).mMode==(fast ? 15 : 0),
            "replacement change=%x fast=%d",change,fast);
    }
    setup();
    tool->mBsPcId = 42;
    tool->speedF = 50;
    midpoint();
    tool->mBsPcId = 43;
    tool->speedF = 0;
    closeStep();
    hybridCheck("king-snapshot",selected==arrow && reads==2 && moveState(boss).mMode==15,
        "retired tool hid second candidate");

    // Framework pause before the rate gate leaves no record this frame.
    setup();
    midpoint();
    closeStep();
    setup();
    step(false);
    daGnd_Execute(boss);
    arrow->actor_condition = fopAcCnd_NOEXEC_e;
    arrow->speedF = 0;
    closeStep();
    hybridCheck("king-snapshot",!selected && !gndHybrid::Shot(arrow).previous,
        "skipped process reused prior frame");

    setup();
    midpoint();
    step(true);
    wwhd_t60_fs_exec(gabi::ea(arrow),1,0);
    arrow->current.angle.y = 0;
    daGnd_Execute(boss);
    hybridCheck("king-snapshot",selected==arrow && !gndHybrid::Shot(arrow).previous &&
        !moveState(boss).mAction,"already-executed actor must use live yaw");
    for (unsigned otherMode : {0u,2u}) {
        setup();
        mode = otherMode;
        midpoint();
        arrow->current.angle.y = 0;
        step(true);
        const gndHybrid::Shot sample(arrow);
        hybridCheck("king-snapshot",!sample.previous && sample.yaw==0,
            "snapshot escaped gameplay mode=%u",otherMode);
    }
}
static void controls() {
    // Suppression is decided before traversal. The ordinary reset allows
    // the next decision to recheck without replaying a previous answer.
    setup();
    moveState(boss).mCheckLightArrows = 0;
    midpoint();
    closeStep();
    hybridCheck("king-controls",!searches && !moveState(boss).mAction,"disabled guard");
    midpoint();
    lists[9].mSize = 0;
    closeStep();
    hybridCheck("king-controls",searches==1 && !selected && !moveState(boss).mAction,
        "cancelled arrow still eligible");
    lists[9].mSize = 1;
    arrow->mBsPcId = 52;
    arrow->speedF = 0;
    midpoint();
    arrow->speedF = 100;
    closeStep();
    hybridCheck("king-controls",!selected && searches==2,"new arrow inherited old flight");
    midpoint();
    closeStep();
    hybridCheck("king-controls",selected==arrow && searches==3 && moveState(boss).mAction==10,
        "re-entry lost");
    for (int n : {1,2,4}) {
        setup();
        mode = 0;
        wwhd_t60_steps = n;
        if (n!=1) {
            midpoint();
            tool->speedF = 50;
        }
        closeStep();
        // Legacy True retains the original post-search rejection.
        hybridCheck("king-legacy",selected==(n==1 ? arrow : tool) && reads==(n==1 ? 2 : 1) &&
            mainFields(boss)->mDamageTimer==(n==1 ? 30 : 0) && decisions==1,
            "legacy selection steps=%d",n);
    }
}
int main() {
    for (auto address : {0u,0x101f0000u}) {
        auto* base = PPC_MEM_BASE+address;
        if (VirtualAlloc(base,address ? 0x10000 : 0x60000,0x3000,4)!=base) return 2;
    }
    Cpu cpu{};
    gabi::cpu = &cpu;
    cpu.r[1] = 0x50000;
    zeldaTiming();
    arrowTiming();
    selection();
    guardCases();
    contactAndTimers();
    snapshots();
    controls();
    return hybridResults();
}
