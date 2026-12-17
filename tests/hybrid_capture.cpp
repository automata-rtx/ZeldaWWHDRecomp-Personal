// Compile the actual spear callback, event countdown and Link's
// sword-return / body damage priority with stand-in engine services.
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include "true60.h"
using u32=unsigned; using s16=short; using BOOL=int; using u8=unsigned char;
using s32=int; using u16=unsigned short; using f32=float;
#define check(x) do { if (!(x)) { std::fprintf(stderr,"line %d: %s\n",__LINE__,#x); std::exit(1); } } while (0)
constexpr int TRUE=1,FALSE=0,ACTION_E3_DEMO=5,fpcNm_PLAYER_e=0xa8,
              dEvtType_OTHER_e=0,dEvtCnd_UNK2_e=1,JA_SE_MAJUTOU_ALERM=0;
unsigned wwhd_t60_steps=2, wwhd_t60_tick30, wwhd_t60_first, wwhd_t60_step_counter;
float wwhd_t60_dt=.5f;
unsigned hybrid=1, orders, alarms, transfers;
bool accepted, wearing;
extern "C" unsigned wwhd_fork_hybrid() { return hybrid; }
static void tick(unsigned t) {
    wwhd_t60_step_counter=t;
    wwhd_t60_tick30=t%2;
    wwhd_t60_first=1-t%2;
}
static bool bk_t60_end(){return wwhd_t60_tick30;}
static unsigned bk_t60_frame_tag(){return wwhd_t60_step_counter/2;}
struct fopAc_ac_c {
    int profile{};
    struct {
        bool checkCommandDemoAccrpt() const {return accepted;}
        void onCondition(int) {}
    } eventInfo;
} player;
struct mo2_class {
    fopAc_ac_c actor;
    struct {int mHitStunTimer{},mAction{},mMode{};} mDamageReaction;
    int mCatchTimer{},mCatchDemoDelay{},mCatchEventPending{},mDemoCamMode{},mSendToPrison{};
    int mTimers[5]{},mSideStepTimer{},mSideStepWait{},mWeaponRunTimer{},mWeaponViewWait{},mDashStopTimer{};
};
struct cXyz {int x{};};
struct dCcD_GObjInf {
    int mAtType{};
    struct {int mSpl{};} mGObjTg;
    struct {cXyz mHitPos;} mGObjAt;
    bool hit{};
} target;
namespace gabi {
unsigned ea(const void* p) {return unsigned(uintptr_t(p));}
template<class T> T* at(unsigned id) {check(id==1);return &target;}
template<class T> struct Local {T v; operator T*(){return &v;}};
}
#include "d/actor/d_a_bk_hybrid.h"
static int rouya_mode=1;
int fpcM_GetName(fopAc_ac_c* p){return p->profile;}
auto* dComIfGp_getPlayer(int){return &player;}
bool daPy_checkGrabWear(fopAc_ac_c* p){return p==&player && wearing;}
int camera_mode(){return 0;}
void fopAcM_orderPotentialEvent(fopAc_ac_c*,int,int,int){++orders;}
void mDoAud_seStop(int,int){++alarms;}
void dComIfGp_setNextStage(const char*,int,int,int,float,int,int,int){++transfers;}
namespace LinkMotionConstants {
enum {AT_TYPE_BOKO_STICK=2,AT_TYPE_WATER=3,daPyRFlg0_UNK80000=4,daPyItem_BOKO_e=5};
}
namespace LinkMotionApi {
bool chkAtHit(dCcD_GObjInf* p){return p->hit;}
unsigned getAtHitGObj(dCcD_GObjInf*){return 1;}
}
void linkCopyPositionWords(unsigned,cXyz* p){check(p->x==123);}
bool dComIfGp_checkPlayerStatus0(int,int){return false;}
struct daPy_lk_c {
    dCcD_GObjInf mAtCps[3]{};
    bool body{},guard{};
    int mCurProc{},mTinkleShieldTimer{},mEquipItem{},spl{},effects{},shocks{};
    float health=12;
    struct {struct {void* get(){return nullptr;}} mActor;} mActorKeepGrab;
    BOOL checkElecReturnDamage(dCcD_GObjInf*,cXyz*);
    BOOL receive(int);
    void setDamagePoint(float d){health+=d;}
    void setResetFlg0(int){} int resetFlg0(){return 0;} int noResetFlg1(){return 0;}
    void setDamageElecEmitter(){++effects;} void setDamageEmitter(){++effects;}
    void LK_changePlayer(){} bool LK_checkPlayerFly(){return false;}
    bool LK_cylChkTgHit(){return body;} int LK_dmType(){return 2;}
    bool procElecDamage_init(cXyz*){++shocks;return true;}
    bool procLargeDamage_init(int,int,int,int){return false;}
    bool procDamage_init(){return false;}
    void freeRopeItem(){} void freeHookshotItem(){} void deleteEquipItem(int){}
    bool checkSuccessGuard(int){return guard;}
};
#include "dispatch.inc"

