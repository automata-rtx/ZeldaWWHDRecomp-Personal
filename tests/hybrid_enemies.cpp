// Enemy decision fixture. The generated include supplies the real actor code.
// Only inputs, memory, tuning, arithmetic primitives and engine calls live here.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <type_traits>
#include <unordered_map>
#include "true60.h"
#include "hybrid_checks.h"

using u32 = uint32_t;
using s8 = int8_t;
using u8 = uint8_t;
using s32 = int32_t;
using s16 = int16_t;
using u16 = uint16_t;
using f32 = float;
using BOOL = int;
template<class T> using be = T;
enum { BK_ACTION_STAND=1, BK_ACTION_STAND2=2 };
enum { FALSE, TRUE, ACTION_JYUNKAI, BK_ACTION_FIGHT_RUN=4, ACTION_FIGHT_RUN=4, ACTION_FIGHT = 5,
       ACTION_B_NIGE, BK_ACTION_B_NIGE, ACTION_NAGE, dRes_INDEX_BK_BCK_BK_BIKKURI_e,
       JA_SE_CV_BK_FOUND_LINK, JA_SE_CV_MO_FIND_ENEMY, dRes_INDEX_TN_BCK_AKIDUKU1_e };
namespace J3DFrameCtrl { enum { EMode_NONE }; }
float wwhd_t60_dt;
u32 wwhd_t60_tick30, wwhd_t60_steps, wwhd_t60_first, wwhd_t60_stepk, wwhd_t60_step_counter;
unsigned hybrid = 1, frame;
extern "C" unsigned wwhd_fork_hybrid() { return hybrid; }
static std::unordered_map<u32,u32> latches;
extern "C" void wwhd_t60_latch_set(u32 address,u32 tag) { latches[address] = tag; }
extern "C" int wwhd_t60_latch_pending(u32 address,u32 tag) {
    auto i = latches.find(address);
    if (i == latches.end()) return 0;
    if (i->second == tag) return 1;
    latches.erase(i);
    return 0;
}
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr,"%s:%d step %u: %s\n",__FILE__,__LINE__,t60_step_counter(),#x); std::exit(1); } } while (0)

struct cXyz {
    float x{}, y{}, z{};
    cXyz get() const { return *this; }
    void copy(const cXyz& v) { *this=v; }
};
using Vec3f = cXyz;
struct fopAc_ac_c {
    u32 mBsPcId = 42;
    u8 mCutType{};
    u32 mFlags{};
    cXyz speed;
    float speedF{}, grabWear{};
    struct { cXyz pos; struct { s16 y{}; } angle; } current{};
};
fopAc_ac_c linkActor;
static constexpr u32 kT60PauseTimer=0x101EACB6;
static s8 currentStop,projectedStop;
static bool sceneFirst=true;
static bool t60_scene_first() { return sceneFirst; }
static s8 t60_pause_timer_this_frame() { return projectedStop; }
namespace gabi {
template<class T> T load(u32 addr) { CHECK(addr==kT60PauseTimer); return T(currentStop); }
template<class T> struct Local {
    T v{};
    T* operator->() { return &v; }
    T& operator*() { return v; }
    T* get() { return &v; }
    operator T*() { return &v; }
};
u32 ea(const void* p) { return u32(uintptr_t(p)); }
template<class T> T* at(u32 a) {
    if constexpr (std::is_same_v<T,cXyz>) {
        CHECK(a == ea(&linkActor) + 0x314);
        return &linkActor.current.pos;
    } else {
        CHECK(a == ea(&linkActor));
        return reinterpret_cast<T*>(&linkActor);
    }
}
float fmadds(float x,float y,float z) { return std::fma(x,y,z); }
float fsubs_ppc(float x,float y) { return x-y; }
}
#include "d/actor/d_a_bk_hybrid.h"
uint32_t wwhd_fork_hit_stop_steps;

