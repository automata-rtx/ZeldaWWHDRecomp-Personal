// Offline. Production midpoint branches, visit decisions, route dispatch,
// chases, Roten walk and movement with synthetic path and attention services.
#include "fixture.inc"
namespace gabi {
template<class T> T load(unsigned addr) { assert(addr == 0x5292); return 0; }
static float fmadds(float a, float b, float c) { return std::fma(a,b,c); }
}
#include "d/actor/fork_npc_steering.h"

static Actor player, partner;
static int partnerMode = 2;
static Actor* dComIfGp_getLinkPlayer() { return &player; }
static Actor* fopAcM_SearchByID(int id) { return id == 1 ? &partner : nullptr; }
static int mk_mode(Actor*) { return partnerMode; }
static Actor* uk_fopAcM_searchFromName(const char*, int, int) { assert(false); return nullptr; }
static int fopAcM_GetID(Actor*) { return 1; }
static void JUT_ASSERT_fail(const char*, int, const char*) { assert(false); }
static int fopAcM_searchActorAngleY(Actor*, Actor*) { return 0; }
static void cXyz_mi(Vec* a, Vec* out, Vec* b) { *out = {a->x-b->x, 0, a->z-b->z}; }
static float uk_sqMagXZ(float x, float z) { return x*x + z*z; }
static float mk_abs2XZ(Actor* a, Actor* b) {
    return uk_sqMagXZ(a->current.pos.x-b->current.pos.x, a->current.pos.z-b->current.pos.z);
}
static bool dNpc_PathRun_chkInside(int* cursor, Vec*) { ++*cursor; return true; }

struct Run {
    int m0 = 1, result = 1, md = 0, m8 = 12, ma = 20;
    float m4 = .5f;
    int runAwayProc(Actor* a, int* route, int* cyl, int* angle) {
        assert(t60::dt() == 1);
        ++*route; ++*cyl; ++*angle; --m8;
        a->current.angle.y = 16; // fixture's second yaw table entry points down +Z
        return result;
    }
#include "speed.inc"
};
static int Mk_runAwayProc(Run* run, Actor* a, int* route, int* cyl, int* angle) {
    return run->runAwayProc(a, route, cyl, angle);
}
struct Child : Actor {
    enum { ACTION_ONGOING, STATE_VISIT, STATE_RUNAWAY };
    int mActionStatus = ACTION_ONGOING, mState = STATE_VISIT, mFlags = 0, mCyl = 0;
    void setFlag(int f) { mFlags |= f; }
};
struct daNpc_Mk_c : Child {
    enum { VISIT_START, VISIT_TALK, VISIT_WALK_PATH, VISIT_RUN_LINK, VISIT_WALK_AROUND_LINK,
           VISIT_REACHED_LINK, VISIT_NOTICE_LINK, VISIT_LEFT_PATH, VISIT_WALK_PATH_FAST,
           VISIT_WALK_PATH_IGNORE_LINK };
    int mVisitMode = 8, mPathRun = 0, mNoticeAreaPath = 0, mChaseAreaPath = 0, mAnmIdx = 5,
        mWaitTimer = 0, mTimerToReachLink = 0, mRunAroundLinkTimer = 3, mIgnoreLinkTimer = 3,
        mTargetAngleY = 0;
    Run mMkStatic;
    void walkPath(int opt) { ++mPathRun; current.angle.y = opt == 2 ? 16 : 0; }
    void runLink() { current.angle.y = 16; }
    void aroundLink() { current.angle.y = mRunAroundLinkTimer ? 16 : 0; }
#include "mk.inc"
};
struct daNpc_Uk_c : Child {
    enum { FLAG_AIRBORNE=512, FLAG_PUSHED=8, FLAG_HIDDEN=16, FLAG_TALKING=1, FLAG_NO_HEAD_TRACK=32 };
    int mVisitMode = 3, mPath = 0, mCurrAnmIdx = 3, mPartnerId = 1, mVisitTimer = 3,
        mVisitTimer2 = 1, mApproachTimer = 0, mDemoTargetAngle = 0;
    float mWalkSpeed = 2.3f, mRunSpeed = 8.5f;
    struct { short y; } shape_angle{};
    Run mMk;
    bool chkFlag(int f) { return mFlags & f; }
    void approachRun(Actor* target) { current.angle.y = target == &partner ? 16 : 0; }
    void aroundWalk(Actor*) { current.angle.y = mVisitTimer2 ? 0 : 16; }
    void surrender() { assert(false); }
#include "uk.inc"
};
struct Route {
    int index = 0;
    bool end = false;
    bool isPath() { return true; }
    int getDir() { return 1; }
    void turnDir() { ++index; }
};
struct NpcDatStruct { float mWalkSpeed = 6; int mWalkHeadTurnVel = 1; } dat;
static NpcDatStruct& npc_dat(int) { return dat; }
static bool roten_dComIfGp_event_runCheck() { return false; }
static bool roten_dNpc_PathRun_chkPointPass(Route*, Vec*, int) { return true; }
static bool roten_dNpc_PathRun_nextIdxAuto(Route* r) { ++r->index; return !r->end; }
static int roten_pathAngle(Actor*) { return 16; }
struct daNpcRoten_c : Actor {
    enum { MODE_WALK, MODE_WAIT };
    int mWaitTimer = 2, mExecuteMode = MODE_WALK, mTalking = 0, mNpcNo = 0, mInAttention = 0,
        mLookAngleY = 0, mLookHeadOnly = 0, mLookMaxVelTarget = 0, mLookMode = 0, waits = 0;
    float mSpeedF = 0;
    bool seesPlayer = false;
    Route mPathRun;
    struct { int mbTrn = 0; } m_jnt;
    void chkAttention() { mInAttention = seesPlayer; }
    bool executeCommon() { return mTalking; }
    void executeSetMode(int m) { ++waits; mExecuteMode = m; mSpeedF = 0; }
#include "roten_exec.inc"
};

