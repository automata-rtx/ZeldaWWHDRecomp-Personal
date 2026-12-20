// Loaded by hybrid_link_contacts.ps1 with the actual 03/04/05 branches.
#include "d/actor/d_a_player_main_03.h"
#include "d/actor/d_a_player_main_04b.h"
#include "d/actor/d_a_player_main_06.h"
#include "d/actor/d_a_player_main_07.h"
#include "d/actor/d_a_player_frontwall_t60.h"
#include "d/actor/d_a_player_climb_t60.h"
#include "d/actor/d_a_player_climb_hybrid.h"
#include "d/actor/d_a_tag_event_t60.h"
#include "d/actor/d_a_player_main_04_update.h"
#include "d/actor/d_a_player_t60.h"
#include "d/actor/d_a_player_swimrise_t60.h"
#include "d/actor/d_a_player_stepdown_t60.h"
#include "d/actor/d_a_player_landhist_t60.h"
#include "d/actor/d_a_player_grabwear_t60.h"

struct LinkFixture : daPy_lk_c {
    void advance();
    void changes(bool liveTerrain);
    bool landingReady(bool liveTerrain);
    void afterBody(bool liveTerrain);
    void observe(u32 acf, float moveStartY);
    BOOL changeDemoProc() { return false; }
    BOOL changeDeadProc() { return false; }
};

