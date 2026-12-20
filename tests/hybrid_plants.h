// Compiled separately for the two private guest layouts. Only the engine
// services are synthetic. The packet controls query flags and slot lifetime.
#ifdef TREE
#include "d/d_tree.h"
#include "d/d_tree_t60.h"
#else
#include "d/d_wood.h"
#include "d/d_wood_t60.h"
#include "sead/ElementAt.h"
#include "gc_api/d/d_com_inf_game.h"
#endif
#include "d/fork_mass_plants.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
using namespace gabi;
extern "C" __declspec(dllimport) void* __stdcall VirtualAlloc(void*, size_t, unsigned long, unsigned long);
extern "C" __declspec(dllimport) unsigned __stdcall SetErrorMode(unsigned);
void ppc_trap(Cpu*, uint32_t) { std::abort(); }
unsigned hybrid=1;
extern "C" unsigned wwhd_fork_hybrid() { return hybrid; }
unsigned wwhd_t60_steps=2, wwhd_t60_first=1, wwhd_t60_tick30=0, wwhd_t60_step_counter=10;
float wwhd_t60_dt=.5f;
constexpr u32 gameEA=0x1000, packetEA=0x20000, attackerEA=0x120000, bodyEA=0x131000, objEA=0x132000;
static u32 scratch=0x140000;
namespace gabi {
template<class T> struct Temporary {
    u32 addr=scratch;
    Temporary() { scratch += (sizeof(T)+15)&~15u; std::memset((void*)get(),0,sizeof(T)); }
    ~Temporary() { scratch=addr; }
    T* get() { return at<T>(addr); }
    T* operator->() { return get(); }
    T& operator*() { return *get(); }
};
}
#define Local Temporary
static int sounds, particles, moves, polls, pushes;
static float tipX, tipZ;
static bool enabled, body, briefBody;
static unsigned attackType;
// Stationary trunk and tip have a combined radius of 2. A body
// overlaps throughout, including when the attacker has left.
static unsigned query(unsigned flags, cXyz* center) {
    ++polls;
    assert(flags==(t60::tick30() ? 19u : 1u));
    float x=tipX-center->x, z=tipZ-center->z;
    if (body && (flags&16)) ++moves;
    return ((body && ((flags&2) || briefBody)) ? 2 : 0) | (enabled && x*x+z*z<=4);
}
#ifdef TREE
static auto* p=at<TreePacketState>(packetEA);
static auto* game=at<TreeGameView>(gameEA);
static u8 l_CutSoundFlag;
static s8 l_stayRoom;
#define g_Counter (*at<TreeCounter>(0x101ff558))
#define l_particleOffset (*at<cXyz>(0x160000))
#define l_scale (*at<cXyz>(0x160010))
static u32 l_particleOffsetReady,l_scaleReady;
static fork60::plants::Half treeSound, treeFall[72];
static int shocks;
u32 getGameInfo() { return gameEA; }
void setMassHeight(void*, f32 h) { assert(h==200); }
void setMassRadius(void*, f32 r) { assert(r==40); }
void constructMassHitInfo(void* h) { std::memset(h,0,sizeof(TreeMassHitInfo)); }
u32 checkMass(void*, void* center, void* owner, void* info) {
    u32 result=query(game->mMassType,static_cast<cXyz*>(center));
    auto& hit=*static_cast<TreeMassHitInfo*>(info);
    auto& actor=*static_cast<be<u32>*>(owner);
    if (result&1) {
        actor=attackerEA;
        hit.mpHitObject=at<TreeAttackView>(objEA);
        hit.mpHitObject->mAttackType=attackType;
        hit.mpHitObject->status=at<TreeMassStatus>(objEA+0x100);
        hit.mpHitObject->status->actor=at<TreeActorView>(attackerEA);
    }
    if (result&2) {
        actor=bodyEA;
        hit.mpCoObject=at<TreeAttackView>(objEA+0x200);
        hit.mpCoObject->status=at<TreeMassStatus>(objEA+0x300);
        hit.mpCoObject->status->actor=at<TreeActorView>(bodyEA);
    }
    return result;
}
void hitCheckCall(void* tree,void*,u32 room) { static_cast<dTree_data_c*>(tree)->hitCheck(0,room); }
void workAttack(void* tree,void* a,u32 flags,u32 room,void* info) {
    assert(ea(a)==attackerEA);
    static_cast<dTree_data_c*>(tree)->WorkAt(static_cast<TreeActorView*>(a),flags,room,static_cast<TreeMassHitInfo*>(info));
}
void workAttackNoCut(void*,void*,u32,u32,void*,void*) { ++pushes; }
static unsigned treeResponses;
void workCollision(void* tree,void* a,u32 flags,u32 room) {
    assert(ea(a)==bodyEA);
    if (briefBody) static_cast<dTree_data_c*>(tree)->WorkCo(static_cast<TreeActorView*>(a),flags,room);
}
void animateTree(void* tree,u32 room) { static_cast<dTree_data_c*>(tree)->animation(room); }
s32 newAnimation(void*,u32 angle) { return p->newAnm(angle); }
void subtractVector(void*,void*,void*) {}
f32 PSVECSquareMag(void*) { return 0; }
s32 cM_atan2s(f32,f32) { return 0; }
u32 getReverb(u32) { return 0; }
void startObjectSound(u32 id,void*,u32,u32) { assert(id==0x6917); ++sounds; }
void startShock(void*,u32,u32,void*) { ++shocks; }
void setSimpleParticle(void*,u32,void*,u32,void*,void*,u32) { std::abort(); }
u32 getSimpleParticleSlot(void*,u32) { return 0; }
void tree_particleState(u32,float) {}
void PSMTXCopy(void*,void*) {}
void PSMTXMultVec(void*,void*,void*) {}
u32 createParticle(void*,u32,u32 id,void*,u32,void*,u32,void*,u32,void*,void*,u32) {
    assert(id==0x2022 || id==0x3df); ++particles; return 0;
}
void chaseFloat(void* value,f32 target,f32 speed) {
    auto& v=*static_cast<be<float>*>(value);
    v=std::fmin(target,v+speed*t60::dt());
}
u32 chaseAngle(void* value,u32 target,u32 speed) {
    auto& v=*static_cast<be<s16>*>(value);
    v=std::fmin(float(target),v+speed*t60::dt());
    return v==int(target);
}
#define l_sincosTable (gabi::at<TreeTrig>(0x104A44F8))
template<class R> R modeCallback(u32,TreeActorView* actor,int mode) {
    assert(ea(actor)==bodyEA && mode==7);
    ++treeResponses;
}
#define call_ptr modeCallback
#include "tree.inc"
#undef call_ptr
static auto& plant=p->mData[0];
static void reset() {
    std::memset((void*)p,0,sizeof(*p));
    game->mpTree=p;
    game->mpPlayer=at<TreeActorView>(attackerEA);
    p->mRoom[0].mpData=p->mRoom[0].mStorage;
    p->mRoom[0].mCount=1;
    p->mRoom[0].mStorage[0]=&plant;
    plant.mState=TreeState_Active;
    shocks=0;
}
static bool cut() { return plant.mCut; }
#else
using namespace dWood;
static auto* p=at<Packet_c>(packetEA);
static auto& plant=p->mUnit[0];
static fork60::plants::Half woodFall[72];
static fork60::plants::Timer woodCooldown[200];
static s32 anm_norm_num;
static f32 collisionRadius=40,cutCollisionRadius=20,collisionPushDistance=1,emitterColorOne=1;
constexpr u32 safeStringVtable=0, emptyColorName=0;
#define L_attr_kSways (*at<AttrSway_c[4][2]>(0x160000))
namespace d_wood_cpp {
float add(float a,float b) { return gabi::fadds_ppc(a,b); }
float cosine(u32) { return 0; }
void applySway(Anm_c*,float,float) {}
}
using namespace d_wood_cpp;
void wood_assert(u32,u32,u32) { std::abort(); }
void woodHitConstruct(HitInf*) {}
u32 woodGetGameInfo() { return gameEA; }
void woodMassSetRadius(u32,f32) {}
void woodMassSetHeight(u32,f32) {}
u32 woodCheckMass(void*,cXyz* center,gptr<fopAc_ac_c>* actor,HitInf* hit) {
    u32 result=query(at<WoodMassView>(gameEA)->mAttribute,center);
    if (result&1) {
        *actor=at<fopAc_ac_c>(attackerEA);
        hit->mpAtObj=at<dCcD_GObjInf>(objEA);
        hit->mpAtObj->mAtType=attackType;
        hit->mpAtObj->mStts=at<dCcD_Stts>(objEA+0x100);
        hit->mpAtObj->mStts->mp_actor=actor->get();
    }
    if (result&2) {
        *actor=at<fopAc_ac_c>(bodyEA);
        hit->mpCoObj=at<dCcD_GObjInf>(objEA+0x200);
        hit->mpCoObj->mStts=at<dCcD_Stts>(objEA+0x300);
        hit->mpCoObj->mStts->mp_actor=actor->get();
        hit->mCoHitLen=briefBody ? 2.f : 0.f;
    }
    return result;
}
s32 woodTargetAngleY(const cXyz* from,const cXyz*) {
    assert(from==&at<fopAc_ac_c>(briefBody ? bodyEA : attackerEA)->current.pos); return 0;
}
void woodEmitterSetColor(JPABaseEmitter*,EmitterColor*) {}
u32 woodGetWindVector() { return 0x161000; }
f32 woodGetWindPower() { return 0; }
s32 woodAtan2(f32,f32) { return 0; }
void cMtx_YrotS(u32,s32) {}
void cMtx_YrotM(u32,s32) {}
void cMtx_XrotM(u32,s32) {}
void wood_stack_transM(f32,f32,f32) {}
void PSMTXCopy(u32,u32) {}
void Anm_c::mode_norm_set_wind(f32,s16) {}
void Anm_c::play(Packet_c* packet) { if (mMode==Mode_Cut) mode_cut(packet); }
void Anm_c::mode_push_into_init(const Anm_c*,s16) { mMode=Mode_PushInto; mCountdown=2; }
struct FakeParticles {
    JPABaseEmitter* set(int,int id,...) { assert(id==0x3e0); ++particles; return nullptr; }
} fakeParticles;
#undef guest_addr
#define guest_addr(x) ea(nullptr)
#define mDoAud_seStart(id,position) ((id)==0x69d1 ? ++sounds : ++pushes)
#define settingTevStruct(...) ((void)0)
#define dComIfGp_getParticle() (&fakeParticles)
#define dComIfGp_roomControl_getStayNo() 0
#define dComIfGp_ea() gameEA
#include "wood.inc"
static bool cut() { return plant.mAnmIdx>=8 && p->mAnm[(s32)plant.mAnmIdx].mMode==Anm_c::Mode_Cut; }
static void reset() {
    std::memset((void*)p,0,sizeof(*p));
    p->mRoom[0].mpUnits=p->mRoom[0].mUnitStorage;
    p->mRoom[0].mCount=1;
    p->mRoom[0].mUnitStorage[0]=&plant;
    plant.mFlags=Unit_c::STATE_ACTIVE;
    for(unsigned i=0;i<72;++i) p->mAnm[i].mMode=i<8 ? Anm_c::Mode_Norm : Anm_c::Mode_Max;
}
static void woodCases();
#endif
static void start() {
    ++wwhd_t60_step_counter;
    reset();
    sounds=particles=moves=polls=pushes=0;
    enabled=body=true;
    briefBody=false;
    attackType=2;
    tipZ=0;
}
static void sample(int phase,float x) {
    ++wwhd_t60_step_counter;
    wwhd_t60_first=phase==1;
    wwhd_t60_tick30=phase==2;
    if (phase==1) store<u32>(0x101FF558,t60_step_counter());
    tipX=x;
    p->calc();
    assert(t60::dt()==.5f && scratch==0x140000);
}
int main() {
    SetErrorMode(3);
    assert(VirtualAlloc(PPC_MEM_BASE,0x200000,0x3000,4)==PPC_MEM_BASE);
    assert(VirtualAlloc(PPC_MEM_BASE+0x101f0000,0x10000,0x3000,4)==PPC_MEM_BASE+0x101f0000);
#ifdef TREE
    assert(VirtualAlloc(PPC_MEM_BASE+0x104a0000,0x20000,0x3000,4)==PPC_MEM_BASE+0x104a0000);
    at<TreeTrig>(0x104a44f8)->mCos=1;
    for (bool sustained : {false,true}) {
        start(); enabled=false; briefBody=true;
        auto* b=at<TreeActorView>(bodyEA);
        b->mName=TreeProcess_Player; b->mSpeedF=5;
        b->__vtbl=at<TreeActorVtable>(bodyEA+0x500);
        treeResponses=0;
        sample(1,6);
        assert(treeResponses==1 && plant.mAnimIdx>=8 && !cut());
        body=sustained;
        sample(2,6);
        assert(treeResponses==1 && moves==sustained);
        body=true;
        sample(1,6);
        assert(treeResponses==2);
    }
#endif
    for(int phase : {1,2}) for(float z : {0.f,2.f,2.125f}) {
        start();
        tipZ=z;
        for(int i=1;i<=8;++i) {
            sample(2-i%2,(i-phase)*6.f);
            bool hit=z<=2 && i>=phase;
            assert(cut()==hit && sounds==hit && moves==i/2);
            if (!hit) continue;
            // Gravity is applied before travel. These binary fractions
            // are exact throughout the uncapped portion under test.
            float t=(i-phase+1)*.5f;
            auto& a=p->mAnm[8];
#ifdef TREE
            assert(shocks==1 && !particles);
            assert(a.mTopOffsetY==12*t-t*(t+1) && a.mFallSpeedY==12-2*t && a.mTopOffsetZ==-2*t);
#else
            assert(particles==1 && a.mCountdown==20-int(t));
            assert(a.mPosOffsetY==18*t-1.5f*t*(t+1) && a.mVelY==18-3*t && a.mPosOffsetZ==2.5f*t);
#endif
        }
    }
    start();
    enabled=false;
    sample(1,0); sample(2,6);
    assert(!sounds && !cut() && moves==1);
    enabled=true;
    sample(1,0); sample(2,0);
    assert(sounds==1 && cut() && moves==2);
    hybrid=0;
    start();
    body=false;
    sample(1,0); sample(2,6);
    assert(polls==1 && !sounds && !cut());
    sample(1,6); sample(2,0);
    assert(polls==2 && sounds==1 && cut());
    // Stock, True 120 and single-step Hybrid fallback keep the closing
    // poll and spend the original first fall increment.
    for (unsigned steps : {1u,4u,1u}) {
        start();
        body=false;
        wwhd_t60_steps=steps;
        wwhd_t60_dt=1.f/steps;
        for (unsigned i=1;i<=steps;++i) {
            ++wwhd_t60_step_counter;
            wwhd_t60_first=i==1;
            wwhd_t60_tick30=i==steps;
            tipX=0;
            p->calc();
            assert(polls==(i==steps) && sounds==(i==steps) && cut()==(i==steps));
        }
#ifdef TREE
        assert(p->mAnm[8].mTopOffsetY==10);
#else
        assert(p->mAnm[8].mPosOffsetY==15 && p->mAnm[8].mCountdown==19);
#endif
        if (steps==4) hybrid=1;
    }
    wwhd_t60_steps=2;
    wwhd_t60_dt=.5f;
    hybrid=1;
#ifdef TREE
    start();
    plant.mState=TreeState_Active|TreeState_NeedsGround;
    sample(1,0);
    assert(!polls && !cut());
    plant.mState=TreeState_Active;
    for(auto& slot:p->mAnm) slot.mState=1;
    sample(2,0);
    assert(!cut() && !shocks && !sounds);
    p->mAnm[8].mState=p->mAnm[9].mState=0;
    auto& other=p->mData[1];
    other.mState=TreeState_Active;
    other.mPos.x=6;
    p->mRoom[0].mStorage[1]=&other;
    p->mRoom[0].mCount=2;
    sample(1,0); sample(2,6);
    assert(cut() && other.mCut && sounds==1 && shocks==2);
    for(int i=1;i<=64;++i) sample(2-i%2,0);
    assert((plant.mState&TreeState_Fallen) && (other.mState&TreeState_Fallen));
    assert(sounds==1 && shocks==2 && particles==4);
    start();
    attackType=1<<21;
    sample(1,0); sample(2,6);
    assert(pushes==1 && !cut() && !shocks);
    std::puts("PASS tree attack, fall, smoke, shared sound, full pool, MOVE and legacy");
#else
    woodCases();
#endif
}
#ifdef WOOD
static void woodCases() {
    start(); enabled=false; briefBody=true;
    at<fopAc_ac_c>(bodyEA)->mProfName=fpcNm_PLAYER_e;
    sample(1,6);
    assert(plant.mAnimCooldown==20 && pushes==1 && !cut());
    body=false;
    sample(2,6);
    assert(pushes==1 && !moves);
    start();
    plant.mAnimCooldown=1;
    attackType=1<<21;
    sample(1,0);
    assert(plant.mAnimCooldown==1 && !pushes);
    sample(2,0);
    assert(plant.mAnimCooldown==20 && pushes==1);
    for(int phase : {1,2}) {
        start();
        attackType=1<<21;
        for(int i=0;i<=40;++i) {
            sample(i%2 ? 3-phase : phase,0);
            assert(!cut() && !sounds && !particles && pushes==1+(i==40));
            assert(plant.mAnimCooldown==20-(i%40)/2);
        }
        start();
        for(int i=8;i<72;++i) p->mAnm[i].mMode=Anm_c::Mode_PushInto;
        auto& other=p->mUnit[1];
        other.mFlags=Unit_c::STATE_ACTIVE;
        other.mAnmIdx=8;
        for(int i=0;i<40;++i) {
            sample(i%2 ? 3-phase : phase,0);
            assert(sounds==1 && particles==1 && !pushes);
            assert(other.mAnmIdx<8 && !(other.mFlags&Unit_c::STATE_CUT));
            assert(bool(plant.mFlags&Unit_c::STATE_CUT)==(i==39));
        }
        start();
        attackType=1<<21;
        sample(phase,0);
        attackType=2;
        sample(3-phase,0);
        assert(pushes==1 && sounds==1 && particles==1 && cut());
    }
    start();
    for(int i=8;i<72;++i) {
        p->mAnm[i].mMode=Anm_c::Mode_Cut;
        p->mAnm[i].mCountdown=8;
    }
    sample(1,0); sample(2,0);
    assert(!cut() && !sounds && !particles && moves==1);
    p->mAnm[9].mMode=Anm_c::Mode_Max;
    sample(1,0);
    assert(cut() && sounds==1 && particles==1 && plant.mAnmIdx==9);
    std::puts("PASS bush cuts, MOVE, cooldown, full pool, preemption, fall, countdown and legacy");
}
#endif