struct Reaction {
    cXyz mHitVec;
    float mPushback{};
    s16 mAction = BK_ACTION_FIGHT_RUN, mMode = 3;
    int mPlayerInView{};
    fopAc_ac_c* mpLookTarget{};
};
enum { ACTION_OSHI=7, ACTION_DEFENCE=10 };
struct tn_class : fopAc_ac_c {
    bool mHeadSph{}, mTgCyl{}, mDefenceSph{};
    Reaction mDamageReaction;
    s16 mNoDamageTimer{}, mNoGuardTimer{};
    u32 mFrameCount=1;
    s8 mRemainingEquipmentPieces{};
    float mPlayerDistance{}, mPlayerHeightDistance{};
    s16 mTargetAngle{}, mMoveTargetTimer{}, mCountDownTimers[5]{0,100};
    int mHasWepon = 1, mWeponSearchGaveUp{}, mRangeOrFrozenAnim=255;
    cXyz mMoveTargetPos;
};
struct bk_class : fopAc_ac_c {
    int health=8, mRecentHitTimer{}, mNoHitTimer{};
    struct { s16 y{}; } shape_angle;
    bool mHasShield=true;
    cXyz mShieldPos, mDefenceSphPos;
    struct Sphere {
        enum : unsigned { kHit=1, dCcG_TgRPrm_HitNoActor_e=1 };
        struct { unsigned mRPrm{}; } mObjTg;
        struct {
            unsigned mApid{},mRPrm{};
            bool deleted{};
            unsigned GetAc() {
                if (deleted) mApid=0xffffffffu;
                return mApid!=0xffffffffu;
            }
        } mGObjTg;
        int reads{};
        void contact(unsigned id) {
            reads=0;
            mObjTg.mRPrm=id!=0;
            mGObjTg={id,0,false};
        }
        bool ChkTgHit() { ++reads; return validated(); }
#define ChkTgHit validated
#include "target.inc"
#undef ChkTgHit
        void* GetTgHitObj() { return this; }
        cXyz* GetTgHitPosP() { return &mSph.mCenter; }
        struct { cXyz mCenter; } mSph;
        float radius{};
        void SetC(cXyz* p) { mSph.mCenter=*p; }
        void SetR(float r) { radius=r; }
    } mDefenceSph, mHeadSph, mTgCyl;
    struct : Reaction { cXyz mJntPos[21]; } dr;
    struct { cXyz position; } attention_info;
    struct { cXyz pos; } home;
    int mJumpStep{}, mJumpMove{}, mHoldWeapon=1, mOshiCount{};
    float mPlayerDistance{};
    s16 mTimers[5]{}, mSideStepTimer{}, mHeadAngleY{}, mTargetAngleY{};
    int mType{}, mSightRangePrm=255;
    cXyz eyePos;
};
struct mo2_class {
    fopAc_ac_c actor;
    unsigned mBsPcId=42;
    struct { s16 y{}; } shape_angle;
    int health=8,mNoHitTimer{},mOshiCount{},mBtCounter{},mBtWindowTimer{},mDemoCamMode{};
    bk_class::Sphere mDefenseSph,mHeadSph,mTgCyl;
    cXyz mSpearShaftPos,mDefenseSphPos;
    Reaction mDamageReaction;
    float mTargetDist{}, mTargetDistY{};
    s16 mTimers[5]{}, mSideStepTimer{}, mTargetAngleY{}, mSoundTargetTimer{};
    int mbHasInnateWeapon=1, mWeaponSearchGaveUp{}, mMode{};
    cXyz mSoundTargetPos;
};
struct { float mAttackRange=250, mFightRange=400, mAttackChance=75, mFightStepSpeed=0, mNoticeRange=1000; int mAttackCheckDelay=30; } l_tnHIO;
struct { float mAttackDist=375, mFightDist=575, mAttackChance=80, mSearchDist=1250; int mAttackCheckWait=15, mViewAngle=12740; } moveHIO;
struct {
    float mAttackDist=400, mFightDist=240, mAttackChance=50, mNoticeDist=1000;
    int mAttackChanceWait=35, mViewAngle=0x6590, mViewHeight=300;
    float mViewBoxHalfX=500, mViewBoxHalfY=300, mViewBoxBack=-125, mViewBoxFront=500;
} boko;
auto& l_bkHIO() { return boko; }
u32 bk_t60_frame_tag() { return frame; }
float tn_sqrtf(float x) { return std::sqrt(x); }
float std_sqrtf(float x) { return std::sqrt(x); }
s16 cM_atan2s(float x,float z) { return s16(std::atan2(x,z)*32768/3.141592653589793); }
void cXyz_mi(cXyz* a,cXyz* d,cXyz* b) { *d = {a->x-b->x,a->y-b->y,a->z-b->z}; }
float PSVECSquareMag(cXyz* v) { return v->x*v->x+v->y*v->y+v->z*v->z; }
namespace tn_abi { void subtractPosition(cXyz* a,cXyz* d,cXyz* b) { cXyz_mi(a,d,b); } }
void cLib_addCalc2(float* speed,float goal,float,float) { CHECK(*speed == goal); }
bool tn_combatDefensiveReaction(tn_class*,fopAc_ac_c*,float,float) { CHECK(false); }
void tn_combatObstacles(tn_class*) { CHECK(false); }
fopAc_ac_c* dComIfGp_getPlayer(int) { return &linkActor; }
bool blocked, charge;
int views, rolls;
float draw;
int search_sp() { return 0; }
float daPy_getGrabWearTimer(fopAc_ac_c* player) { return player->grabWear; }
struct dBgS_LinChk_l { cXyz from, to; };
void dBgS_LinChk_ct(dBgS_LinChk_l*) {}
void dBgS_LinChk_dt(dBgS_LinChk_l*) {}
void dBgS_LinChk_Set_l(dBgS_LinChk_l* line,cXyz* from,cXyz* to,bk_class* owner) {
    CHECK(owner->dr.mpLookTarget==&linkActor);
    *line={*from,*to};
}
// Vertical rectangle perpendicular to z. All test coordinates are dyadic.
double wallZ=200, wallLeft=-100, wallRight=100;
dBgS_LinChk_l ray;
bool LineCross(dBgS_LinChk_l* line) {
    ++views;
    ray=*line;
    const auto [a,b]=ray;
    CHECK(a.z<wallZ && b.z>wallZ);
    const double t=(wallZ-a.z)/(b.z-a.z);
    const double x=a.x+t*(b.x-a.x), y=a.y+t*(b.y-a.y);
    return blocked && x>=wallLeft && x<=wallRight && y>=0 && y<=300;
}
int REG0_S(int) { return 0; }
float REG0_F_(int) { return 0; }
int ground_4_check(bk_class*,int,int,float) { CHECK(false); }
int calc_mtx() { return 0; }
void cMtx_YrotS(int,int angle) { CHECK(!angle); }
void MtxPosition(cXyz* from,cXyz* to) { *to=*from; }
float REG_F(int,int) { return 0; }
bool tn_checkCutCharge(fopAc_ac_c*) { return charge; }
void path_check(tn_class*) {}
void wait_set(tn_class*) {}
int paths;
void path_check(bk_class* a,int mode) { CHECK(!mode && !a->dr.mAction && !a->dr.mMode); ++paths; }
void to_jyunkai(mo2_class* a,int) { a->mDamageReaction.mAction=ACTION_JYUNKAI; a->mDamageReaction.mMode=0; }
float cM_rndF(float n) { CHECK(n==100 && t60::tick30()); ++rolls; return draw; }
int sounds, animations, moveJailMode;
namespace mo2Move { struct Sound { cXyz field_0x0; }; }
u8* dKy_Sound_get() { CHECK(false); }
int REG_S(int,int) { return 0; }
int get_view_H(tn_class*) { return 23000; }
bool daTn_checkNearbyBomb(tn_class*) { CHECK(t60::tick30()); return false; }
bool daBk_bomb_view_check(bk_class*) { CHECK(t60::tick30()); return false; }
void tn_playBombReactionSound(tn_class*,int n) { CHECK(t60::tick30() && (n==0x4885 || n==0x488a)); ++sounds; }
void fopAcM_monsSeStart_mv(bk_class*,int,int) { CHECK(t60::tick30()); ++sounds; }
void fopAcM_monsSeStart(fopAc_ac_c*,int,int) { CHECK(t60::tick30()); ++sounds; }
template<class A> void anm_init(A*,int,float,int,float,int) { CHECK(t60::tick30()); ++animations; }
template<class A> bool visible(A* a,cXyz* at,s16 angle,int limit) {
    CHECK(at==&linkActor.current.pos);
    ++views;
    a->mDamageReaction.mPlayerInView=!blocked && std::abs(angle)<limit;
    return a->mDamageReaction.mPlayerInView;
}
bool daTn_player_view_check(tn_class* a,cXyz* at,s16 angle,int limit) { return visible(a,at,angle,limit); }
bool daMo2_player_view_check(mo2_class* a,cXyz* at,s16 angle,int limit) { return visible(a,at,angle,limit); }