static constexpr u32 play = 0x10200000;
static bool sea;
static int sounds, pillars, entries, landings, jumps;
static float splashY, splashZ, strength;
static const daPy_lk_c* s_forkHopPlayer;
static u32 s_forkHopStep;
extern "C" void gmem_stack_fresh(u32 a, u32 n, u32) { std::memset(ppc_ptr(a), 0, n); }
void daPy_lk_c::endFlameDamageEmitter() {}
void daPy_lk_c::setSwimTimerStartStop() {}
BOOL daPy_lk_c::checkHeavyStateOn() { return false; }
BOOL daPy_lk_c::checkFanGlideProc(int) { return false; }
BOOL daPy_lk_c::changeLandProc(float) { ++landings; mCurProc = 0x25; return true; }
BOOL daPy_lk_c::procSwimWait_init(int) {
    ++entries; gravity = 0; mModeFlg = 0x40000; mCurProc = 0x36; return true;
}
BOOL daPy_lk_c::procSwimUp_init(int splash) {
    assert(!splash); ++entries; gravity = 0; mModeFlg = 0x40000; mCurProc = 0x35; return true;
}
u32 daPy_lk_c::seStartOnlyReverb(u32 id) {
    assert(id == LinkMotionConstants::JA_SE_LK_INTO_WATER); ++sounds; return 0;
}
void LinkMotionApi::createWpillar(cXyz* pos, float size, float k, u32 flags) {
    assert(size == 1 && !flags); ++pillars; splashY = pos->y; splashZ = pos->z; strength = k;
}
BOOL LinkMotionApi::seaChkArea(float, float) { return sea; }
double LinkMotionApi::seaCalcWave(float, float) { return 100; }
double LinkActionApi::groundCross(void*, void*) { return -1e9; }
double LinkActionApi::sqrtWide(double x) { return std::sqrt(x); }
BOOL LinkMotionApi::checkBottle(u32, u32) { return false; }
u32 LinkMotionApi::getMySubstanceP(u32, s32, u32, s32) { std::abort(); }
s32 LinkMotionApi::getWallCode(dBgS*, u32) { std::abort(); }
BOOL daPy_lk_c::procClimbDownStart_init(s16) { std::abort(); }
BOOL daPy_lk_c::procHangFallStart_init(void*) { std::abort(); }
BOOL daPy_lk_c::procAutoJump_init() { ++jumps; mCurProc = 0x24; speed.y = 19; gravity = -3; return true; }
BOOL daPy_lk_c::procFall_init(int, float) { mCurProc = 0x27; return true; }
BOOL lk05ProcFall_init(daPy_lk_c*, s32, float) { std::abort(); }
void lk05SetTextureAnime(daPy_lk_c*, s32, s32) { std::abort(); }
static int surfaces, exits, catches, impacts;
static bool waterfall, safeFloor;
static constexpr u32 plane = play + 0x18000;
BOOL lk05DemoSwimUpInit(daPy_lk_c* p, s32 splash) {
    assert(splash == 1);
    ++surfaces;
    p->mCurProc = 0x35;
    p->current.pos.y = p->mWaterY;
    p->speed.y = 0;
    p->mNoResetFlg0 = p->mNoResetFlg0 | 0x100;
    return true;
}
BOOL daPy_lk_c::checkSwimFallCheck() { return waterfall; }
void daPy_lk_c::swimOutAfter(BOOL on) { assert(on); ++exits; mModeFlg = 0; }
BOOL daPy_lk_c::checkNextMode(int n) { assert(!n); mCurProc = 6; return true; }
BOOL daPy_lk_c::startRestartRoom(u32, int, float, int) { std::abort(); }
namespace Link07 {
static dComIfG_inf_c* fixtureInfo() { return gabi::at<dComIfG_inf_c>(play); }
}
void daPy_lk_c::setFrontWallType() {} // supplied wall classification
void daPy_lk_c::deleteEquipItem(BOOL) {}
BOOL daPy_lk_c::procClimbUpStart_init() { ++catches; mCurProc = 0x3d; return true; }
BOOL daPy_lk_c::procClimbMoveUpDown_init(int up) { assert(up); ++catches; mCurProc = 0x3f; return true; }
BOOL daPy_lk_c::procLadderMove_init(int up, int n, cXyz* pos) {
    assert(up && !n && pos == &current.pos);
    ++catches; mCurProc = 0x3c; return true;
}
BOOL daPy_lk_c::procLadderUpEnd_init(int) { ++catches; mCurProc = 0x39; return true; }
BOOL daPy_lk_c::procLadderUpStart_init() { ++catches; mCurProc = 0x38; return true; }
BOOL daPy_lk_c::procLadderDownStart_init() { ++catches; mCurProc = 0x3a; return true; }
BOOL daPy_lk_c::procHangStart_init() { ++catches; mCurProc = 0x2b; return true; }
BOOL daPy_lk_c::procHangWallCatch_init() { ++catches; return true; }
BOOL daPy_lk_c::procSmallJump_init(int) { ++jumps; return true; }
BOOL daPy_lk_c::procVerticalJump_init() { ++jumps; return true; }
BOOL lk05ChangeSlideProc(daPy_lk_c*) { return false; }
BOOL lk05ProcLargeDamageUp_init(daPy_lk_c* p, s32, s32, s32, s32) {
    ++impacts; p->mCurProc = 0x69; return true;
}
static float wallZ;
static bool intersects;
void lk05LineSet(dBgS_LinChk*, cXyz* a, cXyz* b, fopAc_ac_c*) {
    intersects = a->z < wallZ && wallZ <= b->z;
}
BOOL lk05LineCross(dBgS*, dBgS_LinChk*) { return intersects; }
BOOL daPy_lk_c::procLargeDamageWall_init(int, int, s16, s16) {
    ++impacts; mCurProc = 0x6a; return true;
}
void lk05DeleteEquipItem(daPy_lk_c*, s32) { std::abort(); }
static void lk_paStatus(bool) {}
static u32 lk_linChkTriPla(u32) { std::abort(); }
static float clearance;
static int pulls, rollbacks;
void daPy_lk_c::checkBgCorrectClimbMove(cXyz*, cXyz*) {}
void daPy_lk_c::setClimbShapeOffset() { ++rollbacks; }
double playerMoveRoofCheck(dBgS*, dBgS_RoofChk* q) {
    return q->m_pos.z == 22 ? 130 + clearance : 125;
}
double playerMoveGroundCross(dBgS*, dBgS_GndChk* q) {
    assert(q->m_pos.z == 25 && q->m_pos.y == 155);
    return 130;
}
BOOL daPy_lk_c::commonProcInit(int proc) { mCurProc = proc; ++pulls; return true; }
BOOL daPy_lk_c::setSingleMoveAnime(int, float, float, int, float) { return true; }
static dComIfG_play_c& fixturePlay(u32 base = play) { return LinkActionPlay(base); }
// Synthetic world services. Facing +Z, no wall behind the launch point.
#define LK_demoMode mDemo.mDemoMode
#define LK_demoType mDemo.mDemoType
#define dComIfGp_ea() ::play
#define LinkActionPlay(...) fixturePlay(__VA_ARGS__)
#define LinkActionSave() gabi::object_at<dSv_info_c>(play)
#define PORT_LINK_MOVE(p) (p)
#define dComIfGp_event_runCheck() false
#define dComIfG_Bgsp() nullptr
#define dBgS_LinChk_Set(chk, ...) assert((chk) != nullptr)
#define cBgS_LineCross(...) false
#define cM_atan2s(...) 0
#define cM_ssin(a) (assert((a) == 0), 0.f)
#define cM_scos(...) 1.f
#define cLib_distanceAngleS(...) 0
#define lk_initOldFrameMorf(...) ((void)0)
#define LK_voiceStart(...) ((void)0)
#define lk05VoiceStart(...) std::abort()
#define lk05SeStartSystem(...) std::abort()
#define cLib_chaseAngleS(a,b,c) assert(!(b) && !(c))
#define dBgS_ChkPolySafe_l(...) safeFloor
#define dBgS_GetTriPla_l(...) plane
#define gameInfo() fixtureInfo()
#define PORT_CLIMB_LEDGE(p,ground,...) (ground)
#define playerMoveTriPla(...) gabi::at<cM3dGPla>(plane)
#define playerMoveChkPolySafe(...) true
#define playerMoveChkMoveBG(...) false
// All terrain here is fixed. A moving attachment request is a failure.
// hybrid_climb exercises the actual server against moving meshes.
extern "C" unsigned wwhd_fork_climb(unsigned, unsigned, unsigned) { std::abort(); }
#define playerDemoVoiceStart(...) ((void)0)
#define dComIfGp_setPlayerStatus0(...) ((void)0)
#include "terrain.inc"
#undef gameInfo

