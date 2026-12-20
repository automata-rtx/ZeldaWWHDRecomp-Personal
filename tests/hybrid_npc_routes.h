// Actor methods extracted by hybrid_npc_walk.ps1. Synthetic route queries,
// look controller and terrain, real branch order, chases and mover.
#include <algorithm>
namespace routes {
constexpr int TRUE = 1;
static void cXyz_mi(Vec* a, Vec* out, Vec* b) {
    *out = {a->x-b->x, a->y-b->y, a->z-b->z};
}
static float PSVECSquareMag(Vec* v) { return v->x*v->x + v->y*v->y + v->z*v->z; }
static float std_sqrtf(float v) { return std::sqrt(v); }
static Actor player;
static Actor* dComIfGp_getPlayer(int) { return &player; }
struct Route : Actor {
    dNpc_PathRun_c mPathRun;
    struct { int mbTrn = 0; } m_jnt;
    struct Morf { int plays = 0; void setPlaySpeed(float) { ++plays; } } morf, *mpMorf = &morf;
    int end = 0, commits = 0, mLookMode = 0;
    bool attention = false;
    bool chk_talk() { assert(false); return false; }
    void setStt(int) { ++commits; speedF = 0; }
};
using Kk1PathFlags = Kf1Path;
template<class T> T* Kk1_view(T* p) { return p; }
struct Mila : Route {
    using Kk1ActionFields = Mila;
    enum { KK1_ACTION_WAIT, KK1_ACTION_WAIT_FAR };
    int mHomeInitialized = 1, mDemoSuspend = 0, mActionState = 3, mTalkRequested = 0,
        mActionStep = 2, mOnPath = 1, mHeadOnlyFollow = 0, mWaitingAtPathEnd = 0, mOrderEvent = 0;
    struct { int mAngleScale = 1, mAngleMaxStep = 32;
        float mWalkSpeed = 6, mWalkAcceleration = 2, mPathPointRadius = 2,
              mAnimationSpeedScale = 1; } l_action_parameters;
    Mila& Kk1_fields(Mila*) { return *this; }
    void setAnm_NUM(int,int) { assert(false); }
    void Kk1_pathPoint(Vec* p, dNpc_PathRun_c*) { *p = {1,0,0}; }
    int Kk1_pathNextIdx(dNpc_PathRun_c* p) { ++p->mIdx; return !end; }
    int Kk1_shopCreateCount() { return 4; }
    void Kk1_pathDecIdx(dNpc_PathRun_c* p) { --p->mIdx; }
    bool chk_attn() { assert(current.angle.y == 16); return attention; }
#include "kk1_b.inc"
};
struct Yw : Route {
    enum { Yw1Talk, Yw1Turn, Yw1Wait, Yw1Walk };
    int mbInit = 1, mbAwaitRescue = 0, mbTalk = 0, mStt = Yw1Walk, mbTsuboLost = 0,
        mActStep = 1, mbPathEnd = 0, mHioNo = 0, mOrderType = 0, mbHeadOnly = 1;
    struct Child { int mTurnScale = 1, mTurnStep = 32;
        float mAreaRadius = 100, mWalkSpd = 6, mWalkAccel = 2, mWalkAnmRate = 1; };
    Child l_child(int) { return {}; }
    bool chk_brkTsubo() { assert(!mbTsuboLost); return false; }
    bool chk_areaIN(float,float,int,Vec*) { return attention; }
    bool chk_bm1Odoroki() { return false; }
    bool dNpc_PathRun_chkPointPass(dNpc_PathRun_c*, Vec*, bool) { return true; }
    int dNpc_PathRun_nextIdx(dNpc_PathRun_c* p) { ++p->mIdx; return !end; }
    void dNpc_PathRun_getPoint(dNpc_PathRun_c*, Vec* p, int idx) { *p = {float(idx),0,0}; }
#include "yw1.inc"
};
template<class A> void steering() {
    for (int kind : {0,1,2,3,4}) {
        A a;
        a.end = kind == 2;
        a.attention = kind == 1 || kind == 3;
        if (kind == 3) a.speedF = 2.5f; // last brake snaps to zero
        if (kind == 4) a.speedF = 0;
        const float start = a.speedF;
        const float target = kind == 0 ? 6 : kind == 3 ? 0 : 2;
        const bool turn = kind == 0 || kind == 4;
        step(true);
        a.mid();
        assert(routeLatch == ~0u);
        const float travel = start/2 + (target-start)*.375f;
        assert(a.current.pos.x == (turn ? 0 : travel) && a.current.pos.z == (turn ? travel : 0));
        assert(a.speedF == (start+target)/2 && a.mPathRun.mIdx == 0 && a.mPathRun.mbDir == 1);
        if constexpr (std::is_same_v<A,Mila>) assert(a.mOnPath == 1);
        else assert(!a.mbPathEnd);
        assert(!a.morf.plays && !a.commits && a.moves == 1 && a.corrections == 1);
        step(false);
        a.old = a.current;
        auto* w = hybridNpc::decide(&a);
        assert(w && a.speedF == start && a.current.angle.y == 0);
        a.walk_1();
        hybridNpc::move(&a,w);
        assert(a.current.pos.x == (turn ? 0 : target) && a.current.pos.z == (turn ? target : 0));
        assert(a.speedF == target && a.mPathRun.mIdx == 1 && a.morf.plays == 1);
        assert(a.commits == (kind == 3) && a.corrections == 2 && t60::dt() == 1);
    }
}

struct Niko : Actor {
    enum { TYPE_P2B_e = 1, P2_intro_action = 2, MODE_GOAL_TO_TALK = 9, MODE_TALK_TO_GOAL,
           MODE_GOAL_WAIT, MODE_DEMO_GOAL, MODE_GOAL_TALK_WAIT };
    struct { int f = P2_intro_action; } mAction;
    int mType = TYPE_P2B_e, mActionStatus = 1, mbRopeHang = 0, mbTalk = 0, mOrder = 0,
        mMode = 9, mbBigCyl = 0, mAnm = 1, checks = 0;
    short heading = 0;
    short cLib_targetAngleY(Vec*, Vec* target) {
        assert(target->z == (mMode == 9 ? -2915 : current.pos.z < -3125 ? -2715 : -3380));
        return heading;
    }
    int l_goal_pos_init = 0, l_talk_pos_init = 0, l_pos1_init = 0, l_pos2_init = 0, l_pos3_init = 0;
    Vec l_goal_pos{}, l_talk_pos{}, l_pos1{}, l_pos2{}, l_pos3{}, mLookPos{};
    struct daNpc_P2_childHIO_c { float mGoalDist = 100, mGoalTalkR = 1, mGoalTalkH = 1;
        Vec mGoalTalkPos{}; } child;
    daNpc_P2_childHIO_c* p2_child(int) { return &child; }
    bool p2_event_getMode() { return eventActive; }
    float fopAcM_searchActorDistanceXZ(Actor* a, Actor* b) {
        return std::hypot(a->current.pos.x-b->current.pos.x, a->current.pos.z-b->current.pos.z);
    }
    void p2_copyPosition(Vec* out, Vec* v) { *out = *v; }
    void p2_setAttnDist(Actor*,int) {}
    void p2_goalCheck(Actor*,Actor*,Vec*,float,float,int) { ++checks; }
#include "p2_exec.inc"
    void close() {
        auto* w = hybridNpc::decide(this);
        if (mMode == 9) goal_goalpos_to_talkpos();
        else goal_talkpos_to_goalpos();
        current.angle.y = 16; // lookBack after the goal action
        hybridNpc::move(this,w);
    }
};
static void goals() {
    for (int route : {9,10}) for (int kind : {0,1,2,3,4,5,6}) {
        Niko n;
        n.mMode = route;
        n.speedF = 0;
        const float goal = route == 9 ? -2915.f : -3130.f;
        const float offset = kind == 3 ? 4 : kind == 4 ? 5 : 60;
        n.current.pos = {offset <= 5 ? 0.f : 10.f,0,goal+offset};
        player.current.pos = n.current.pos;
        player.current.pos.y = kind == 1 ? (route == 9 ? -299 : -301) : -300;
        n.current.angle.y = kind == 2 ? 5376 : 5375;
        if (kind == 6) {
            n.current.angle.y = -32768;
            n.heading = 32767;
        }
        if (kind == 1 || kind == 2 || kind == 6) {
            n.mAnm = 4;
            n.mLookPos.z = route == 9 ? -2715 : -3380;
        }
        const int previous = n.mAnm;
        step(true);
        n.mid();
        const bool moving = kind != 1 && kind != 2 && kind != 6 && !(route == 10 && kind == 3);
        assert(n.moves == moving && !n.checks && n.mAnm == previous && !n.mbBigCyl);
        if (moving) {
            // Geometric residual after half an interval, subject to 2 units travel.
            assert(n.current.pos.z == float(goal + std::max(offset-2., offset*std::sqrt(.9))));
            if (offset > 5) assert(n.current.pos.x == float(10*std::sqrt(.9)));
        }
        if (kind == 5) player.current.pos.y = route == 9 ? -299 : -301;
        step(false);
        n.old = n.current;
        n.close();
        assert(n.checks == (kind != 1 && kind != 5) && n.moves == 1+moving);
        const float travel = !moving ? 0 : kind == 5 ? 2 : std::min(4.f, offset*.1f);
        assert(n.current.pos.z == goal + offset - travel);
        if (kind == 0) assert(n.current.pos.x == 9 && n.mAnm == 4);
        if (kind == 3) assert(n.mMode == (route == 9 ? Niko::MODE_GOAL_TALK_WAIT : Niko::MODE_GOAL_WAIT));
    }
    for (bool early : {true,false}) {
        Niko n;
        n.current.pos = {-60,0,-3000};
        n.speedF = 0;
        player.current.pos.y = -300;
        step(true);
        n.wall = early ? -59 : 100;
        n.mid();
        assert(n.current.pos.x == (early ? -59 : -58) && n.current.pos.z == -2998);
        step(false);
        n.wall = early ? 100 : -57;
        n.close();
        assert(n.current.pos.x == -57 && n.current.pos.z == -2996 && n.clips == 1);
        assert(n.corrections == 2 && n.checks == 1);
    }
}

struct Tc : Actor {
    enum { TYPE_NORMAL, TcHelpAction, ACTION_ONGOING, STATUS_WALK_TO_JAIL, STATUS_WALK_TO_STOOL,
           STATUS_TALK_NEAR_JAIL, STATUS_DEMO_TALK, ANM_PRM_IDX_WALK01, ANM_PRM_IDX_WAIT03, ANM_PRM_IDX_WAIT01 };
    int mType = TYPE_NORMAL, mActionStatus = ACTION_ONGOING, mStatus = STATUS_WALK_TO_JAIL,
        mAnmPrmIdx = ANM_PRM_IDX_WALK01, mTalkingNearJail = 0, mHasTalkedNearJail = 0, mEventIdx = 0;
    s16 mMaxHeadTurnVelocity = 1;
    u8 mHasAttention = 0;
    float mTargetSpeed = 4;
    struct { int f = TcHelpAction; } mCurrActionFunc;
    struct { int mbAttention = 0; } mEventCut;
    struct { int turns = 0; } m_jnt;
    struct { float mWalkSpeed = 4, mWalkStartSpeed = 8, mWalkToJailDist = 400;
        int mAlwaysTalkNearJail = 0; } l_HIO;
    Vec mDeltaPos{};
    void lookBack() { ++m_jnt.turns; ++mMaxHeadTurnVelocity; mHasAttention = 1; }
    void dComIfGp_event_reset() { assert(false); }
    int dComIfGs_getClearCount() { return 0; }
    int dComIfGs_isEventBit(int) { return 0; }
    void dComIfGs_onEventBit(int) { assert(false); }
    bool Tc_playerInCircle(Vec*,float,float) { return true; }
    float cM_scos(short) { return 1; }
#include "tc.inc"
};
static void jail() {
    for (bool early : {true,false}) {
        Tc a;
        step(true);
        a.wall = early ? 1 : 100;
        a.mid();
        assert(!a.m_jnt.turns && !a.mHasAttention && a.mMaxHeadTurnVelocity == 1);
        assert(a.current.pos.x == (early ? 1 : 2) && a.corrections == 1);
        step(false);
        a.old = a.current;
        a.wall = early ? 100 : 3;
        a.close();
        assert(a.m_jnt.turns == 1 && a.mDeltaPos.x == -1 && a.current.pos.x == 3);
        assert(a.speedF == 4 && a.mObjAcch.ChkWallHit() && a.lastDt == .5f);
        step(true);
        a.mid();
        assert(a.moves == 2);
        step(false);
        a.wall = 100;
        a.close();
        assert(a.mTargetSpeed == 0 && a.speedF == 3.9f && !a.mObjAcch.ChkWallHit());
        assert(a.mDeltaPos.x == 0 && a.moves == 3 && a.lastDt == 1);
        step(true);
        a.mid();
        assert(a.moves == 4 && a.speedF == 3.95f);
        step(false);
        a.close();
        assert(a.moves == 5 && a.speedF == 4 && a.corrections == 5);
    }
}
} // namespace routes
static void npcRoutes() {
    using namespace routes;
    path.mClosed = 0;
    steering<Mila>();
    steering<Yw>();
    goals();
    jail();
    for (unsigned n : {1u,2u,4u}) {
        mode = 0;
        wwhd_t60_steps = n;
        Mila a; Yw b; Niko c; Tc d;
        c.speedF = 0;
        step(true);
        a.mid(); b.mid(); c.mid(); d.mid();
        assert(!a.moves && !b.moves && !c.moves && !d.moves);
        step(false);
        a.walk_1(); b.walk_1(); c.close(); d.close();
        assert(a.morf.plays == 1 && b.morf.plays == 1 && c.moves == 1 && d.moves == 1);
    }
    mode = 1;
    wwhd_t60_steps = 2;
    path.mClosed = 1;
}
