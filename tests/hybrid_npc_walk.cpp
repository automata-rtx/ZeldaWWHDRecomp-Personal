// Offline. Run tests/hybrid_npc_walk.ps1 to include the actual mover and floor checks.
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <type_traits>
#include "hybrid_reference.h"
#define GABI_GAME_BUILD 1
#include "d/fork_hybrid.h"

static unsigned mode = 1;
extern "C" {
unsigned wwhd_fork_hybrid() { return mode; }
static unsigned routeLatch = ~0u, modelLatch = ~0u;
void wwhd_t60_latch_set(unsigned key, unsigned id) {
    if (key == 0x822700e1u) { modelLatch = id; return; }
    assert(key == 0x822700e0u);
    routeLatch = id;
}
int wwhd_t60_latch_pending(unsigned key, unsigned id) {
    if (key == 0x822700e1u) return modelLatch == id;
    return key == 0x822700e0u && routeLatch == id;
}
unsigned wwhd_t60_step_counter, wwhd_t60_steps = 2, wwhd_t60_tick30, wwhd_t60_first = 1;
float wwhd_t60_dt = .5f;
}
struct Vec { float x, y, z; void copy(const Vec& other) { *this = other; } };
using f32 = float;
using u32 = unsigned;
using u16 = unsigned short;
using u8 = unsigned char;
using BOOL = int;
using cXyz = Vec;
struct cBgW { u8 m_flags = 0; } room;
using cBgWMesh = cBgW;
struct MeshPointer {
    cBgW* p = &room;
    cBgW* get() { return p; }
    operator bool() const { return p != nullptr; }
};
struct cBgS_PolyInfo {
    unsigned mPolyIndex = 0, mBgIndex = 0, mActorId = 123;
    MeshPointer mpBgW;
};
struct cBgS_ChkElm {
    enum { USED = 1 };
    unsigned m_flags = USED, m_actor_id = 123;
    MeshPointer m_bgw_base_ptr;
};
struct cBgS {
    enum { INVALID_POLY = 65535, MAX_BG = 1 };
    cBgS_ChkElm m_chk_element[1];
    bool ChkPolySafe(cBgS_PolyInfo*);
};
namespace BgSystemHD {
using cBgS_PolyInfo = ::cBgS_PolyInfo;
using dBgW = cBgW;
struct dBgS : cBgS { bool ChkMoveBG(cBgS_PolyInfo*); } world;
}
static auto* dComIfG_Bgsp() { return &BgSystemHD::world; }
static unsigned dComIfGp_ea() { return 0; }
static cBgW* BgAPI_cBgS_GetBgWPointer(unsigned, cBgS_PolyInfo* p) { return p->mpBgW.get(); }
namespace gabi {
template<class R> R call(unsigned address, BgSystemHD::dBgS* bg, cBgS_PolyInfo* p) {
    if (address == 0x02008254) return bg->ChkPolySafe(p);
    assert(address == 0x024EEABC);
    return bg->ChkMoveBG(p);
}
static float fadds_ppc(float a, float b) { return a + b; }
static float fmuls_ppc(float a, float b) { return a * b; }
static float fsubs_ppc(float a, float b) { return a - b; }
static unsigned ea(const void*) { return 0; }
}
struct Actor {
    struct Place { Vec pos; struct { short y; } angle; } current{}, old{};
    Vec speed{};
    float speedF = 4, gravity = -9, maxFallSpeed = -100;
    unsigned demoActorID = 0, mBsPcId = 7;
    struct { unsigned mCommand; } eventInfo{};
    struct { Vec m_cc_move; } mStts{};
    int moves = 0, corrections = 0;
    float wall = 1e6f, lastSweep = 0, attempted = 0;
    int clips = 0;
    struct Ground {
        Actor* a;
        cBgS_PolyInfo m_gnd{};
        unsigned m_flags = 0x20;
        bool hit = true;
        bool ChkGroundHit() { return hit; }
        unsigned ChkWallHit() { return m_flags & 0x10; }
        void CrrPos(BgSystemHD::dBgS*) {
            m_flags = 0x20;
            a->correctionDt = t60::dt();
            assert(a->correctionDt == a->lastDt);
            ++a->corrections;
            assert(a->corrections == a->moves);
            a->lastSweep = a->old.pos.x;
            a->attempted = a->current.pos.x;
            if (a->attempted > a->wall) {
                m_flags |= 0x10;
                ++a->clips;
                a->current.pos.x = a->wall;
            }
            a->current.pos.y = a->speed.y = 0;
        }
    } mObjAcch{this};
    float lastDt = 0, correctionDt = 0;
};
using fopAc_ac_c = Actor;
struct ActorManagerSinCos { float sin, cos; } sincosTable{1, 0};
static Actor* active;
static Actor* actorMngActor(unsigned) { return active; }
template<class T> static T* actorMngView(unsigned address) {
    if constexpr (std::is_same_v<T, cXyz>)
        return address == 0x314 ? &active->current.pos : &active->mStts.m_cc_move;
    else {
        static ActorManagerSinCos turn{0, 1};
        return address == 16 ? &turn : &sincosTable;
    }
}
using s16 = short;
using s32 = int;
template<class T> using be = T;
using gabi::fadds_ppc;
using gabi::fmuls_ppc;
using gabi::fsubs_ppc;
static constexpr float zeroValueHD = 0;
#include "npc_walk.inc"
static void fopAcM_posMoveF(Actor* a, Vec* push) {
    assert(push == &a->mStts.m_cc_move);
    ++a->moves;
    a->lastDt = t60::dt();
    active = a;
    fopAcM_posMoveFRegister(0, 1);
}
namespace gabi {
template<class T> struct Local {
    T v{};
    T* get() { return &v; }
    T* operator->() { return &v; }
    operator T*() { return &v; }
};
static int ftoi(float x) { return int(x); }
}
struct Kf1Path { int mClosed = 1; } path;
using Pf1Path = Kf1Path;
template<class T> T* Pf1_view(T* p) { return p; }
template<class T> T* Kf1_view(T* p) { return p; }
struct dNpc_PathRun_c {
    struct Path { Kf1Path* get() { return &path; } } mPath;
    int mIdx = 0, mbDir = 1;
    float plane = -1e6f;
    int arg = 255, advances = 0;
    bool chkPointPass(Vec* p, bool forward) { return (p->x > plane) == forward; }
    int pointArg(int) { return arg; }
    bool nextIdxAuto() {
        ++advances;
        if (!mbDir) {
            if (--mIdx >= 0) return true;
            mIdx = path.mClosed ? 2 : 1;
            return path.mClosed;
        }
        if (++mIdx < 3) return true;
        mIdx = path.mClosed ? 0 : 1;
        return path.mClosed;
    }
    void getPoint(Vec* v, int idx) { v->x = float(idx); }
};
static short cLib_targetAngleY(Vec*, Vec* point) { return short(point->x * 16); }
static void cLib_addCalcAngleS(short* yaw, short target, int, int, int) { *yaw = target; }
#include "d/actor/fork_npc.h"
static bool eventActive;
static bool dComIfGp_event_runCheck() { return eventActive; }
static int dComIfGp_getStartStageLayer() { return 0; }
static int cLib_calcTimer(int* t) { return --*t; }
static int rolls;
static int cLib_getRndValue(int, int) { ++rolls; return 10; }
struct MnFigureView : Actor { bool mbDisplay = false; } figure;
static Actor* fopAcM_searchFromName(const char*, int, int) { return &figure; }
struct NpcDatStruct { float mWalkSpeed = 6, mWalkAnmRate = 1; int mWalkLookAtMaxVel = 1; } mnData;
static NpcDatStruct* mn_npc_dat(int) { return &mnData; }
static void dNpc_calc_DisXZ_AngY(Vec*, Vec*, void*, short* yaw) { *yaw = 0; }
struct Walker : Actor {
    enum { MOVE_PROC_WAIT = 0, LOOK_MODE_TURN = 1 };
    int mFigureArg=0, mFigureMsgIdx=0, mbLookFigure=0, mbPlayerAttention=0, mbNearPlayer=0,
        mHomeYRot=0, mTargetYRot=0, mHeadOnlyFollow=0, mLookMode=0, mLookAtMaxVel=0;
    struct { int mbTrn=0; } m_jnt;
    struct Morf { void setPlaySpeed(float) {} } morf, *mpMorf=&morf;
    bool executeCommon() { return false; }
    void executeSetMode(int state) { mMoveState=state; speedF=mTargetSpeedF=0; }
    int getRand(int) { return ++rolls; }
    enum { GP1_WALK = 4, Ob1Walk = 3, KO1_MOVE_WALK = 1, KO1_MOVE_RUN = 2, ACTION_ONGOING = 1,
           BCK_WALK = 1, MOVE_PROC_WALK = 1, TALK3_INIT = 0, NPC_BMCON2 = 2 };
    int mbHomeSet = 1, mbHidden = 0, mbDemo = 0, mbNoMove = 0, mbTalk = 0, mStt = 3,
        mMoveState = 1, mbPathEnd = 0, mWaitTimer2 = 50, mbInit = 1, mbSkipMove = 0,
        mbPointPassed = 0, mMoveMode = 1, mbWaitForDemo = 0, mbForceEvent = 0,
        mWalkTimer = 10, mTimer = 10, mbAcchFlag20 = 0, mbAcchFlag1000 = 0, mbRanExecute = 1,
        mHidden = 0, mInDemo = 0, mTalking = 0, mSkipMovement = 0, mbMoveFinished = 0,
        mStatus = 4, mZigzagTimer = 3, mSttTimer = 10, mZigzagDirection = 0,
        mPreviousGroundHit = 0, mbInitPostman0 = 0, mbInDemo = 0, mSkipPosMove = 0,
        mFlyState = 0, mWalkArrived = 0, mHD_A08 = 0, mAnmNum = 0x14,
        mActionStatus = 1, mMode = 1, mbTurnToPath = 0, mWaitTimer = 0, arrivals = 0,
        mExecuteMode = 2, mAnmIdx = 3, mBckIdx = 1, mTalkOrder = 0, mTalk3State = 0,
        mExeMode = 2, mTalk = 0, mbChangingStage = 0, mNpcNo = 1, mCanMove = 1;
    unsigned mParameters = 0;
    float mTargetSpeed = 6, mTargetSpeedF = 6, mWalkSpd = 6, mWalkAccel = 2;
    dNpc_PathRun_c mPathRun;
    dNpc_PathRun_c::Path mpPath;
    struct { struct { int mWalkTurnScale = 1, mWalkTurnStep = 32, mTurnScale = 1, mTurnMaxStep = 32;
                     float mWalkSpeed = 6, mWalkAccel = 2; } mPrm; } l_HIO;
    bool chk_forceTlkArea() { return false; }
    static Walker& Ko1B_fields(Walker* a) { return *a; }
    void chase() { cLib_chaseF(&speedF, 6, 2); }
    bool endEvent_check() { return false; }
    bool startEvent_check() { return mTalking; }
    void ob_clcMovSpd() { chase(); }
    void bm_clcMovSpd() { chase(); }
    static void Btsw2PosMove(Walker* a, decltype(mStts)* s) { fopAcM_posMoveF(a, &s->m_cc_move); }
#include "npc_branches.inc"
};