// Straight stroke in the middle of the cycle. No animation wrap, turns
// or AI input. The sine lookup has an exact unit peak at frame 8.5.
static constexpr float l_crawl_frame_radians = 3.14159265f / 17.f;
#undef cM_ssin
#define cM_ssin(a) (assert((a) == 16384), 1.f)
#define cM_rad2s(x) (assert((x) == 3.14159265f * .5f), 16384)
#define lkT60_endFrame(fc) ((fc)->getFrame() + (fc)->getRate() * .5f)
#define lkT60_endRate(fc) ((fc)->getRate())
#define lkT60_pass(...) false
#define dComIfGp_setRStatus(...) ((void)0)
#define cLib_addCalcAngleS(...) (std::abort(), 0)
#define cLib_addCalc(...) std::abort()
#define cXyz_mi(a,b,c) assert((a)->z > (c)->z)
#define playerMoveCrawlInitRegister(...) std::abort()
#define setCrawlMoveDirectionArrow() std::abort()
#define setDoStatusCrawl() std::abort()
#define getDirectionFromShapeAngle() (std::abort(), 0)
#define initSeAnime() std::abort()
#include "crawl.inc"

static u32 start(LinkFixture* p, int proc, float y, float vy, u32 flags = 0, unsigned mode = 1,
                 float gravity = -4) {
    std::memset(ppc_ptr(gabi::ea(p)), 0, sizeof(*p));
    sea = false;
    sounds = pillars = entries = jumps = landings = 0;
    step(1, mode);
    const u32 tag = t60_step_counter();
    gabi::store<u32>(0x101ff558, tag);
    LinkActionPlay().mPlayerInfo[0].mpPlayer.v = gabi::ea(p);
    p->mEquipItem = 0x100;
    p->mCurProc = proc;
    if (proc == 0x68) p->mProcVar3 = 1; // already launched
    p->mModeFlg = proc == 6 ? 0 : 2;
    p->speed.z = p->mNormalSpeed = 16;
    p->speed.y = vy;
    p->old.pos.y = p->current.pos.y = y;
    p->maxFallSpeed = -100;
    p->gravity = gravity;
    p->mAcch.m_flags = flags;
    p->mAcch.m_ground_h = -1e9;
    assert(!lkT60Bg::decisionBegin(p, tag));
    lkT60Land::frameStart(p, tag, false);
    lkT60_liftOffStart(y, vy, gravity, -100, false, flags & Bg::GROUND_HIT, proc != 6);
    p->advance();
    assert(!lkT60Land::begin(flags, p->old.pos, p->current.pos, tag, false));
    lkT60LandHist::note(flags, false, tag);
    assert(p->current.pos.z == 8 && p->speed.y == vy + gravity * .5f);
    if (gravity == 0) assert(p->current.pos.y == y + vy * .5f);
    else assert(p->current.pos.y == hybridReference::semiImplicitArc(y, vy, gravity, -100, .5).position);
    return tag;
}

static void check(LinkFixture* p, u32 flags, u32 before = 0) {
    auto& pos = p->current.pos;
    p->mAcch.m_flags = flags;
    lkT60Land::end(flags, p->old.pos, pos);
    p->observe(before, p->old.pos.y);
    p->old.pos.copy(pos);
}

