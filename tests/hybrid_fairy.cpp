// Controlled poses and engine services. The production cylinder intersection,
// catch decisions and body-hit read are extracted in fairy.inc.
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <initializer_list>

#define CHECK(expr) do { if (!(expr)) { std::fprintf(stderr, "line %d: %s\n", __LINE__, #expr); std::exit(1); } } while (0)
using BOOL = int;
using f32 = float;
using u32 = uintptr_t; // guest addresses are native pointers in this fixture
using u16 = uint16_t;
using s16 = int16_t;
using s32 = int32_t;
using u8 = uint8_t;
using s8 = int8_t;
template<class T> using be = T;
constexpr int TRUE = 1, FALSE = 0, dEvtCmd_INCATCH_e = 6, dEvtCnd_CANCATCH_e = 64,
    dItemNo_FAIRY_BOTTLE_e = 0x57, dItemNo_RECOVER_FAIRY_e = 0x16, dEvtMode_DEMO_e = 2;
namespace gabi {
template<class T> T* at(u32 p) { return reinterpret_cast<T*>(p); }
u32 ea(const void* p) { return reinterpret_cast<u32>(p); }
template<class T> struct Local {
    T val{};
    T* get() { return &val; }
    T* operator->() { return get(); }
};
float fadds_ppc(float a,float b) { return a+b; }
float fsubs_ppc(float a,float b) { return a-b; }
float fmuls_ppc(float a,float b) { return a*b; }
float fmadds(float a,float b,float c) { return std::fma(a,b,c); }
}
struct cXyz { float x{}, y{}, z{}; };
struct cM3dGCyl { cXyz mCenter; float mRadius, mHeight; };
void checkFloat(float v,const char*,int,const char*) { CHECK(std::isfinite(v)); }
float cM3dSDK_sqrtfHD(float v) { return std::sqrt(v); }
struct fopAc_ac_c {
    cXyz attention;
    struct { u16 mCondition{}, mCommand{}; } eventInfo;
    struct { cXyz pos; struct { s16 y{}; } angle; s8 roomNo{}; } current, home;
    u32 id{};
};
namespace AttentionHD {
struct Catch {
    u32 mRequestActorID{}, mRequestPriority{}, mCatghTargetID{};
    float mDistance{};
    u8 mCatchItemNo{}, mChangeItem{};
};
template<class T> T* view(u32 addr) { return gabi::at<T>(addr); }
}
struct EventAttention {
    AttentionHD::Catch mCatch;
    int mLook{};
    u8& mCatchChgItem = mCatch.mChangeItem;
};
struct dComIfG_inf_c {
    struct {
        EventAttention mAttention;
        struct { struct { fopAc_ac_c* ptr{}; auto get() { return ptr; } } mpPlayer; } mPlayerInfo[1];
        int mCcS{};
    } play;
} world;
auto* play() { return &world; }
auto* dComIfGp_get() { return play(); }
auto& attention = world.play.mAttention.mCatch;
constexpr int AC_ATTN_POS = 0;
u32 getID(u32 actor) { return gabi::at<fopAc_ac_c>(actor)->id; }
u32 player0() { return gabi::ea(world.play.mPlayerInfo[0].mpPlayer.ptr); }
void att1_cXyz_mi(u32 a, u32 v, u32 b) {
    auto p = gabi::at<fopAc_ac_c>(a)->attention, q = gabi::at<fopAc_ac_c>(b)->attention;
    *gabi::at<cXyz>(v) = {p.x-q.x, p.y-q.y, p.z-q.z};
}
float absXZ(u32 v) { auto p = gabi::at<cXyz>(v); return std::hypot(p->x,p->z); }
int globe_angle(u32 v, u32) {
    auto p = gabi::at<cXyz>(v);
    return std::lround(std::abs(std::atan2(double(p->x), double(p->z))) * 32768 / std::acos(-1.));
}
struct EventOrder { u32 mActor1{}, mActor2{}; } pending;
struct EventControl {
    s16 mEventId = -1;
    int mMode{}, mItemNo{}, mEventFlag{};
    void setParam(u32) {}
    BOOL catchCheck(u32);
    bool order(u32) { return false; }
} event;
auto* evmng() { return &event; }
void JUT_ASSERT_fail(const char*, int, const char*) { CHECK(false); }