static void step(bool first) {
    ++wwhd_t60_step_counter;
    wwhd_t60_first = first;
    wwhd_t60_tick30 = !first;
    wwhd_t60_dt = first ? .5f : 1.f; // whole guard owns tick30
}
#include "hybrid_npc_routes.h"
// Isolate calcSpeed + posMove before the walking fixture's floor snap.
// Stock adds g before displacement. All values are exact binary fractions,
// including the half steps on either side of the apex. No cap or contacts.
static void freeMotion() {
    Actor a;
    a.speed.y = 11;
    a.gravity = -2;
    a.current.pos.y = 40;
    for (int k = 1; k <= 20; ++k) {
        step(k % 2);
        wwhd_t60_dt = .5f;
        fopAcM_posMoveF(&a, &a.mStts.m_cc_move);
        const double t = k * .5;
        assert(a.speed.y == 11 - 2*t && a.current.pos.y == 40 + 11*t - t*(t+1));
        assert(a.speed.x == 4 && a.current.pos.x == 4*t && a.current.pos.z == 0);
    }
}

// A wall is present for just one half. Test a clip, exact touch and
// near miss at each phase, followed by release and re-entry.
static void wallContacts() {
    for (bool early : {true, false}) for (float gap : {-1.f, 0.f, .125f}) {
        Actor a;
        float x = 0;
        int clips = 0;
        for (int k = 0; k < 6; ++k) {
            const bool first = k % 2 == 0;
            const bool present = first == early && k / 2 != 1;
            const float target = x + 2;
            a.wall = present ? target + gap : 100;
            step(first);
            a.old = a.current;
            if (first) hybridNpc::advance(&a);
            else {
                auto* walk = hybridNpc::decide(&a);
                assert(walk);
                hybridNpc::move(&a, walk);
            }
            assert(a.moves == k+1 && a.corrections == k+1 && a.lastDt == .5f);
            assert(a.lastSweep == x && a.attempted == target && a.speed.x == 4);
            if (present && gap < 0) ++clips;
            x = 2*(k+1) - clips;
            assert(a.clips == clips && a.current.pos.x == x);
        }
    }
}
static void actorBranches() {
    // A deterministic path change and end-of-timer brake. The path copy
    // must not consume either operation. The start flags include water,
    // cleared by the first correction, and are read once before the last.
    for (int timer : {1, 10}) {
        Walker a;
        a.mWalkTimer = timer;
        a.mObjAcch.m_flags = 0x1020;
        step(true);
        a.kf1Mid();
        const int dv = timer == 1 ? -2 : 2;
        const float half = 2 + 0.375f * dv;
        assert(a.mWalkTimer == timer && a.mPathRun.mIdx == 0 && !a.mbAcchFlag1000);
        assert(a.current.pos.x == 0 && a.current.pos.z == half);
        assert(a.speedF == 4 + dv/2 && a.speed.z == a.speedF && a.correctionDt == .5f);
        step(false);
        a.old = a.current;
        const auto* w = hybridNpc::decide(&a);
        assert(w && a.speedF == 4 && a.current.angle.y == 0 && !a.current.pos.z);
        a.current.angle.y = 16;
        a.speedF += dv;
        a.kfClose(w);
        assert(a.current.pos.z == 4 + dv && a.speed.z == 4 + dv);
        assert(a.mbAcchFlag20 && a.mbAcchFlag1000 && a.mObjAcch.m_flags == 0x20);
        assert(a.corrections == 2 && a.correctionDt == .5f && t60::dt() == 1);
    }
    Walker pf;
    step(true);
    pf.mTalking = 1;
    pf.pf1Mid();
    assert(!pf.moves);
    pf.mTalking = 0;
    pf.pf1Mid();
    assert(pf.current.pos.z == 2.75f && pf.mTimer == 10 && pf.mPathRun.mIdx == 0);
    step(false);
    auto* route = hybridNpc::decide(&pf);
    pf.current.angle.y = 16;
    pf.chase();
    hybridNpc::move(&pf, route);
    assert(pf.current.pos.z == 6 && pf.corrections == 2);

    // SetMtx actors. The short wall clips 0.75 at the first sweep.
    // Releasing it leaves 6 - 2.75 = 3.25 of this interval to travel.
    for (auto mid : {&Walker::gp1Mid, &Walker::ob1Mid, &Walker::bm1_bMid, &Walker::ko1_bMid}) {
        Walker a;
        if (mid == &Walker::gp1Mid) a.mStt = Walker::GP1_WALK;
        if (mid == &Walker::bm1_bMid) a.mStatus = 0x11;
        a.wall = 2;
        step(true);
        eventActive = true;
        (a.*mid)();
        eventActive = false;
        assert(!a.moves);
        (a.*mid)();
        assert(a.attempted == 2.75f && a.current.pos.x == 2 && a.speedF == 5);
        assert(a.mZigzagTimer == 3 && !rolls && a.clips == 1);
        step(false);
        a.old = a.current;
        a.wall = 20;
        auto* w = hybridNpc::decide(&a);
        assert(w && !hybridNpc::decide(&a) && a.speedF == 4);
        if (mid == &Walker::ko1_bMid) a.ko_clcMovSpd();
        else a.chase();
        hybridNpc::prepare(&a, w);
        assert(a.corrections == 1 && a.moves == 2 && t60::dt() == 1);
        if (mid == &Walker::ko1_bMid) {
            a.koClose();
            assert(a.mPreviousGroundHit && a.mZigzagTimer == 2 && !rolls);
        } else hybridNpc::correct(&a);
        assert(a.clips == 1 && a.lastSweep == 2 && a.old.pos.x == 0);
        assert(a.current.pos.x == 5.25f && a.speedF == 6 && a.correctionDt == .5f);
    }

    Walker b;
    step(true);
    b.mbPointPassed = b.mFlyState = b.mWaitTimer = b.mbForceEvent = 1;
    b.mZigzagTimer = 1;
    b.ob1Mid(); b.kf1Mid(); b.ko1_bMid(); b.btsw2Mid();
    b.mStatus = 0x11;
    b.bm1_bMid();
    assert(!b.moves && !rolls && b.mWaitTimer == 1);
    step(false);
    b.mStatus = 4;
    b.ko_clcMovSpd();
    assert(rolls == 1 && b.mZigzagTimer == 10 && b.mZigzagDirection == 1);
    b.mWaitTimer = 0;
    step(true);
    b.btsw2Mid();
    assert(!b.arrivals && b.moves == 1 && b.current.pos.x == 1 && b.speedF == 2);
    step(false);
    assert(hybridNpc::decide(&b));
    b.pathMove();
    hybridNpc::correct(&b);
    assert(b.arrivals == 1 && b.current.pos.x == 2 && b.lastSweep == 1 && b.corrections == 2);

    for (auto mid : {&Walker::photo_execMid, &Walker::bmcon1Mid,
                     &Walker::mn_execMid, &Walker::people_execMid}) {
        Walker a;
        a.speedF = 0;
        if (mid == &Walker::bmcon1Mid) a.mAnmIdx = 5;
        if (mid == &Walker::people_execMid) a.mAnmIdx = 2;
        const float dv = mid == &Walker::mn_execMid || mid == &Walker::bmcon1Mid ? .3f : .1f;
        step(true);
        (a.*mid)();
        assert(a.current.pos.x == float(.375 * dv) && a.speedF == .5f * dv);
        // Projecting the half speed through a float ratio rounds twice.
        const float ulp = std::nextafter(a.speedF, INFINITY) - a.speedF;
        assert(std::abs(a.speed.x - .5 * dv) <= 2 * ulp);
        step(false);
        auto* w = hybridNpc::decide(&a);
        assert(w && a.speedF == 0);
        cLib_chaseF(&a.speedF, 6, dv);
        hybridNpc::move(&a, w);
        assert(a.current.pos.x == dv && a.speed.x == dv && a.corrections == 2);
    }
}