static void capture(int phase) {
    mo2_class m{};
    auto strike=[&]{
        wwhd_t60_dt=1; // scene collision, outside the actor's execute
        AtHitCallback(&m.actor,nullptr,&player,nullptr);
        wwhd_t60_dt=.5f;
    };
    orders=alarms=transfers=0;
    wearing=accepted=false;
    player.profile=fpcNm_PLAYER_e;
    tick(0);
    execute(&m);
    strike();
    wearing=true;
    rouya_mode=0;
    strike();
    rouya_mode=1;
    player.profile=1;
    strike();
    check(!m.mCatchEventPending && !m.mCatchTimer);
    player.profile=fpcNm_PLAYER_e;
    if (phase) {tick(1);execute(&m);}
    strike();
    check(m.mCatchTimer==200 && m.mCatchDemoDelay==1 && m.mCatchEventPending);
    // A midpoint strike cannot consume a whole delay in the next half.
    // Both strikes can enter the script at the next eligible closing step.
    for(unsigned t=1+phase;t<=401;++t){
        tick(t);
        if(t==5) accepted=true;
        const bool moved=execute(&m);
        check(moved==(t==401));
        check(orders==unsigned(t>=3) && alarms==unsigned(t>=341));
        check(m.mCatchEventPending==(t<5));
        check(m.mDemoCamMode==(t>=3) && m.mDamageReaction.mAction==(t>=3?ACTION_E3_DEMO:0));
        if(t==4 || t==7) strike();
        if(t<401) check(m.mCatchTimer==200-int((t-1)/2));
    }
    check(transfers==1);
    m={}; // reuse, sighting already pending
    m.mCatchEventPending=1;
    strike();
    check(!m.mCatchTimer && !m.mCatchDemoDelay);
    m.mCatchEventPending=0;
    strike();
    check(m.mCatchTimer==200);
    hybrid=0;
    m.mCatchTimer=21;
    strike();
    check(m.mCatchTimer==200);
    hybrid=1;
}
int main(){
    capture(0); capture(1);
    // A sword return takes priority over the body. Multiple blade
    // segments and overlapping body contact still cost one damage event.
    for(bool charge:{false,true}) for(bool body:{false,true})
    for(bool guard:{false,true}) for(int type:{0,2,3}) {
        daPy_lk_c link{};
        target.mGObjTg.mSpl=charge;
        link.body=body;
        link.guard=guard;
        for(auto& blade:link.mAtCps){
            blade.hit=true;
            blade.mAtType=type;
            blade.mGObjAt.mHitPos.x=123;
        }
        bool sword=charge && !type;
        bool injured=sword || (body && !guard);
        check(link.receive(3)==injured);
        check(link.effects==injured && link.shocks==injured);
        check(link.health==(sword?11:injured?9:12));
    }
    std::puts("PASS Hybrid jail capture, event retry, alarm and transfer clock, electric return priority");
}