using TnPlayer=fopAc_ac_c;
using TnAttention=fopAc_ac_c;
static u32 lockTarget;
static void* dComIfGp_get() { return reinterpret_cast<void*>(uintptr_t(&linkActor)-0x5804); }
static bool daTn_player_way_check(tn_class*) { return true; }
static float REG0_F(int) { return 0; }
namespace tn_abi {
bool checkTargetHit(void* p) { return *static_cast<bool*>(p); }
u32 getTargetHitObject(void* p) { return checkTargetHit(p) ? 1 : 0; }
bool attentionLockon(u8*) { return true; }
u32 attentionActionTarget(u8*,int) { return lockTarget; }
}
static bk_class::Sphere* registered;
struct Damage {
    u32 hitObject{}, hitPosition{}, mpObj{}, pParticlePos{},mpActor{};
    int mDamage{},mResultingAttackType{},mPlCutBit{},mHitSoundId{},mbDead{};
};
using dCcD_GObjInf = bk_class::Sphere;
struct MoDamage { dCcD_GObjInf* mpObj{}; cXyz* pParticlePos{}; int mDamage{},mResultingAttackType{},mpActor{}; };
static int power=1,guardSounds,damages;
static unsigned damagedBy, swordHead;
static int headPower;
template<class D> void at_power_check(gabi::Local<D>& info) {
    info->mDamage=power;
    if constexpr (std::is_same_v<D,Damage>) {
        if (swordHead && info->mpObj==swordHead) {
            info->mDamage=headPower;
            info->mPlCutBit=8;
            info->mHitSoundId=2;
            info->mbDead=1;
        }
    }
}
template<class A,class D> int cc_at_check(A* actor,gabi::Local<D>& info) {
    ++damages;
    unsigned addr;
    if constexpr (std::is_same_v<D,Damage>) addr=info->mpObj;
    else addr=gabi::ea(info->mpObj);
    auto* body=addr==gabi::ea(&actor->mHeadSph)?&actor->mHeadSph:&actor->mTgCyl;
    CHECK(gabi::ea(body)==addr);
    if constexpr (std::is_same_v<D,Damage>) {
        CHECK(info->pParticlePos==gabi::ea(body->GetTgHitPosP()));
        if (swordHead && addr!=swordHead)
            CHECK(!info->mPlCutBit && !info->mHitSoundId && !info->mbDead);
    }
    damagedBy=body->mGObjTg.mApid;
    actor->health-=info->mDamage;
    return 1;
}
template<class A> void def_se_set(A*,void*,int) { ++guardSounds; }
static bool heldDispatch;
bool mo2_t60_ai_held(mo2_class*) { return heldDispatch; }
void dComIfG_Ccsp_Set(bk_class::Sphere* p) { registered=p; }
#include "decisions.inc"
void sense(tn_class* a) { tn_updateMovementTarget(a,&linkActor); }
Reaction& state(tn_class& a) { return a.mDamageReaction; }
Reaction& state(mo2_class& a) { return a.mDamageReaction; }
Reaction& state(bk_class& a) { return a.dr; }
s16& timer(tn_class& a) { return a.mCountDownTimers[3]; }
s16& timer(mo2_class& a) { return a.mTimers[4]; }
s16& timer(bk_class& a) { return a.mTimers[4]; }
float distance(tn_class& a) { return a.mPlayerDistance; }
float distance(mo2_class& a) { return a.mTargetDist; }
float distance(bk_class& a) { return a.mPlayerDistance; }

template<class F> void tick(F fn, unsigned steps=2) {
    ++frame;
    wwhd_t60_steps=steps;
    for (unsigned i=1;i<=steps;++i) {
        wwhd_t60_stepk=i;
        wwhd_t60_first=i==1;
        wwhd_t60_tick30=i==steps;
        t60_set_dt(t60_step_dt());
        fn(i);
        finishPhysicalStep();
    }
}

template<class Enemy> void combat(float radius,int delay,float chance) {
    // Tangent pass at 12 units per original tick. Squared doubles give
    // exactly one valid sample. Offset 1/64 exceeds 500 float ulps here.
    for (int phase : {1,2}) for (float bias : {-.015625f,0.f,.015625f}) {
        Enemy a;
        rolls=0; draw=chance-1;
        tick([&](int i) {
            const double x=6*(i-phase), z=radius+62.5+bias;
            const bool hit=x*x+z*z < (radius+62.5)*(radius+62.5);
            CHECK(hit==(i==phase && bias<0));
            linkActor.current.pos={float(x),0,float(z)};
            count(&a); sense(&a);
            CHECK((distance(a)<radius+62.5)==hit);
            fight(&a);
            const bool commit=i==2 && bias<0;
            CHECK(rolls==int(commit) && timer(a)==(commit ? delay : 0));
            CHECK(state(a).mAction==(commit ? ACTION_FIGHT : BK_ACTION_FIGHT_RUN));
            CHECK(state(a).mMode==(commit ? 0 : 3));
        });
    }
    for (bool leave : {false,true}) {
        Enemy a;
        rolls=0; draw=chance;
        for (int n=0;n<=delay;++n) {
            tick([&](int i) {
                // On the expiry tick the midpoint is still inside cooldown.
                linkActor.current.pos={0,0,radius+(leave && n==delay && i==2 ? 64.f : 62.f)};
                count(&a); sense(&a); fight(&a);
                const bool due=n==delay && i==2 && !leave;
                CHECK(rolls==(n==0 && i==1 ? 0 : 1+int(due)));
                CHECK(timer(a)==(rolls==0 ? 0 : due ? delay : delay-n));
                CHECK(state(a).mMode==3);
            });
        }
        if (leave) {
            draw=chance-1;
            tick([&](int i) {
                linkActor.current.pos.z=radius+(i==1?62.f:64.f);
                count(&a); sense(&a); fight(&a);
            });
            CHECK(rolls==2 && timer(a)==delay && state(a).mAction==ACTION_FIGHT);
        }
    }
    // Last blocked half-step, then a real re-entry. A side-step count
    // reaching two is eligible only at the end of the tick. A Darknut
    // whose combat mode expired no longer reaches the range tail.
    {
        Enemy a;
        rolls=0; draw=0;
        if constexpr (std::is_same_v<Enemy,tn_class>) a.mCountDownTimers[1]=1;
        else a.mSideStepTimer=3;
        tick([&](int i) {
            linkActor.current.pos={0,0,radius+(i==1?62.f:64.f)};
            count(&a); sense(&a);
            if constexpr (std::is_same_v<Enemy,tn_class>) {
                if (i==2) { CHECK(state(a).mMode==2); return; }
            }
            fight(&a);
        });
        CHECK(!rolls && timer(a)==0);
        state(a).mMode=3;
        if constexpr (std::is_same_v<Enemy,tn_class>) a.mCountDownTimers[1]=20;
        tick([&](int i) {
            linkActor.current.pos.z=radius+(i==1?62.f:64.f);
            count(&a); sense(&a); fight(&a);
        });
        CHECK(rolls==1 && timer(a)==delay);
    }
    // A cancelled sample, changed process, mode, or skipped end must not replay.
    for (int cancel=0;cancel<5;++cancel) {
        Enemy a;
        rolls=0; draw=0;
        tick([&](int i) {
            linkActor.current.pos={0,0,radius+(i==1?62.f:64.f)};
            if (i==2) {
                if (cancel==0) ++linkActor.mBsPcId;
                if (cancel==1) state(a).mMode=4;
                if (cancel==2) return;
                if (cancel==3) timer(a)=3;
                if (cancel==4) {
                    if constexpr (std::is_same_v<Enemy,mo2_class>) ++a.actor.mBsPcId;
                    else ++a.mBsPcId;
                }
            }
            count(&a); sense(&a);
            if constexpr (std::is_same_v<Enemy,tn_class>) {
                if (cancel==1 && i==2) { tn_combatRangeTransition(&a,&linkActor); return; }
            }
            fight(&a);
        });
        state(a).mMode=3;
        tick([&](int i) { sense(&a); if (i==2) fight(&a); });
        CHECK(!rolls);
    }
    if constexpr (!std::is_same_v<Enemy,bk_class>) {
        Enemy a;
        rolls=0;
        tick([&](int i) {
            // The horizontal and vertical tests must pass simultaneously.
            linkActor.current.pos={0,i==1 ? 250.f : 249.f,radius+(i==1?62.f:64.f)};
            count(&a); sense(&a); fight(&a);
        });
        CHECK(!rolls);
        tick([&](int i) {
            linkActor.current.pos={0,i==1 ? 249.f : 250.f,radius+(i==1?62.f:64.f)};
            count(&a); sense(&a); fight(&a);
        });
        CHECK(rolls==1 && state(a).mAction==ACTION_FIGHT);
    }
    hybrid=0;
    for (int steps : {1,2,4}) {
        Enemy a;
        rolls=0;
        tick([&](int i) {
            linkActor.current.pos={0,0,radius+(i==1?62.f:64.f)};
            count(&a); sense(&a); fight(&a);
        },steps);
        CHECK(rolls==(steps==1));
    }
    hybrid=1;
}

