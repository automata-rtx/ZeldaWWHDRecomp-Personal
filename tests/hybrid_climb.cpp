// Offline player branches, J3D playback and the optional mod's execute tail.
#include "d/actor/d_a_player_main_06.h"
#include "d/actor/d_a_player_main_03.h"
#include "d/actor/d_a_player_main_04b.h"
#include "d/actor/d_a_player_frontwall_t60.h"
#include "d/actor/d_a_player_contact_hybrid.h"
#include "d/actor/d_a_player_terrain_hybrid.h"
struct WallBg { cM3dGPla* GetTriPla(u16, u16); };
static WallBg wallBg;
namespace gabi {
template<class R> R call(u32, WallBg*, cBgS_PolyInfo*);
}
#define dComIfG_Bgsp() (&wallBg)
#include "d/actor/d_a_player_climb_hybrid.h"
#undef dComIfG_Bgsp
#include "d/actor/d_a_player_climb_t60.h"
#include "d/actor/d_a_player_posadd_t60.h"
#include "j3d_animation_t60.h"
#include "fork/wall_climb.h"
#include "fork/hybrid.h"
#include <bit>
#include <cassert>
#include <cstdio>
#include <unordered_map>
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

float wwhd_t60_dt;
u32 wwhd_fork_hit_stop_steps;
u32 wwhd_t60_steps, wwhd_t60_first, wwhd_t60_tick30, wwhd_t60_stepk, wwhd_t60_step_counter;
static unsigned mode;
static std::unordered_map<u32, u32> latches;
extern "C" void ppc_trap(Cpu*, u32) { std::abort(); }
extern "C" unsigned wwhd_fork_hybrid() { return mode; }
extern "C" void gmem_stack_fresh(u32 ea, u32 n, u32) { std::memset(ppc_ptr(ea), 0, n); }
extern "C" void wwhd_t60_latch_set(u32 key, u32 stamp) { latches[key] = stamp; }
extern "C" int wwhd_t60_latch_pending(u32 key, u32 stamp) {
    if (latches.contains(key) && latches.at(key) == stamp) return true;
    latches.erase(key);
    return false;
}
static void step(unsigned half, unsigned hybrid = 1, unsigned n = 2, bool held = false) {
    mode = hybrid;
    fork::hybrid::current = mode ? 120 : 0;
    fork::hybrid::gamePass = mode != 2;
    wwhd_t60_steps = n;
    wwhd_t60_stepk = half;
    wwhd_t60_first = half == 1;
    wwhd_t60_tick30 = half == n;
    wwhd_t60_dt = held ? 1.f : 1.f / n;
    ++wwhd_t60_step_counter;
    if (half == 1) gabi::store<u32>(0x101ff558, t60_step_counter());
}

constexpr u32 linkEA = 0x10000000, plane = linkEA + 0x9000, previous = plane + 256, root = previous + 256;
static daPy_lk_c* p;
struct Playback : J3DFrameCtrl { void update(); s32 pass(float); };
constexpr float l_frameEpsilon = .001f;
static double J3DFrameCtrl_fmod(double x, double y) { return std::fmod(x, y); }
#include "play.inc"
#include "pass.inc"
extern "C" void decomp_lcall(Cpu*, u32, u32, uint64_t*) { std::abort(); }
void gmem_call(Cpu* c, u32 addr, int, int, int) {
    assert(addr == 0x027F2BF8);
    c->r[3] = gabi::at<Playback>(c->r[3])->pass(c->f[1].ps0);
}
namespace gabi {
template<class R=void> R call(u32 fn, J3DFrameCtrl* fc) {
    assert(fn == 0x027F2FC4);
    static_cast<Playback*>(fc)->update();
}
template<class R> R call(u32 fn, J3DFrameCtrl* fc, float frame) {
    assert(fn == 0x027F2BF8);
    return static_cast<Playback*>(fc)->pass(frame);
}
}
#include "d/actor/d_a_player_anm_t60.h"
static void play(J3DFrameCtrl& fc, int slot) {
    assert(!lkT60_anmSetPending(gabi::ea(&fc)));
    const auto put = lkT60_rateHoldBegin(&fc, slot);
    static_cast<Playback&>(fc).update();
    lkT60_rateHoldEnd(&fc, slot, put);
}

// Wall at z=20.5, terminating at a horizontal tread. Only the
// shoulder-height ray can clear the lip while the waist remains attached.
struct World {
    float lip = 200, edge = 0, space = 128, ceiling = 1000;
    bool wall = true, moving = false, movingTop = false, safe = true, floor = true;
    int rays = 0, starts = 0, voices = 0, falls = 0, feet = 0, exits = 0, carries = 0;
    float rayY = 0;
    unsigned face = 0, tread = 0, reports = 0;
    bool held = false, turned = false;
    int actions = 0, waist = 0, prompts = 0;
} w;
cM3dGPla* WallBg::GetTriPla(u16, u16) { return gabi::at<cM3dGPla>(plane); }
namespace gabi {
template<class R> R call(u32 fn, WallBg*, cBgS_PolyInfo* poly) {
    if (fn == 0x02008254) return w.safe;
    assert(fn == 0x024EEABC);
    return w.moving || poly->mBgIndex != 0;
}
}

