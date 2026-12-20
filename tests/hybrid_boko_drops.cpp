#include <type_traits>
// Real actor procedures against synthetic engine services, no game data.
#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <initializer_list>
#include <unordered_map>
#include "hybrid_reference.h"
#undef assert
#define assert(ok) do { if (!(ok)) { std::fprintf(stderr,"%s:%d: %s\n",__FILE__,__LINE__,#ok); std::exit(1); } } while (0)
using f32 = float;
using s32 = int;
using s16 = int16_t;
using s8 = int8_t;
using u32 = uint32_t;
using u8 = uint8_t;
using u16 = uint16_t;
using BOOL = int;
template <class T> using be = T;
constexpr int TRUE = 1, FALSE = 0;
struct cXyz {
    float x{}, y{}, z{};
    void copy(cXyz v) { *this = v; }
};
struct Angle {
    s16 x{}, y{}, z{};
};
struct Place {
    cXyz pos;
    Angle angle;
    int roomNo{};
};
namespace gabi {
template <class T> struct Local {
    T data{};
    T *get() { return &data; }
    T *operator->() { return get(); }
    operator T *() { return get(); }
};
template <class T> struct ptmf;
template <class T> T *at(u32) {
    static T t{};
    return &t;
}
float fmadds(float a, float b, float c) { return std::fma(a, b, c); }
float fnmsubs(float a, float b, float c) { return std::fma(-a, b, c); }
u32 ea(const void *p) { return static_cast<u32>(reinterpret_cast<uintptr_t>(p)); }
int ftoi(float f) { return int(f); }
} // namespace gabi
#define GABI_GAME_BUILD 1
#include "d/fork_hybrid.h"
#include "d/fork_hit_clock.h"
u32 wwhd_fork_hit_stop_steps;
constexpr u32 fopAcStts_NOPAUSE_e=0x20000;
float wwhd_t60_dt;
u32 wwhd_t60_steps, wwhd_t60_first, wwhd_t60_tick30, wwhd_t60_stepk, wwhd_t60_step_counter;
unsigned mode;
extern "C" unsigned wwhd_fork_hybrid() { return mode; }
static std::unordered_map<u32,u32> latches;
void wwhd_t60_latch_set(u32 key, u32 stamp) { latches[key] = stamp; }
int wwhd_t60_latch_pending(u32 key, u32 stamp) {
    auto it = latches.find(key);
    if (it == latches.end()) return 0;
    if (it->second == stamp) return 1;
    latches.erase(it);
    return 0;
}
struct World {
    float floor = -100000, water = -100000, lava = -1e9f, wall = 1e9f, tip = 2, root = -2, tipHeight = 0;
    int moves{}, probes{}, lines{}, sounds{}, attacks{}, cylinders{}, grants{}, saves{}, pickups{}, splashes{}, deletes{},
        spins{}, sprites{}, flames{}, anim{}, hits{}, farHits{}, random{}, models{}, turns{};
    bool enabled = true, attack = false, wet = false;
} w;
struct Actor;
struct cBgS_PolyInfo {
    u16 mPolyIndex{}, mBgIndex{};
};
struct dBgS_GndChk : cBgS_PolyInfo {
    cXyz m_pos;
} m_ground_check;
struct dBgS_Acch {
    enum { GROUND_HIT = 32, GROUND_LANDING = 128, LINE_CHECK = 8192 };
    unsigned m_flags{};
    float m_ground_h{};
    dBgS_GndChk m_gnd;
    void OnLineCheck() { m_flags |= LINE_CHECK; }
    void OffLineCheck() { m_flags &= ~LINE_CHECK; }
    bool ChkGroundHit() { return m_flags & 32; }
    bool ChkGroundLanding() { return m_flags & 128; }
    bool ChkWaterHit() { return m_flags & 2048; }
    void CrrPos(int);
};
struct Actor {
    u32 mBsPcId = 1, actor_status{};
    Place current, old;
    Angle shape_angle;
    float speedF = 8, gravity = -3, maxFallSpeed = -100;
    cXyz speed, eyePos, scale;
    struct {
        cXyz position;
        u32 flags{};
    } attention_info;
    struct {
        cXyz m_cc_move;
    } mStts;
    struct {
        int m_wall_angle_y{};
    } mAcchCir;
    dBgS_Acch mAcch;
    int mName{}, mProcName{};
    Actor() { current.pos.y = 100; }
};
using fopAc_ac_c = Actor;
Actor *moving;
Actor link;
float cM_ssin(s16 a) { return std::sin(a * 3.141592653589793 / 32768); }
float cM_scos(s16 a) { return std::cos(a * 3.141592653589793 / 32768); }
void fopAcM_posMoveF(Actor *a, const cXyz *push) {
    ++w.moves;
    float dt = t60::dt(), v = a->speed.y;
    auto &q = a->current.pos;
    a->speed = {a->speedF * cM_ssin(a->current.angle.y), std::fmax(a->maxFallSpeed, v + a->gravity * dt),
                a->speedF * cM_scos(a->current.angle.y)};
    q.x += a->speed.x * dt;
    q.z += a->speed.z * dt;
    q.y += a->speed.y * dt;
    q.y += (a->speed.y - v) * (1 - dt) * .5f;
    if (push) {
        q.x += push->x * dt;
        q.y += push->y * dt;
        q.z += push->z * dt;
    }
}
void dBgS_Acch::CrrPos(int) {
    auto &q = moving->current.pos;
    ++w.probes;
    if (m_flags & LINE_CHECK)
        ++w.lines;
    bool prior = ChkGroundHit();
    m_flags &= LINE_CHECK;
    if (q.y < w.floor) {
        q.y = w.floor;
        m_flags |= 32 | (prior ? 0 : 128);
        moving->speed.y = 0;
    }
    if (q.y < w.water)
        m_flags |= 2048;
}
namespace t60w {
template <class A> struct Guard {
    bool skip = !t60::tick30(), model = false;
    float prev = t60::dt();
    Guard(A *, int) {
        if (!skip)
            t60_set_dt(1);
    }
    ~Guard() { t60_set_dt(prev); }
};
} // namespace t60w
namespace item_t60 {
int kOps;
int held_picture(void *) { return 1; }
} // namespace item_t60
namespace boko_t60 {
int ops() { return 0; }
bool held(void *) { return false; }
int heldPicture(void *) { return 1; }
} // namespace boko_t60
void t60w_picture_step(u32) {}
#include "items.inc"
constexpr int dItemNo_HEART_e = 0, dItemNo_BOMB_10_e = 12, dItemNo_BOMB_30_e = 14, dItemNo_ARROW_10_e = 16,
              dItemNo_ARROW_30_e = 18, dItemNo_BIRD_BAIT_5_e = 99, dItemNo_HYOI_PEAR_e = 100,
              fopAcStts_CARRY_e = 0x2000, fopAcStts_HOOK_CARRY_e = 0x100000, fopAcStts_UNK4000_e = 0x4000;