static void closeWindow(LinkFixture* p, bool live) {
    p->afterBody(live);
    auto* c = p->mAcchCir;
    lkT60Bg::end(p->mAcch.m_flags, c[0].m_flags, c[1].m_flags, c[2].m_flags);
    lkT60Land::bodyPos(0, 0, 0, lkT60_frameTag());
}

static void ledge(LinkFixture* p) {
    for (int phase : {1, 2, 0}) {
        // A thin horizontal tread at y=0. The descending trajectory is
        // y=5-12t-2t^2, z=16t. Its unique crossing lies on [6,8].
        const float y = phase == 2 ? 13 : 5;
        const double crossing = 16 * (std::sqrt(36 + 2*y) - 6) / 2;
        const double lo = phase == 1 ? 6 : phase == 2 ? 14 : 8.25;
        const double hi = phase == 1 ? 8 : phase == 2 ? 16 : 9;
        assert((lo <= crossing && crossing <= hi) == (phase != 0));
        u32 tag = start(p, 0x29, y, -10);
        lkT60Bg::procEntered(gabi::ea(&p->mCurProc), tag);
        auto& pos = p->current.pos;
        for (int half = 1; half <= 2; ++half) {
            bool hit = pos.y <= 0 && pos.z >= lo && pos.z <= hi;
            if (hit) pos.y = p->speed.y = 0;
            check(p, hit ? Bg::GROUND_HIT | Bg::GROUND_FIND | Bg::GROUND_LANDING : 0);
            step(half == 1 ? 2 : 1);
            const bool live = lkT60Bg::decisionBegin(p, tag + half - 1);
            assert(p->landingReady(live) == (half == 1 && hit));
            if (p->mCurProc == 0x29 && p->mAcch.ChkGroundHit()) p->procSmallJump();
            assert(landings == (phase != 0 && half >= phase));
            closeWindow(p, live);
            if (half == 2) break;
            if (hit) p->speed.z = 4;
            p->advance();
            lkT60Land::begin(p->mAcch.m_flags, p->old.pos, pos, tag, false);
            if (hit) {
                assert(p->old.pos.z == 8 && p->old.pos.y == 0 && pos.z == 10);
                assert(pos.y == -1.5 && p->speed.y == -2);
                // Vertical wall z=9 only spans [-1,0]. A chord replay
                // starting at y=5 would miss this second contact.
                const float t = (9 - p->old.pos.z) / (pos.z - p->old.pos.z);
                assert(t == .5f && p->old.pos.y + t*(pos.y - p->old.pos.y) == -.75f);
                pos.z = 9;
            } else {
                assert(pos.z == 16 && pos.y == y - 14 && p->speed.y == -14);
            }
        }
    }
}

static void water(LinkFixture* p) {
    for (int stop : {0,1,3}) for (int phase : {1, 2}) for (float incoming : {-38.f, -40.f, -60.f}) {
        // A pool present only on the crossing sample. Waves set the
        // independent sea flag even when the water polygon is absent.
        const float y = phase == 1 ? 7 - incoming*.5f : 9 - incoming;
        const auto tag = start(p, 0x27, y, incoming);
        for (int half = 1; half <= phase; ++half) {
            sea = phase == 2 && half == 2;
            reinterpret_cast<LinkMotionWater*>(&p->mAcch.m_wtr)->m_height = sea ? 0 : 100;
            check(p, phase == 1 ? Bg::WATER_HIT | Bg::WATER_IN : 0);
            step(half == 1 ? 2 : 1);
            const bool live = lkT60Bg::decisionBegin(p, tag + half - 1);
            p->changes(live);
            if (half != phase) {
                assert(!entries && !sounds && !pillars);
                closeWindow(p, live);
                p->advance();
                continue;
            }
            const float impact = incoming - half*2;
            const float vy = impact < -50 ? -50 : impact;
            const float depthY = y + (half == 1 ? incoming*.5f - 1.5f : incoming - 4);
            assert(depthY < 10 && p->current.pos.y == depthY + 90 && p->speed.y == vy);
            assert(entries == 1 && sounds == 1 && pillars == 1 && p->mNormalSpeed == 12);
            assert(splashY == 100 && splashZ == half * 8);
            assert(strength == std::fmin(1.f, std::fma(impact*impact, .0004f, .2f)));
            assert(LinkActionPlay().mAirMeter == 900 && LinkActionPlay().mItemTimeMax == 900);
            assert(!p->changeSwimUpProc());
            closeWindow(p, live);
            p->speed.z = 12;
            p->advance();
            assert(p->current.pos.z == half * 8 + 6);
            assert(p->current.pos.y == depthY + 90 + vy*.5f + 2.25f && p->speed.y == vy + 3);
            // Sum stock +6 pushes from the actual instant of entry.
            // Negate Y to use the independent lower-limit oracle.
            const double startY = depthY + 90;
            for (int n = 2; n <= 22; ++n) {
                // Freeze at the first pair boundary after water entry.
                if (n==phase+1) for (int i=0;i<stop*2;++i) {
                    step(1+i%2);
                    fork60::hit_clock::finishStep(true);
                }
                step((half + n) % 2 == 1 ? 1 : 2);
                p->changes(false);
                assert(entries == 1 && pillars == 1 && sounds == 1);
                assert(!p->changeSwimUpProc());
                p->advance();
                const auto ref = hybridReference::semiImplicitArc(-startY, -vy, -6, -9.5, n*.5);
                assert(p->speed.y == -ref.velocity && p->current.pos.y == -ref.position);
            }
        }
    }
}

