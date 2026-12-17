// Execute the actor and its attack dispatch with synthetic engine services.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string_view>
#include <unordered_map>
#include "d/fork_hit_clock.h"
using s32 = int;
using u32 = unsigned;
using s16 = short;
using s8 = signed char;
using f32 = float;
using BOOL = int;
using u8 = unsigned char;
using u16 = unsigned short;
using f64 = double;
constexpr int FALSE = 0, TRUE = 1;
#define CHECK(e)                                                                                                  \
    do {                                                                                                          \
        if (!(e)) {                                                                                               \
            std::fprintf(stderr, "line %d: %s\n", __LINE__, #e);                                                  \
            std::exit(1);                                                                                         \
        }                                                                                                         \
    } while (0)
float wwhd_t60_dt = 1;
u32 wwhd_t60_tick30, wwhd_t60_steps = 2, wwhd_t60_first, wwhd_t60_stepk, wwhd_t60_step_counter,
                     wwhd_fork_hit_stop_steps;
unsigned modeValue = 1;
extern "C" unsigned wwhd_fork_hybrid() { return modeValue; }
std::unordered_map<unsigned, unsigned> tags;
extern "C" void wwhd_t60_latch_set(unsigned a, unsigned b) { tags[a] = b; }
extern "C" int wwhd_t60_latch_pending(unsigned a, unsigned b) {
    if (tags.contains(a) && tags[a] == b) return 1;
    tags.erase(a);
    return 0;
}
namespace gabi {
unsigned ea(const void* p) { return unsigned(uintptr_t(p)); }
unsigned contactID, contactStatus;
template <class T> T load(unsigned address) {
    CHECK(!contactStatus || address == contactStatus + 0x10);
    return contactID;
}
float fmadds(float x, float y, float z) { return std::fma(x, y, z); }
int ftoi(float x) { return int(x); }
template <class T> struct Local {
    T v{};
    T* operator->() { return &v; }
    operator T*() { return &v; }
};
} // namespace gabi
namespace t60c {
float step(float v) { return v * t60::dt(); }
bool first() { return t60::dt() == 1 || t60::first_step(); }
bool end() { return t60::dt() == 1 || t60::tick30(); }
int heldInt(int v, int, void*) { return v; }
bool held(bool v, int, void*) { return v; }
} // namespace t60c
struct cXyz {
    float x{}, y{}, z{};
    cXyz get() const { return *this; }
    void copy(cXyz v) { *this = v; }
    void set(float a, float b, float c) { *this = {a, b, c}; }
};
using Vec3f = cXyz;
struct fopAc_ac_c {
    struct {
        cXyz pos;
        struct {
            s16 x{}, y{};
        } angle;
    } current{}, old{}, home{};
    float speedF{};
    cXyz speed{}, eyePos{};
    struct {
        cXyz position;
        int flags;
    } attention_info{};
    struct {
        s16 x, y, z;
    } shape_angle{};
    cXyz scale{};
    int tevStr{}, model{};
    unsigned actor_status{};
    unsigned id = 42;
    int health = 1;
};
unsigned fopAcM_GetID(fopAc_ac_c* a) { return a->id; }
int REG0_S(int) { return 0; }
float REG0_F(int) { return 0; }
float REG_F(int, int) { return 0; }
#define REG8_F(i) REG_F(8, i)
float std_sqrtf(float x) { return std::sqrt(x); }
struct dCcD_Sph {
    struct {
        unsigned mSPrm = 1;
    } mObjCo;
    struct {
        cXyz center;
        float mRadius;
        void SetC(cXyz* p) { center = *p; }
    } mSph{};
    float radius{};
    int power{}, type{};
    bool tg{}, at{}, co{};
    void SetR(float r) { radius = mSph.mRadius = r; }
    void SetAtAtp(int n) { power = n; }
    void ClrAtHit() { at = false; }
    void OffCoSPrmBit(unsigned n) { mObjCo.mSPrm &= ~n; }
    void OnCoSPrmBit(unsigned n) { mObjCo.mSPrm |= n; }
    void OnAtSPrmBit(unsigned) {}
    bool ChkAtHit() { return at; }
    bool ChkTgHit() { return tg; }
    bool ChkCoHit() { return co; }
    void* GetTgHitObj() { return &type; }
    cXyz* GetTgHitPosP() { return &mSph.center; }
};
int submissions, corrections, animations, sounds, damage;
float floorHeight = -10000.f, wallX = 10000.f;
fopAc_ac_c* ac;
int attacks;
dCcD_Sph* bite;
void dComIfG_Ccsp_Set(dCcD_Sph* s) {
    if (!t60::tick30()) CHECK(!s->mObjCo.mSPrm);
    if (s == bite) ++attacks;
    ++submissions;
}
int dComIfG_Bgsp() { return 0; }
struct Ice {
    struct {
        void Init(int, int, void*) {}
    } mStts;
    struct {
        int mStts;
        void Set(int) {}
        void SetR(float) {}
        void SetH(float) {}
    } mCyl{};
    struct {
        void Set(...) {}
    } mBgAcch;
    struct {
        void SetWall(float, float) {}
    } mBgAcchCir;
    int mFreezeDuration{}, mLightShrinkTimer{}, mMode{1}, mFreezeTimer{};
    float mWallRadius = 30, mCylHeight = 30, mParticleScale = .5f, mYOffset = 10, mScaleY{}, mScaleXZ{},
          mBodyLiftY{};
    cXyz mSpeed;
};
struct J3DModel {
} model;
#include "j3d_animation_t60.h"
#include "m_Do/m_Do_ext_morf_snd_t60.h"
constexpr float l_frameEpsilon = .001f;
double J3DFrameCtrl_fmod(double x, double y) { return std::fmod(x,y); }
struct J3DFrameCtrl {
    enum { EMode_NONE, EMode_RESET, EMode_LOOP, EMode_REVERSE, EMode_LOOP_REVERSE };
    enum { STATE_STOP_E = 1, STATE_LOOP_E = 2 };
    float mFrame{}, mRate{1};
    s16 mStart{}, mEnd{30}, mLoop{};
    u8 mState{}, mAttribute{EMode_LOOP};
    void update();
};
#include "frame.inc"
struct Morph : J3DFrameCtrl {
    int plays{}, calcs{}, cues{};
    float evaluated{}, lastDt{};
    void setPlayMode(int attr) { mAttribute = attr; }
    void setPlaySpeed(float speed) { mRate = speed; }
    void play(cXyz*, int, int) {
        ++plays;
        update();
        if (morf_t60_animSoundStep()) ++cues;
    }
    J3DModel* getModel() { return &model; }
    void calc() {
        ++calcs;
        evaluated = mFrame;
        lastDt = t60::dt();
    }
} morph;
struct ki_class {
    enum {
        ACT_WAIT_MOVE_e = 0,
        ACT_FLY_MOVE_e = 1,
        ACT_FIRE_SET_MOVE_e = 2,
        ACT_ATTACK_MOVE_e = 3,
        ACT_ATTACK_MOVE_INDEX_e = 10,
        ACT_DAMAGE_MOVE_e = 20,
        ACT_FAIL_MOVE_e = 30
    };
    fopAc_ac_c actor;
    int mPathPoint{}, mPathDir = 1, mFireCallBack{};
    struct KiPath* ppd{};
    struct Emitter {
        void* p{};
        void* get() { return p; }
        operator void*() const { return p; }
        Emitter& operator=(void* v) { p = v; return *this; }
    } mFireEmitter;
    struct {
        cXyz m_cc_move;
        int mAtSpl{}, moves{};
        void Move() { ++moves; }
    } mStts;
    struct {
        bool wall{};
        bool ChkWallHit() { return wall; }
        void CrrPos(int) {
            ++corrections;
            auto& p = ac->current.pos;
            wall = p.x > wallX;
            if (wall) p.x = wallX;
            if (p.y < floorHeight) {
                p.y = floorHeight;
                ac->speed.y = 0;
            }
        }
    } mAcch;
    Ice mEnemyIce;
    Morph* mpMorf = &morph;
    int mParameters = 3, mKiPathIndex = 255, mAnmPause{}, mBtkAnm{}, mFallSpinDir{};
    s16 mHeadTargetAngleX{}, mHeadTargetAngleY{}, mHeadAngleX{}, mHeadAngleY{};
    float mMaxAttackMoveDist300 = 300;
    struct {
        int mFireDuration{}, mMode{};
    } mEnemyFire;
    int mFrameCounter{}, mAction = 3, mBehaviorType = 3, mCurrKiPathIndex{}, mTimers[4] = {90, 20, 0, 10};
    int mNoHitTimer{}, mVanish{}, mAppearSwitch{}, mDamageType{}, mBgCheckOn{}, mKnockbackAngleY{}, mRand2000{};
    float mPosMoveTarget = 30, mPosMoveMaxSpeed = 3, mTurnScale{}, mPosMoveDist{}, mKnockbackSpeed{};
    cXyz mPosMove{};
    dCcD_Sph mDamageSphere, mAtSph, mCoSph;
};
struct kiHIO_c {
    bool mDebugPause{}, mDebugNoDeath{}, mDebugReport{};
    int mAttackModeTimeMax = 800, mAttackModeTimeMin = 300, mAttackCheckTime = 30, mCrowdFightCount = 3,
        mJoinFightCount = 7;
    float mCircleMoveRate = 3, mReserveMoveSpeed = 7, mAttackChance = .2f, mCircleAngleRange = 60,
          mCircleDist = 175, mCircleHeight = 55;
    float mAttack1AnmSpeed = 2, mFly1AnmSpeed = 1, mAttackSpeed = 30, mCoSphRadius = 80, mFlyWanderRange = 500,
          mWallStunSpeed = 15, mKnockbackDecay = 7;
    float mFlySpeed = 30, mFly2AnmSpeed = 1.5, mHitKnockback = 65, mHitKnockbackSpl = 100;
} l_kiHIO;
unsigned ki_t60_state(const ki_class* k) {
    return unsigned(u8(k->mAction)) | (unsigned(u8(k->mBehaviorType)) << 8) |
           (unsigned(u8(k->mCurrKiPathIndex)) << 16) | (unsigned(u8(k->mVanish)) << 24);
}
void ki_t60_note(ki_class*, unsigned) {}
void anm_init(ki_class*, int, float, int, float, int) { ++animations; }
enum {
    dRes_INDEX_KI_BCK_FLY2_e,
    dRes_INDEX_KI_BAS_FLY2_e,
    JA_SE_CV_KI_DAMAGE,
    fpcNm_BGN_e,
    fpcNm_BGN2_e,
    fpcNm_BGN3_e
};
namespace KiAttackType {
enum { LIGHT_ARROW = 1, ICE_ARROW = 2, FIRE_ARROW = 4, FIRE = 8, WIND = 16 };
}
struct KiAttackInfo {
    unsigned mpObj;
    fopAc_ac_c* mpActor;
    cXyz* pParticlePos;
    int mResultingAttackType;
};
int fpcM_GetName(fopAc_ac_c*) { return -1; }
bool cCcD_Obj_ChkAtType(void* p, int mask) { return *static_cast<int*>(p) & mask; }
void enemy_fire_remove_x(void*) {}
fopAc_ac_c* cc_at_check(fopAc_ac_c* a, KiAttackInfo* info) {
    ++damage;
    --a->health;
    info->mResultingAttackType = 0;
    return nullptr;
}
int fopAcM_searchPlayerAngleY(fopAc_ac_c*) { return 123; }
int draws;
float cM_rndF(float range) {
    ++draws;
    return range * .125f;
}
void fopAcM_monsSeStart(fopAc_ac_c*, int, int) { ++sounds; }
constexpr double unit = 3.141592653589793 / 32768;
s16 cM_atan2s(float x, float z) { return s16(std::atan2(x, z) / unit); }
float cM_ssin(int a) { return std::sin(s16(a) * unit); }
float cM_scos(int a) { return std::cos(s16(a) * unit); }
void cLib_addCalcAngleS2(s16* v, s16 t, int scale, int cap) {
    int d = s16(t - *v);
    if (t60::dt() == .5f) {
        cap /= 2;
        float part = d * t60_ratio(1.f / scale, .5f);
        *v += std::clamp(int(part), -cap, cap);
    } else *v += std::clamp(d / scale, -cap, cap);
}
void cLib_addCalc2(float* v, float target, float scale, float cap) {
    *v += std::clamp((target - *v) * scale, -cap, cap);
}
int calc_mtx() { return 0; }
s16 yaw, pitch;
void cMtx_YrotS(int, s16 y) {
    yaw = y;
    pitch = 0;
}
void cMtx_XrotM(int, s16 x) { pitch = x; }
void MtxPosition(cXyz* p, cXyz* out) {
    out->set(p->z * cM_ssin(yaw) * cM_scos(pitch), -p->z * cM_ssin(pitch), p->z * cM_scos(yaw) * cM_scos(pitch));
}
fopAc_ac_c linkActor;
fopAc_ac_c* dComIfGp_getPlayer(int) { return &linkActor; }
void cLib_addCalc0(float*, float, float);
#include "d/actor/d_a_ki_hybrid.h"
#include "hybrid_keese_services.h"
#include "flight.inc"

using namespace fork60::keese;
static void phase(bool closing) {
    ++wwhd_t60_step_counter;
    wwhd_t60_tick30 = closing;
    wwhd_t60_first = !closing;
    wwhd_t60_dt = .5f;
}
static void openFlight(ki_class& k) {
    phase(false);
    ac = &k.actor;
    gabi::contactID = ac->id;
    gabi::contactStatus = gabi::ea(&k.mStts);
    CHECK(fork60::enemy::midpoint());
    CHECK(route(&k) != Route::Whole);
    t60_set_dt(1);
    ki_begin_flight(&k, route(&k));
    t60_set_dt(.5f);
}
static Flight* closeFlight(ki_class& k) {
    phase(true);
    auto* f = take(&k);
    CHECK(f);
    mark(gabi::ea(&k), f->id);
    CHECK(registered(gabi::ea(&k), k.actor.id));
    return f;
}
static void execute(ki_class& k, bool closing) {
    phase(closing);
    ac = &k.actor;
    gabi::contactID = ac->id;
    gabi::contactStatus = gabi::ea(&k.mStts);
    bite = &k.mAtSph;
    ac->old = ac->current;
    CHECK(daKi_Execute(&k));
    CHECK(t60::dt() == .5f);
}
static void animationAndRoutes(std::string_view fault) {
    ki_class k;
    linkActor = {};
    linkActor.current.pos.z = 1000;
    for (bool decision : {false,true}) {
        k = {};
        k.mDamageType = 128;
        k.mBehaviorType = decision ? 2 : 3;
        k.mTimers[2] = 1;
        k.actor.speedF = 30;
        morph = {};
        morph.mRate = 1.5f;
        morph.mFrame = 29;
        if (fault == "whole-animation") morph.mRate *= 2;
        materialFrame = 0;
        execute(k,false);
        CHECK(morph.evaluated == 29.75f && morph.calcs == 1 && morph.lastDt == .5f && !morph.cues);
        CHECK(materialFrame == .5f && modelPosition.z == (decision ? 0 : 15));
        execute(k,true);
        CHECK(morph.evaluated == .5f && morph.calcs == 2 && morph.lastDt == .5f && morph.cues == 1);
        CHECK(materialFrame == 1);
    }
    k = {};
    k.mAction = k.mParameters = 0;
    k.mBehaviorType = 2;
    k.mTimers[0] = 1;
    int se = sounds;
    execute(k,false);
    execute(k,true);
    CHECK(k.mBehaviorType == 3 && sounds == se+1 && k.mTimers[0] == 40);
    execute(k,false);
    execute(k,true);
    CHECK(k.mAnmPause);
    const int plays = morph.plays, calcs = morph.calcs;
    for (int n=0; n<39; ++n) {
        execute(k,false);
        execute(k,true);
    }
    CHECK(!k.mBehaviorType && !k.mTimers[0] && sounds == se+1);
    CHECK(morph.plays == plays && morph.calcs == calcs+78);
    k = {};
    k.mEnemyIce.mMode = 0;
    k.mAction = k.mParameters = 2;
    k.mDamageType = 128;
    k.mBehaviorType = 0;
    int rng = draws;
    execute(k,false);
    execute(k,true);
    CHECK(k.mEnemyIce.mMode == 1 && k.mBehaviorType == 1 && particles[0] == 1 && draws == rng+2);
    // The fixture draws 1/8 of each range. Launch v=100.75, gravity
    // follows displacement. Release tests v before the next arc.
    for (int n=1; n<=21; ++n) {
        const float v = 100.75f-8*n;
        CHECK(route(&k) == Route::Flame && k.actor.speed.y == v);
        for (float t : {.5f,1.f}) {
            execute(k,t == 1);
            const float elapsed = n+t;
            const float arcHeight = 100.75f*elapsed - 4*elapsed*(elapsed-1);
            if (fault == "linear-arc" && t == .5f) k.actor.current.pos.y -= 1;
            CHECK(k.actor.current.pos.y == arcHeight && k.actor.speed.y == v-8*t);
            CHECK(k.actor.current.pos.z == 36.25f*elapsed && k.actor.shape_angle.x == s16(int(0x1400*elapsed)));
        }
    }
    CHECK(route(&k) == Route::Whole && !removed);
    execute(k,false);
    execute(k,true);
    CHECK(removed == 1 && particles[1] == 1 && particles[2] == 1 && k.mAction == 10 && !k.mBehaviorType);
    k = {};
    k.mAction = k.mParameters = 2;
    k.mBehaviorType = 10;
    execute(k,false);
    execute(k,true);
    CHECK(k.mTimers[1] == 100 && k.actor.current.pos.y == 20);
    execute(k,false);
    CHECK(k.actor.current.pos.y == 30 && k.actor.speed.y == 12);
    execute(k,true);
    CHECK(k.actor.current.pos.y == 40 && k.actor.speed.y == 12 && k.mTimers[1] == 99);
    for (int arg : {0,6}) {
        KiPath path{};
        path.points[1].m_position.set(112.5f,112.5f,312.5f);
        path.points[1].mArg3 = arg;
        k = {};
        k.mEnemyIce.mMode = 0;
        k.mAction = k.mParameters = 1;
        k.mCurrKiPathIndex = 1;
        k.mKiPathIndex = 0;
        k.ppd = &path;
        k.mBehaviorType = 0;
        int gone = deletes;
        execute(k,false);
        execute(k,true);
        CHECK(k.mPathPoint == 1 && k.mPosMove.z == 200 && k.actor.current.pos.z == 2);
        execute(k,false);
        CHECK(deletes == gone);
        execute(k,true);
        CHECK(deletes == gone+(arg == 6) && !k.mBehaviorType);
    }
    for (int type : {1,2}) {
        k = {};
        k.mDamageSphere.tg = true;
        k.mDamageSphere.type = type;
        k.mStts.m_cc_move.x = 8;
        execute(k,false);
        CHECK(k.actor.current.pos.x == 4);
        execute(k,true);
        CHECK(k.actor.current.pos.x == 8 && !k.mFrameCounter);
    }
    for (int timer : {1,2}) {
        k = {};
        k.mAction = k.mParameters = 1;
        k.mBehaviorType = 1;
        k.mTimers[1] = timer;
        k.mPosMove.x = 500;
        k.mPosMoveDist = 1;
        k.mTurnScale = 3000;
        k.mPosMoveMaxSpeed = 2;
        int rolls = draws;
        execute(k,false);
        CHECK(draws == rolls && k.actor.current.angle.y == (timer == 1 ? 0 : 3000));
        execute(k,true);
        CHECK(draws == rolls+(timer == 1 ? 4 : 0) && k.mPosMoveDist == (timer == 1 ? .04f : 1.f));
    }
}
static void responses(std::string_view fault) {
    namespace body = fork60::contact;
    ki_class k;
    linkActor = {};
    for (int order : {-1, 0, 1}) {
        for (float dx : {.75f, 1.f, 1.5f, 0.f}) {
            for (int wait : {1, 3}) {
                k = {};
                k.mAction = k.mParameters = 0;
                k.mBehaviorType = wait;
                k.mTimers[0] = 1;
                t60objw::order = order;
                t60objw::previous = {};
                t60objw::start.x = order == 1 ? dx : 0;
                linkActor.current.pos.x = dx;
                // The second leg can be shorter than one unit, or a
                // reversal can exceed it with zero net displacement.
                linkActor.old.pos.x = order == 0 ? 0 : dx ? dx*.5f : 2.f;
                execute(k, false);
                CHECK(k.mBehaviorType == wait && k.mTimers[0] == 1);
                if (fault == "short-wake" && order == -1) t60objw::order = 0;
                execute(k, true);
                const bool wakes = dx > 1;
                if (wait == 1) CHECK(k.mBehaviorType == (wakes ? 2 : 1) && k.mTimers[0] == (wakes ? 10 : 0));
                else CHECK(k.mAction == (wakes ? 10 : 0) && !k.mBehaviorType);
            }
        }
    }
    t60objw::order = 0;
    // Rising terrain zeroes vertical velocity alone. XZ still travels
    // the full commanded distance, including the separate Co vector.
    k = {};
    k.actor.speedF = 30;
    k.actor.current.angle.x = 0x2000;
    k.mStts.m_cc_move.x = 6;
    floorHeight = -30;
    execute(k, false);
    CHECK(!k.actor.speed.y && !k.actor.current.pos.y && k.actor.current.pos.x == 3);
    if (fault == "lost-horizontal") flights.at(&k).remaining.z = 0;
    execute(k, true);
    const float horizontal = 30*cM_scos(0x2000);
    CHECK(k.actor.current.pos.z == horizontal && k.actor.current.pos.x == 6 && !k.actor.speed.y);
    floorHeight = -10000;
    for (int hit : {1, 2, 3}) {
        k = {};
        k.actor.speedF = 30;
        k.mStts.m_cc_move.set(8, -2, 4);
        int published = body::published;
        execute(k, false);
        CHECK(body::published == published && !k.mCoSph.radius);
        k.mAtSph.at = hit == 1;
        k.mDamageSphere.tg = hit == 2;
        if (hit == 3) k.actor.speedF = -5;
        execute(k, true);
        CHECK(k.actor.current.pos.x == 8 && k.actor.current.pos.y == -2 && k.actor.current.pos.z == 19);
        CHECK(k.actor.speedF == (hit == 1 ? -15 : hit == 2 ? 30 : -5));
        CHECK((k.mAction == 20) == (hit == 2));
    }
    for (int event : {0,1,2,3}) {
        k = {};
        k.mBehaviorType = 1;
        k.actor.speedF = 30;
        k.mStts.m_cc_move.set(6,0,2);
        linkActor.current.pos.set(0,-80,500);
        body::payments[0] = body::payments[1] = body::published = 0;
        body::grant[0] = {4,1};
        body::grant[1] = {-2,2};
        if (event == 1) wallX = 5;
        execute(k, false);
        CHECK(body::payments[0] == 1 && !body::payments[1] && body::published == 1);
        CHECK(body::radius == 80 && body::center.x == (event == 1 ? 5 : 7) && body::center.z == 17);
        CHECK(body::clipped[0].x == (event == 1 ? -2 : 0));
        wallX = 10000;
        linkActor.current.pos.set(500,-80,0);
        if (event == 2) k.mDamageSphere.tg = true;
        if (event == 3) k.actor.current.pos.x = 10;
        if (fault == "lost-extra") body::grant[1] = {};
        execute(k, true);
        CHECK(body::payments[0] == 1 && body::payments[1] == 1 && body::published == 1);
        for (auto p : body::native) CHECK(p.x == 3 && p.z == 1);
        const float paidX = event == 0 ? 30*cM_ssin(3276)+8 : event == 1 ? 6 : event == 2 ? 8 : 11;
        const float paidZ = event == 0 ? 30*cM_scos(3276)+5 : event == 2 ? 20 : 35;
        CHECK(k.actor.current.pos.x == paidX && k.actor.current.pos.z == paidZ);
        CHECK(k.mCoSph.mSph.center.x == paidX && modelPosition.z == paidZ);
    }
    body::grant[0] = body::grant[1] = {};
    for (int cooldown : {0,1,2}) {
        k = {};
        k.mAction = k.mParameters = 1;
        k.mBehaviorType = 1;
        k.mTimers[2] = cooldown;
        k.mPosMoveDist = 0;
        k.mPosMove.z = 500;
        k.actor.speedF = 30;
        k.mStts.m_cc_move.x = 8;
        wallX = 2;
        execute(k, false);
        CHECK(k.mAcch.wall);
        wallX = 10000;
        if (fault == "lost-wall") flights.at(&k).wall = false;
        execute(k, true);
        const bool reverse = cooldown <= 1;
        CHECK(!k.mAcch.wall && k.actor.current.angle.y == (reverse ? -32768 : 0));
        CHECK(k.mTimers[2] == (reverse ? 20 : 1));
    }
    for (int block : {0,1,2,3}) {
        k = {};
        k.mParameters = 1;
        k.mAction = 10;
        k.mBehaviorType = 1;
        k.actor.speedF = 30;
        linkActor.current.pos.set(0,-80,500);
        obstruction = block == 1 || block == 3 ? 15 : 10000;
        execute(k, false);
        CHECK(k.mAction == 10);
        obstruction = block == 2 ? 30 : 10000;
        if (block == 3) k.mDamageSphere.tg = true;
        execute(k, true);
        CHECK(k.mAction == (block == 0 ? 10 : block == 3 ? 20 : 1));
    }
    obstruction = 10000;
    k = {};
    k.mAction = 20;
    k.mBehaviorType = 1;
    k.mKnockbackSpeed = 65;
    k.mNoHitTimer = 3;
    for (int v = 65; v > 0; v -= 7) {
        const float start = k.actor.current.pos.z;
        const int decay = std::min(v,7);
        execute(k, false);
        CHECK(k.actor.current.pos.z == start - (v*.5f + decay*.125f));
        CHECK(k.mKnockbackSpeed == v - decay*.5f && !registered(gabi::ea(&k),42));
        execute(k, true);
        CHECK(k.actor.current.pos.z == start - v && k.mKnockbackSpeed == v - decay && k.mNoHitTimer == 3);
    }
}
static void dispatch(std::string_view fault) {
    ki_class k;
    linkActor.current.pos.set(0, -80, 500);
    k.mEnemyIce.mMode = 0;
    k.mPosMoveTarget = k.mPosMoveMaxSpeed = k.mTurnScale = k.mPosMoveDist = 0;
    k.mBehaviorType = 0;
    for (auto& timer : k.mTimers)
        timer = 0;
    CHECK(route(&k) == Route::Whole);
    execute(k, false);
    CHECK(!k.mFrameCounter);
    execute(k, true);
    CHECK(k.mEnemyIce.mMode == 1 && k.mBehaviorType == 1 && k.mFrameCounter == 1);
    CHECK(k.actor.current.pos.z == 2);
    if (fault == "uninitialized") k.mEnemyIce.mMode = 0;
    const int begin = draws;
    execute(k, false);
    CHECK(k.actor.current.pos.z == 3.75f && k.actor.speedF == 3);
    CHECK(registered(gabi::ea(&k), 42));
    // Link turns across the flight. Native yaw is one fifth of a quarter
    // turn from the original heading and speed increases only once.
    linkActor.current.pos.set(500, -80, 2);
    if (fault == "double-turn") flights.at(&k).yaw = 4096;
    execute(k, true);
    CHECK(k.actor.current.angle.y == 3276 && k.actor.speedF == 4 && k.mFrameCounter == 2);
    CHECK(k.actor.current.pos.x == 4 * cM_ssin(3276) && k.actor.current.pos.z == 2 + 4 * cM_scos(3276));
    CHECK(draws == begin && registered(gabi::ea(&k), 42));
    // Continuous transverse motion, including the substep at nonzero
    // pitch. Test the speed integral and quantized bearing independently.
    k = {};
    k.mBehaviorType = 1;
    k.actor.speedF = 22;
    k.mStts.m_cc_move.x = 4;
    for (int step : {1, 2}) {
        linkActor.current.pos.set(float(10 * step), 20, 500);
        execute(k, step == 2);
        const float t = step * .5f;
        const float travel = 22 * t + t * (t + 1);
        const int heading = int(std::atan2(10. * step, 500.) / unit) / 5;
        const int elevation = -int(std::atan2(100., std::hypot(10. * step, 500.)) / unit) / 5;
        CHECK(k.actor.current.angle.y == heading && k.actor.current.angle.x == elevation);
        CHECK(k.actor.current.pos.x == travel * cM_ssin(heading) * cM_scos(elevation) + 4 * t);
        const float y = -travel * cM_ssin(elevation);
        // Rotating the two speeds before the sum measured one float
        // ULP at t=.5 (0.4628787637 vs 0.4628787339). The closing
        // terrain check applies the original 30-unit origin offset.
        if (step == 1)
            CHECK(std::abs(k.actor.current.pos.y - y) <= std::nextafter(y, 1.f) - y);
        else
            CHECK(k.actor.current.pos.y == (y - 30.f) + 30.f);
        CHECK(k.actor.current.pos.z == travel * cM_scos(heading) * cM_scos(elevation));
        CHECK(k.actor.speedF == 22 + step);
    }
    for (int distance : {299, 300, 301}) {
        k = {};
        k.mBehaviorType = 1;
        k.actor.speedF = 30;
        linkActor.current.pos.set(0, -80, float(distance));
        execute(k, false);
        CHECK(k.actor.current.pos.z == 15);
        execute(k, true);
        CHECK(k.actor.current.pos.z == 30);
        CHECK(k.mBehaviorType == (distance < 300 ? 10 : 1));
    }
    // A correction owns the new origin. A later Link turn cannot undo it.
    k = {};
    k.mBehaviorType = 1;
    k.actor.speedF = 30;
    execute(k, false);
    k.actor.current.pos.z = 8;
    linkActor.current.pos.set(500, -80, 0);
    execute(k, true);
    CHECK(k.actor.current.pos.z == 23 && k.actor.current.pos.x == 0);
    for (int n : {6, 7}) {
        k = {};
        k.mBehaviorType = 10;
        k.mPosMoveDist = 1;
        k.mFrameCounter = -1;
        k.mPosMove.set(100, 10, -100);
        ki_fight_count = n;
        int before = joins;
        execute(k, false);
        CHECK(k.actor.current.pos.x == 3.5f && k.actor.current.pos.z == 0 && joins == before);
        // Half of a 10% ease, within one float ULP at the resulting value.
        float ref = float(10 * (1 - std::sqrt(1. - double(.1f))));
        CHECK(std::abs(k.actor.current.pos.y - ref) <= std::nextafter(ref, 1.f) - ref);
        execute(k, true);
        CHECK(k.actor.current.pos.x == 7 && k.actor.current.pos.y == 1 && k.actor.current.pos.z == 0);
        CHECK(k.mBehaviorType == (n < 7 ? 2 : 10) && joins == before + 1 && draws == begin);
    }
    k = {};
    k.mBehaviorType = 2;
    k.mTimers[2] = 2;
    k.mPosMoveDist = 1;
    k.mPosMove.x = 500;
    ki_fight_count = 1;
    execute(k, false);
    CHECK(k.actor.current.pos.x == 1.5f);
    execute(k, true);
    CHECK(k.actor.current.pos.x == 3 && k.mTimers[2] == 1);
    CHECK(route(&k) == Route::Whole);
    execute(k, false);
    CHECK(draws == begin);
    execute(k, true);
    CHECK(draws == begin + 1 && k.mBehaviorType == 3 && k.mTimers[1] == 30);
    CHECK(!k.mAtSph.radius);
    // With a crowd the same 0.125 roll misses the halved chance and
    // doubles the next interval. The two choices spend one roll each.
    k = {};
    k.mBehaviorType = 2;
    k.mTimers[2] = 1;
    ki_fight_count = 3;
    execute(k, false);
    execute(k, true);
    CHECK(draws == begin + 2 && k.mBehaviorType == 2 && k.mTimers[2] == 60);
    k.mTimers[1] = 1;
    execute(k, false);
    CHECK(draws == begin + 2);
    execute(k, true);
    CHECK(draws == begin + 5 && k.mTimers[1] == 26);
    k = {};
    k.mEnemyIce.mMode = 0;
    k.mAction = k.mParameters = 1;
    k.mBehaviorType = 0;
    k.mTimers[1] = 0;
    linkActor.current.pos.set(0, 0, 2000);
    int startDraws = draws;
    execute(k, false);
    execute(k, true);
    CHECK(k.mEnemyIce.mMode == 1 && route(&k) == Route::Wander && draws == startDraws + 4);
    execute(k, false);
    CHECK(k.actor.speedF == 3 && k.mDamageSphere.radius == 40 && k.mFrameCounter == 1);
    execute(k, true);
    CHECK(k.actor.speedF == 4 && k.mFrameCounter == 2 && draws == startDraws + 4);
    for (int type : {0, 1, 2, 3, 4}) {
        // End of the window. 0 = miss, 1 = At, 2 = Co, 3 = replaced
        // process, 4 = simultaneous incoming damage.
        k = {};
        k.mTimers[1] = 1;
        k.mDamageType = 128;
        int count = attacks;
        execute(k, false);
        execute(k, true);
        CHECK(k.mBehaviorType == 1 && k.mAtSph.power == 2 && attacks == count + 2);
        k.mAtSph.at = type == 1 || type >= 3;
        k.mDamageSphere.co = type == 2;
        if (type == 1 && fault == "lost-bite") moves.erase(&k);
        if (type == 3) ++k.actor.id;
        if (type == 4) k.mDamageSphere.tg = true;
        execute(k, false);
        bool recoil = type == 1 || type == 2;
        CHECK((k.mBehaviorType == 4) == recoil);
        if (recoil) CHECK(k.actor.speedF == -14.5f && k.mTimers[1] == 30);
        execute(k, true);
        if (recoil) CHECK(k.actor.speedF == -14 && k.mTimers[1] == 29);
        if (type == 4) CHECK(k.mAction == 20);
        CHECK(!k.mAtSph.at && attacks == count + 2);
        CHECK(!moves.contains(&k) || !moves.at(&k).finalBite);
    }
    // A stopped step preserves a result. Missing an active step invalidates
    // it. No stale flag can turn a later pursuit back into recoil.
    for (bool stopped : {false, true}) {
        k = {};
        k.mTimers[1] = 1;
        execute(k, false);
        execute(k, true);
        k.mAtSph.at = true;
        phase(false);
        if (stopped) ++wwhd_fork_hit_stop_steps;
        execute(k, false);
        CHECK((k.mBehaviorType == 4) == stopped);
        execute(k, true);
        CHECK(!k.mAtSph.at);
    }
    // The last path step can enter pursuit on the same Move as the hit.
    // The hit still precedes pursuit setup and its RNG draw.
    k = {};
    k.mParameters = k.mAction = 1;
    k.mBehaviorType = 1;
    k.mCurrKiPathIndex = 5;
    k.mKiPathIndex = 4;
    k.mPosMove.z = 700;
    linkActor.current.pos.set(0, 0, 100);
    execute(k, false);
    execute(k, true);
    CHECK(k.mAction == 10 && k.mBehaviorType == 0 && route(&k) == Route::Pursuit);
    k.mDamageSphere.tg = true;
    int beforeHit = damage;
    float contact = k.actor.current.pos.z;
    execute(k, false);
    CHECK(k.actor.current.pos.z == contact && k.mAction == 20 && damage == beforeHit + 1);
    execute(k, true);
    CHECK(damage == beforeHit + 1);
    // A lethal/nonlethal interrupt must release the path override.
    for (bool closing : {false, true})
        for (int hp : {1, 2})
            for (float z : {150.f, 900.f}) {
                k = {};
                k.mAction = 1;
                k.mParameters = 1;
                k.mBehaviorType = 1;
                k.mKiPathIndex = 4;
                k.mCurrKiPathIndex = 5;
                k.actor.health = hp;
                k.mPosMove.z = 700;
                linkActor.current.pos.set(0, 0, z);
                int hit = damage, drop = drops, deleted = deletes;
                if (closing) k.mDamageSphere.tg = true;
                execute(k, false);
                if (!closing) k.mDamageSphere.tg = true;
                float stopped = k.actor.current.pos.z;
                execute(k, true);
                if (fault == "stale-path") k.mCurrKiPathIndex = 5;
                CHECK(!k.mCurrKiPathIndex && k.mKiPathIndex == 4 && k.mAction == 20);
                if (!closing) CHECK(k.actor.current.pos.z == stopped);
                k.mDamageSphere.tg = false;
                for (int n = 0; n < 14 && k.mAction == 20; n++) {
                    execute(k, false);
                    execute(k, true);
                }
                CHECK(k.actor.current.pos.z < stopped && damage == hit + 1 && k.actor.health == hp - 1);
                CHECK(k.mAction == (hp == 1 ? 30 : 10));
                if (hp == 1) {
                    execute(k, false);
                    execute(k, true);
                }
                CHECK(drops == drop + (hp == 1) && deletes == deleted + (hp == 1));
            }
    for (int mode : {0, 1, 2, 3}) {
        k = {};
        k.mEnemyIce.mMode = mode;
        CHECK((route(&k) == Route::Lunge) == (mode == 1));
    }
    k = {};
    k.mEnemyIce.mFreezeDuration = 300;
    CHECK(route(&k) == Route::Whole);
    execute(k, false);
    execute(k, true);
    CHECK(k.mEnemyIce.mMode == 2 && k.mEnemyIce.mFreezeTimer == 300 && !k.mFrameCounter);
    k.mEnemyIce.mMode = 1;
    k.mEnemyIce.mFreezeTimer = 0;
    CHECK(route(&k) == Route::Lunge);
    k.mEnemyIce.mLightShrinkTimer = 1;
    CHECK(route(&k) == Route::Whole);
    k = {};
    k.mEnemyFire.mFireDuration = 100;
    CHECK(route(&k) == Route::Whole);
    k = {};
    k.mEnemyFire.mMode = 1;
    CHECK(route(&k) == Route::Lunge);
    int burns = fireSteps;
    execute(k, false);
    CHECK(fireSteps == burns);
    execute(k, true);
    CHECK(fireSteps == burns + 1);
    k.mEnemyFire.mMode = 2;
    CHECK(route(&k) == Route::Whole);
    for (bool clipped : {false, true}) {
        k = {};
        k.actor.speedF = 30;
        k.mStts.m_cc_move.set(6, -4, 2);
        execute(k, false);
        CHECK(k.actor.current.pos.x == 3 && k.actor.current.pos.y == -2 && k.actor.current.pos.z == 16);
        if (clipped) k.actor.current.pos.x = 1;
        if (fault == "double-push") k.actor.current.pos.x += 6;
        execute(k, true);
        CHECK(k.actor.current.pos.x == (clipped ? 4 : 6) && k.actor.current.pos.y == -4 &&
              k.actor.current.pos.z == 32);
        k.mStts.m_cc_move = {}; // native closing Move clears the status
        execute(k, false);
        execute(k, true);
        CHECK(k.actor.current.pos.z == 62);
    }
    // An externally changed action cancels the command. Only half the
    // push remains for the replacement, never a second whole push.
    k = {};
    k.mStts.m_cc_move.x = 8;
    execute(k, false);
    CHECK(k.actor.current.pos.x == 4);
    k.mAction = 20;
    k.mBehaviorType = 0;
    k.mKnockbackSpeed = 5;
    execute(k, true);
    CHECK(k.actor.current.pos.x == 8 && !registered(gabi::ea(&k), 42));
    // A new target hit while pursuing must stop re-aim and suppress the
    // closing state change. Test both elemental early exits.
    for (int type : {1, 2}) {
        k = {};
        k.mBehaviorType = 1;
        k.actor.speedF = 30;
        linkActor.current.pos.set(0, -80, 500);
        execute(k, false);
        k.mDamageSphere.tg = true;
        k.mDamageSphere.type = type;
        linkActor.current.pos.set(50, -80, 0);
        execute(k, true);
        CHECK(k.actor.current.pos.z == 15 && k.actor.current.pos.x == 0);
        CHECK((type == 1 ? k.mEnemyIce.mLightShrinkTimer : k.mEnemyIce.mFreezeDuration) == (type == 1 ? 1 : 300));
        CHECK(route(&k) == Route::Whole);
    }
    for (unsigned other : {0u, 2u}) {
        modeValue = other;
        k = {};
        k.actor.speedF = 30;
        execute(k, false);
        CHECK(k.actor.current.pos.z == 0 && !registered(gabi::ea(&k), 42));
        execute(k, true);
        CHECK(k.actor.current.pos.z == 30 && k.mFrameCounter == 1);
    }
    modeValue = 1;
}
int main(int argc, char** argv) {
    ki_class k;
    // The analytic discrete sum at t=1/2 is v/2+3d/8.
    // Dyadic inputs keep all these samples exactly representable.
    k.mTimers[1] = 30;
    for (int n = 0; n < 30; n++) {
        const float v = k.actor.speedF, z = k.actor.current.pos.z;
        const float w = n < 19 ? std::min(30.f, v + 3) : std::max(0.f, v - 3);
        execute(k, false);
        CHECK(k.actor.speedF == (v + w) / 2 && k.actor.current.pos.z == z + v / 2 + 3 * (w - v) / 8);
        if (w != v) CHECK(k.actor.current.pos.z != z + w / 2); // naive half displacement
        CHECK(k.mAtSph.radius == 30 && k.mAtSph.power == 1 && k.mDamageSphere.radius == 20);
        CHECK(k.mDamageSphere.mObjCo.mSPrm == 1 && submissions == 5 * n + 2);
        CHECK(registered(gabi::ea(&k), 42) && tags[gabi::ea(&k.mAtSph) + 5] == t60_step_counter());
        CHECK(k.mTimers[1] == 30 - n && k.mFrameCounter == n);
        execute(k, true);
        CHECK(k.mTimers[1] == 29 - n && k.mFrameCounter == n + 1);
        CHECK(k.actor.current.pos.z == z + w && k.actor.speedF == w);
    }
    CHECK(corrections == 60 && attacks == 60 && k.mBehaviorType == 1);
    execute(k, false);
    execute(k, true);
    CHECK(attacks == 60);
    k = {};
    k.actor.speedF = 30;
    openFlight(k);
    k.actor.current.pos.z = 9;
    ki_finish_flight(&k, closeFlight(k));
    CHECK(k.actor.current.pos.z == 24);
    openFlight(k);
    k.actor.speed.z = -3;
    ki_finish_flight(&k, closeFlight(k));
    CHECK(k.actor.current.pos.z == 39 && k.actor.speed.z == -3);
    // Relative geometry: moving 30 units per tick past a stationary
    // receiver. Tangency at z=15 lasts one sample. Check either phase.
    for (bool closing : {false, true})
        for (int offset : {-1, 0, 1}) {
            k = {};
            k.actor.speedF = 30;
            k.mDamageType = 1;
            openFlight(k);
            CHECK(k.mAtSph.power == 2);
            const float center = closing ? 30 : 15;
            auto overlaps = [&](float z) { return std::hypot(z - center, 40.f + offset) <= 40; };
            CHECK(!overlaps(0) && !overlaps(center + 15));
            k.mAtSph.at = overlaps(k.mAtSph.mSph.center.z);
            int before = animations;
            ki_finish_flight(&k, closeFlight(k));
            if (closing) {
                k.mAtSph.at = overlaps(k.actor.current.pos.z);
                openFlight(k);
                CHECK(animations == before);
                ki_finish_flight(&k, closeFlight(k));
            }
            CHECK(animations - before == (offset <= 0));
            if (offset <= 0) {
                CHECK(k.mBehaviorType == 4 && k.mTimers[1] == 30);
                if (!closing) CHECK(k.actor.current.pos.z == 15 && k.actor.speedF == -15);
            } else
                CHECK(k.mBehaviorType == 3);
        }
    // A blade point passes the 20-unit damage sphere at the midpoint
    // and exits before the closing read. Damage wins a simultaneous bite.
    for (int offset : {-1, 0, 1}) {
        k = {};
        k.actor.speedF = 30;
        openFlight(k);
        const float dy = 20.f + offset;
        CHECK(std::hypot(15.f, dy) > 20);
        k.mDamageSphere.tg = std::hypot(15.f - k.mDamageSphere.mSph.center.z, dy) <= 20;
        k.mAtSph.at = true;
        int hits = damage, noise = sounds, rebounds = animations;
        const bool interrupted = ki_finish_flight(&k, closeFlight(k));
        CHECK(interrupted == (offset <= 0));
        if (interrupted) ki_take_hit(&k, ki_t60_state(&k));
        CHECK(damage - hits == interrupted && sounds - noise == interrupted);
        CHECK(animations - rebounds == !interrupted && k.actor.health == 1 - interrupted);
        CHECK(k.actor.current.pos.z == 15);
    }
    for (int type : {0, 2, 4, 16}) {
        k = {};
        k.mDamageSphere.type = type;
        k.mDamageSphere.tg = true;
        int hits = damage, noise = sounds;
        openFlight(k);
        CHECK(k.actor.current.pos.z == 0 && route(&k) == Route::Whole);
        CHECK(damage - hits == (type == 0 || type == 4) && sounds - noise == (type != 2));
        CHECK(k.mNoHitTimer == (type == 4 ? 50 : 10));
        if (type == 2)
            CHECK(k.mEnemyIce.mFreezeDuration == 300);
        else
            CHECK(k.mAction == 20 && k.mKnockbackSpeed == (type == 16 ? 100 : 65));
    }
    // A pause advances the scheduler, but not the live motion clock.
    k = {};
    openFlight(k);
    phase(false);
    ++wwhd_fork_hit_stop_steps;
    closeFlight(k);
    CHECK(!take(&k));
    k = {};
    openFlight(k);
    ++k.actor.id;
    phase(true);
    CHECK(!take(&k));
    CHECK(!registered(gabi::ea(&k), 43));
    openFlight(k);
    k.mBehaviorType = 1;
    phase(true);
    CHECK(!take(&k));
    k.mBehaviorType = 3;
    CHECK(!take(&k));
    openFlight(k);
    phase(false);
    phase(true);
    CHECK(!take(&k));
    k.mAction = 1;
    k.mBehaviorType = 1;
    k.mPosMove.z = 500;
    CHECK(route(&k) == Route::Wander);
    k.mTimers[1] = 1;
    CHECK(route(&k) == Route::Retarget);
    k.mCurrKiPathIndex = 1;
    CHECK(route(&k) == Route::Path);
    k.mPosMove.z = 20;
    CHECK(route(&k) == Route::Whole);
    dispatch(argc > 1 ? argv[1] : "");
    responses(argc > 1 ? argv[1] : "");
    animationAndRoutes(argc > 1 ? argv[1] : "");
    phase(false);
    modeValue = 0;
    CHECK(!fork60::enemy::midpoint());
    modeValue = 2;
    CHECK(!fork60::enemy::midpoint());
    std::puts("PASS Keese dispatch, wake, J3D playback, elemental arcs, steering, interrupted travel, path deletion and contacts");
}