static void mannyStops() {
    // At x=0 the incoming walk has already passed x=-1. Crossing x=1
    // during this move instead belongs to the NEXT route decision.
    for (bool forward : {false,true}) for (bool loop : {false,true}) for (bool passed : {false,true})
    for (int reason : {0,1,2,3}) {
        Walker a;
        path.mClosed = loop;
        a.mPathRun.mbDir = forward;
        a.mPathRun.mIdx = forward ? 2 : 0;
        a.mPathRun.plane = passed == forward ? -1 : 1;
        a.mPathRun.arg = reason == 1 || reason == 2 ? 7 : 255;
        figure.mbDisplay = reason == 1;
        a.speedF = 6;
        a.mStts.m_cc_move.z = 2;
        const bool stop = passed && (!loop || reason == 1);
        const int before = rolls;
        step(true);
        a.mn_execMid();
        assert(a.current.pos.x == (stop ? 0 : 3) && a.current.pos.z == 1);
        assert(a.speedF == (stop ? 0 : 6) && a.corrections == 1);
        assert(a.mPathRun.mIdx == (forward ? 2 : 0) && !a.mPathRun.advances && rolls == before);
        step(false);
        a.old = a.current;
        a.mbNearPlayer = reason == 3; // genuine intervening stop
        a.mnClose();
        assert(a.current.pos.x == (stop ? 0 : reason == 3 ? 3 : 6));
        assert(a.speedF == (stop || reason == 3 ? 0 : 6) && a.current.pos.z == 2);
        assert(a.mPathRun.advances == passed && a.corrections == 2);
        // Attention returns before the ordinary end-of-route reversal.
        assert(a.mPathRun.mbDir == (forward ^ (passed && !loop && reason != 3)));
        assert(rolls == before + int(passed && reason == 1));
    }
    // executeSetMode reset the prior command on entry to the walk.
    Walker entry;
    entry.speedF = entry.mTargetSpeedF = 0;
    entry.mPathRun.plane = 1;
    step(true);
    entry.mn_execMid();
    assert(entry.current.pos.x == .375f*.3f && entry.speedF == .15f);
    step(false);
    entry.old = entry.current;
    entry.mnClose();
    assert(entry.current.pos.x == .3f && entry.speedF == .3f);
    path.mClosed = 1;
}
static void otherModes() {
    for (unsigned n : {1u, 2u, 4u}) {
        mode = 0;
        wwhd_t60_steps = n;
        Walker a;
        for (unsigned k = 1; k < n; ++k) {
            step(true);
            wwhd_t60_dt = 1.f/n;
            a.ko1_bMid(); a.btsw2Mid(); a.kf1Mid(); a.mn_execMid();
            assert(!a.moves && !a.corrections);
        }
        step(false);
        assert(!hybridNpc::decide(&a));
        a.pathMove();
        hybridNpc::correct(&a);
        assert(a.current.pos.x == 2 && a.speed.x == 2 && a.arrivals == 1);
        assert(a.moves == 1 && a.corrections == 1 && a.lastDt == 1);
    }
    mode = 1;
    wwhd_t60_steps = 2;
}