template<class Enemy> void alert(float range) {
    for (int phase : {1,2}) for (bool wall : {false,true}) {
        Enemy a;
        state(a).mAction=ACTION_JYUNKAI;
        blocked=wall; sounds=views=0;
        tick([&](int i) {
            linkActor.current.pos={float(12*(i-phase)),0,range-.015625f};
            sense(&a); patrol(&a);
            const bool due=!wall && i==2;
            CHECK(views==int(i>=phase) && sounds==int(due));
            CHECK(state(a).mAction==(due ? ACTION_FIGHT_RUN : ACTION_JYUNKAI));
            CHECK(state(a).mMode==(due ? (std::is_same_v<Enemy,tn_class> ? -10 : 0) : 3));
        });
    }
}

template<class Enemy> void stand() {
    for (int phase : {1,2}) for (int delay : {0,1}) {
        Enemy a;
        auto& timers=[&]() -> auto& {
            if constexpr (std::is_same_v<Enemy,tn_class>) return a.mCountDownTimers;
            else return a.mTimers;
        }();
        state(a).mAction=0;
        timers[1]=0; timers[2]=delay;
        blocked=false; sounds=animations=0;
        tick([&](int i) {
            linkActor.current.pos={float(8*(i-phase)),0,499.984375f};
            count(&a); sense(&a); stand_sight(&a);
            const bool due=i==2 && (phase==2 || !delay);
            CHECK(animations==int(due) && sounds==int(due));
            CHECK(state(a).mMode==(due ? 20 : 3) && timers[1]==(due ? 30 : 0));
        });
    }
}

static void pursuitSight() {
    // Mode 5 strafe at 20 per frame. At half-step time h the simultaneous
    // ray halfway to Link crosses x=(10h +/- 6h)/2. It stays clear of x<=-5
    // (2h) or enters x>=10 at h=1.25 (8h). Link moves first, so the
    // actual checks cross at -3,-1 or 3,11. A stale eye gives -6 or 6.
    for (bool right : {true,false}) for (bool close : {false,true}) {
        const float dx=right ? 6.f : -6.f;
        wallZ=close ? 80 : 200; // close also runs the push-back sight check
        bk_class a;
        a.dr.mMode=5;
        a.dr.mPlayerInView=1;
        a.eyePos={0,125,0};
        a.mTimers[1]=16;
        a.mTimers[4]=9;
        blocked=true;
        wallLeft=right ? 10 : -100;
        wallRight=right ? 100 : -5;
        paths=views=rolls=0;
        tick([&](int i) {
            linkActor.current.pos={dx*i,0,float(2*wallZ)};
            bk_t60_calc_keep(&a);
            BkT60CalcPublish publish{&a};
            const auto before=bk_t60_ai_state(&a);
            count(&a);
            bk_t60_calc_restore(&a);
            CHECK(!bk_t60_ai_held(&a));
            sense(&a);
            fight(&a);
            pursuit(&a,before);
            bk_t60_ai_note(&a,before);
            const bool lost=right && i==2;
            CHECK(paths==int(lost) && a.dr.mAction==(lost ? 0 : BK_ACTION_FIGHT_RUN));
            CHECK(a.dr.mMode==(lost ? 0 : 5) && a.dr.mPlayerInView==!lost);
            CHECK(a.mOshiCount==int(close && !lost && i==2));
            CHECK(views==i+int(close && i==2));
            CHECK(ray.from.x==10*(i-1) && ray.from.y==125 && ray.from.z==0);
            CHECK(ray.to.x==dx*i && ray.to.y==75 && ray.to.z==2*wallZ);
            CHECK(a.mTimers[1]==15 && a.mTimers[4]==8 && !rolls);
            CHECK(a.eyePos.x==0 && linkActor.current.pos.y==0);
            // Model calculation after dispatch. Publication hides this
            // midpoint from other actors until the closing calculation.
            a.current.pos.x=a.eyePos.x=float(10*i);
            publish.calculated=true;
        });
        CHECK(a.eyePos.x==20);
    }
    // A narrow post blocks just one sample. Disengage immediately, hold
    // the new action through this pair and allow a fresh patrol sighting.
    wallZ=200; wallLeft=-1; wallRight=1;
    for (int phase : {1,2}) {
        bk_class a;
        a.eyePos={0,125,0};
        a.dr.mPlayerInView=1;
        a.mTimers[1]=12;
        paths=views=0;
        tick([&](int i) {
            linkActor.current.pos={float(8*(i-phase)),0,400};
            const auto before=bk_t60_ai_state(&a);
            count(&a);
            CHECK(bk_t60_ai_held(&a)==(i>phase));
            if (bk_t60_ai_held(&a)) bk_t60_sense(&a);
            else { sense(&a); pursuit(&a,before); }
            bk_t60_ai_note(&a,before);
            CHECK(paths==int(i>=phase) && views==(i>phase ? 1 : i));
            CHECK(a.dr.mAction==(i>=phase ? 0 : BK_ACTION_FIGHT_RUN));
            CHECK(a.dr.mPlayerInView==(i<phase) && a.mTimers[1]==11);
        });
        tick([&](int i) {
            linkActor.current.pos.x=float(8*(2+i-phase));
            CHECK(!bk_t60_ai_held(&a));
            count(&a); sense(&a); jyunkai_notice(&a,0);
            CHECK(a.dr.mAction==(i==2 ? BK_ACTION_FIGHT_RUN : 0));
            CHECK(a.dr.mPlayerInView==(i==2) && paths==1);
        });
    }
    blocked=false;
}