struct JPABaseEmitter {};
struct ItemEmitter {
    u8 mVersion;
    cXyz mGlobalTranslation;
    int mMaxFrame;
};
float item_getH(int) { return 10; }
struct dPa_levelEcallBack {};
struct Cylinder {
    int hit{};
    cXyz center{};
    Actor *source = &link;
    Actor *GetTgHitAc() { return source; }
    bool ChkTgHit() { return hit; }
    void *GetTgHitObj() { return &hit; }
    void SetC(cXyz *p) { center = *p; }
    void SetTgType(int) {}
    void OffCoSPrmBit(int) {}
    void ClrTgHit() { hit = 0; }
};
struct daItem_c : Actor {
    enum {
        STATUS_UNK0,
        STATUS_UNK1,
        STATUS_WAIT_MAIN,
        STATUS_BRING_NEZUMI,
        STATUS_UNK4,
        STATUS_INIT_NORMAL,
        STATUS_MAIN_NORMAL,
        STATUS_INIT_GET_DEMO,
        STATUS_WAIT_GET_DEMO,
        STATUS_MAIN_GET_DEMO,
        STATUS_WAIT_BOSS1,
        STATUS_WAIT_BOSS2
    };
    enum { MODE_WAIT = 0, MODE_WATER = 2, FLAG_UNK02 = 2, FLAG_UNK04 = 4, FLAG_BOOMERANG = 8, FLAG_UNK10 = 16, FLAG_HOOK = 64 };
    int mItemStatus{}, mMode{}, mType{}, mAction{}, mItemBitNo{}, mFlag{}, mNoCollect{}, mOnGroundTimer{},
        m_timer{}, m_get_timer = 10, mWaitTimer = 20, mDisappearTimer = 30, m_itemNo = 1, mExtraZRot{},
                   mRotateSpeed{}, mTargetAngleX{}, mSpawnSwitchNo = 255, mCollideSwitchNo = 255,
                   mPtclSmokeCb[4]{};
    float mLastSpeedY{};
    cXyz mScaleTarget;
    Cylinder mCyl;
    JPABaseEmitter *mpParticleEmitter{};
    void clrFlag(int f) { mFlag &= ~f; }
    void setFlag(int f) { mFlag |= f; }
    bool checkFlag(int f) { return mFlag & f; }
    BOOL _daItem_execute(), checkGetItem(), checkPlayerGet(), timeCount(), itemActionForRupee(),
        itemActionForKey(), itemActionForHeart(), itemActionForEmono(), itemActionForArrow();
    void execWaitMain(), mode_wait(), itemGetExecute();
    void set_mtx() { ++w.models; }
    void mode_proc_call();
    void mode_water() {}
    void mode_water_init() {
        mMode = 2;
        speed = {};
        current.pos.y = w.water;
        ++w.splashes;
        if (mNoCollect)
            mWaitTimer = 0;
    }
    void itemDefaultRotateY() { ++w.spins; }
    void checkTingleBottleDelete() {}
    void set_bound_se() {
        if (m_get_timer >= 10)
            ++w.sounds;
    }
    void checkWall() {}
    void show() {}
    void changeDraw() {}
    bool checkActionNow() { return speedF != 0; }
    BOOL checkItemDisappear();
    void execBringNezumi() {}
    void execInitNormalDirection() { mItemStatus = STATUS_MAIN_NORMAL; }
    void execMainNormalDirection() {}
    void execInitGetDemoDirection() {}
    void execWaitGetDemoDirection() {}
    void execMainGetDemoDirection() {}
    void execWaitMainFromBoss() {}
    void animPlay(...) { ++w.anim; }
    void itemActionForSword() { assert(false); }
    void itemActionForThrownItem() { assert(false); }
};
struct {
    float mGroundReflect = .5f, mScaleAnimSpeed = 1, mHeartAmplitude = 4, mHeartFallSpeed = -2;
    int mNoGetTime = 10, mFlashCycleTime = 8, mRotateXSpeed = 100, mRotateYSpeed = 20, mHeartFallCycleTime = 500;
} data;
auto daItem_getData() { return &data; }
struct dItemDataView {
    static int getFlag(int) { return 0; }
};
struct GuestFrame {
    int sp{};
    explicit GuestFrame(int) {}
};
void throwToTarget(...) {}
void cLib_chaseF(...) {}
void cLib_chaseAngleS(...) { ++w.turns; }
void cLib_addCalcAngleS(...) {}
void fopAcM_addAngleY(...) {}
void fopAcM_SetSpeedF(Actor *a, float f) { a->speedF = f; }
void fopAcM_delete(...) { ++w.deletes; }
bool fopAcM_isSwitch(...) { return w.enabled; }
int dComIfG_Bgsp() { return 0; }
void dComIfG_Ccsp_Set(...) { ++w.cylinders; }
void dComIfGp_get() {}
bool dComIfGp_event_runCheck() { return false; }
bool itemCheckAppearEffect(int) { return true; }
int itemGetAppearEffect(int) { return 0; }
void dComIfGp_particle_setSimple(...) { ++w.sprites; }
JPABaseEmitter *dComIfGp_particle_set(...) { return nullptr; }
void invalidateItemEmitter(...) {}
float acch_waterH(...) { return w.water; }
bool daSea_ChkArea(...) { return false; }
float daSea_calcWave(...) { return 0; }
void yoganChk_ct(...) {}
void gndChk_dt(...) {}
float cBgS_GroundCross(...) { return w.lava; }
bool cCcD_Obj_ChkAtType(void *p, int v) { return *(int *)p == v; }
struct dCcD_GObjInf {};
using ItemCollisionActor = Actor;
Actor *daPy_getPlayerLinkActorClass() { return &link; }
int dComIfGp_getPlayerStatus0(int) { return 0; }
void itemClearCoHit(...) {}
void mDoAud_seStart_id(...) { ++w.pickups; }
void mDoAud_seStartName(...) {}
struct { void (daItem_c::*mProc)(); } l_modeProc[] = {
    {&daItem_c::mode_wait}, {&daItem_c::mode_wait}, {&daItem_c::mode_water}
};
Actor *boomerang, *scriptItem;
Actor *itemSearchByName(int name) {
    return name == fpcNm_BOOMERANG_e ? boomerang : name == 0xff ? scriptItem : nullptr;
}
void execItemGet(int) { ++w.grants; }
bool dComIfGs_isGetItemBeast(int) { return false; }
bool dComIfGs_isGetItemBait(int) { return false; }
void dComIfGs_onGetItemBeast(int) {}
void dComIfGs_onGetItemBait(int) {}
struct ItemSave {
    int mMemory, mSave;
};
int dComIfGs_ea() { return 0; }
void itemOnSwitch(...) { ++w.saves; }
void itemOnItem(...) { ++w.saves; }
#include "d/actor/d_a_item_hybrid.h"