static void walk(LinkFixture* p) {
    for (bool tread : {false, true}) {
        // The lower tread ends at z=9. The lookahead at z=16 sees no
        // floor. At z=8 Link is still within the normal step-down range.
        const u32 tag = start(p, 6, 20, 0, Bg::GROUND_HIT);
        p->mAcch.m_ground_h = tread ? 0.f : -100.f;
        p->mStickDistance = 1;
        LinkActionSave().mSavedata.mPlayer.mPlayerStatusA.mLife = 12;
        check(p, 0, Bg::GROUND_HIT);
        assert(p->mAcch.ChkGroundHit() == tread);
        assert(p->current.pos.y == (tread ? 0 : 18.5f));
        step(2);
        bool live = lkT60Bg::decisionBegin(p, tag);
        assert(live && lkT60Bg::midpoint.edge == !tread);
        p->changes(live);
        closeWindow(p, live);
        if (tread) {
            assert(!jumps && !p->speed.y);
            p->advance();
            p->mAcch.m_ground_h = -100;
            check(p, 0, Bg::GROUND_HIT);
            assert(p->current.pos.y == -1.5f && p->speed.y == -2 && !p->mAcch.ChkGroundHit());
            step(1);
            p->changes(false);
            assert(jumps == 1 && p->current.pos.y == 0 && p->speed.y == 19);
        } else {
            assert(jumps == 1 && p->current.pos.y == 20 && p->speed.y == 19);
            p->advance();
            lkT60Land::begin(0, p->old.pos, p->current.pos, tag, false);
            assert(p->current.pos.y == 28.375f && p->speed.y == 17.5f);
        }
    }
}

static void walls(LinkFixture* p) {
    // At z=12, a thin upper wall covers y >=37.125 and a lower wall
    // covers y <=37.125. The long chord hits the wrong one. Coordinates
    // are relative to the circle's constant probe height.
    for (unsigned mode : {0u, 1u}) {
        const auto tag = start(p, 0x27, 40, 0, Bg::LINE_CHECK, mode);
        check(p, Bg::LINE_CHECK, Bg::LINE_CHECK);
        step(2, mode);
        closeWindow(p, lkT60Bg::decisionBegin(p, tag));
        p->advance();
        auto& old = p->old.pos;
        auto& pos = p->current.pos;
        lkT60Land::begin(Bg::LINE_CHECK, old, pos, tag, false);
        assert(pos.y == 36 && pos.z == 16 && p->speed.y == -4);
        const double ref = hybridReference::semiImplicitArc(40, 0, -4, -100, .75).position;
        const float h = old.y + (pos.y - old.y) * ((12 - old.z) / (pos.z - old.z));
        if (mode) assert(ref > 37.125 && h > 37.125 && old.z == 8);
        else assert(h == 37 && old.z == 0); // legacy long-segment control
        lkT60Land::end(Bg::LINE_CHECK_HIT, old, pos);
    }
    for (int proc : {6, 0x24, 0x27, 0x36}) {
        const auto tag = start(p, proc, 40, -2, Bg::WALL_HIT);
        auto& c = p->mAcchCir[0];
        c.m_flags = dBgS_AcchCir::WALL_HIT;
        c.mPolyIndex = 14;
        c.m_wall_angle_y = -400;
        p->current.pos.z = 6; // blocked before the z=8 target
        check(p, Bg::WALL_HIT, Bg::WALL_HIT);
        step(2);
        const bool live = lkT60Bg::decisionBegin(p, tag);
        assert(live && p->mAcch.ChkWallHit() && c.ChkWallHit());
        assert(c.mPolyIndex == 14 && c.GetWallAngleY() == -400);
        assert(!lkT60Bg::midpoint.take(p, tag));
        closeWindow(p, live);
        p->speed.z = -6; // leave wall, first move must stay clipped
        p->advance();
        lkT60Land::begin(Bg::WALL_HIT, p->old.pos, p->current.pos, tag, false);
        assert(p->old.pos.z == 6 && p->current.pos.z == 3);
    }
}