// Four float roundings for the chase, midpoint projection and velocity rescale.
// Track actual error in units of the adjacent float at each expected value.
static double worst;
static void check(float actual, double expected) {
    float f = float(expected);
    double ulps = std::abs(actual - expected) / (std::nextafter(f, INFINITY)-f);
    assert(ulps <= 4);
    if (ulps > worst) worst = ulps;
}
template<class A> static void visitPair(A& a, double end) {
    double initial = a.speedF, dv = end-initial;
    step(true);
    a.mid();
    assert(a.moves == 1 && a.corrections == 1 && a.lastDt == .5f && t60::dt() == .5f);
    assert(a.current.pos.x == 0 && a.current.angle.y == 16);
    check(a.current.pos.z, initial*.5 + dv*.375);
    check(a.speed.z, initial + dv*.5);
    check(a.speedF, initial + dv*.5);
    a.old = a.current;
    step(false);
    auto* w = hybridNpc::decide(&a);
    assert(w && a.current.pos.z == 0 && a.current.angle.y == 0 && a.speedF == initial);
    a.visit();
    hybridNpc::move(&a,w);
    assert(a.moves == 2 && a.corrections == 2 && a.lastDt == .5f && t60::dt() == 1);
    check(a.current.pos.z,end); check(a.speed.z,end); check(a.speedF,end);
}
template<class A> static void excluded(A& a) {
    step(true); a.mid();
    assert(a.moves == 0 && a.current.angle.y == 0 && t60::dt() == .5f);
    step(false);
    assert(!hybridNpc::decide(&a));
}
static void visits() {
    daNpc_Mk_c mk;
    mk.speedF = 0;
    visitPair(mk,1.1);
    assert(mk.mPathRun == 1 && mk.mIgnoreLinkTimer == 2);
    daNpc_Mk_c notice;
    notice.mVisitMode = 2;
    excluded(notice);
    assert(!notice.mNoticeAreaPath);
    daNpc_Mk_c circle;
    circle.mVisitMode = 5; circle.speedF = 12;
    visitPair(circle,9.2);
    assert(circle.mRunAroundLinkTimer == 2 && circle.mChaseAreaPath == 1);

    partner.current.pos.x = 80;
    daNpc_Uk_c uk;
    visitPair(uk,2.3f);
    partner.current.pos.x = 79;
    daNpc_Uk_c push;
    excluded(push); // about to enter surrender
    push.mPartnerId = 0;
    excluded(push);
    partnerMode = 4;
    daNpc_Uk_c orbit;
    orbit.mVisitMode = 7; orbit.mCurrAnmIdx = 4; orbit.speedF = 5;
    visitPair(orbit,6);
    assert(orbit.mVisitTimer2 == 0);
    daNpc_Uk_c pushed;
    pushed.mFlags = pushed.FLAG_PUSHED;
    excluded(pushed);
}
template<class A> static void runaway(A& a, Run& run, int& path) {
    a.mState = A::STATE_RUNAWAY;
    for (int transition : {2,3,4}) {
        run.result = transition;
        excluded(a);
        assert(!path && !a.mCyl && run.m8 == 12);
    }
    run.result = 1; a.speedF = 7;
    step(true); a.mid();
    assert(!path && !a.mCyl && run.m8 == 12 && run.m4 == .5f);
    check(a.current.pos.z, 3.6875); check(a.speedF,7.25);
    step(false); auto* w = hybridNpc::decide(&a);
    int angle = 0;
    assert(w && run.runAwayProc(&a,&path,&a.mCyl,&angle) == 1);
    cLib_chaseF(&a.speedF,run.getSpeedF(15,18),2.8f);
    hybridNpc::move(&a,w);
    assert(path == 1 && a.mCyl == 1 && run.m8 == 11 && run.m4 == 1);
    check(a.current.pos.z,7.5);
}
static void merchants() {
    for (bool early : {false,true}) {
        daNpcRoten_c a;
        a.speedF = 0;
        a.wall = early ? 2 : 100;
        step(true); a.mid();
        assert(a.current.pos.x == (early ? 2 : 3) && a.speedF == 6 && a.mSpeedF == 0);
        assert(a.mWaitTimer == 2 && !a.mPathRun.index);
        a.old = a.current;
        a.wall = early ? 100 : 5;
        step(false); auto* w = hybridNpc::decide(&a);
        assert(w && a.speedF == 0);
        a.executeWalk(); a.speedF = a.mSpeedF;
        hybridNpc::move(&a,w);
        assert(a.current.pos.x == 5 && a.clips == 1 && a.corrections == 2);
        assert(a.mWaitTimer == 1 && a.mPathRun.index == 1 && a.mLookAngleY == 16);
    }
    for (int reason : {0,1,2}) {
        daNpcRoten_c a;
        a.mWaitTimer = reason == 0 ? 1 : 2;
        a.seesPlayer = reason == 1;
        a.mPathRun.end = reason == 2;
        excluded(a);
        assert(!a.mInAttention && !a.mPathRun.index && !a.waits);
        a.chkAttention(); a.executeWalk();
        assert(a.waits == 1 && a.mSpeedF == 0);
    }
}
static void interruptions() {
    for (bool talk : {false,true}) for (bool clipped : {false,true}) {
        daNpcRoten_c a;
        a.wall = clipped ? 2 : 100;
        step(true); a.mid();
        const float x = clipped ? 2 : 3;
        assert(a.current.pos.x == x);
        a.old = a.current;
        step(false);
        a.eventInfo.mCommand = talk;
        auto* w = hybridNpc::decide(&a);
        assert(w);
        a.seesPlayer = true;
        a.chkAttention(); a.executeWalk(); a.speedF = a.mSpeedF;
        hybridNpc::move(&a,w);
        assert(a.waits == 1 && a.current.pos.x == x && a.lastSweep == x);
        assert(a.corrections == 2 && a.lastDt == .5f && a.clips == int(clipped));
        assert(!hybridNpc::decide(&a));
        // Re-enter walk after the wait. The previous stop cannot replay.
        a.wall = 100; a.seesPlayer = false; a.mExecuteMode = a.MODE_WALK;
        a.eventInfo.mCommand = 0;
        step(true); a.mid();
        assert(a.current.pos.x == x+3 && a.waits == 1);
        step(false); w = hybridNpc::decide(&a);
        assert(w);
        a.chkAttention(); a.executeWalk(); a.speedF = a.mSpeedF;
        hybridNpc::move(&a,w);
        assert(a.current.pos.x == x+6 && a.corrections == 4 && a.waits == 1);
    }
}
int main() {
    daNpc_Mk_c mk;
    daNpc_Uk_c uk;
    daNpcRoten_c shop;
    mode = 0;
    excluded(mk); excluded(uk); excluded(shop);
    daNpc_Mk_c legacy;
    legacy.visit();
    hybridNpc::move(&legacy,nullptr);
    assert(legacy.moves == 1 && legacy.lastDt == 1 && legacy.current.pos.z == 5.1f);
    assert(legacy.mPathRun == 1 && legacy.mIgnoreLinkTimer == 2);
    mode = 1;
    mk.eventInfo.mCommand = 1;
    excluded(mk);
    mk.eventInfo.mCommand = 0;
    step(true); hybridNpc::advance(&mk);
    assert(mk.current.pos.x == 2 && mk.current.pos.z == 0); // stale-command negative control
    daNpc_Mk_c turned;
    visitPair(turned,5.1);
    visits();
    daNpc_Mk_c runner;
    runaway(runner,runner.mMkStatic,runner.mPathRun);
    uk.mCurrAnmIdx = 4;
    runaway(uk,uk.mMk,uk.mPath);
    merchants();
    interruptions();
    std::printf("Mk/Uk/Roten steering passed. Maximum error %.3f ULP\n",worst);
}