struct Mtx34 {
    float m[3][4]{};
};
struct J3DModel {
    Mtx34 m;
    Mtx34 *getBaseTRMtx() { return &m; }
} hand;
struct Ptr {
    u32 v{};
    void *get() { return nullptr; }
    operator J3DModel *() { return &hand; }
} bokoMatrixPointer;
struct Capsule {
    cXyz mStart, mEnd;
};
struct daBoko_c : Actor {
    enum {
        Mode_WAIT_e,
        Mode_MOVE_e,
        Mode_ENEMY_CARRY_e,
        Mode_PLAYER_CARRY_e,
        Mode_THROW_e = 6,
        Type_BOKO_STICK_e = 0,
        Type_MOBLIN_SPEAR_e = 4,
        Type_PGANON_SWORD_e = 5
    };
    int mNowMode = Mode_THROW_e, mParameters = 3, mProcDelta{}, mProcSlot = -1, mSpawnDelay{}, mChainTimer{},
        mbThrow{}, mThrowAngle{}, mPitchSpeed{}, mRotAngleSpeed{}, mGroundSnapCount = 5, mThrowGravityDelay{},
        mbFloorFlg{}, mFlameTimer{}, cullType{};
    u32 mCurrentProc = 0x020C2978;
    cXyz mRootPos, mTopPos;
    Ptr mpModel, mpLineKe;
    Capsule mCps;
    struct {
        struct {
            u32 mSPrm;
        } mObjAt;
        int mSph;
    } mSph{};
    struct {
        Ptr mpEmitter;
    } mParticleCallBack;
    struct {
        cXyz mPos;
        float mPower;
    } mLight;
    struct {
        struct {
            u8 mState;
            float mRate;
        } mFrameCtrl;
    } mBrkAnm;
    float mFlameScale{};
    BOOL execute(), procThrow(), procCarry(), procMove(), procMove_init(), procWait_init();
    BOOL hold() { return 1; }
    void setThrowReverse(s16);
    void setRoomInfo() {}
    void setBaseMatrix() {}
    void setFlameEffect() { ++w.flames; }
    void keCalc() {}
    void setTopRootPos(int) {
        mTopPos = mRootPos = current.pos;
        mTopPos.z += w.tip;
        mRootPos.z += w.root;
        mTopPos.y += w.tipHeight;
    }
    daBoko_c() {
        actor_status = 0x2000;
        setTopRootPos(0);
    }
};
auto bokoCurrentProcedure(daBoko_c &a) {
    if (a.mNowMode == a.Mode_PLAYER_CARRY_e)
        return &daBoko_c::procCarry;
    return a.mNowMode == 6 ? &daBoko_c::procThrow : a.mNowMode == 1 ? &daBoko_c::procMove : &daBoko_c::hold;
}
struct BokoVectorFrame {
    cXyz payload;
};
struct BokoFloatFrame {
    float payload;
};
struct dBgS_LinChk : cBgS_PolyInfo {
    struct {
        cXyz mStart, mEnd;
    } mLin;
} m_line_check;
struct {
    struct {
        int mBgS, mCcS;
        Ptr mParticle;
        Actor *mpPlayerPtr[1] = {&link};
    } play;
    struct {
        struct {
            int mEvent;
        } mSavedata;
    } save;
} info;
auto bokoGameInfo() { return &info; }
struct {
    auto get() { return &info; }
} bokoGameInfoPointer;
template <class T> u32 &bokoWord(T &f) { return reinterpret_cast<u32 &>(f); }
int m_bound_se[6]{}, bokoCarryHideTimer, bokoSlopeAngle;
float bokoChainIndexDamping, bokoGroundGap, bokoGroundCorrection, bokoMoveDamping;
void bokoStartSound(...) { ++w.sounds; }
void bokoStartCarry(Actor *a, int) { a->actor_status |= 0x2000; }
void bokoMatrixToRotation(...) {}
void bokoResetAttackHit(...) { w.attack = false; }
void bokoVectorMultiply(...) { assert(false); }
void bokoAddVector(...) { assert(false); }
void bokoRotateYSet(...) { assert(false); }
void bokoTransformStackVector(...) { assert(false); }
void bokoCallMove(...) { assert(false); }
void bokoCancelCarry(...) {}
int bokoReverb(int) { return 0; }
int bokoAngleDistance(...) { return 0; }
float bokoRandom(float) {
    ++w.random;
    return 0;
}
float bokoRandomSymmetric(float) {
    ++w.random;
    return 0;
}
void bokoMovePosition(Actor *a, int) { fopAcM_posMoveF(a, nullptr); }
float bokoGroundCross(...) { return w.floor; }
float bokoVectorSquareMagnitude(cXyz *v) { return v->x * v->x + v->z * v->z; }
float bokoSqrt(float f) { return std::sqrt(f); }
int bokoAtan2(float x, float z) { return int(std::atan2(x, z) * 32768 / 3.141592653589793); }
void bokoApproachAngle(...) {}
void bokoCorrectPosition(dBgS_Acch *a, int *) { a->CrrPos(0); }
bool bokoCheckMovingBackground(...) { return false; }
Actor *bokoBackgroundActor(...) { return nullptr; }
struct Plane {
    cXyz mNormal;
} plane{{0, 0, -1}};
Plane *bokoTrianglePlane(...) { return &plane; }
bool bokoAttackHit(...) { return w.attack; }
void bokoSetCapsuleEnds(cXyz *start, cXyz *a, cXyz *b) {
    auto *c = reinterpret_cast<Capsule *>(start);
    c->mStart = *a;
    c->mEnd = *b;
}
void bokoRegisterCollision(int *, Capsule *c) {
    ++w.attacks;
    if (c->mStart.z <= 30 && c->mEnd.z >= 30)
        ++w.hits;
    if (c->mStart.z <= 37 && c->mEnd.z >= 37)
        ++w.farHits;
}
void bokoRegisterCollision(int *, void *) {}
void bokoSetLine(dBgS_LinChk *l, cXyz *a, cXyz *b, void *) { l->mLin = {*a, *b}; }
bool bokoLineCross(int *, dBgS_LinChk *l) {
    if (l->mLin.mStart.z < w.wall && l->mLin.mEnd.z >= w.wall) {
        l->mLin.mEnd.z = w.wall;
        return true;
    }
    return false;
}
bool bokoTargetHit(...) { return false; }
struct Hit {
    u32 mAtType;
};
Hit *bokoTargetHitObject(...) { return nullptr; }
void bokoModelCalculate(...) { ++w.models; }
bool bokoWaterHeight(cXyz *, float *f) {
    *f = w.water;
    return w.wet;
}
void bokoSetParticle(...) { ++w.splashes; }
void bokoEndFlame(...) {}
struct BokoStageInfo {
    u32 mFlags;
};
void *dComIfGp_getStageStagInfo() { return nullptr; }
void bokoResetTargetHit(...) {}
void bokoSetSphereCenter(...) {}
int bokoCollisionMass(...) { return 0; }
void bokoSetCollisionMass(...) {}
bool bokoCheckEventBit(...) { return false; }
void bokoPlayAnimation(...) {}
void bokoRequestDelete(...) {}
#include "d/actor/d_a_boko_hybrid.h"
#include "d/fork_projectile.h"
#include "actors.inc"