static void controls(LinkFixture* p) {
    for (int cancel = 0; cancel < 7; ++cancel) {
        const auto tag = start(p, 0x29, 5, -10);
        p->current.pos.y = p->speed.y = 0;
        check(p, Bg::GROUND_HIT);
        if (cancel == 0) p->mDemo.mDemoType = 5;
        if (cancel == 1) p->mCurProc = 0x68;
        if (cancel == 2) p->mAcch.ClrGroundHit();
        if (cancel == 3) gabi::store<u32>(gabi::ea(p) + 4, 123);
        if (cancel == 4) step(1);
        step(2, cancel == 5 ? 0 : 1);
        assert(!lkT60Bg::midpoint.take(p, tag + (cancel == 6)));
    }
    for (int test = 0; test < 6; ++test) {
        // y=10 is exactly 90 below the surface. No water hit, a
        // different player, ship mode and the legacy grid also exclude entry.
        const unsigned mode = test == 4 ? 0 : 1;
        const auto tag = start(p, 0x27, test == 0 ? 31.5f : 27.f, -40, 0, mode);
        reinterpret_cast<LinkMotionWater*>(&p->mAcch.m_wtr)->m_height = 100;
        if (test == 2) LinkActionPlay().mPlayerInfo[0].mpPlayer.v = 0;
        if (test == 3) p->mModeFlg = 0x2000;
        check(p, test == 1 ? 0 : Bg::WATER_HIT);
        if (test == 5) p->mNoResetFlg0 = 0;
        step(2, mode);
        const bool live = lkT60Bg::decisionBegin(p, tag);
        p->changes(live);
        closeWindow(p, live);
        assert(!sounds && !pillars && !entries);
    }
    // Only midair entry emits a pillar. Continued swimming must not
    // restart the meter, but leaving and wading back in must restart it.
    const auto tag = start(p, 6, 10, 0, Bg::GROUND_HIT);
    reinterpret_cast<LinkMotionWater*>(&p->mAcch.m_wtr)->m_height = 100;
    p->current.pos.y = 9;
    check(p, Bg::GROUND_HIT | Bg::WATER_HIT, Bg::GROUND_HIT);
    step(2);
    const bool live = lkT60Bg::decisionBegin(p, tag);
    p->changes(live);
    closeWindow(p, live);
    assert(p->mCurProc == 0x35 && entries == 1 && !sounds && !pillars);
    LinkActionPlay().mAirMeter = 890;
    step(1);
    p->changes(false);
    assert(entries == 1 && LinkActionPlay().mAirMeter == 890);
    p->mCurProc = 6;
    p->mModeFlg = 0;
    p->mAcch.m_flags = Bg::GROUND_HIT;
    p->setWaterY();
    p->changes(false);
    assert(entries == 1);
    gabi::store<u32>(0x101ff558, tag + 1);
    check(p, Bg::GROUND_HIT | Bg::WATER_HIT, Bg::GROUND_HIT);
    step(2);
    p->changes(lkT60Bg::decisionBegin(p, tag + 1));
    assert(entries == 2 && !sounds && !pillars && LinkActionPlay().mAirMeter == 900);
}

#include "hybrid_link_transitions.h"

static void terrainTests(LinkFixture* p) {
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    assert(VirtualAlloc(ppc_ptr(play), 0x20000, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE) == ppc_ptr(play));
    Cpu cpu{};
    cpu.r[1] = play + 0x20000;
    gabi::tls.cpu = &cpu;
    ledge(p);
    water(p);
    walk(p);
    walls(p);
    controls(p);
    heldPositions(p);
    straightTunnel(p);
    impactsOnTerrain(p);
    wallTransitions(p);
    ledgeClearance(p);
    swimTransitions(p);
    gabi::tls.cpu = nullptr;
}