static void pursuitFreshness() {
    // Only a fresh midpoint can see the post. A replacement actor has
    // its own eye and must inherit neither the saved nor the published one.
    enum Source { Fresh, NoExecute, EarlyExit, Reused, OtherFrame, SkippedStep, Legacy };
    wallZ=200; wallLeft=3; wallRight=5;
    blocked=true;
    linkActor.current.pos={0,0,400};
    bk_class a;
    for (auto source : {Fresh,NoExecute,EarlyExit,Reused,OtherFrame,SkippedStep,Legacy}) {
        a.dr.mAction=BK_ACTION_FIGHT_RUN;
        a.dr.mMode=3;
        a.dr.mPlayerInView=1;
        a.mPlayerDistance=400;
        a.eyePos={-8,125,0};
        paths=views=0;
        hybrid=source!=Legacy;
        tick([&](int i) {
            if (i==1) {
                if (source==NoExecute) return;
                bk_t60_calc_keep(&a);
                BkT60CalcPublish publish{&a};
                sense(&a);
                a.eyePos={8,130,0};
                publish.calculated=source!=EarlyExit;
                return;
            }
            CHECK(a.eyePos.x==-8);
            if (source==Reused) { ++a.mBsPcId; a.eyePos.x=-12; }
            if (source==OtherFrame) ++frame;
            if (source==SkippedStep) t60_step_counter_advance();
            bk_t60_calc_restore(&a);
            sense(&a);
            pursuit(&a,bk_t60_ai_state(&a));
            const float fallback=source==Reused ? -12.f : -8.f;
            CHECK(a.eyePos.x==fallback && a.eyePos.y==125);
            CHECK(views==1 && ray.from.x==(source==Fresh ? 8 : fallback));
            CHECK(ray.from.y==(source==Fresh ? 130 : 125));
            CHECK(paths==int(source==Fresh) && a.dr.mPlayerInView==(source!=Fresh));
        });
    }
    blocked=false;
    hybrid=1;
}

static void guardPursuit() {
    // Each guard returns to its post strictly beyond 1.5 times its
    // sight parameter in tens. No grace on either step, even in clear view.
    for (int type : {4,6,10}) for (int phase : {1,2}) {
        bk_class a;
        a.mType=type;
        a.mSightRangePrm=50;
        a.mTimers[1]=12;
        a.dr.mPlayerInView=1;
        tick([&](int i) {
            const auto before=bk_t60_ai_state(&a);
            a.current.pos.x=float(750+10*(i-phase+1));
            count(&a);
            guardHome(&a);
            bk_t60_ai_note(&a,before);
            const int stand=type==6 ? BK_ACTION_STAND2 : BK_ACTION_STAND;
            CHECK(a.dr.mAction==(i>=phase ? stand : BK_ACTION_FIGHT_RUN));
            CHECK(a.dr.mMode==(i>=phase ? 51 : 3));
            CHECK(a.mTimers[1]==(i>=phase ? 0 : 11) && a.mTimers[2]==(i>=phase ? 60 : 0));
        });
        for (int n=1;n<=60;++n) tick([&](int) {
            count(&a);
            CHECK(a.mTimers[2]==60-n);
        });
    }
}

// A sword hit requests a scene freeze starting with the next frame.
// Physical steps continue while actors skip execution. On thaw, the
// scene can run a single full step before resuming paired updates.
static void frozenProtection() {
    using namespace fork60::enemy;
    const unsigned start=fork60::hit_clock::stamp();
    hybrid=2; currentStop=1; finishPhysicalStep(); // display-only pass
    CHECK(fork60::hit_clock::stamp()==start);
    hybrid=0; finishPhysicalStep(); // legacy doesn't publish Hybrid freezes
    CHECK(fork60::hit_clock::stamp()==start+1);
    hybrid=1; currentStop=0;
    for (int phase : {1,2}) for (int freeze : {1,4}) for (int resume : {1,2}) {
        s16 immune=0,guard=0,stun=0;
        int elapsed=-1;
        auto actor=[&](int i) {
            if (elapsed>=0) elapsed+=wwhd_t60_steps==1 ? 2 : 1;
            for (auto* timer : {&immune,&guard,&stun}) countHit(15,*timer,i==1);
            auto window=HitWindow(15,immune,guard,stun);
            if (elapsed<0 && i==phase) {
                immune=4; guard=25; stun=10;
                elapsed=0;
            }
            window.finish();
            if (elapsed>=0) {
                // Independent elapsed gameplay time in 1/60 s units.
                CHECK(immune==std::max(0,4-elapsed/2));
                CHECK(guard==std::max(0,25-elapsed/2));
                CHECK(stun==std::max(0,10-elapsed/2));
            }
        };
        tick(actor);
        const unsigned stamp=fork60::hit_clock::stamp();
        sceneFirst=freeze==1;
        for (int f=0; f<freeze; ++f) tick([&](int i) {
            projectedStop=1;
            currentStop=sceneFirst || i==2 || f>0;
            CHECK(immune==4 && guard==25 && stun==10);
        }, f==0 ? 2 : 1);
        CHECK(fork60::hit_clock::stamp()==stamp);
        currentStop=projectedStop=0;
        sceneFirst=true;
        tick(actor,resume);
        for (int f=0; f<26; ++f) tick(actor);
        CHECK(lateHits.empty());
    }
}