namespace Link07 {
enum { dItemNo_WATER_BOTTLE_e = 0x56, dItemNo_EMPTY_BOTTLE_e = 0x50, JA_SE_LK_SCOOP_WATER, daPyStts0_SHIP_RIDE_e };
}
struct J3DFrameCtrl { float f{}; float getFrame() { return f; } };
struct daPy_demo_c { enum { TYPE_SPECIAL_e = 5 }; int mDemoType{}; };
struct daPy_lk_c : fopAc_ac_c {
    J3DFrameCtrl mFrameCtrlUnder[1];
    int mProcVar6{}, mProcVar7{}, mProcVar2{}, mReadyItemBtn{}, mEquipItem{}, m355E{}, mModeFlg{}, mGameOverId{};
    int ready = Link07::dItemNo_EMPTY_BOTTLE_e;
    float mWaterY = -100, m35A0 = 15;
    daPy_demo_c mDemo;
    int getReadyItem() { return ready; }
    void setBottleModel(int item) { mEquipItem = item; }
    void setShipRidePosUseItem() {}
    BOOL procBottleSwing();
} hero;
int heals, bottles, sounds;
float lifeRequested;
fopAc_ac_c* target;
u32 lk_att_getCatchTarget() { return target && attention.mCatghTargetID == target->id ? gabi::ea(target) : 0; }
void Link07_orderCatchEvent(daPy_lk_c* p, u32 a) { pending = {gabi::ea(p), a}; }
int dComIfGp_event_getPreItemNo() { return event.mItemNo; }
void Link07_setEquipBottleItemIn(int, int, u32 item) { CHECK(item == dItemNo_FAIRY_BOTTLE_e); ++bottles; }
#define SAVE_OFF(field) 0
int dComIfGs_ea() { return 0; }
float lkT60_endRate(J3DFrameCtrl*) { return 1; }
float lkT60_endFrame(J3DFrameCtrl* ctrl) { return ctrl->f; }
// Unreachable water and animation-end branches.
#define seStartOnlyReverb(...) CHECK(false)
#define lk_stageNameIs(...) false
#define dComIfGs_checkBottle(...) false
#define Link07_resetItemRecordTimer(...) CHECK(false)
#define dComIfGp_checkPlayerStatus0_l(...) false
#define setBlendMoveAnime(...) CHECK(false)
#define checkEndMessage(...) false
#define dComIfGp_event_reset() CHECK(false)
#define endDemoMode() CHECK(false)
#define procBottleGet_init() CHECK(false)
#define procShipPaddle_init() CHECK(false)
#define checkNextMode(...) CHECK(false)