template <class A> void step(A &a, int k, int m = 1, int n = 2) {
    moving = &a;
    a.old = a.current;
    mode = m;
    ++wwhd_t60_step_counter;
    wwhd_t60_dt = 1.f / n;
    wwhd_t60_stepk = k;
    wwhd_t60_first = k == 1;
    wwhd_t60_tick30 = k == n;
    wwhd_t60_steps = n;
    if constexpr (std::is_same_v<A, daItem_c>)
        a._daItem_execute();
    else
        static_cast<daBoko_c &>(a).execute();
    assert(wwhd_t60_dt == 1.f / n && !(a.mAcch.m_flags & 8192));
}
// These fixtures use binary-exact inputs for vertical movement. At sea
// coordinates use float-rounded stock sums and demand no accumulated drift.
template <class A> void flight(float v) {
    w = {};
    A a;
    if constexpr (std::is_same_v<A, daItem_c>) a.mWaitTimer = 100;
    a.current.pos.z = 90000;
    a.current.pos.y = 20000;
    a.speed.y = v;
    a.speedF = 3.13f;
    float z = 90000;
    for (int n = 0; n < 80; ++n) {
        for (int k = 1; k <= 2; ++k) {
            step(a, k);
            const auto expect = hybridReference::semiImplicitArc(20000, v, -3, -100, n + k * .5);
            assert(a.current.pos.y == expect.position && a.speed.y == expect.velocity);
            assert(a.current.pos.z == z + a.speedF * (k * .5f));
            assert(w.probes == 2 * n + k && w.lines == w.probes);
            if constexpr (std::is_same_v<A, daItem_c>) {
                assert(a.m_timer == n + k / 2 && w.anim == a.m_timer && w.cylinders == 2*n+k);
                assert(w.turns == a.m_timer);
            } else
                assert(w.attacks == 2 * n + k);
        }
        z += a.speedF;
    }
}
void landing(int kind, int phase) {
    w = {};
    daItem_c a;
    a.m_itemNo = kind;
    a.speed.y = a.mLastSpeedY = -12;
    a.current.pos.y = phase == 1 ? 7 : 8; // y(.5)=start-7.125, y(1)=start-15
    w.floor = 0;
    step(a, 1);
    assert(w.cylinders == (kind != dItemNo_SMALL_KEY_e) && a.m_timer == 0);
    if (phase == 1)
        assert(a.current.pos.y == 0 && a.speed.y == 6);
    else
        assert(a.current.pos.y == .875 && a.mLastSpeedY == -12);
    step(a, 2);
    assert(a.current.pos.y == (phase == 1 ? 1.875 : 0) && a.speed.y == (phase == 1 ? 4.5 : 6));
    assert(w.sounds == (kind == dItemNo_SMALL_KEY_e ? 0 : 1) && w.cylinders == 1 + w.sounds);
    if (kind == 1 || kind == 21)
        assert(w.turns == 1);
    assert(a.current.pos.z == (kind == 16 && phase == 1 ? 6 : 8));
    // Separate, then re-enter. Each landing is allowed its own sound.
    for (int i = 0; i < 6; ++i) {
        step(a, 1);
        step(a, 2);
    }
    assert(w.sounds == (kind == dItemNo_SMALL_KEY_e ? 0 : 2));
}
void drops() {
    for (int phase : {1, 2}) {
        for (int kind : {1, 9, 16, 21})
            landing(kind, phase);
        for (bool water : {false, true}) {
            w = {};
            daItem_c a;
            a.current.pos.y = phase == 1 ? 7 : 8;
            a.speed.y = -12;
            if (water)
                w.water = 0;
            else
                w.lava = 0;
            step(a, 1);
            assert(w.deletes + w.splashes == (phase == 1));
            step(a, 2);
            assert(w.deletes == !water && w.splashes == water && w.cylinders == (water ? 2 : phase-1));
            assert(w.probes == phase);
        }
    }
    w = {};
    daItem_c a;
    a.m_itemNo = 0;
    a.speed.y = 1;
    step(a, 1);
    assert(a.speed.y == -.5f && a.gravity == -3 && a.speedF == 8);
    step(a, 2);
    assert(a.current.pos.y == 98 && a.gravity == 0 && a.speed.y == -2);
    float drift = a.speedF;
    step(a, 1);
    step(a, 2);
    assert(a.current.pos.z == 8 + drift && a.current.pos.y == 96);

    w = {};
    daItem_c b;
    b.mNoCollect = 1;
    w.floor = 99;
    step(b, 1);
    step(b, 2);
    assert(b.mWaitTimer == 0 && b.mDisappearTimer == 30 && !b.checkPlayerGet());
    assert(w.probes == 1 && w.sounds == 1);
    step(b, 1);
    step(b, 2);
    assert(b.mDisappearTimer == 29 && w.sounds == 1);
    w = {};
    daItem_c wet;
    wet.mNoCollect = 1;
    w.water = 99;
    step(wet, 1);
    step(wet, 2);
    assert(wet.mDisappearTimer == 30 && wet.mWaitTimer == 0 && w.splashes == 1);

    w = {};
    daItem_c c;
    c.m_get_timer = 9;
    step(c, 1);
    itemGetCallBack(&c, nullptr, &link, nullptr);
    assert(!w.grants && !w.cylinders && c.m_get_timer == 9);
    c.mCyl.hit = 2; // stale sword contact cannot age into eligibility
    step(c, 2);
    assert(w.cylinders == 1 && c.m_get_timer == 10 && !w.grants && !c.mCyl.hit);
    Actor other;
    itemGetCallBack(&c, nullptr, &other, nullptr);
    assert(!w.grants);
    for (int i = 0; i < 2; ++i)
        itemGetCallBack(&c, nullptr, &link, nullptr);
    assert(w.grants == 1 && w.saves == 1);
    step(c, 1);
    step(c, 2);
    assert(w.moves == 2 && w.grants == 1 && w.cylinders == 1);
}
void contact(daItem_c& a, Actor& source, fork60::pickup::Slot slot) {
    a.mCyl.hit = slot == fork60::pickup::Sword ? 2 : 0x40;
    fork60::pickup::record(gabi::ea(&a), slot, gabi::ea(&source), source.mBsPcId);
}
void pickups() {
    for (int phase : {1, 2}) for (bool sword : {false, true}) for (bool miss : {false, true}) {
        w = {};
        daItem_c a;
        a.gravity = 0;
        // Item travels +8, collector -8 per design interval. Combined
        // radius 2, so the overlap exists at exactly one of the polls.
        for (int i=1; i<=4; ++i) {
            const int before = w.cylinders;
            step(a, 2-i%2);
            if (w.cylinders != before) {
                const float dz = (8*phase - 4*i) - a.mCyl.center.z;
                const float x = miss ? 2.125f : 1.875f;
                assert(a.mCyl.center.z == 4*i);
                if (dz*dz + x*x < 4) {
                    if (sword) contact(a, link, fork60::pickup::Sword);
                    else itemGetCallBack(&a, nullptr, &link, nullptr);
                }
            }
            const bool claimed = !miss && i >= phase + int(sword);
            if (claimed) itemGetCallBack(&a, nullptr, &link, nullptr);
            assert(w.grants == claimed && w.saves == claimed);
        }
    }
    for (int cancel : {0,1,2,3}) {
        w = {};
        daItem_c a;
        a.mType = 1;
        a.mCollideSwitchNo = 8;
        step(a,1);
        assert(w.cylinders == 1);
        contact(a, cancel == 3 ? a : link, fork60::pickup::Sword);
        if (cancel == 0) ++a.mBsPcId;
        if (cancel == 1) w.enabled = false;
        if (cancel == 2) a.mNoCollect = 1;
        step(a,2);
        assert(!w.grants && !a.mCyl.hit);
        w.enabled = true;
        a.mNoCollect = 0;
        step(a,1);
        itemGetCallBack(&a,nullptr,&link,nullptr);
        assert(w.grants == 1 && w.saves == 1);
    }
    w = {};
    daItem_c expiry;
    expiry.mWaitTimer = 0;
    expiry.mDisappearTimer = 1;
    step(expiry,1);
    assert(w.cylinders == 1 && expiry.mDisappearTimer == 1);
    step(expiry,2);
    itemGetCallBack(&expiry,nullptr,&link,nullptr);
    assert(w.cylinders == 1 && w.deletes == 1 && !w.grants);
}
void pickupRateChanges() {
    using namespace fork60::pickup;
    Actor flight;
    boomerang=&flight;
    for (int n : {1,2,4}) for (bool enter : {true,false})
    for (int kind : {0,1,2}) for (int cancel : {0,1,2,3,4}) {
        w={};
        latches.clear();
        daItem_c a;
        a.mType=1;
        a.mCollideSwitchNo=8;
        const int oldN=enter?n:2, newN=enter?2:n;
        const int oldMode=enter?int(n==1):1, newMode=enter?1:int(n==1);
        for (int k=1;k<=oldN;++k) step(a,k,oldMode,oldN);
        assert(a.mCyl.center.z==a.current.pos.z);
        // Last Move before the rate change. No subsequent attack.
        if (kind!=1) contact(a,link,Sword);
        if (kind!=0) contact(a,flight,Boomerang);
        if (cancel==1) ++a.mBsPcId;
        if (cancel==2) { ++link.mBsPcId; ++flight.mBsPcId; }
        if (cancel==3) w.enabled=false;
        if (cancel==4) a.actor_status=fopAcStts_HOOK_CARRY_e;
        flight.current.pos.z=32;
        for (int k=1;k<=newN;++k) step(a,k,newMode,newN);
        assert(!a.mCyl.hit);
        assert(a.checkFlag(a.FLAG_BOOMERANG)==(!cancel && kind==1));
        if (!cancel && kind==1) {
            assert(!w.grants && a.current.pos.z==32);
            itemGetCallBack(&a,nullptr,&link,nullptr);
        }
        assert(w.grants==!cancel && w.saves==!cancel && w.pickups==!cancel);
        w.enabled=true;
        a.actor_status=0;
        for (int k=1;k<=2;++k) step(a,k);
        assert(w.grants==!cancel && w.saves==!cancel);
    }
    boomerang=nullptr;
}
void pausedPickups() {
    using namespace fork60::pickup;
    Actor flight;
    boomerang=&flight;
    enum Gap { Stop, Menu, LiveSkip, NoPause, Reuse, Cancel };
    for (auto gap : {Stop,Menu,LiveSkip,NoPause,Reuse,Cancel})
    for (int route : {0,1,2,3}) for (auto slot : {Sword,Boomerang}) {
        w={};
        latches.clear();
        daItem_c a;
        a.mType=1;
        a.mCollideSwitchNo=8;
        if (gap==NoPause) a.actor_status=fopAcStts_NOPAUSE_e;
        if (route==2) step(a,1,1,1);
        else { step(a,1); step(a,2); }
        const int age=a.m_get_timer;
        contact(a,slot==Sword?link:flight,slot);
        for (int i=0;i<(gap==Menu?18:4);++i) {
            ++wwhd_t60_step_counter;
            wwhd_t60_steps=(route==1 || route==2)?1:2;
            wwhd_t60_stepk=1+i%wwhd_t60_steps;
            wwhd_t60_tick30=wwhd_t60_stepk==wwhd_t60_steps;
            wwhd_t60_first=wwhd_t60_stepk==1;
            if (gap==Menu) fork60::hit_clock::noteActorPause();
            fork60::hit_clock::finishStep(gap!=Menu && (gap!=LiveSkip || i!=1));
            assert(!registered(gabi::ea(&a),a.mBsPcId));
        }
        if (gap==Reuse) ++a.mBsPcId;
        if (gap==Cancel) w.enabled=false;
        const int n=route==1?1:route==3?4:2;
        const bool valid=gap==Stop || gap==Menu;
        for (int k=1;k<=n;++k) step(a,k,n!=4,n);
        assert(a.m_get_timer==age+1);
        assert(!a.mCyl.hit && a.checkFlag(a.FLAG_BOOMERANG)==(valid && slot==Boomerang));
        if (valid && slot==Boomerang) itemGetCallBack(&a,nullptr,&link,nullptr);
        assert(w.grants==valid && w.saves==valid && w.pickups==valid);
        w.enabled=true;
        step(a,1); step(a,2);
        assert(w.grants==valid && w.saves==valid && w.pickups==valid);
        if (!valid) {
            contact(a,link,Sword);
            step(a,1);
            assert(w.grants==1 && w.saves==1);
        }
    }
    // An exempt item gets real turns during the freeze. A rejected
    // attack cannot become collectible when the live stamp catches up.
    for (bool cancel : {false,true}) for (int half : {1,2}) {
        w={};
        latches.clear();
        daItem_c a;
        a.mType=1;
        a.mCollideSwitchNo=8;
        a.actor_status=fopAcStts_NOPAUSE_e;
        step(a,1);
        if (half==2) step(a,2);
        contact(a,link,Sword);
        for (int k=0;k<5;++k) {
            if (k<3) fork60::hit_clock::noteActorPause();
            fork60::hit_clock::finishStep(false);
            w.enabled=!cancel || k!=0;
            step(a,1+(half+k)%2);
            assert(w.grants==!cancel && w.saves==!cancel && w.pickups==!cancel);
        }
    }
    boomerang=nullptr;
}
void competition() {
    using namespace fork60::pickup;
    Actor flight;
    flight.mBsPcId = 31;
    boomerang = &flight;
    for (int phase : {1,2}) {
        for (int tie : {0,1,2,3}) {
            w = {};
            daItem_c a;
            a.gravity = 0;
            step(a,1);
            if (phase == 2) step(a,2);
            // The drop traveled 4 per poll. A single crossing with a
            // boomerang moving -8 per poll, no continued overlap.
            flight.current.pos.z = 4*phase;
            link.current.pos.z = tie ? flight.current.pos.z : flight.current.pos.z - 16;
            assert(a.mCyl.center.z == flight.current.pos.z);
            if (tie == 1) contact(a,link,Sword);
            contact(a,flight,Boomerang);
            if (tie == 2) contact(a,link,Sword);
            if (tie == 3) itemGetCallBack(&a,nullptr,&link,nullptr);
            assert(w.grants == (tie == 3));
            flight.current.pos.z -= 8;
            a.mCyl.ClrTgHit(); // later Move or another target writer
            step(a,3-phase);
            if (tie == 0) {
                assert(a.checkFlag(a.FLAG_BOOMERANG) && !w.grants && !w.saves && !w.pickups);
                assert(a.current.pos.z == flight.current.pos.z && a.mCyl.center.z == a.current.pos.z);
                // A later sword cannot take the attached item. Delivery
                // follows the carrier and accepts a body overlap once.
                a.mCyl.hit = 2;
                flight.current.pos.z -= 8;
                step(a,phase);
                assert(!w.grants && a.checkFlag(a.FLAG_BOOMERANG));
                assert(a.mCyl.center.z == link.current.pos.z);
            } else {
                assert(!a.checkFlag(a.FLAG_BOOMERANG) && w.grants == 1);
            }
            itemGetCallBack(&a,nullptr,&link,nullptr);
            itemGetCallBack(&a,nullptr,&link,nullptr);
            step(a,t60::tick30()?1:2);
            assert(w.grants == 1 && w.saves == 1 && w.pickups == 1 && !w.deletes);
        }
        for (int cancel=0; cancel<9; ++cancel) {
            w = {};
            daItem_c a;
            Actor replacement = flight;
            a.mType = 1;
            a.mCollideSwitchNo = 1;
            step(a,1);
            if (phase == 2) step(a,2);
            contact(a,flight,Boomerang);
            switch (cancel) {
            case 0: ++a.mBsPcId; break;
            case 1: ++flight.mBsPcId; break;
            case 2: boomerang = &replacement; break;
            case 3: boomerang = nullptr; break;
            case 4: w.enabled = false; break;
            case 5: a.mNoCollect = 1; break;
            case 6: a.actor_status = fopAcStts_HOOK_CARRY_e; break;
            case 7: wwhd_t60_step_counter += 2; break;
            case 8: contact(a,link,Sword); ++link.mBsPcId; break;
            }
            step(a,3-phase);
            assert(!w.grants && !w.saves && !a.mCyl.hit);
            // An invalid sword cannot suppress a valid same-Move catch.
            assert(a.checkFlag(a.FLAG_BOOMERANG) == (cancel==8));
            if (cancel==8) {
                ++flight.mBsPcId; // reuse after attachment, before body callback
                itemGetCallBack(&a,nullptr,&link,nullptr);
                assert(!w.grants);
            }
            a.actor_status = 0;
            a.mNoCollect = 0;
            w.enabled = true;
            boomerang = &flight;
            step(a,phase);
            assert(!w.grants && !a.checkFlag(a.FLAG_BOOMERANG));
            contact(a,flight,Boomerang);
            step(a,3-phase);
            assert(a.checkFlag(a.FLAG_BOOMERANG) && !w.grants);
            itemGetCallBack(&a,nullptr,&link,nullptr);
            assert(w.grants==1 && w.saves==1 && w.pickups==1);
        }
    }
    // Contact on the last open half precedes timer expiry. An old raw
    // collision cannot start a trip on the half that expires instead.
    for (bool valid : {false,true}) {
        w = {};
        daItem_c a;
        a.mWaitTimer = 0;
        a.mDisappearTimer = 1;
        step(a,1);
        if (valid) contact(a,flight,Boomerang);
        else a.mCyl.hit = 0x40;
        step(a,2);
        assert(w.deletes == !valid && a.checkFlag(a.FLAG_BOOMERANG) == valid);
        itemGetCallBack(&a,nullptr,&link,nullptr);
        assert(w.grants == valid && w.saves == valid);
    }
    boomerang = nullptr;
}
void ownershipChanges() {
    using namespace fork60::pickup;
    for (int phase : {1,2}) for (bool script : {false,true}) {
        w = {};
        daItem_c a;
        a.mType = 1;
        step(a,1);
        if (phase==2) step(a,2);
        contact(a,link,Sword);
        // Changed since registration. Neither the old Co callback nor
        // the raw target slot authorizes a reward in the new state.
        if (script) a.mAction = daItemAct_THROW_TO_PLAYER_e;
        else a.actor_status = fopAcStts_HOOK_CARRY_e;
        itemGetCallBack(&a,nullptr,&link,nullptr);
        step(a,3-phase);
        assert(!w.grants && !w.saves && !a.mCyl.ChkTgHit());
        a.mAction = 0;
        a.actor_status = 0;
        step(a,phase);
        assert(!w.grants);
        contact(a,link,Sword);
        step(a,3-phase);
        assert(w.grants==1 && w.saves==1);
    }
}
void scriptedRewards() {
    w = {};
    daItem_c sword, shield;
    sword.mType = shield.mType = 1;
    sword.m_itemNo = dItemNo_SWORD_e;
    shield.m_itemNo = dItemNo_SHIELD_e;
    scriptItem = &shield;
    step(sword,1);
    itemGetCallBack(&sword,nullptr,&link,nullptr);
    assert(!w.cylinders && !sword.mItemStatus && !shield.mItemStatus);
    step(sword,2);
    itemGetCallBack(&sword,nullptr,&link,nullptr);
    assert(sword.mItemStatus == sword.STATUS_INIT_GET_DEMO && shield.mItemStatus == shield.STATUS_INIT_GET_DEMO);
    shield.mItemStatus = shield.STATUS_WAIT_GET_DEMO;
    itemGetCallBack(&shield,nullptr,&link,nullptr);
    assert(shield.mItemStatus == shield.STATUS_WAIT_GET_DEMO && !w.grants && !w.saves);
    scriptItem = nullptr;
}
void throws() {
    w = {};
    daBoko_c release;
    release.mNowMode = release.Mode_PLAYER_CARRY_e;
    release.mCurrentProc = 0x020C3480;
    hand.m.m[1][3] = 150;
    step(release, 1);
    step(release, 2);
    assert(!w.moves && release.current.pos.y == 150);
    release.actor_status = 0;
    release.mbThrow = 1;
    w.attack = true;
    step(release, 1);
    assert(!w.moves && release.mbThrow);
    step(release, 2);
    assert(w.moves == 1 && release.current.pos.z == 70 && release.mThrowGravityDelay == 1 && !w.attack);
    step(release, 1);
    step(release, 2);
    assert(w.moves == 3 && release.current.pos.z == 140 && !release.mThrowGravityDelay && release.gravity == -3);
    for (int type : {0, 1, 2, 3, 4, 5}) {
        w = {};
        daBoko_c b;
        b.mParameters = type;
        b.mThrowGravityDelay = 1;
        b.gravity = 0;
        b.speedF = 70;
        step(b, 1);
        assert(b.mThrowGravityDelay == 1 && w.attacks == 1 && b.current.pos.z == 35);
        assert(b.mCps.mStart.z == -2 && b.mCps.mEnd.z == 37 && w.hits == 1);
        assert(wwhd_t60_latch_pending(gabi::ea(&b.mCps)+fork60::projectile::First,t60_step_counter()));
        step(b, 2);
        assert(!b.mThrowGravityDelay && b.gravity == -3 && b.current.pos.y == 100);
        // The whole interval is available to slower targets. Actual hit
        // delivery to either category is checked at the server separately.
        assert(b.mCps.mStart.z == -2 && b.mCps.mEnd.z == 72 && w.hits == 2 && w.attacks == 2);
        assert(wwhd_t60_latch_pending(gabi::ea(&b.mCps)+fork60::projectile::Continue,t60_step_counter()));
        step(b, 1);
        assert(b.current.pos.y == 98.875);
    }
    for (float wall : {36.f, 37.f, 38.f, 72.f, 72.125f}) {
        w = {};
        daBoko_c a;
        a.gravity = 0;
        a.speedF = 70;
        w.wall = wall;
        step(a, 1);
        assert(w.attacks == 1 && w.sounds == (wall <= 37));
        assert(a.mCps.mEnd.z == std::fmin(wall,37.f));
        if (wall <= 37)
            assert(a.mNowMode == 1 && a.speedF == 17.5);
        step(a, 2);
        assert(w.attacks == 2 && w.hits == 2);
        assert(w.farHits == 2*(wall >= 37)); // centre-line extent, no radial narrow phase here
        const auto tag = wall <= 37 ? fork60::projectile::Stopped : fork60::projectile::Continue;
        assert(wwhd_t60_latch_pending(gabi::ea(&a.mCps)+tag,t60_step_counter()));
        assert(w.sounds == (wall <= 72) && w.random == 2 * w.sounds);
        assert(a.mCps.mEnd.z == std::fmin(wall, 72.f));
        if (wall <= 37)
            assert(a.current.pos.z == 26.25 && a.current.pos.y == 98.875);
        else
            assert(a.current.pos.z == 70);
    }
    w = {};
    daBoko_c b;
    b.mParameters = 0;
    b.mFlameTimer = 50;
    w.wet = true;
    w.water = 99;
    step(b, 1);
    w.wet = false;
    step(b, 2);
    assert(!b.mFlameTimer && w.splashes == 1 && !w.flames);
    w = {};
    daBoko_c c;
    c.procMove_init();
    c.current.pos.y = 9;
    c.speed.y = -12;
    w.tipHeight = -3;
    w.floor = 0;
    step(c, 1);
    assert(c.speed.y == 6.75 && c.current.pos.y == 3 && c.mGroundSnapCount == 4);
    step(c, 2);
    assert(c.current.pos.y == 5.25 && c.speed.y == 5.25 && w.sounds == 1);
    w = {};
    daBoko_c d;
    d.procMove_init();
    d.mRotAngleSpeed = 2001;
    step(d, 1);
    step(d, 2);
    assert(d.shape_angle.x == 2001);
    w = {};
    daBoko_c e;
    e.procMove_init();
    e.current.pos.y = 4;
    e.speed.y = -1;
    w.tipHeight = -3;
    w.floor = 0;
    step(e, 1);
    step(e, 2);
    assert(w.sounds == 1 && e.mGroundSnapCount == 4 && e.speedF == 8 * .7f);
    w = {};
    daBoko_c f;
    f.procMove_init();
    f.current.pos.y = 4;
    f.speed.y = -1;
    w.tipHeight = -3;
    w.floor = 0;
    step(f, 1);
    w.floor = .5;
    ++m_ground_check.mPolyIndex;
    step(f, 2);
    assert(w.sounds == 2 && f.mGroundSnapCount == 3);
    w = {};
    daBoko_c hit;
    w.attack = true;
    step(hit, 1);
    step(hit, 2);
    assert(w.random == 3 && w.sounds == 1 && !w.attacks && hit.mNowMode == hit.Mode_MOVE_e);
    w = {};
    daBoko_c early;
    early.speedF = 70;
    early.gravity = 0;
    step(early,1);
    assert(w.attacks == 1 && early.current.pos.z == 35);
    w.attack = true;
    step(early,2);
    // Zero scatter returns the same yaw. The remaining half uses the
    // impact speed (70 / 4), without another damaging sweep.
    assert(w.attacks == 1 && early.current.pos.z == 43.75f && early.mNowMode == early.Mode_MOVE_e);
    assert(w.random == 3 && w.sounds == 1);
}
void controls() {
    for (int n : {1, 2, 4}) {
        w = {};
        daItem_c a;
        daBoko_c b;
        for (int k = 1; k <= n; ++k) {
            step(a, k, 0, n);
            step(b, k, 0, n);
            assert(w.probes == (k == n ? 2 : 0));
        }
        assert(a.current.pos.y == 97 && b.current.pos.y == 97 && !w.lines);
    }
    w = {};
    daItem_c a;
    a.actor_status = fopAcStts_HOOK_CARRY_e;
    step(a, 1);
    assert(!w.moves);
    a.actor_status = 0;
    step(a, 2);
    assert(w.moves == 1 && a.current.pos.y == 97);
    a.mStts.m_cc_move.x = 4;
    step(a, 1);
    step(a, 2);
    assert(w.moves == 2 && a.current.pos.x == 4);
    a.mStts.m_cc_move.x = 0;
    step(a, 1);
    a.mStts.m_cc_move.x = 4;
    a.current.pos.y = 1000;
    a.speed.y = 10;
    step(a, 2);
    assert(a.current.pos.x == 8 && a.current.pos.y == 1003.875);
    a.mStts.m_cc_move.x = 0;
    step(a, 1);
    a.actor_status = fopAcStts_HOOK_CARRY_e;
    a.current.pos.y = 300;
    step(a, 2);
    assert(a.current.pos.y == 300);
    a.actor_status = 0;
    step(a, 1);
    a.mBsPcId++;
    a.current.pos.y = 100;
    a.speed.y = 0;
    step(a, 2);
    assert(a.current.pos.y == 97);
    w = {};
    daItem_c s;
    s.mCyl.hit = 2;
    step(s, 1, 0);
    assert(!w.moves && !w.grants);
    step(s, 2, 0);
    assert(w.moves == 1 && w.grants == 1 && w.saves == 1);
    w = {};
    daItem_c hidden;
    hidden.mSpawnSwitchNo = 1;
    w.enabled = false;
    step(hidden, 1);
    step(hidden, 2);
    assert(!w.moves && !w.cylinders && !hidden.m_timer);
    step(hidden, 1);
    w.enabled = true;
    step(hidden, 2);
    assert(w.moves == 1 && w.cylinders == 1 && hidden.current.pos.y == 97);
    w = {};
    daItem_c carried;
    for (int flag : {carried.FLAG_HOOK, carried.FLAG_BOOMERANG}) {
        carried.mFlag = flag;
        step(carried, 1);
        assert(!w.moves);
    }
    carried.mFlag = 0;
    for (int kind : {dItemNo_SWORD_e, dItemNo_SHIELD_e, dItemNo_HD_THROWN_ITEM_e, dItemNo_TINGLE_BOTTLE_e}) {
        carried.m_itemNo = kind;
        step(carried, 1);
        assert(!w.moves);
    }
    carried.m_itemNo = 1;
    carried.mAction = daItemAct_THROW_TO_PLAYER_e;
    step(carried, 1);
    assert(!w.moves);
    carried.mAction = 0;
    carried.mItemStatus = carried.STATUS_WAIT_BOSS1;
    step(carried, 1);
    assert(!w.moves);
    w = {};
    daBoko_c b;
    b.mNowMode = b.Mode_PLAYER_CARRY_e;
    step(b, 1);
    step(b, 2);
    assert(!w.moves);
    b.mNowMode = b.Mode_THROW_e;
    b.mSpawnDelay = 1;
    step(b, 1);
    step(b, 2);
    assert(!w.moves && !b.mSpawnDelay);
    step(b, 1);
    step(b, 2);
    assert(w.moves == 2);
}
int main() {
    for (float v : {19.f, -98.f, -99.f, -100.f}) {
        flight<daItem_c>(v);
        flight<daBoko_c>(v);
    }
    drops();
    pickups();
    pickupRateChanges();
    pausedPickups();
    competition();
    ownershipChanges();
    scriptedRewards();
    throws();
    controls();
    std::puts("Hybrid Boko and drops: offline actor checks passed");
}