// Run the BG export and real rider history. Only the world lookup,
// scheduling inputs and native TransPos callback are synthetic.
static u32 wwhd_t60_exec_proc = linkEA;
#include "d/fork_passenger_motion.h"
static fork60::passengers::Motion passengerMotion;
static fork60::passengers::History passengerHistory;
constexpr u32 worldEA = linkEA + 0xa000, tableEA = worldEA + 0x100;
static u32 actor(unsigned slot) { return worldEA + slot * 0x800; }
struct BgVtable { be<u32> mTransPos; };
namespace BgSystemHD {
struct cBgS_PolyInfo { be<u16> index, m_bg_index; be<u32> mesh, owner; };
struct dBgW {
    u32 m_id, pm_base = 1, m_flags = 1, m_crr_func = 0x024EE708;
    u32 m_move_flag = 0, __vtbl = tableEA;
    struct { float m[3][4]; } mCurMtx{}, mOldMtx{};
    s16 m_diff_shape_angle_y = 0;
};
struct Entry {
    u32 m_actor_ptr, m_actor_id;
    gptr<dBgW> m_bgw_base_ptr;
    bool ChkUsed() const { return m_actor_ptr != 0; }
};
struct dBgS { Entry m_chk_element[3]; };
}
static auto& mesh(unsigned slot) { return *gabi::at<BgSystemHD::dBgW>(actor(slot)+0x400); }
static void polygon(cBgS_PolyInfo* poly, unsigned slot) {
    poly->mBgIndex = slot;
    poly->mPolyIndex = 13 + slot;
    poly->mpBgW = slot ? gabi::ea(&mesh(slot)) : 0;
    poly->mActorId = 10 + slot;
}
namespace sead {
inline auto* elementPtr(BgSystemHD::Entry* entries, unsigned index) { return entries + index; }
}
static bool BgAPI_cBgS_ChkPolySafe(BgSystemHD::dBgS*, BgSystemHD::cBgS_PolyInfo* poly) {
    const unsigned slot = poly->m_bg_index;
    return w.safe && slot && slot <= 2 && poly->mesh == gabi::ea(&mesh(slot)) &&
           poly->owner == gabi::load<u32>(actor(slot)+4);
}
namespace t60wc { bool isWhole(u32) { return false; } }
extern "C" int wwhd_t60_held(unsigned) { return w.held; }
extern "C" void wwhd_t60_link_carry(unsigned rider, float x, float y, float z, int yaw) {
    assert(rider == linkEA && x == 0 && y == 0 && z == 0 && yaw == 0);
    ++w.reports;
}
namespace gabi {
void call_ptr(u32, BgSystemHD::dBgW* bg, BgSystemHD::cBgS_PolyInfo*, u32, u32,
              cXyz* pos, csXyz* angle, csXyz* shape) {
    assert(pos == &p->current.pos && angle == &p->current.angle && shape == &p->shape_angle);
    ++w.carries;
    if (bg->m_diff_shape_angle_y == 0x4000) {
        // Quarter-turn about the origin, with no translation.
        const float x = pos->x;
        pos->x = pos->z;
        pos->z = -x;
    }
    pos->x = pos->x + (bg->mCurMtx.m[0][3] - bg->mOldMtx.m[0][3]);
    pos->y = pos->y + (bg->mCurMtx.m[1][3] - bg->mOldMtx.m[1][3]);
    angle->y = s16(angle->y + bg->m_diff_shape_angle_y);
    shape->y = s16(shape->y + bg->m_diff_shape_angle_y);
}
}
#define dComIfGp_ea() (worldEA - 0x12a0)
#include "passenger.inc"
#undef dComIfGp_ea

static bool line(cXyz* a, cXyz* b) {
    polygon(playerDemoLinePoly(p), w.face);
    assert(a->y == b->y);
    const float from = w.turned ? a->x : a->z, to = w.turned ? b->x : b->z;
    if (to - from == 100) { ++w.rays; w.rayY = a->y; }
    if (to - from == 80) ++w.waist;
    playerMoveLineCross(p).z = w.turned ? float(a->z) : 20.5f;
    playerMoveLineCross(p).x = w.turned ? 20.5f : float(a->x);
    return w.wall && from < 20.5f && to >= 20.5f && a->y < (w.edge ? w.edge : w.lip);
}
static bool hit;
double playerMoveRoofCheck(dBgS*, dBgS_RoofChk* q) {
    return q->m_pos.z == 22 ? w.lip + w.space : w.ceiling;
}
double playerMoveGroundCross(dBgS*, dBgS_GndChk* q) {
    polygon(playerMoveGroundPoly(p), w.tread);
    return w.floor && q->m_pos.z > 20.5f && q->m_pos.y >= w.lip ? w.lip : -1e9;
}
void daPy_lk_c::checkBgCorrectClimbMove(cXyz*, cXyz*) {}
void daPy_lk_c::setClimbShapeOffset() {}
void daPy_lk_c::setLadderFootSe() { ++w.feet; }
float daPy_lk_c::getLadderMoveAnmSpeed() { return 1; }
float daPy_lk_c::getClimbMoveAnmSpeed() { return 1; }
BOOL daPy_lk_c::procFall_init(int, float) { ++w.falls; mCurProc = 0x27; return true; }
BOOL daPy_lk_c::commonProcInit(int proc) {
    mFrontWallTimer = 0;
    lkT60_procEntered(gabi::ea(&mCurProc));
    if (proc != 0x30) { ++w.actions; mCurProc = proc; return true; }
    ++w.starts; mCurProc = proc; mRootMoveMode = 11;
    return true;
}
BOOL daPy_lk_c::setSingleMoveAnime(int anm, float rate, float start, int end, float) {
    if (mCurProc == 0x30)
        assert(anm == player_move::ANM_VJMPCL && end == 24 && start == 0 && rate == .75f);
    if (end == -1) end = mCurProc == 0x3d ? 12 : 46; // synthetic track lengths
    for (auto* fc : {&mFrameCtrlUnder[0], &mFrameCtrlUpper[0]}) {
        fc->setRate(rate); fc->setFrame(start); fc->setEnd(end);
        lkT60_markAnmSet(gabi::ea(fc));
    }
    return true;
}
BOOL daPy_lk_c::checkNextMode(int allow) {
    if (allow) assert(mFrameCtrlUnder[0].getFrame() > 23);
    else { ++w.exits; mCurProc = 6; }
    return true;
}
static float endRate(J3DFrameCtrl* fc) {
    return fc->getFrame() + (1.f - t60::dt()) * fc->getRate() >= fc->getEnd() ? 0 : fc->getRate();
}
static float sine(int a) { return a == 0x4000 ? 1.f : a == -0x4000 ? -1.f : 0.f; }
static float cosine(int a) { return std::abs(a) == 0x4000 ? 0.f : a == 0 ? 1.f : -1.f; }
#define lkT60_endRate(fc) endRate(fc)
#define lkT60_hangClimbEndFrame(fc) ((fc)->getFrame() + (fc)->getRate() * .5f)
#define dComIfG_Bgsp() nullptr
#define playerMoveChkPolySafe(poly) w.safe
#define playerMoveChkMoveBG(poly) ((poly)->mBgIndex != 0 || ((poly) == playerMoveGroundPoly(this) ? w.movingTop : w.moving))
#define playerMoveMoveBgTransPos(...) (++w.carries)
#define playerMoveGetWallCode(...) 1
#define playerMoveTriPla(poly) gabi::at<cM3dGPla>(plane + ((poly) == playerMoveGroundPoly(this) ? 128 : 0))
#define PORT_CLIMB_STEEP(site,tri,y) (y)
#define PORT_CLIMB_LEDGE(p,g,...) (g)
#define dBgS_LinChk_Set(chk,a,b,...) (hit = line(a,b))
#define cBgS_LineCross(...) hit
#define cM_atan2s(...) (w.turned ? -0x4000 : -32768)
#define cLib_distanceAngleS(...) 32768
#define cM_ssin(a) sine(a)
#define cM_scos(a) cosine(a)
#define playerDemoVoiceStart(...) (++w.voices)
#define dComIfGp_setPlayerStatus0(...) ((void)0)
#define dComIfGp_setDoStatus(status) (w.prompts += ((status) == player_move::dActStts_LET_GO_e))
static void difference(const cXyz* a, cXyz* b, const cXyz* c) {
    b->x = a->x - c->x; b->y = a->y - c->y; b->z = a->z - c->z;
}
#define cXyz_mi(a,b,c) difference(a,b,c)
#define std_sqrtf(v) std::sqrt(v)
#define PSVECSquareMag(v) ((v)->x * (v)->x)
#include "climb.inc"
#include "hybrid_climb_wall.h"