namespace CollisionHD {
struct dCcD_GObjInf {
    enum { kHit = 1, dCcG_CoRPrm_HitNoActor_e = 1 };
    struct { int mRPrm{}; } mObjCo;
    struct { int mRPrm{}; bool live{}; bool GetAc() { return live; } } mGObjCo;
    cXyz mCyl;
    bool registered{};
    u32 ChkCoHit();
};
}
using Cylinder = CollisionHD::dCcD_GObjInf;
void fa1_cylinderSetCenter(cXyz* c, cXyz* pos) { *c = *pos; }
void fa1_collisionSet(int*, Cylinder* c) { CHECK(!c->registered); c->registered = true; }
BOOL fa1_cylinderCheckCoHit(Cylinder* c) { return c->ChkCoHit(); }
namespace fork60 { int active; int mode() { return active; } }
namespace t60 { int count; int steps() { return count; } }
namespace t60w {
bool mid, open;
bool begin(void*, int) { CHECK(!open); open = !mid; return mid; }
void end(void*, int, bool) { CHECK(open); open = false; }
}
namespace fa1_t60 { constexpr int kOps = 1; }
struct daNpc_Fa1_c : fopAc_ac_c {
    enum { Mode_NORMAL_MOVE_e, Mode_PLAYER_MOVE_e, Mode_ESCAPE_MOVE_e, Type_BABA_e = 3 };
    int mMode{}, mSubMode{}, mStatus = 1, mType = 1;
    u16 mTimer = 12;
    s16 mOrbitSpeed{};
    float mPlayerR{}, gravity{}, maxFallSpeed{}, speedF{};
    struct { s16 mNeckAngle{}; } mMcaMorfCallback1;
    struct { s16 y{}; } shape_angle;
    struct { void* get() { return nullptr; } } mpMorf, mpEmitter;
    cXyz speed, mPlayerOffset;
    Cylinder mCyl;
    int deletes{};
    BOOL _execute(), checkBinCatch();
    void normal_move(), init_get_player_move(), get_player_move(), init_escape_move(), escape_move();
    void position_move(float,float);
    void straight() {}
    void BGCheck() {}
    void findPlayer() {}
    void setPointLightParam() { CHECK(false); }
    void setMtx() { attention = current.pos; }
} fairy;
namespace fa1_hd {
using Attention = EventAttention;
using MovePtmf = void (daNpc_Fa1_c::*)();
struct EmitterRatePrefix { float mRate; };
}
fa1_hd::MovePtmf moveProc[] = {&daNpc_Fa1_c::normal_move, &daNpc_Fa1_c::get_player_move, &daNpc_Fa1_c::escape_move};
fa1_hd::MovePtmf moveSubProc[] = {&daNpc_Fa1_c::straight};
// Fa1 l_hioInitial. Freeze horizontal travel to vary the contact independently.
struct {
    struct {
        int mCatchAngle = 8192, mGetTimer = 45, mEscapeTimer = 300;
        float mCatchHorizontalDist = 200, mCatchUpDist = 100, mCatchDownDist = -50;
        float mNormalSpeed{}, mEscapeGravity = 8, mEscapeMaxSpeed = 12, mGetRiseSpeed = 3.5f;
        int mGetOrbitSpeed = 4000, mGetOrbitAccel = 85, mGetOrbitSpeedMax = 5000;
    } prm;
} l_HIO;
constexpr float l_moveHeight = 10, l_one = 1, l_zero = 0, l_playerRadius = 60;
constexpr int l_lookRadius = 1, l_lookUpper = 1, l_lookLower = -1, JA_SE_OBJ_FAILY_GET = 1;
void fa1_attentionCatchRequest(AttentionHD::Catch&, fopAc_ac_c*, int, s16, int, float, float, float);
void fa1_attentionLookRequest(int, void*, int, int, float, float, float) {}
void fa1_morfPlay(void*,int,int,int) {}
void fopAcM_delete(daNpc_Fa1_c* a) { ++a->deletes; }
void fa1_seStart(int, cXyz*, void*, int) { ++sounds; }
int fa1_getReverb(int) { return 0; }
void dComIfGp_setItemLifeCount(float amount) { ++heals; lifeRequested += amount; }
void item_func_recover_faily();
void execItemGet(int item) { CHECK(item == dItemNo_RECOVER_FAIRY_e); item_func_recover_faily(); }
void Fa1_speedAnimation(void*) {}
float cM_ssin(u16 a) { return std::sin(a * 0.0000958738f); }
float cM_scos(u16 a) { return std::cos(a * 0.0000958738f); }
void fa1_vectorAdd(cXyz* a, cXyz* r, cXyz* b) { *r = {a->x+b->x,a->y+b->y,a->z+b->z}; }
void Fa1_copyPosition(daNpc_Fa1_c* a, cXyz* p) { a->current.pos = *p; }
void fopAcM_posMove(daNpc_Fa1_c* a, void*) { fa1_vectorAdd(&a->current.pos,&a->current.pos,&a->speed); }

#include "fairy.inc"

void fa1_attentionCatchRequest(AttentionHD::Catch& c, fopAc_ac_c* actor, int item, s16 angle, int priority,
                               float radius, float up, float down) {
    dAttCatch_c_request(gabi::ea(&c),gabi::ea(actor),item,radius,up,down,angle,priority);
}