static void protection() {
    using namespace fork60::enemy;
    for (int phase : {1,2}) {
        s16 immune=0,guard=0,stun=0;
        int elapsed=-1;
        for (int f=0;f<27;++f) tick([&](int i) {
            countHit(15,immune,i==1);
            countHit(15,guard,i==1);
            countHit(15,stun,i==1);
            auto window=HitWindow(15,immune,guard,stun);
            if (!f && i==phase) {
                immune=4; guard=25; stun=10;
                elapsed=0;
            }
            window.finish();
            if (elapsed>=0) {
                // Independent elapsed-time deadlines. No shortened last half.
                CHECK((immune>0)==(elapsed<8));
                CHECK((guard>0)==(elapsed<50));
                CHECK((stun>0)==(elapsed<20));
                ++elapsed;
            }
        });
    }
    for (int cancel : {0,1,2,3}) {
        s16 timer=0,guard=0,stun=0;
        tick([&](int i) {
            if (i!=2) return;
            auto window=HitWindow(15,timer,guard,stun);
            timer=4;window.finish();
        });
        if (cancel==0) timer=6; // scripted replacement
        if (cancel==1) t60_step_counter_advance(); // skipped dispatch
        if (cancel==2) hybrid=0;
        tick([&](int i) {
            countHit(cancel==3?16:15,timer,i==1);
            CHECK(timer==(cancel==0?5:3));
        });
        hybrid=1;
    }
    CHECK(lateHits.empty());
}

static void dodgeWindow() {
    for (int control : {0,1,2,3}) {
        tn_class a;
        a.mRemainingEquipmentPieces=control==1 ? 1 : 0;
        lockTarget=control==2 ? 0 : gabi::ea(&a);
        linkActor.mCutType=2;
        const int steps=control==3 ? 1 : 2;
        const bool jump=control==0 || control==3;
        tick([&](int i) {
            dodgeCount(&a);
            CHECK(dodge(&a)==(jump && i==steps));
        },steps);
        CHECK(a.mNoDamageTimer==(jump ? 10 : 0));
        if (!jump) continue;
        CHECK(a.mDamageReaction.mMode==-20);
        for (int n=0;n<11;++n) tick([&](int i) {
            dodgeCount(&a);
            const int elapsed=n*steps+i;
            const bool vulnerable=elapsed>=10*steps;
            hybridCheck("dodge-immunity", (exposed(&a)==0)==vulnerable &&
                a.mNoDamageTimer==std::max(0,10-elapsed/steps),
                "elapsed=%d/%d timer=%d body y=%.1f",elapsed,steps,a.mNoDamageTimer,exposed(&a));
        },steps);
    }
    // Deliver a single independent short crossing, then run the real
    // prepareDamage reader on the next execute. No active defence sphere.
    for (int strike : {19,20,21}) {
        tn_class a;
        lockTarget=gabi::ea(&a);
        tick([&](int i) { CHECK(dodge(&a)==(i==2)); });
        int hits=0;
        for (int n=0;n<12;++n) tick([&](int i) {
            dodgeCount(&a);
            hits+=readBody(&a).hitPart==2;
            a.mTgCyl=(2*n+i==strike && exposed(&a)==0);
        });
        hybridCheck("dodge-immunity",hits==int(strike>=20),"strike=%d/2 accepted=%d",strike,hits);
    }
    linkActor.mCutType=0;
}

static void shieldWindow() {
    // Native order: defence copies the previous calc after damage_check.
    // The next registration therefore uses the joint two ticks behind.
    // Quadratic travel makes a linear average of endpoints detectably wrong.
    for (int sign : {-1,1}) for (int steps : {1,2}) {
        bk_class a;
        a.dr.mAction=10; a.dr.mMode=1;
        auto joint=[&](int half) { return float(sign*half*half); };
        a.mShieldPos.x=joint(0);
        a.mDefenceSphPos.x=joint(-2);
        for (int n=0;n<5;++n) tick([&](int i) {
            // Read the preceding Move, including the close-to-midpoint handoff.
            int half=n*2+2*i/steps-2/steps;
            const float center=a.mDefenceSph.mSph.mCenter.x;
            const float radius=a.mDefenceSph.radius;
            bk_t60_calc_keep(&a);
            bk_t60_calc_restore(&a);
            shield(&a);
            defend(&a);
            a.mShieldPos.x=joint(half+2/steps);
            bk_t60_calc_publish(&a,true);
            CHECK(registered==&a.mDefenceSph && registered->radius==60);
            if (half<=4) return;
            const float want=joint(half-4);
            for (float distance : {79.75f,80.25f}) {
                // Radius 20 normal cut against radius 60 shield, either edge.
                for (int side : {-1,1}) {
                    const float blade=want+side*distance;
                    const bool block=std::abs(center-blade)<radius+20;
                    // Also inject a weak body hit. Sample the
                    // real block and damage gates with a one-point attack.
                    bk_class victim=a;
                    victim.mDefenceSph.contact(block?81:0);
                    victim.mTgCyl.contact(81);
                    latches.erase(gabi::ea(&victim.mDefenceSph));
                    readGuard(&victim);
                    hybridCheck("shield-pose",block==(distance<80) && center==want &&
                        victim.health==(distance<80 ? 8 : 7) &&
                        victim.dr.mPushback==(distance<80 ? -20 : 0),
                        "half=%d steps=%d center=%.1f want=%.1f block=%d",half,steps,center,want,block);
                }
            }
        },steps);
        // Drop the guard, then re-enter. Neither the hidden sentinel nor
        // a replacement actor may borrow a stored midpoint.
        tick([&](int) {
            bk_t60_calc_keep(&a); bk_t60_calc_restore(&a);
            shield(&a); bk_t60_calc_publish(&a,true);
            CHECK(registered->radius<0);
        },steps);
        tick([&](int) {
            bk_t60_calc_keep(&a); bk_t60_calc_restore(&a);
            shield(&a); defend(&a); bk_t60_calc_publish(&a,true);
            CHECK(registered->mSph.mCenter.y==-10000);
        },steps);
        ++a.mBsPcId;
        a.mDefenceSphPos={300,0,0};
        tick([&](int) {
            bk_t60_calc_keep(&a); bk_t60_calc_restore(&a);
            shield(&a); defend(&a); bk_t60_calc_publish(&a,true);
            CHECK(registered->mSph.mCenter.x==300);
        },steps);
    }
}