// Supply the blended track sample, then execute posMove's root addition.
static float delta, lateral, forward;
void daPy_lk_c::posMove() {
    gabi::Local<cXyz> start;
    start->copy(mPrevRootTrans);
    mPrevRootTrans.x = mPrevRootTrans.x + lateral;
    mPrevRootTrans.y = mPrevRootTrans.y + delta;
    mPrevRootTrans.z = mPrevRootTrans.z + forward;
    lkT60_rootStart(start->x, start->y, start->z);
    // Zero speed and push on the wall. Still run the real closing add,
    // which can otherwise remove a previous half's root on a transition.
    if (t60::dt() != 1.f) {
        const float xyz[] = {current.pos.x, current.pos.y, current.pos.z};
        const double speed[3]{};
        const float push[3]{};
        float q[3];
        lkT60_posAdd(xyz, speed, speed, q);
        assert(lkT60_posAddCc(q, push, q));
        current.pos.x = q[0]; current.pos.y = q[1]; current.pos.z = q[2];
    } else lkT60_posAddReset();
    const float cs = cosine(shape_angle.y), sn = sine(shape_angle.y);
    u8 m;
#include "root.inc"

static void reset(int proc = 0x3f) {
    w = {};
    std::memset(ppc_ptr(linkEA), 0, 65536);
    for (unsigned i : {1u,2u}) {
        auto& entry = gabi::at<BgSystemHD::dBgS>(worldEA)->m_chk_element[i];
        entry.m_actor_ptr = actor(i);
        entry.m_actor_id = 10+i;
        entry.m_bgw_base_ptr = &mesh(i);
        mesh(i) = BgSystemHD::dBgW{i};
        gabi::store<u32>(actor(i)+4,10+i);
        gabi::store<s16>(actor(i)+14,0x39);
    }
    gabi::store<s16>(linkEA + 14, 0xa8);
    gabi::store<u32>(linkEA + 4, t60_step_counter() + 10);
    p->mCurProc = proc;
    p->mAcch.m_ground_h = -1000;
    p->mFrameCtrlUnder[0].setRate(1);
    p->mFrameCtrlUnder[0].setEnd(24);
    p->m_old_fdata = previous;
    playerDemoOldFrame(previous)->mpOldFrameTransInfo.v = root;
    gabi::at<cM3dGPla>(plane + 128)->mNormal.y = 1;
    p->mProcVar0 = 1;
    p->mProcVar2 = 0x4000;
    p->m35A0 = 10;
}
static void body() {
    p->old.pos.copy(p->current.pos);
    hybridClimb::beforeCarry(p);
    p->mRootMoveMode = 0; // execute clears the previous stroke before dispatch
    play(p->mFrameCtrlUnder[0], 0);
    lkT60_procOpen(gabi::ea(&p->mCurProc));
    if (p->mCurProc == 0x3d) p->procClimbUpStart();
    else if (p->mCurProc == 0x3e) p->procClimbDownStart();
    else if (p->mCurProc == 0x40) p->procClimbMoveSide();
    else p->procClimbMoveUpDown();
}
static void move(float dy, float dx = 0, float dz = 0) {
    delta = dy; lateral = dx; forward = dz;
    p->posMove();
    hybridClimb::afterMove(p);
    hybridClimb::afterMove(p); // consumes at most once
}

static void crossing(int phase) {
    reset();
    w.lip = phase == 1 ? 126 : 128;
    p->mAcch.m_flags = dBgS_Acch::ROOF_HIT; // stale
    // Constant +4 per stock frame. The top ray clears at t=.25 or .75.
    for (int k = 1; k <= phase; ++k) {
        step(k);
        body();
        assert(!w.starts && w.rays == k-1);
        move(2);
        assert(w.rays == k && w.rayY == 125 + k*2);
        assert(w.starts == (k == phase));
        if (k < phase) assert(p->current.pos.y == 2 && p->mCurProc == 0x3f);
    }
    assert(p->mCurProc == 0x30 && w.voices == 1 && p->current.pos.y == w.lip && p->current.pos.z == 22);
    const auto& t = gabi::at<PlayerDemoTransform>(root)->mTranslate;
    assert(t.z == -22 && t.y == (phase-1)*2 - w.lip);
    assert(!lkT60_procEnteredThisFrame(gabi::ea(&p->mCurProc)));
    assert(wwhd_t60_latch_pending(fork::wall_climb::key(hybridClimb::id(p)), t60_step_counter()));
    for (int i = 1; i <= 64; ++i) {
        step(1 + (phase+i-1)%2);
        play(p->mFrameCtrlUnder[0], 0);
        play(p->mFrameCtrlUpper[0], 2);
        p->procHangClimb();
        assert(w.exits == (i == 64) && !w.falls && w.voices == 1 && w.starts == 1);
        for (auto* fc : {&p->mFrameCtrlUnder[0], &p->mFrameCtrlUpper[0]}) {
            assert(fc->getFrame() == (i == 64 ? 24.f - l_frameEpsilon : i*.375f));
            assert(fc->getRate() == (i == 64 ? 0 : .75f));
        }
    }
}

static void sustained() {
    for (bool side : {false,true}) for (int sign : {-1,1}) {
        reset(side ? 0x40 : 0x3f);
        auto& fc = p->mFrameCtrlUnder[0];
        fc.setRate(sign);
        fc.setFrame(10);
        for (int i = 1; i <= 16; ++i) {
            step(1 + (i-1)%2);
            // Spacing changes by 5 per frame. The intervening extremum
            // must not contribute a second absolute displacement.
            p->mRightHandPos.x = (i%2) ? 10 + 5*((i+1)/2) : 90;
            body();
            move(side ? 0 : sign*2);
            assert(fc.getFrame() == 10 + sign*i*.5f);
            assert(p->current.pos.x == (side ? 2*i : 0));
            assert(p->current.pos.y == (side ? 0 : sign*2*i));
            assert(w.rays == i && !w.starts && !w.falls);
        }
    }
}

static void strokeEnd() {
    for (int action : {0x3f,0x40}) for (bool cancel : {false,true}) {
        reset(action);
        auto& fc = p->mFrameCtrlUnder[0];
        fc.setFrame(23);
        for (int k : {1,2}) {
            step(k);
            body(); move(1);
            assert(w.feet == (k == 2) && w.rays == k);
        }
        // A new stroke entered on the first half holds playback until
        // next frame, but the closing body can still let go.
        step(1);
        lkT60_procOpen(gabi::ea(&p->mCurProc));
        assert(!p->setMoveBGCorrectClimb());
        lkT60_procEntered(gabi::ea(&p->mCurProc));
        fc.setFrame(0); fc.setRate(1);
        lkT60_markAnmSet(gabi::ea(&fc));
        hybridClimb::restart(p);
        assert(!lkT60_procEnteredThisFrame(gabi::ea(&p->mCurProc)));
        step(2);
        assert(lkT60_anmSetPending(gabi::ea(&fc)));
        p->mItemTrigger = cancel;
        if (action == 0x3f) p->procClimbMoveUpDown();
        else p->procClimbMoveSide();
        move(0);
        assert(w.falls == cancel && w.feet == 1 && w.rays == 2);
        assert(hybridClimb::checked(p) && fc.getFrame() == 0);
    }
}

static void controls(int phase) {
    for (int test = 0; test < 11; ++test) {
        step(phase); reset();
        w.lip = 126;
        if (test == 0) p->mItemTrigger = 1;
        if (test == 1) w.moving = true;
        if (test == 2) w.safe = false;
        if (test == 3) w.wall = false;
        if (test == 4) w.movingTop = true;
        if (test == 5) w.floor = false;
        if (test == 6) p->mDemo.mDemoType = 5;
        if (test == 7) w.ceiling = 125;
        if (test == 8) gabi::at<cM3dGPla>(plane)->mNormal.y = .051f;
        body();
        if (test == 9) p->mCurProc = 0x68;
        if (test == 10) gabi::store<u32>(linkEA + 4, 0);
        move(2);
        assert(!w.starts && !w.voices && w.carries == (test == 1));
        assert(w.falls == (test == 0 || test == 3 || test == 5 || test == 8));
        if (test == 4 || test == 7) assert(p->current.pos.y == 0);
        if (test == 1 || test == 2 || test == 4 || test == 6) assert(!hybridClimb::checked(p));
        if (test >= 9) assert(!w.rays);
    }
    step(phase); reset();
    w.lip = 126;
    for (int n = 0; n < 8; ++n) {
        if (n) step(1+(phase+n-1)%2);
        w.space = 125;
        body(); move(2);
        assert(!w.starts && !w.voices && !w.falls && p->current.pos.y == 0 && p->current.pos.z == 0);
    }
    step(phase); w.space = 126;
    body(); move(2);
    assert(w.starts == 1 && w.voices == 1);
    step(3-phase); reset(); p->mCurProc = 0x30;
    assert(!hybridClimb::continuing(p));
    for (unsigned n : {1u,2u,4u}) {
        step(1,0,n); reset();
        w.lip = 126;
        body();
        assert(w.rays == 1 && w.rayY == 125);
        move(2);
        assert(!w.starts && !hybridClimb::checked(p));
    }
    // First eligible wall body can run held. Only a fresh static
    // measurement releases the following pair, including on re-entry.
    step(2,1,2,true);
    reset();
    fork::wall_climb::State gate;
    const auto id = hybridClimb::id(p);
    assert(gate.request(id,1,0x3d));
    body(); move(4);
    assert(!gate.request(id,2,p->mCurProc,hybridClimb::checked(p)));
    step(1);
    assert(!hybridClimb::checked(p));
    p->mItemTrigger = 1;
    body(); move(2);
    assert(w.falls == 1 && w.rays == 1);
    step(2);
    p->mItemTrigger = 0;
    p->mCurProc = 0x3f;
    w.lip = 131;
    body(); move(2);
    assert(w.starts == 1 && w.voices == 1 && w.falls == 1);
    assert(!gate.request(id,3,p->mCurProc,hybridClimb::checked(p)));
    step(1);
    p->mDemo.mDemoType = 5;
    assert(!hybridClimb::continuing(p));
}

static void translate(unsigned slot, float x, float y) {
    auto& bg = mesh(slot);
    bg.mCurMtx.m[0][3] = x;
    bg.mCurMtx.m[1][3] = y;
}
static void grab(unsigned slot, int action = 0x3f) {
    p->mCurProc = 6;
    assert(!hybridClimb::beforeCarry(p));
    polygon(playerDemoPolyInfo(p), w.face = slot);
    p->mCurProc = action;
    hybridClimb::afterMove(p);
    assert(!slot || hybridClimb::ride.owns(p));
}

static void startMotion(int action, unsigned slot, bool late) {
    reset(6);
    step(1); step(2);
    assert(!hybridClimb::beforeCarry(p));
    polygon(playerDemoPolyInfo(p), w.face = slot);
    p->mEquipItem = player04b::daPyItem_NONE_e;
    p->m352C = -32768;
    p->m3724.z = 20.5f;
    const bool up = action == 0x3d;
    if (up) assert(p->procClimbUpStart_init());
    else {
        p->current.pos.z = 20.5f;
        p->current.pos.y = 20;
        assert(p->procClimbDownStart_init(-32768));
        // Already at this transform. A second correction would pay it twice.
        assert(p->procClimbDownStart());
    }
    assert(p->mCurProc == action && w.actions == 1 && !w.carries);
    hybridClimb::afterMove(p);
    assert(hybridClimb::checked(p) && !heldNext());
    auto& fc = p->mFrameCtrlUnder[0];
    assert(fc.getFrame() == (up ? 0 : 30) && fc.getRate() == (up ? 1.f : 1.3f));
    // Synthetic tracks rise/fall by 4 per original interval, with a
    // lateral offset of 2. Descent clears the lip before the waist ray.
    const int stop = up ? 24 : 25; // ceil(2*(end-start)/rate)
    float base = up ? 0 : 30, rate = up ? 1 : 1.3f;
    if (slot && late) translate(1,3,1);
    for (int i = 1; i <= stop+2; ++i) {
        step(1 + (i-1)%2);
        if (slot && !late) translate(1,3*i,i);
        p->mItemTrigger = i == stop-1 || i == stop+2;
        body();
        const bool released = i == stop+2;
        // Original checkPass examines [frame,frame+rate) after playback.
        // Down begins at 30, so the 26 cue has already passed.
        assert(w.feet == (up ? (i >= 18)+(i >= stop) : (i >= 8)+(i >= 20)));
        assert(w.falls == released && w.prompts == std::max(0,i-stop+1));
        const float expected = base + rate * (i%2 ? .5f : 1.f);
        if (!(i%2)) base = expected;
        assert(fc.getFrame() == (i >= stop ? (up ? 12 : 46)-l_frameEpsilon : expected));
        assert(fc.getRate() == (i >= stop ? 0 : rate));
        assert(w.waist == (up ? i : std::max(0,i-stop+1)));
        const int n = std::min(i,stop);
        move(i > stop ? 0 : up ? 2 : -2, i <= stop, up ? (i <= stop ? 1 : 0) : (i < stop ? -2 : 0));
        assert(p->current.pos.x == n + (slot ? 3*i : 0));
        assert(p->current.pos.y == (up ? 2 : -2)*n + (slot ? i : 0));
        // A static face anchors the up track once per original interval.
        const float z = up ? (i <= stop ? (i%2 ? 1 : 2) : 0) : (i < stop ? 55.5f - 2*i : 0);
        assert(p->current.pos.z == z);
        assert(w.carries == (slot ? i : 0) && w.actions == 1);
        if (!released) assert(hybridClimb::checked(p) && !heldNext());
        if (slot && late) translate(1,3*(i+1),i+1);
    }
    assert(p->mCurProc == 0x27 && w.feet == 2 && !hybridClimb::ride.player);
}

static void qualification(int action) {
    for (int phase : {1,2}) {
        reset(); step(2);
        p->mProcVar6 = 1;
        p->mStickDistance = 1;
        grab(1,action);
        auto& fc = p->mFrameCtrlUnder[0];
        fc.setFrame(phase == 1 ? 23.5f : 23.f);
        for (int i = 1; i <= phase; ++i) {
            step(i); translate(1,2*i,i);
            body(); move(0);
            assert(p->mCurProc == (i == phase ? 0x3f : action));
            assert(w.actions == (i == phase) && w.carries == i && !w.falls);
        }
        assert(fc.getFrame() == 0 && p->mProcVar0 == 1);
        step(3-phase);
        p->mItemTrigger = 1;
        if (phase == 1) {
            assert(!lkT60_procEnteredThisFrame(gabi::ea(&p->mCurProc)));
            assert(lkT60_anmSetPending(gabi::ea(&fc)));
            assert(hybridClimb::beforeCarry(p));
            p->procClimbMoveUpDown();
        } else body();
        move(0);
        assert(w.falls == 1 && w.actions == 1 && !hybridClimb::ride.player);
    }
    for (int test = 0; test <= 8; ++test) {
        reset(6); step(1); step(2);
        p->mProcVar6 = test != 0;
        if (test == 1) w.safe = false;
        if (test == 2) w.moving = true;
        if (test == 3) gabi::at<cM3dGPla>(plane)->mNormal.y = .051f;
        if (test == 4) p->mDemo.mDemoType = 1;
        if (test == 5) p->setNoResetFlg1(0x02000000);
        if (test == 6) step(2,0);
        grab(0,action);
        if (test == 7) step(2); // stale evidence
        if (test == 8) gabi::store<u32>(linkEA+4,0); // reused address
        assert(heldNext());
    }
    for (int phase : {1,2}) {
        reset(); step(2);
        p->mProcVar6 = 1;
        grab(1,action);
        for (int k = 1; k <= phase; ++k) {
            step(k);
            if (k == phase) gabi::store<u32>(actor(1)+4,81);
            body(); move(0);
            assert(w.falls == (k == phase));
        }
        assert(!hybridClimb::ride.player);
    }
}

static void approach(int type, bool extended) {
    reset(6);
    p->mAcch.m_flags = dBgS_Acch::WALL_HIT;
    p->mAcchCir[0].m_wall_r = 35;
    p->mFrontWallType = type;
    p->mStickDistance = 1;
    p->m3724.y = w.lip = type == 6 ? 51 : type == 7 ? 85 : type == 8 ? 120 : 150;
    p->m3724.z = 35;
    p->setResetFlg0(extended ? 8 : 0);
    p->gravity = -3;
    p->maxFallSpeed = -50;
}

static void poll(int phase, bool fresh = true) {
    if (phase == 1) { step(1); return; }
    hybridLink::Terrain sample{};
    if (!t60::first_step()) step(1);
    sample.checked(p,lkT60_frameTag(),p->mAcch.m_flags,0,false);
    step(2);
    if (fresh) assert(sample.take(p,lkT60_frameTag()));
}

static void jumpArc() {
    // 51-unit step, 45 units clearance, g=-3. All values on this arc
    // are exact binary fractions, including the half-interval samples.
    assert(p->speed.y == 24 && p->mNormalSpeed == 5 && p->mProcVar6 == 2);
    assert(w.voices == 1);
    lkT60_posAddReset();
    if (!t60::first_step()) hybridLink::remainder.begin(p);
    for (int i = 1; i <= 32; ++i) {
        if (i > 1) step(t60::first_step() ? 2 : 1);
        p->posMoveFromFootPos();
        const double t = .5*i;
        assert(p->speed.y == 24-3*t && p->current.pos.y == 24*t-1.5*t*(t+1));
        assert(w.voices == 1 && w.actions == 1);
    }
}

static void delays(int phase) {
    approach(6,false);
    for (int i = 0; i <= 8; ++i) {
        poll(1+(phase-1+i)%2, i != 8);
        assert(bool(p->changeFrontWallTypeProc()) == (i == 8 && phase == 1));
    }
    if (phase == 2) {
        assert(!w.actions && p->mFrontWallTimer == 4); // stale closing hit
        poll(1);
        assert(p->changeFrontWallTypeProc() && w.actions == 1);
    }
    for (int type : {6,7,8,9}) for (bool extended : {false,true}) {
        approach(type,extended);
        const int deadline = type == 6 ? 8 : extended ? 28 : 14;
        for (int i = 0; i <= deadline; ++i) {
            poll(1+(phase-1+i)%2);
            assert(bool(p->changeFrontWallTypeProc()) == (i == deadline));
            assert(w.actions == (i == deadline));
            if (i != deadline) {
                assert(p->mFrontWallTimer == 1+i/2);
                assert(!p->changeFrontWallTypeProc()); // repeated query
                assert(p->mFrontWallTimer == 1+i/2 && !w.actions);
            }
        }
        assert(!p->mFrontWallTimer && p->mCurProc == (type == 6 ? 0x29 : type == 7 ? 0x31 : 0x2a));
        if (type == 6) jumpArc();
        if (type == 7) assert(p->current.pos.y == 85 && p->current.pos.z == 33.5f);
        if (type >= 8) assert(p->mProcVar6 == (type == 9) && p->speed.y == 0);
    }
    for (int reason = 0; reason < 7; ++reason) {
        approach(7,false);
        for (int i = 0; i <= 14; ++i) {
            poll(1+(phase-1+i)%2);
            if (i == 14) {
                if (reason == 0) p->mStickDistance = .05f;
                if (reason == 1) p->mAcch.m_flags = 0;
                if (reason == 2) p->mFrontWallType = 2;
                if (reason == 3) p->setNoResetFlg1(0x02000000);
                if (reason == 4) w.floor = false;
                if (reason == 5) p->m3724.z = 55.125f;
                if (reason == 6) gabi::store<u32>(linkEA+4,555);
            }
            assert(!p->changeFrontWallTypeProc() && !w.actions);
        }
        p->mStickDistance = 1;
        p->mAcch.m_flags = dBgS_Acch::WALL_HIT;
        p->mFrontWallType = 7;
        p->setNoResetFlg1(0);
        p->m3724.z = 55;
        w.floor = true;
        const int remaining = reason == 4 || reason == 5 ? 1 : reason == 6 ? 14 : 15;
        for (int j = 1; j <= remaining; ++j) {
            poll(1+(phase-1+j)%2);
            assert(bool(p->changeFrontWallTypeProc()) == (j == remaining));
        }
        assert(w.actions == 1 && p->current.pos.z == 53.5f);
    }
}

static void travel() {
    for (bool late : {false,true}) for (int action : {0x3f,0x40}) {
        reset();
        step(2);
        // The mesh's native flag is still set at grab. Only movement
        // since the contact can be charged, including a later actor's.
        translate(1, 50, 10);
        mesh(1).m_move_flag = 1;
        grab(1, action);
        assert(w.carries == 0 && p->current.pos.x == 0);
        if (late) translate(1,53,11);
        for (int i = 1; i <= 12; ++i) {
            step(1+(i-1)%2);
            if (!late) translate(1,50+3*i,10+i);
            mesh(1).m_move_flag = !late;
            mesh(1).mOldMtx.m[0][3] = -80;
            p->mRightHandPos.x = i%2 ? 10+5*((i+1)/2) : 90;
            body();
            assert(hybridClimb::beforeCarry(p)); // duplicate, same instant
            move(action == 0x3f ? 2 : 0);
            // Carrier (+6,+2) and stroke (+4 along its axis) per frame.
            assert(p->current.pos.x == 3*i + (action == 0x40 ? 2*i : 0));
            assert(p->current.pos.y == i + (action == 0x3f ? 2*i : 0));
            assert(w.rays == i && w.carries == i && w.reports == unsigned(i));
            assert(hybridClimb::checked(p) && mesh(1).mOldMtx.m[0][3] == -80);
            if (late) translate(1,50+3*(i+1),10+i+1);
        }
    }
    // Wrapped carrier yaw (+90 degrees) between root samples. At t=1
    // both half-unit strokes belong to local +X, now world -Z.
    reset();
    step(2);
    gabi::store<s16>(actor(1)+0x32a,0x7000);
    grab(1);
    step(1); body(); move(2,.5f);
    assert(p->current.pos.x == .5f && p->current.pos.z == 0);
    step(2);
    w.turned = true;
    gabi::store<s16>(actor(1)+0x32a,s16(0xb000));
    body(); move(2,.5f);
    assert(p->current.angle.y == 0x4000 && p->shape_angle.y == 0x4000);
    assert(p->current.pos.x == 0 && p->current.pos.z == -1 && p->current.pos.y == 4);
    assert(w.carries == 1 && w.reports == 1 && w.rays == 2);
    // Already attached when switching into Hybrid. First ordinary
    // delta once, followed by a held carrier and a missed midpoint.
    reset();
    step(2,1,2,true);
    polygon(playerDemoPolyInfo(p), w.face = 1);
    translate(1,6,2);
    mesh(1).m_move_flag = 1;
    body(); move(4);
    assert(w.carries == 1 && p->current.pos.x == 6 && p->current.pos.y == 6);
    assert(hybridClimb::checked(p));
    for (int k : {1,2}) {
        step(1); step(2,1,2,true);
        w.held = k == 1;
        translate(1,6*(k+1),2*(k+1));
        body(); move(4);
        assert(w.carries == k+1 && !w.falls && hybridClimb::checked(p) == !w.held);
        assert(p->current.pos.x == 6*(k+1) && p->current.pos.y == 6*(k+1));
    }
}

static void movingLip(int phase, unsigned wall, unsigned top) {
    reset();
    step(2);
    grab(wall);
    w.tread = top;
    // Wall and Link rise together. Relative +4/frame clears the edge
    // at .25 or .75. A second mesh can present an independent tread.
    for (int k = 1; k <= phase; ++k) {
        step(k);
        translate(1,3*k,k);
        translate(2,80-k,6-k);
        w.edge = 124 + phase*2 + (wall ? k : 0);
        w.lip = top == 2 ? 132-k : 124 + phase*2 + (top ? k : 0);
        body();
        assert(!w.starts && w.rays == k-1);
        move(2,1);
        assert(w.rayY == 125 + (wall ? 3 : 2)*k);
        assert(w.starts == (k == phase) && w.carries == (wall ? k : 0));
        assert(p->current.pos.x == (wall ? 4 : 1)*k);
        if (k < phase) assert(p->current.pos.y == (wall ? 3 : 2)*k);
    }
    assert(w.voices == 1 && !w.falls && p->current.pos.y == w.lip && p->current.pos.z == 22);
    assert(playerDemoPolyInfo(p)->mBgIndex == top);
    const auto& t = gabi::at<PlayerDemoTransform>(root)->mTranslate;
    assert(t.x == -1 && t.y == (phase-1)*2 + (wall ? phase : 0) - w.lip && t.z == -22);
    polygon(playerMoveGroundPoly(p),0);
    polygon(playerDemoLinePoly(p),0);
    const float startX = p->current.pos.x;
    for (int i = 1; i <= 64; ++i) {
        step(1+(phase+i-1)%2);
        translate(1,3*(phase+i),phase+i);
        translate(2,80-phase-i,6-phase-i);
        p->old.pos.copy(p->current.pos);
        assert(hybridClimb::beforeCarry(p) == bool(top));
        p->mRootMoveMode = 0; // execute reset before dispatch
        play(p->mFrameCtrlUnder[0],0); play(p->mFrameCtrlUpper[0],2);
        p->procHangClimb();
        move(0);
        assert(p->current.pos.x == startX + (top == 2 ? -i : top ? 3*i : 0));
        assert(p->current.pos.y == w.lip + (top == 2 ? -i : top ? i : 0));
        assert(w.carries == (wall ? phase : 0) + (top ? i : 0));
        assert(w.exits == (i == 64) && w.voices == 1 && w.starts == 1 && !w.falls);
        if (i < 64) assert(p->mFrameCtrlUnder[0].getFrame() == .375f*i);
    }
    assert(!hybridClimb::ride.player);
    step(phase == 1 ? 2 : 1);
    assert(!hybridClimb::beforeCarry(p)); // ordinary ground owns the next move
}

static void changes(int phase) {
    // The lip is in vertical range [ray-30,ray+30] for one sample
    // only. At the first sample the ray is at 127, so 96 misses by one.
    for (bool miss : {false,true}) {
        reset(); step(3-phase); grab(1);
        w.tread = 2;
        w.edge = 126;
        step(phase);
        translate(2,0,miss ? 96 : 97);
        w.lip = mesh(2).mCurMtx.m[1][3];
        body(); move(2);
        assert(w.starts == !miss && w.voices == !miss && w.falls == miss);
        step(3-phase);
        translate(2,0,96);
        assert(hybridClimb::beforeCarry(p) == !miss);
        if (!miss) {
            assert(p->current.pos.y == 96);
            p->procHangClimb();
            assert(w.starts == 1 && w.voices == 1 && !w.falls);
        }
    }
    reset();
    step(3-phase);
    grab(0);
    // Each waist hit transfers future movement only. Both meshes move
    // during each transfer, so a displaced grab or an old carry is visible.
    for (int i = 1; i <= 4; ++i) {
        step(1+(phase+i-2)%2);
        translate(1,3*i,0); translate(2,50+5*i,0);
        w.face = i <= 2 ? i : 0;
        body(); move(1);
        assert(hybridClimb::checked(p) && playerDemoPolyInfo(p)->mBgIndex == w.face);
        assert(p->current.pos.x == (i == 1 ? 0 : i == 2 ? 3 : 8));
        assert(p->current.pos.y == i && w.rays == i && w.carries == std::min(i-1,2));
    }
    reset();
    step(3-phase);
    grab(1);
    w.tread = 2;
    w.space = 125;
    w.lip = 127;
    step(phase);
    translate(1,2,1);
    body(); move(2);
    assert(!w.starts && p->current.pos.y == 1 && playerDemoPolyInfo(p)->mBgIndex == 1);
    // One clear half only. Keep the blocked grab until clearance, then
    // consume the new tread even if the scratch ground contact changes.
    step(3-phase);
    translate(1,4,2); translate(2,90,0);
    w.space = 126;
    body(); move(2);
    assert(w.starts == 1 && w.voices == 1 && p->current.pos.x == 4);
    assert(playerDemoPolyInfo(p)->mBgIndex == 2);
    step(phase);
    w.floor = false;
    translate(1,34,3); translate(2,91,1);
    assert(hybridClimb::beforeCarry(p));
    assert(p->current.pos.x == 5 && p->current.pos.y == 128);
    p->procHangClimb();
    step(3-phase);
    passengerMotion.reset(2); // same address and process, different slot lifetime
    mesh(2).m_move_flag = 1; translate(2,190,0);
    assert(hybridClimb::beforeCarry(p)); // suppress a stale ground correction too
    p->procHangClimb(); hybridClimb::afterMove(p);
    assert(w.falls == 1 && !hybridClimb::ride.player && p->current.pos.x == 5);
    assert(!hybridClimb::beforeCarry(p));
    assert(!hybridClimb::continuing(p));

    for (int action : {0x3f,0x40}) {
        reset(); step(3-phase); grab(1,action);
        step(phase);
        p->mItemTrigger = 1;
        translate(1,4,1);
        body(); move(2);
        assert(!hybridClimb::ride.player && w.falls == 1 && w.rays == 0);
        assert(p->current.pos.x == 4 && p->current.pos.y == 1);
        assert(!hybridClimb::passenger(p,hybridClimb::Consume));
        step(3-phase);
        translate(1,90,40);
        p->mItemTrigger = 0;
        grab(1,action);
        assert(p->current.pos.x == 4 && w.carries == 1);
        step(phase);
        translate(1,91,41); w.wall = false;
        body(); move(0);
        assert(w.falls == 2 && w.carries == 2 && p->current.pos.x == 5);
        assert(!hybridClimb::ride.player);
    }
    // A release interrupts the old stroke. No full-frame root follows
    // to replace its first half, even when the wall hasn't turned.
    for (bool cancel : {false,true}) {
        reset(); step(2); grab(1);
        step(1); body(); move(2,1);
        step(2); p->mItemTrigger = cancel; w.wall = cancel;
        translate(1,3,1);
        body(); move(2,1);
        assert(w.falls == 1 && p->current.pos.x == 4 && p->current.pos.y == 3);
    }
    for (int test = 0; test < 5; ++test) {
        reset(); step(3-phase); grab(1);
        step(phase);
        translate(1,100,20);
        if (test == 0) passengerMotion.reset(1);
        if (test == 1) gabi::store<u32>(actor(1)+4,99);
        if (test == 2) w.safe = false;
        if (test == 3) p->mDemo.mDemoType = 1;
        if (test == 4) gabi::store<u32>(linkEA+4,12345);
        if (test < 3) {
            body(); move(0);
            assert(w.falls == 1 && !w.rays && !hybridClimb::ride.player);
        } else {
            p->mCurProc = 6;
            assert(!hybridClimb::beforeCarry(p));
        }
        assert(!w.carries && !w.starts && p->current.pos.x == 0);
    }
    reset(); step(3-phase); grab(1);
    step(phase);
    w.tread = 2; w.lip = 126;
    translate(1,2,0);
    body(); move(2);
    assert(w.starts == 1);
    step(3-phase,0);
    translate(2,80,10);
    assert(!hybridClimb::beforeCarry(p) && !hybridClimb::ride.player);
    step(phase);
    assert(!hybridClimb::beforeCarry(p) && !hybridClimb::continuing(p));
    assert(p->current.pos.x == 2 && w.carries == 1);

    reset(); step(3-phase); grab(1);
    step(phase);
    translate(1,4,2);
    mode = 2;
    assert(!hybridClimb::beforeCarry(p));
    hybridClimb::afterMove(p);
    assert(w.carries == 0 && hybridClimb::ride.owns(p));
    mode = 1;
    body(); move(2);
    assert(w.carries == 1 && p->current.pos.x == 4 && p->current.pos.y == 4);
    step(3-phase,0);
    assert(!hybridClimb::beforeCarry(p) && !hybridClimb::ride.player);
    // Legacy already paid through x=100. Only its latest native delta
    // is owed on the first supported call after switching back.
    p->current.pos.x = 100;
    mesh(1).mOldMtx.m[0][3] = 100;
    mesh(1).mOldMtx.m[1][3] = 2;
    mesh(1).m_move_flag = 1;
    translate(1,102,2);
    step(phase); body(); move(2);
    assert(w.carries == 2 && p->current.pos.x == 102 && p->current.pos.y == 6);
}

namespace mod {
#define WWHD_DECOMP 1
#define LOG(...) do { if (false) std::printf(__VA_ARGS__); } while (false)
#define ld32(ea) gabi::load<u32>(ea)
#define u32_as_f32(x) std::bit_cast<float>(x)
static float climb_seconds() { return 12; }
#include "charge.inc"
static void test() {
    reset();
    float remaining = 1;
    g_fake = true;
    for (int tick = 1; tick <= 360; ++tick) {
        for (int k : {1,2}) {
            step(k);
            charge(linkEA);
            if (k == 2) remaining = std::max(0.f, remaining - (1.f/30)/12);
            assert(g_stamina == (k == 2 ? remaining : std::max(0.f, remaining - (1.f/60)/12)));
        }
    }
    step(1); charge(linkEA);
    assert(g_exhausted && g_stamina == 0);
    remaining = 0;
    p->mCurProc = 6;
    for (int tick = 1; tick <= 86; ++tick) {
        for (int k : {1,2}) { step(k); charge(linkEA); }
        if (tick >= 9) remaining = std::min(1.f, remaining + (1.f/30)/2.5f);
        assert(g_stamina == remaining);
    }
    assert(!g_exhausted && !g_block);
    for (unsigned hybrid : {0u,1u}) {
        step(2, hybrid, 2, hybrid == 1);
        g_fake = true;
        g_stamina = 1;
        p->mCurProc = 0x40;
        charge(linkEA);
        assert(g_stamina == 1.f - (1.f/30)/12);
    }
}
}

int main() {
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    for (u32 ea : {linkEA, 0x101f0000u})
        assert(VirtualAlloc(ppc_ptr(ea),65536,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE) == ppc_ptr(ea));
    Cpu cpu{};
    cpu.r[1] = linkEA + 65536;
    gabi::tls.cpu = &cpu;
    p = gabi::at<daPy_lk_c>(linkEA);
    sustained();
    strokeEnd();
    travel();
    for (int action : {0x3d,0x3e}) {
        startMotion(action,0,false);
        startMotion(action,1,false);
        startMotion(action,1,true);
        qualification(action);
    }
    for (int phase : {1,2}) {
        delays(phase);
        crossing(phase); controls(phase);
        movingLip(phase,1,1);
        movingLip(phase,1,2);
        movingLip(phase,0,2);
        movingLip(phase,1,0);
        changes(phase);
    }
    mod::test();
    std::puts("Hybrid climb starts, wall delays, jump arc, moving walls and lips, release, pull-up and stamina passed");
}