static void interruptions() {
    for (bool talk : {false, true}) for (bool wall : {false, true}) {
        struct Postman : Actor { bool mHD_A08 = false, mbInDemo = false; } a;
        step(true);
        if (wall) a.wall = 1;
        hybridNpc::advance(&a);
        const float x = wall ? 1.f : 2.f;
        assert(a.current.pos.x == x);
        a.old = a.current;
        step(false);
        auto* w = hybridNpc::decide(&a);
        a.speedF = 0;
        a.eventInfo.mCommand = talk;
        hybridNpc::prepare(&a, w);
        hybridNpc::modelCorrection(&a, w, [&] {
            assert(t60::dt() == 1.f && modelLatch == a.mBsPcId);
            hybridNpc::modelGround(&a);
            assert(t60::dt() == 1.f);
        });
        assert(a.old.pos.x == 0 && a.lastSweep == x && a.current.pos.x == x);
        assert(a.corrections == 2 && a.correctionDt == .5f && modelLatch == ~0u);
    }
    for (int i = 0; i < 5; ++i) {
        Actor a;
        step(true);
        a.wall = 1;
        hybridNpc::advance(&a);
        assert(a.clips == 1 && a.current.pos.x == 1);
        step(false);
        a.old = a.current;
        a.wall = 100;
        if (i == 0) a.speedF = -2;
        if (i == 1) a.speed.y = 12;
        if (i == 2) a.mStts.m_cc_move.x = -4;
        if (i == 3) a.current.angle.y = 16;
        auto* w = hybridNpc::decide(&a);
        assert(w && w->redirected == (i == 0 || i == 3));
        if (i == 4) a.mStts.m_cc_move.x = -4;
        float y = 0;
        hybridNpc::move(&a, w, [&] { y = a.current.pos.y; });
        assert(a.moves == 2 && a.lastSweep == 1 && a.corrections == 2 && a.lastDt == .5f);
        assert(a.current.pos.x == (i == 0 ? 0 : i == 1 ? 3 : 1));
        assert(a.current.pos.z == (i == 3 ? 2 : 0));
        assert(y == (i == 1 ? 6.f : 0.f) - .375f * 9);
    }
    for (bool stop : {false, true}) {
        Walker a;
        step(true);
        a.wall = 1;
        a.ob1Mid();
        assert(a.current.pos.x == 1 && a.speedF == 5);
        step(false);
        a.wall = 100;
        a.mStts.m_cc_move.x = -2;
        auto* w = hybridNpc::decide(&a);
        assert(w && a.speedF == 4);
        if (stop) a.speedF = 0;
        else cLib_chaseF(&a.speedF, 12, 2);
        hybridNpc::move(&a, w);
        // Only the last half of the new push applies. Stop consumes no
        // further forward motion. Otherwise 3.25 units remain after contact.
        assert(a.speedF == (stop ? 0 : 6));
        assert(a.current.pos.x == (stop ? 0 : 3.25f));
    }
}
int main() {
    npcRoutes();
    actorBranches();
    mannyStops();
    otherModes();
    interruptions();
    constexpr double interval = 1 / hybridReference::designHz;
    freeMotion();
    wallContacts();
    step(true);
    Actor a, b;
    a.mStts.m_cc_move = {2, 0, 1};
    b.wall = 1;
    hybridNpc::advance(&a);
    hybridNpc::advance(&b);
    const auto beforeRepeat = a.current.pos;
    hybridNpc::advance(&a);
    assert(a.current.pos.x == beforeRepeat.x && a.current.pos.z == beforeRepeat.z && a.moves == 1);
    assert(a.current.pos.x == 3 && a.current.pos.z == .5f && a.speed.x == 4);
    assert(b.attempted == 2 && b.current.pos.x == b.wall && b.clips == 1);
    mode = 2;
    assert(!hybridNpc::midpoint() && !hybridNpc::decide(&a));
    mode = 1;
    step(false);
    a.old = a.current;
    auto* w = hybridNpc::decide(&a);
    assert(w && a.current.pos.x == 0 && a.current.pos.z == 0);
    a.speedF = 5;
    int animation = 0;
    const float savedDt = t60::dt();
    hybridNpc::move(&a, w, [&] { ++animation; });
    assert(animation == 1 && t60::dt() == savedDt && a.lastSweep == 3 && a.speed.x == 5);
    assert(a.current.pos.x == hybridReference::linear(0, 5 + 2, interval));
    assert(a.current.pos.z == hybridReference::linear(0, 1, interval));
    b.old = b.current;
    hybridNpc::move(&b, hybridNpc::decide(&b));
    assert(b.current.pos.x == b.wall && b.lastSweep == 1 && b.attempted == 3 && b.clips == 2);

    // P2's two direct goal routes. Only the action decides arrival.
    for (float goal : {-2915.f, -3130.f}) {
        Actor n;
        n.speedF = 0;
        n.current.pos = {10, 0, -3000};
        const float dz = goal > -3000 ? 4.f : -4.f;
        step(true);
        hybridNpc::advance(&n, goal);
        assert(n.current.pos.x == float(10 * std::sqrt(.9)) && n.current.pos.z == -3000 + dz/2);
        step(false);
        n.old = n.current;
        w = hybridNpc::decide(&n);
        assert(w && n.current.pos.x == 10 && n.current.pos.z == -3000);
        n.current.pos.x -= 1;
        n.current.pos.z += dz;
        hybridNpc::move(&n, w);
        assert(n.current.pos.z == hybridReference::linear(-3000, dz, interval));
        assert(n.current.pos.x == hybridReference::linear(10, -1, interval));
    }
    Actor sea;
    sea.speedF = 1.115f;
    constexpr float start = 200000;
    sea.current.pos.x = start;
    const double ulp = std::nextafter(start, INFINITY) - start;
    double error = 0;
    // Each stock tick rounds once at this magnitude. Check against that
    // recurrence as well as the independent accumulated roundoff bound.
    float stock = start;
    for (int i = 1; i <= 120; ++i) {
        step(true);
        sea.old = sea.current;
        hybridNpc::advance(&sea);
        const float middle = float(double(stock) + double(1.115f)/2);
        assert(sea.current.pos.x == middle && sea.speed.x == 1.115f && sea.lastSweep == stock);
        step(false);
        sea.old = sea.current;
        hybridNpc::move(&sea, hybridNpc::decide(&sea));
        stock = float(double(stock) + 1.115f);
        assert(sea.current.pos.x == stock && sea.lastSweep == middle && sea.speed.x == 1.115f);
        error = sea.current.pos.x - hybridReference::linear(start, 1.115f, i * interval);
        assert(std::abs(error) <= i * ulp / 2 + 1e-8);
    }
    std::printf("NPC sea-coordinate walk matches stock, float rounding after 4 s: %+.3f units\n", error);
    Actor c;
    step(true);
    // Actor 123 owns the room in every normal walk above. Same owner,
    // moving mesh with no passenger channel must still stay whole.
    room.m_flags = 1;
    hybridNpc::advance(&c);
    auto& entry = dComIfG_Bgsp()->m_chk_element[0];
    entry.m_actor_id = c.mObjAcch.m_gnd.mActorId = ~0u;
    hybridNpc::advance(&c);
    entry.m_actor_id = c.mObjAcch.m_gnd.mActorId = 123;
    room.m_flags = 0;
    entry.m_flags = 0;
    hybridNpc::advance(&c);
    entry.m_flags = cBgS_ChkElm::USED;
    c.mObjAcch.m_gnd.mpBgW.p = nullptr;
    hybridNpc::advance(&c);
    c.mObjAcch.m_gnd.mpBgW.p = &room;
    c.mObjAcch.m_gnd.mActorId = ~0u;
    hybridNpc::advance(&c);
    c.mObjAcch.m_gnd.mActorId = 123;
    c.eventInfo.mCommand = 1;
    hybridNpc::advance(&c);
    c.eventInfo.mCommand = 0;
    c.demoActorID = 1;
    hybridNpc::advance(&c);
    c.demoActorID = 0;
    c.mObjAcch.hit = false;
    hybridNpc::advance(&c);
    c.mObjAcch.hit = true;
    mode = 2;
    hybridNpc::advance(&c);
    mode = 1;
    wwhd_t60_steps = 1;
    hybridNpc::advance(&c);
    wwhd_t60_steps = 2;
    mode = 0;
    hybridNpc::advance(&c);
    wwhd_t60_steps = 4;
    hybridNpc::advance(&c);
    assert(!c.moves);
    step(false);
    hybridNpc::move(&c, hybridNpc::decide(&c));
    assert(c.moves == 1 && c.current.pos.x == 4 && c.lastDt == 1);
    mode = 1;
    wwhd_t60_steps = 2;
    for (int i = 0; i < 3; ++i) {
        step(true);
        hybridNpc::advance(&c);
        step(false);
        if (i == 0) ++c.mBsPcId;
        if (i == 1) ++wwhd_t60_step_counter;
        if (i == 2) c.current.pos.x = 123;
        assert(!hybridNpc::decide(&c));
    }
    assert(c.current.pos.x == 123);
    step(true);
    hybridNpc::advance(&c);
    step(false);
    w = hybridNpc::decide(&c);
    assert(w);
    c.eventInfo.mCommand = 2;
    c.current.pos.x = 300; // cut placed the actor after the action began
    c.speedF = 0;
    hybridNpc::move(&c, w);
    assert(c.current.pos.x == 300 && c.lastDt == 1);
    std::puts("Hybrid NPC walk checks passed");
}