static auto& shieldOf(bk_class& a) { return a.mDefenceSph; }
static auto& shieldOf(mo2_class& a) { return a.mDefenseSph; }

template<class Enemy> static void guardDelivery() {
    enum { Arrow, Same, Both, Overlap, Simultaneous, Immune, Reentry, Reuse, Skip, Freeze, Unknown, Miss };
    constexpr unsigned sword=81, arrow=82;
    for (int phase : {1,2}) for (int test=Arrow;test<=Miss;++test) {
        Enemy a;
        a.mBsPcId=1000+frame;
        guardSounds=damages=damagedBy=0;
        int time=0;
        for (int f=0;f<3;++f) tick([&](int) {
            const int elapsed=++time-phase;
            const int when=test==Reentry?2:test==Simultaneous?0:1;
            if (elapsed==when) {
                if (test==Immune) a.mNoHitTimer=2;
                if (test==Reuse) ++a.mBsPcId;
                if (test==Skip || test==Freeze) t60_step_counter_advance();
                if (test==Freeze) ++wwhd_fork_hit_stop_steps;
            }
            shieldOf(a).contact(elapsed==0 || (elapsed==1 && test==Overlap)?sword:0);
            a.mHeadSph.contact(elapsed==1 && test==Both?sword:0);
            unsigned body=(test==Same || (test>=Reentry && test<=Freeze))?sword:arrow;
            if (test==Unknown) body=0xffffffffu;
            if (test==Miss) body=0;
            a.mTgCyl.contact(elapsed==when?body:0);
            readGuard(&a);
            CHECK(shieldOf(a).reads==1 && a.mHeadSph.reads<=1 && a.mTgCyl.reads<=1);
            const bool due=elapsed>=when && test!=Same && test!=Immune && test!=Freeze && test!=Unknown && test!=Miss;
            hybridCheck("guard-delivery",damages==int(due) && a.health==8-int(due) &&
                (!due || damagedBy==body) && guardSounds==int(elapsed>=0),
                "phase=%d case=%d elapsed=%d guards=%d damage=%d source=%u",phase,test,elapsed,guardSounds,damages,damagedBy);
        });
    }
    for (int strength : {1,4}) for (int phase : {1,2}) {
        Enemy a;
        a.mBsPcId=2000+frame;
        guardSounds=damages=0;
        power=strength;
        tick([&](int i) {
            shieldOf(a).contact(i==phase?sword:0);
            a.mTgCyl.contact(i==phase?sword:0);
            readGuard(&a);
        });
        CHECK(guardSounds==1 && damages==int(strength==4 && std::is_same_v<Enemy,bk_class>));
        power=1;
    }
    hybrid=0;
    Enemy legacy;
    guardSounds=damages=0;
    tick([&](int i) {
        shieldOf(legacy).contact(i==1?sword:0);
        legacy.mTgCyl.contact(i==2?arrow:0);
        readGuard(&legacy);
    });
    CHECK(guardSounds==1 && !damages);
    hybrid=1;
}

// The shield can retain its radius while defence expires and both body
// targets are restored. A weak sword on the head cannot eat the arrow.
static void simultaneousBoko() {
    for (int phase : {1,2}) for (int strength : {1,4})
    for (unsigned cylinder : {0u,81u,82u}) for (bool recent : {false,true}) {
        bk_class a;
        a.mBsPcId=5000+frame;
        a.mOshiCount=7;
        a.dr.mAction=recent?15:ACTION_FIGHT_RUN;
        a.mRecentHitTimer=recent?3:0;
        guardSounds=damages=damagedBy=0;
        swordHead=gabi::ea(&a.mHeadSph);
        headPower=strength;
        tick([&](int i) {
            a.mDefenceSph.contact(i==phase?81:0);
            a.mHeadSph.contact(i==phase?81:0);
            a.mTgCyl.contact(i==phase?cylinder:0);
            readGuard(&a);
            CHECK(a.mDefenceSph.reads==1 && a.mHeadSph.reads<=1 && a.mTgCyl.reads<=1);
            if (i==phase) CHECK(a.mTgCyl.reads==int(strength<4));
        });
        const unsigned winner=strength==4?81:(!recent && cylinder==82?82:0);
        CHECK(guardSounds==1 && a.dr.mPushback==-20 && !a.mOshiCount && a.mNoHitTimer==4);
        CHECK(damages==int(winner!=0) && damagedBy==winner && a.health==8-(winner?strength:0));
        swordHead=0;
    }
}

template<class Enemy> static void guardValidity() {
    for (int phase : {1,2}) for (int delay : {0,1}) for (bool noActor : {false,true}) {
        Enemy a;
        a.mBsPcId=6000+frame;
        guardSounds=damages=damagedBy=0;
        int time=0;
        for (int f=0;f<2;++f) tick([&](int) {
            const int elapsed=++time-phase;
            auto& shield=shieldOf(a);
            // Identical raw hit with no resolvable actor. Only the native
            // HitNoActor exception permits the block to enter history.
            shield.contact(elapsed==0?0xffffffffu:0);
            shield.mGObjTg.mRPrm=noActor;
            a.mHeadSph.contact(0);
            a.mTgCyl.contact(elapsed==delay?82:0);
            readGuard(&a);
            CHECK(shield.reads==1 && a.mTgCyl.reads<=1);
        });
        CHECK(guardSounds==int(noActor) && damages==int(!noActor));
        CHECK(a.health==(noActor?8:7) && damagedBy==(noActor?0:82));
    }
    for (int phase : {1,2}) {
        Enemy a;
        a.mBsPcId=7000+frame;
        guardSounds=damages=0;
        int time=0;
        for (int f=0;f<2;++f) tick([&](int) {
            const int elapsed=++time-phase;
            auto& shield=shieldOf(a);
            shield.contact(elapsed==0?81:0);
            shield.mGObjTg.deleted=true;
            a.mHeadSph.contact(0);
            a.mTgCyl.contact(elapsed==1?81:0);
            readGuard(&a);
            CHECK(shield.reads==1);
            if (elapsed==0) CHECK(shield.mGObjTg.mApid==0xffffffffu);
        });
        CHECK(!guardSounds && damages==1 && damagedBy==81);
    }
}