// Model the pot still at its placement on break. The drop uses current.pos.
// Hold the fairy still to isolate relative motion and the first competing hit.
void placeLink(float distance) {
    hero.current.pos = {fairy.home.pos.x, 6000, 650-distance};
    hero.attention = hero.current.pos;
}
void reset(float x, bool hybrid = true, int steps = 2) {
    fork60::active = hybrid;
    t60::count = steps;
    hero = {};
    fairy = {};
    target = &fairy;
    fairy.id = 70;
    fairy.current.pos = fairy.home.pos = fairy.attention = {x,6000,650};
    world.play.mPlayerInfo[0].mpPlayer.ptr = &hero;
    pending = {};
    event = {};
    heals = bottles = sounds = 0;
    lifeRequested = 0;
    dAttCatch_c_init(gabi::ea(&attention));
    placeLink(60);
}
// Scene event selection precedes the next attention publication. The fixture
// models a single queue slot and one eligible pair of synthetic cylinders.
bool scene() {
    bool accepted = pending.mActor1 && event.catchCheck(gabi::ea(&pending));
    pending = {};
    dAttCatch_c_proc(gabi::ea(&attention));
    return accepted;
}
void swing(float frame) {
    hero.mFrameCtrlUnder[0].f = frame;
    CHECK(hero.procBottleSwing());
}
void step(bool mid) {
    CHECK(!fairy.deletes);
    t60w::mid = mid;
    if (!mid) fairy.eventInfo.mCondition = 0;
    CHECK(fairy._execute() && !t60w::open);
    auto& c = fairy.mCyl;
    if (!c.registered) return;
    CHECK(!mid);
    c.registered = false;
    auto p = c.mCyl, q = hero.current.pos;
    // l_cyl_src + 0x30 and Link's ordinary 30-unit radius. Assume an
    // upright pose, both feet level and the neck 80 units above them.
    cM3dGCyl fa{p,10,20}, lk{q,30,80+40.1f};
    float depth;
    bool overlap = cM3d_Cross_CylCylDepth(&fa,&lk,&depth);
    c.mObjCo.mRPrm = overlap;
    c.mGObjCo.live = overlap;
}
void prime() {
    step(true);
    CHECK(fairy.mTimer == 12 && !fairy.eventInfo.mCondition && !lk_att_getCatchTarget());
    step(false);
    CHECK(fairy.mTimer == 11 && !fairy.mCyl.ChkCoHit() && !scene());
    CHECK(lk_att_getCatchTarget() == gabi::ea(target));
}
void finishHeal() {
    CHECK(fairy.mMode == fairy.Mode_PLAYER_MOVE_e && sounds == 1 && !bottles && !heals);
    for (int remaining = l_HIO.prm.mGetTimer; remaining; --remaining) {
        step(true);
        CHECK(!heals && fairy.mTimer == remaining);
        step(false);
        CHECK(fairy.mTimer == remaining-1 && sounds == 1 && heals == (remaining == 1));
    }
    CHECK(fairy.deletes == 1 && !bottles && lifeRequested == 40);
}
void gates() {
    reset(800);
    prime();
    for (float f : {0.6f,0.999f,1.f,1.2f,1.8f,2.4f,3.f,3.6f,4.f,4.001f,4.2f}) {
        pending = {};
        swing(f);
        CHECK(bool(pending.mActor1) == (f >= 1 && f <= 4));
    }
    hero.ready = dItemNo_FAIRY_BOTTLE_e;
    swing(2);
    CHECK(!pending.mActor1);
    for (auto p : {cXyz{0,100,200}, cXyz{0,-50,200}, cXyz{40,0,40}, cXyz{0,101,40},
                   cXyz{0,-51,40}, cXyz{0,0,201}, cXyz{41,0,40}}) {
        reset(15);
        hero.attention = {};
        fairy.attention = p;
        CHECK(!fairy.checkBinCatch() && !scene());
        CHECK(bool(lk_att_getCatchTarget()) == (p.z <= 200 && p.y <= 100 && p.y >= -50 && p.x <= p.z));
    }
    reset(800);
    prime();
    swing(2);
    fairy.eventInfo.mCondition = 0;
    CHECK(!scene() && !hero.eventInfo.mCommand && !fairy.eventInfo.mCommand);
    swing(2);
    CHECK(!pending.mActor1);
    // A hit flag with a missing actor is insufficient unless explicitly marked.
    auto& c = fairy.mCyl;
    c.mObjCo.mRPrm = 1;
    CHECK(!c.ChkCoHit());
    c.mGObjCo.mRPrm = 1;
    CHECK(c.ChkCoHit());
    c.mObjCo.mRPrm = 0;
    CHECK(!c.ChkCoHit());
}
void priorHit(bool early) {
    reset(15);
    placeLink(10);
    step(false);
    CHECK(fairy.mCyl.ChkCoHit() && !scene());
    placeLink(60);
    if (early) swing(3.6f);
    step(true);
    if (!early) swing(1.2f);
    CHECK(pending.mActor1);
    step(false); // the earlier contact has already won before event selection
    CHECK(!scene() && !hero.eventInfo.mCommand);
    finishHeal();
}
void reentry() {
    reset(15);
    prime();
    swing(3.6f);
    CHECK(pending.mActor1);
    pending = {}; // cancelled before selection
    placeLink(201);
    step(true);
    step(false);
    CHECK(!scene() && !lk_att_getCatchTarget());
    placeLink(60);
    step(true);
    swing(1.2f);
    CHECK(!pending.mActor1);
    step(false);
    CHECK(!scene() && lk_att_getCatchTarget());
    ++fairy.id; // same storage, different process before the swing reads the list
    swing(1.8f);
    CHECK(!pending.mActor1);
    step(true);
    step(false);
    CHECK(!scene() && lk_att_getCatchTarget());
    swing(2.4f);
    step(true);
    step(false);
    CHECK(scene());
    swing(3.f);
    step(true);
    step(false);
    CHECK(bottles == 1 && !sounds && !heals && fairy.deletes == 1);
}
void rejected(bool early) {
    reset(800);
    prime();
    if (early) swing(3.6f);
    step(true);
    if (!early) swing(1.2f);
    CHECK(pending.mActor1);
    pending = {}; // another event won
    placeLink(10);
    step(false);
    CHECK(!scene());
    step(true);
    step(false);
    finishHeal();
}
int failures;
void accepted(float x, bool early, bool expiry, bool overlap, bool single=false) {
    reset(x);
    prime();
    if (expiry) fairy.mTimer = 1;
    // 1.2 animation frames per original turn. Cross the end of the
    // window after an opening request, or enter it on the closing half.
    swing(early ? 3.6f : 0.6f);
    CHECK(bool(pending.mActor1) == early);
    step(true);
    swing(early ? 4.2f : 1.2f);
    CHECK(pending.mActor2 == gabi::ea(target));
    placeLink(overlap ? 39.75f : 40.25f);
    step(false);
    CHECK(bool(fairy.mCyl.ChkCoHit()) == overlap);
    CHECK(fairy.mMode == (expiry ? fairy.Mode_ESCAPE_MOVE_e : fairy.Mode_NORMAL_MOVE_e));
    // The next scene may have only one game step. The command still
    // belongs to both actors regardless of the pair that requested it.
    if (single) t60::count = 1;
    CHECK(scene() && event.mItemNo == dItemNo_FAIRY_BOTTLE_e);
    if (!single) {
        step(true);
        swing(early ? 4.8f : 1.8f);
        CHECK(bottles == 1 && !fairy.deletes && !sounds && !heals);
    }
    step(false);
    swing(early ? 5.4f : 2.4f);
    if (bottles != 1 || sounds || heals || fairy.deletes != 1) {
        ++failures;
        const int immediate = fairy.deletes;
        // Follow an unconsumed fairy through the delayed reward or escape.
        for (int i = 0; i <= l_HIO.prm.mGetTimer && !fairy.deletes; ++i) {
            step(true);
            step(false);
        }
        std::fprintf(stderr, "x=%.0f early=%d expiry=%d overlap=%d immediate=%d bottles=%d sounds=%d heals=%d deletes=%d\n",
                     x, early, expiry, overlap, immediate, bottles, sounds, heals, fairy.deletes);
    }
}
int main() {
    gates();
    reentry();
    for (bool early : {false,true}) {
        priorHit(early);
        rejected(early);
        for (float x : {800.f,15.f})
            for (bool expiry : {false,true})
                for (bool overlap : {false,true})
                    for (bool single : {false,true})
                        accepted(x,early,expiry,overlap,single);
    }
    CHECK(!failures);
    // Scope the original CO-first rule to stock and legacy True logic.
    for (int count : {1,2,4}) {
        reset(800,false,count);
        placeLink(10);
        step(false);
        fairy.eventInfo.mCommand = dEvtCmd_INCATCH_e;
        step(false);
        CHECK(!fairy.deletes && sounds == 1);
    }
    std::puts("Fairy catch, attention, swing, prior hit, rejection, expiry and recovery passed");
}