static void moblinGuard() {
    // A mode change selects the new radius after the damage read. The
    // preceding two samples still determine the registered shaft point.
    for (int phase : {1,2}) for (int from : {ACTION_DEFENCE,ACTION_OSHI}) {
        mo2_class a;
        a.mBsPcId=8000+frame;
        const int to=from==ACTION_DEFENCE?ACTION_OSHI:ACTION_DEFENCE;
        int t=0;
        for (int f=0;f<5;++f) tick([&](int) {
            ++t;
            a.mDamageReaction.mAction=t<4+phase?from:to;
            a.mSpearShaftPos.x=float(t*t);
            heldDispatch=t==6+phase;
            guardPose(&a);
            readGuard(&a);
            if (!heldDispatch) spear(&a);
            if (t>2) {
                const int sampled=t-2==6+phase?t-3:t-2;
                CHECK(registered->mSph.mCenter.x==sampled*sampled);
                CHECK(registered->radius==(a.mDamageReaction.mAction==ACTION_DEFENCE?62.5f:87.5f));
            }
            heldDispatch=false;
        });
    }
    for (int action : {ACTION_DEFENCE,ACTION_OSHI}) for (int dir : {-1,1})
    for (int steps : {1,2}) {
        mo2_class a;
        a.mBsPcId=3000+frame;
        a.mDamageReaction.mAction=action;
        auto joint=[&](int t) { return float(dir*t*t); };
        int half=0;
        for (int f=0;f<6;++f) tick([&](int) {
            half+=2/steps;
            a.mSpearShaftPos.x=joint(half); // calc precedes damage_check
            guardPose(&a); readGuard(&a); spear(&a);
            CHECK(registered==&a.mDefenseSph);
            if (half<=2) return;
            const float reach=(action==ACTION_DEFENCE?62.5f:87.5f)+20;
            const float want=joint(half-2), center=registered->mSph.mCenter.x;
            for (int side : {-1,1}) for (float offset : {-.25f,.25f}) {
                const float tip=want+side*(reach+offset);
                const bool hit=std::abs(tip-center)<registered->radius+20;
                mo2_class victim=a;
                victim.mBsPcId+=unsigned(half);
                victim.mDefenseSph.contact(hit?81:0);
                victim.mTgCyl.contact(81);
                readGuard(&victim);
                hybridCheck("spear-edge",center==want && hit==(offset<0) &&
                    victim.health==(offset<0?8:7) && victim.mDamageReaction.mPushback==(offset<0?-15:0),
                    "action=%d steps=%d half=%d center=%.1f expected=%.1f hit=%d hp=%d push=%.1f",
                    action,steps,half,center,want,hit,victim.health,victim.mDamageReaction.mPushback);
            }
        },steps);
        a.mDamageReaction.mAction=ACTION_FIGHT_RUN;
        tick([&](int) { guardPose(&a); readGuard(&a); CHECK(registered->radius<0); },steps);
        a.mDamageReaction.mAction=action;
        tick([&](int) {
            guardPose(&a); readGuard(&a); spear(&a);
            CHECK(registered->mSph.mCenter.y==-10000);
        },steps);
    }
    for (int test=0;test<5;++test) {
        mo2_class a;
        a.mBsPcId=4000+frame;
        a.mDamageReaction.mAction=ACTION_OSHI;
        tick([&](int i) {
            a.mDefenseSphPos.x=i*10;
            guardPose(&a);
        });
        if (test==0) ++a.mBsPcId;
        if (test==1) t60_step_counter_advance();
        if (test==2) a.mDemoCamMode=1;
        if (test==3) a.mbHasInnateWeapon=0;
        if (test==4) { t60_step_counter_advance(); ++wwhd_fork_hit_stop_steps; }
        a.mDefenseSphPos.x=30;
        tick([&](int i) {
            guardPose(&a);
            CHECK(registered->mSph.mCenter.x==(test==4 && i==1?20:30));
        });
    }
}

int main() {
    simultaneousBoko();
    guardValidity<bk_class>();
    guardValidity<mo2_class>();
    guardDelivery<bk_class>();
    guardDelivery<mo2_class>();
    moblinGuard();
    dodgeWindow();
    shieldWindow();
    protection();
    frozenProtection();
    combat<tn_class>(250,30,75);
    combat<bk_class>(240,35,50);
    combat<mo2_class>(375,15,80);
    alert<tn_class>(1000);
    alert<mo2_class>(1250);
    stand<tn_class>();
    stand<bk_class>();
    // A non-player move target can sit in the attack band. Link never
    // enters it, and the sound/move-target timer runs out on this pair.
    {
        mo2_class m;
        tn_class t;
        rolls=0;
        m.mSoundTargetTimer=t.mMoveTargetTimer=1;
        m.mSoundTargetPos.z=375; t.mMoveTargetPos.z=250;
        linkActor.current.pos={0,0,450};
        tick([&](int i) {
            if (i==2) { m.mSoundTargetPos.z=450; t.mMoveTargetPos.z=450; }
            count(&m); count(&t); sense(&m); sense(&t);
            fight(&m); fight(&t);
        });
        CHECK(!rolls);
    }
    for (int cancel : {0,1,2}) {
        tn_class a;
        rolls=0; draw=0;
        tick([&](int i) {
            linkActor.current.pos={0,0,i==1 || cancel ? 311.f : 313.f};
            count(&a);
            if (i==1) {
                sense(&a); fight(&a);
                CHECK(!rolls);
            } else {
                if (cancel==1) a.mDamageReaction.mAction=99;
                if (cancel==2) ++a.mBsPcId;
                tn_t60_sense_end(&a,&linkActor);
                for (int call=0;call<2;++call) tn_t60_tail_held(&a,&linkActor,1,10);
                CHECK(rolls==int(!cancel) && timer(a)==(cancel ? 0 : 30));
            }
        });
    }
    for (int phase : {1,2}) for (int miss=0;miss<4;++miss) {
        bk_class a;
        a.dr.mAction=0;
        a.mTimers[1]=7;
        a.mHeadAngleY=miss==3 ? 30000 : 0;
        blocked=miss==1; views=0;
        tick([&](int i) {
            linkActor.current.pos={float(8*(i-phase)),miss==2 ? 251.f : 250.f,999.984375f};
            sense(&a);
            CHECK((a.mPlayerDistance<1000)==(i==phase));
            jyunkai_notice(&a,0);
            CHECK(views==int(i>=phase));
            CHECK(a.dr.mPlayerInView==int(!miss && i==2 && phase==2));
            CHECK(a.dr.mAction==(!miss && i==2 ? BK_ACTION_FIGHT_RUN : 0));
            CHECK(a.mTimers[1]==(!miss && i==2 ? 0 : 7));
        });
    }
    pursuitSight();
    pursuitFreshness();
    guardPursuit();
    const int result=hybridResults();
    if (!result) std::puts("PASS enemy guards, damage delivery, sensing, pursuit, phase crossings, cooldown, hit stop and legacy gates");
    return result;
}
