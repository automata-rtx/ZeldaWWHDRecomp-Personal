// Run tests/hybrid_projectile_actors.ps1. Real actor functions, synthetic engine calls.
#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <initializer_list>
#include "hybrid_reference.h"
using u8 = uint8_t;
using s8 = int8_t;
using s16 = int16_t;
using s32 = int32_t;
using u32 = uint32_t;
using u64 = uint64_t;
using f32 = float;
using BOOL = int;
constexpr int TRUE = 1, FALSE = 0;
template <class T> using be = T;
struct cXyz {
    float x{}, y{}, z{};
    void set(float a, float b, float c) { *this = {a, b, c}; }
    void copy(cXyz v) { *this = v; }
};
struct csXyz {
    s16 x{}, y{}, z{};
};
static u32 frame, mode, key, tag;
namespace gabi {
template <class T> struct ptmf;
template <class T> struct Local {
    T data;
    T *get() { return &data; }
    operator T *() { return get(); }
    T *operator->() { return get(); }
};
template <class T> T *at(u32 addr) {
    assert(addr == 0x101FF558);
    return &frame;
}
u32 ea(const void *p) { return u32(uintptr_t(p)); }
float fadds_ppc(float a, float b) { return a + b; }
float fsubs_ppc(float a, float b) { return a - b; }
float fmuls_ppc(float a, float b) { return a * b; }
float fmadds(float a, float b, float c) { return std::fma(a, b, c); }
int ftoi(float v) { return int(v); }
} // namespace gabi
#define GABI_GAME_BUILD 1
#include "d/actor/d_a_projectile_hybrid.h"
float wwhd_t60_dt;
u32 wwhd_t60_steps, wwhd_t60_first, wwhd_t60_tick30, wwhd_t60_stepk, wwhd_t60_step_counter;
extern "C" unsigned wwhd_fork_hybrid() { return mode; }
void wwhd_t60_latch_set(u32 k, u32 t) {
    key = k;
    tag = t;
}
int wwhd_t60_latch_pending(u32 k, u32 t) { return key == k && tag == t; }
void step(unsigned k, unsigned m = 1, unsigned n = 2) {
    mode = m;
    wwhd_t60_steps = n;
    wwhd_t60_stepk = k;
    wwhd_t60_dt = 1.f / n;
    wwhd_t60_first = k == 1;
    wwhd_t60_tick30 = k == n;
    if (k == 1 && m != 2) ++frame;
}
struct {
    float floor = -10000, water = -1e9f, wave = -10000, lava = -1e9f;
    float wall = 1e9f;
    int lines = 0, draws = 0, deletes = 0, particles = 0, splashes = 0, sounds = 0, registers = 0, moves = 0;
    int particleKind = -1, soundKind = -1;
} world;
struct Place {
    cXyz pos;
    csXyz angle;
};
struct J3DModel {
    cXyz mBaseScale;
};
struct esa_class {
    Place current, old;
    cXyz speed, scale;
    float speedF{}, mGroundHeight{};
    int mState{}, mActionState = 1, mTimer[2]{}, mTaken{}, mBobAngle{}, actor_status{};
    J3DModel *mpModel{};
    struct {
        void *getEmitter() { return nullptr; }
    } mRippleCb;
};
#include "d/actor/d_a_esa_t60.h"
template <class T> bool fopAcM_delete(T *) {
    ++world.deletes;
    return true;
}
struct dBgS_GndChk {
    cXyz m_pos;
};
struct dBgS_LinChk { cXyz from, to; };
struct dBgS_ObjGndChk_Yogan {
    float y;
    void SetPos(cXyz *p) { y = p->y; }
};
struct BG {
    float GroundCross(dBgS_ObjGndChk_Yogan *c) { return c->y >= world.lava ? world.lava : -1e9f; }
} bg;
BG *dComIfG_Bgsp() { return &bg; }
constexpr int l_gnd_vt = 1, l_lin_vt = 2, OQ_LINCHK_VT = 3, fopAcStts_UNK4000_e = 4;
void dBgS_GndChk_ct(dBgS_GndChk *, int, bool) {}
void dBgS_LinChk_ct(dBgS_LinChk *, int, bool) {}
void esaGroundCheckDestruct(dBgS_GndChk *) {}
void esaLineCheckDestruct(dBgS_LinChk *) {}
void dBgS_LinChk_dt_oq(dBgS_LinChk *) {}
void dBgS_LinChk_Set(dBgS_LinChk *line, cXyz *from, cXyz *to, void *) { *line = {*from, *to}; }
bool cBgS_LineCross(BG *, dBgS_LinChk *line) {
    ++world.lines;
    return (line->from.z <= world.wall && line->to.z >= world.wall) ||
           (line->to.z <= world.wall && line->from.z >= world.wall);
}
float cBgS_GroundCross(BG *, dBgS_GndChk *) { return world.floor; }
float dBgS_GetWaterHeight(cXyz *) { return world.water; }
bool daSea_ChkArea(float, float) { return world.wave > -10000; }
float daSea_calcWave(float, float) { return world.wave; }
void cXyz_mi(const cXyz *a, cXyz *r, const cXyz *b) { r->set(a->x - b->x, a->y - b->y, a->z - b->z); }
void cXyz_ml(cXyz *a, cXyz *r, float b) { r->set(a->x * b, a->y * b, a->z * b); }
void cXyz_pl(const cXyz *a, cXyz *r, cXyz *b) { r->set(a->x + b->x, a->y + b->y, a->z + b->z); }
void PSVECAdd(cXyz *a, cXyz *b, cXyz *r) { cXyz_pl(a, r, b); }
float PSVECSquareMag(cXyz *a) { return a->x * a->x + a->z * a->z; }
float std_sqrtf(float x) { return std::sqrt(x); }
int calc_mtx() { return 0; }
static s16 rotation;
void cMtx_YrotS(int, int angle) { rotation = s16(angle); }
void MtxPosition(cXyz *a, cXyz *r) {
    const double angle = rotation * (3.141592653589793 / 32768);
    r->set(float(a->x * std::cos(angle) + a->z * std::sin(angle)), a->y,
           float(a->z * std::cos(angle) - a->x * std::sin(angle)));
}
float cM_rndF(float x) {
    ++world.draws;
    return x * .5f;
}
float cM_rndFX(float x) { return cM_rndF(x); }
int esa_setMtx(esa_class *) { return 1; }
void esa_setRipple(esa_class *) { ++world.splashes; }
int dComIfGp_getPEvtManager() { return 0; }
bool esaEventStartCheck(int, const char *) { return false; }
float cM_ssin(int) { return 0; }
float REG18_F(int) { return 0; }
void fopKyM_createWpillar(cXyz *, float, float, int) {}
void cLib_addCalc0(float *v, float, float x) { *v -= x * t60::dt(); }

struct Sphere {
    struct Hit {
        int mRPrm{};
        cXyz mHitPos;
    } mGObjAt, mGObjTg;
    bool attack{};
    void *target{};
    void OnAtSPrmBit(int) {}
    void OffAtSPrmBit(int) {}
    void OffTgSPrmBit(int) {}
    bool ChkTgHit() { return target != nullptr; }
    bool ChkAtHit() { return attack; }
    void *GetTgHitObj() { return target; }
    void ClrTgHit() {}
};
struct dBgS_Acch {
    enum { WALL_HIT = 1, GROUND_HIT = 2, LINE_CHECK_HIT = 4, LINE_CHECK = 8 };
    int m_flags{};
};
struct fopAc_ac_c {};
struct oq_class : fopAc_ac_c {
    struct { struct { int mSPrm{}; } mObjCo; } mBodyCoCyl;
    struct { cXyz m_cc_move; } mStts;
    int mMode = 0x29, mTimer[1]{200}, mActionFlags[6]{}, mType = 6, mDeleted{};
    csXyz mSpin, shape_angle;
    cXyz scale{1, 1, 1}, speed;
    float speedF = 40, gravity{};
    Place current;
    Sphere mTamaAtSph, mTamaTgSph;
    dBgS_Acch mAcch;
};
struct OqAttackView {
    int mType;
};
constexpr int OQ_PLACE = 3, OQ_ROCK = 6;
void oqExecBackground(oq_class *a) {
    if (a->mAcch.m_flags & dBgS_Acch::LINE_CHECK) a->mAcch.m_flags |= dBgS_Acch::LINE_CHECK_HIT;
}
csXyz oqSpins[4];
void dComIfGp_get() {}
int fpcM_GetName(void *) { return 1; }
fopAc_ac_c *dCcD_GAtTgCoCommonBase_GetAc(void *) { return nullptr; }
void oq_clearActionFlags(oq_class *) {}
void oq_particle(int, cXyz *) { ++world.particles; }
void oq_se(oq_class *, int, int) { ++world.sounds; }
void oq_se_a(oq_class *, int, int) { ++world.sounds; }
void shibuki_set_(oq_class *, cXyz *, float) { ++world.splashes; }
void csXyz_add(csXyz *, csXyz *) {}
bool oq_t60_first() { return t60c::first(); }
bool oq_t60_end() { return t60c::end(); }
u32 bk_t60_frame_tag() { return frame; }

namespace t60objw {
template <class A> struct Logic {
    static constexpr int kOps = 0;
};
} // namespace t60objw
namespace t60w {
template <class A> struct Guard {
    bool skip = !t60c::end(), model = false;
    float dt = t60::dt();
    Guard(A *, int) {
        if (!skip) t60_set_dt(1.f);
    }
    ~Guard() { t60_set_dt(dt); }
};
} // namespace t60w
enum {
    JA_SE_OBJ_BREAK_ROCK,
    JA_SE_OBJ_FALL_WATER_M,
    JA_SE_OBJ_FALL_WATER_L,
    JA_SE_OBJ_FALL_MAGMA_M,
    JA_SE_OBJ_FALL_MAGMA_L
};
struct daFallRock_c {
    static constexpr int m_rot_speed = 1000, m_falllen = 7000;
    int field_0x614{};
    Place current, old;
    csXyz shape_angle;
    cXyz speed, scale{1, 1, 1};
    float speedF{}, gravity = -5, maxFallSpeed = -70, mFallDist{};
    struct {
        cXyz m_cc_move;
    } mStts;
    struct {
        float *y;
        bool land{}, wet{};
        void CrrPos(BG *) {
            land = *y <= world.floor;
            if (land) *y = world.floor;
            wet = *y <= world.water;
        }
        bool ChkGroundLanding() { return land; }
        bool ChkWaterIn() { return wet; }
    } mAcch{&current.pos.y};
    struct {
        void SetC(cXyz *) {}
    } mCyl;
    void set_mtx() {}
    void setParticle(int kind, cXyz *) { ++world.particles; world.particleKind = kind; }
};
void fopAcM_posMoveF(daFallRock_c *a, cXyz *push) {
    ++world.moves;
    float v = a->speed.y, dt = t60::dt();
    a->speed.y = std::fmax(v + dt * a->gravity, a->maxFallSpeed);
    a->current.pos.y += dt * a->speed.y;
    a->current.pos.y += .5f * (1 - dt) * (a->speed.y - v);
    a->current.pos.y += push->y * dt;
}
void fopAcM_seStart(void *, int kind, int) { ++world.sounds; world.soundKind = kind; }
void dComIfG_Ccsp_Set(void *) { ++world.registers; }
void cLib_chaseAngleS(s16 *a, s16 b, int) { *a = b; }
// fopAcM_posMoveRegister with no external push or calcSpeed record.
// daOQ_Execute computes its own gravity and supplies the arc correction.
void fopAcM_posMove(oq_class* actor, const cXyz* push) {
    assert(!push);
    actor->current.pos.y += actor->speed.y * t60::dt();
}
bool oq_t60_push_step(oq_class*, cXyz*, bool co) { assert(!co); return false; }
bool oq_t60_bob_ran(oq_class*) { return false; }
#include "actors.inc"

static constexpr double interval = 1 / hybridReference::designHz;

// All flight samples here are small binary fractions, exact even in float.
static bool onPath(float y, float vy, hybridReference::Vertical expected) {
    return y == expected.position && vy == expected.velocity;
}

static void trajectoryControls() {
    const auto baitEnd = hybridReference::explicitArc(100, -2, -3, 1);
    const auto rockEnd = hybridReference::semiImplicitArc(100, -66, -5, -70, 1);
    assert(onPath(98, -5, baitEnd) && onPath(30, -70, rockEnd));
    // Integrating raw gravity gives the right speed but the wrong height.
    assert(!onPath(96.5f, -5, baitEnd));
    assert(!onPath(31.6f, -70, rockEnd));
    // Endpoint repair alone must not hide a straight chord at the midpoint.
    assert(!onPath(99, -3.5f, hybridReference::explicitArc(100, -2, -3, .5)));
}

static void bait() {
    world = {};
    esa_class flying;
    flying.current.pos.y = 100;
    flying.speed.y = -2;
    flying.speedF = flying.speed.z = 10;
    // Continue past -100 to catch an accidental fall cap.
    for (unsigned half = 1; half <= 70; ++half) {
        step(half % 2 ? 1 : 2);
        daEsa_Execute(&flying);
        const double t = half * .5;
        assert(flying.current.pos.z == 10 * t && flying.speed.z == 10);
        assert(onPath(flying.current.pos.y, flying.speed.y, hybridReference::explicitArc(100, -2, -3, t)));
        assert(!flying.mState && !world.draws && !world.splashes);
    }

    for (int surface : {1, 2, 3}) {
        world = {};
        if (surface == 1) world.floor = 0;
        if (surface == 2) world.wave = 1;
        if (surface == 3) world.water = 1;
        esa_class a;
        a.current.pos.y = 1.5f;
        a.speed.y = -2;
        a.speedF = a.speed.z = 10;
        bool contacted = false;
        for (int frameIndex = 0; frameIndex < 2; ++frameIndex) {
            for (unsigned k : {1u, 2u}) {
                step(k);
                daEsa_Execute(&a);
                contacted |= a.mState == surface;
                assert(a.current.pos.y >= (surface == 1 ? world.floor : 1.f));
            }
        }
        assert(contacted && !world.deletes);
        if (surface == 1) {
            assert(a.speedF > 0 && a.speedF < 10 && !world.splashes);
        } else {
            assert(a.mActionState == 3 && world.splashes == 1 && world.draws == 1);
            for (unsigned k : {1u, 2u}) {
                step(k);
                daEsa_Execute(&a);
            }
            assert(world.splashes == 1 && world.draws == 1);
        }
    }

    // The plane is reached before or after the midpoint, or lies out of range.
    for (float wall : {3.f, 6.f, 9.f, 12.f, 100.f}) {
        world = {};
        world.wall = wall;
        esa_class a;
        a.speedF = a.speed.z = 12;
        step(1, 2);
        daEsa_Execute(&a);
        assert(!world.lines && !a.current.pos.z);
        for (unsigned k : {1u, 2u}) {
            step(k);
            daEsa_Execute(&a);
            assert(a.current.pos.z <= wall);
            // The miss is also beyond the stock end-of-tick lookahead.
            const bool reached = wall <= 12 * k * .5;
            assert(a.speedF == (reached ? 6 : 12));
            assert(a.current.pos.z == (reached ? 0 : 6 * k));
        }
        if (wall <= 12) {
            assert(a.speedF == 6 && a.speed.z < 0 && a.current.angle.y == -32768);
        } else {
            assert(a.speedF == 12 && a.current.pos.z == hybridReference::linear(0, 12, interval));
        }
    }
    world = {};
    world.floor = 0;
    esa_class placed;
    placed.current.pos.y = .5f;
    placed.speed.y = -2;
    step(1);
    daEsa_Execute(&placed);
    placed.current.pos.y = 100;
    step(2);
    daEsa_Execute(&placed);
    assert(placed.current.pos.y > 90 && !placed.mState && !world.splashes);
}

static void rocks() {
    // Zero pitch, no push. daOQ_Execute is outside actors.inc. Supply its
    // forward move and test the real action and horizontal reconciliation.
    world = {};
    oq_class shot;
    for (unsigned half = 1; half <= 6; ++half) {
        step(half % 2 ? 1 : 2);
        action_tama_shoot(&shot, false);
        assert(shot.gravity == 0 && shot.speedF == 40 && !world.deletes);
        const float z = shot.current.pos.z;
        shot.speed.z = shot.speedF;
        shot.current.pos.z += shot.speed.z * t60::dt();
        hybridProjectile::finish(&shot, 0, z, shot.current.pos, shot.speed);
        assert(shot.current.pos.z == 20 * half);
    }
    step(1);
    shot.mTimer[0] = 0;
    action_tama_shoot(&shot, false);
    assert(shot.gravity == -3 && shot.mMode == 0x2a);

    for (unsigned k : {1u, 2u}) {
        step(k);
        oq_class rock;
        BG_check_(&rock);
        assert(rock.mAcch.m_flags & dBgS_Acch::LINE_CHECK_HIT);
    }
    // Each result is injected at the action's input, where the actual
    // collision engine would supply it. Check the reaction and its lifetime.
    enum Hit { Clear, Wall, Ground, Line, Water, Attack, Shield, Sword, Shrink };
    for (Hit hit : {Clear, Wall, Ground, Line, Water, Attack, Shield, Sword, Shrink}) {
        for (unsigned arrival : {1u, 2u}) {
            world = {};
            oq_class a;
            OqAttackView sword{OQ_PLACE};
            const bool reflection = hit == Shield || hit == Sword;
            const bool serverHit = hit == Attack || reflection;
            if (hit == Shrink) {
                a.mMode = 0x2a;
                a.scale.x = .11f;
            }
            for (unsigned k : {1u, 2u}) {
                if (k == arrival) {
                    if (hit == Wall) a.mAcch.m_flags = dBgS_Acch::WALL_HIT;
                    if (hit == Ground) a.mAcch.m_flags = dBgS_Acch::GROUND_HIT;
                    if (hit == Line) a.mAcch.m_flags = dBgS_Acch::LINE_CHECK_HIT;
                    if (hit == Attack) a.mTamaAtSph.attack = true;
                    if (hit == Shield) a.mTamaTgSph.mGObjAt.mRPrm = 1;
                    if (hit == Sword) a.mTamaTgSph.target = &sword;
                    if (hit == Water || hit == Shrink || (serverHit && arrival == 1)) world.wave = 20;
                }
                step(k);
                action_tama_shoot(&a, false);
                if (k == arrival && !serverHit && hit != Clear && hit != Shrink)
                    assert(a.mDeleted && world.deletes == 1 && !oq_t60_delete_pending(&a));
                oq_t60_delete_due(&a);
                a.mAcch.m_flags = 0; // next Acch pass may clear this edge
                if (reflection) world.wave = -10000; // contest the reflection only
            }
            oq_t60_delete_due(&a); // repeated drain cannot deliver the same request twice
            if (serverHit && arrival == 2 && !world.particles) {
                // A slower reader may get its first opportunity in the next
                // interval. The fixture retains the server result until then.
                for (unsigned k : {1u, 2u}) {
                    step(k);
                    action_tama_shoot(&a, false);
                    oq_t60_delete_due(&a);
                }
            }
            const bool broke = hit == Wall || hit == Ground || hit == Line || hit == Attack;
            if (world.deletes != (hit != Clear && !reflection))
                std::fprintf(stderr, "Rock hit=%d input step=%u deletions=%d\n", hit, arrival, world.deletes);
            assert(world.deletes == (hit != Clear && !reflection));
            assert(world.splashes == (hit == Water));
            assert(world.particles == (broke || reflection));
            assert(world.sounds == world.particles);
            if (reflection) assert(a.speedF == -40 && a.mActionFlags[0] == 1 && a.mTimer[0] == 200);
            if (hit == Clear) assert(a.speedF == 40 && !a.mActionFlags[0]);
        }
    }
}

static void drops() {
    // Natural launch, then both halves of a cap transition and terminal travel.
    for (float launch : {0.f, -66.f, -69.f}) {
        world = {};
        daFallRock_c a;
        a.current.pos.y = 100;
        a.speed.y = launch;
        for (unsigned half = 1; half <= 36; ++half) {
            a.old = a.current;
            step(half % 2 ? 1 : 2);
            daFallRock_Execute(&a);
            const auto expected = hybridReference::semiImplicitArc(100, launch, -5, -70, half * .5);
            assert(onPath(a.current.pos.y, a.speed.y, expected));
            if (half % 2 == 0) assert(a.mFallDist == 100 - expected.position);
            assert(!world.deletes && !world.sounds && !world.particles);
        }
    }

    enum Hit { Clear, EarlyFloor, Water, Lava, LateFloor, Overlap };
    for (Hit hit : {Clear, EarlyFloor, Water, Lava, LateFloor, Overlap}) {
        world = {};
        daFallRock_c a;
        a.current.pos.y = 100;
        a.speed.y = -66;
        if (hit == EarlyFloor) world.floor = 80;
        if (hit == Water) world.water = 80;
        if (hit == Lava) world.lava = 200;
        if (hit == LateFloor) world.floor = 40;
        if (hit == Overlap) {
            world.floor = 40;
            world.water = 41;
            world.lava = 190;
        }
        step(1, 2);
        daFallRock_Execute(&a);
        assert(a.current.pos.y == 100 && !world.particles && !world.deletes);
        for (unsigned k : {1u, 2u}) {
            a.old = a.current;
            step(k);
            daFallRock_Execute(&a);
            const auto free = hybridReference::semiImplicitArc(100, -66, -5, -70, k * .5);
            assert(a.mAcch.land == (free.position <= world.floor));
            assert(a.mAcch.wet == (free.position <= world.water));
            if (!a.mAcch.land && !a.mAcch.wet)
                assert(onPath(a.current.pos.y, a.speed.y, free));
            assert(a.current.pos.y >= world.floor);
        }
        const int particle = hit == Clear ? -1 : hit == Water || hit == Overlap ? 2 : hit == Lava ? 1 : 0;
        const int sound = hit == Clear ? -1 : hit == Water || hit == Overlap ? JA_SE_OBJ_FALL_WATER_M :
                          hit == Lava ? JA_SE_OBJ_FALL_MAGMA_M : JA_SE_OBJ_BREAK_ROCK;
        assert(a.shape_angle.x == daFallRock_c::m_rot_speed);
        assert(world.particles == (hit != Clear) && world.sounds == world.particles && world.deletes == world.particles);
        assert(world.particleKind == particle && world.soundKind == sound);
        if (hit == Clear) assert(world.registers > 0);
    }

    // At terminal speed the ideal trajectory is linear. Verify the elapsed
    // range limit using distance, including the non-expiring equality case.
    world = {};
    world.floor = -100000;
    daFallRock_c terminal;
    terminal.speed.y = terminal.maxFallSpeed;
    for (int i = 1; i <= 101; ++i) {
        for (unsigned k : {1u, 2u}) {
            step(k);
            terminal.old = terminal.current;
            daFallRock_Execute(&terminal);
        }
        const int expected = -70 * i;
        assert(terminal.current.pos.y == expected && terminal.speed.y == -70);
        assert(world.deletes == (-expected > daFallRock_c::m_falllen));
        assert(!world.particles && !world.sounds);
    }

    for (bool lateSpawn : {false, true}) {
        daFallRock_c a;
        world = {};
        a.speed.y = a.maxFallSpeed;
        if (!lateSpawn) {
            a.mStts.m_cc_move.y = 3;
            step(1);
            daFallRock_Execute(&a);
        } else {
            step(1);
        }
        step(2);
        daFallRock_Execute(&a);
        const float push = lateSpawn ? 0.f : 3.f;
        assert(a.current.pos.y == a.maxFallSpeed + push && !world.deletes);
    }
}

static void legacyCompatibility() {
    for (unsigned n : {1u, 2u, 4u}) {
        world = {};
        esa_class bait;
        bait.speed.z = 12;
        daFallRock_c drop;
        for (unsigned k = 1; k <= n; ++k) {
            step(k, 0, n);
            daEsa_Execute(&bait);
            daFallRock_Execute(&drop);
        }
        assert(world.lines == 1 && world.moves == 1 && world.registers == 1 && drop.current.pos.y == -5);
    }
    std::puts("Projectile original and legacy scheduling compatibility passed");
}

// Uninterrupted, deliberately synthetic states at the terminal-speed boundary.
// Verify the full move in stock mode before testing both Hybrid samples.
static int shotCapErrors() {
    int failures = 0;
    for (float v : {-97.f, -98.f, -99.f, -100.f}) {
        for (unsigned n : {1u, 2u}) {
            oq_class shot{};
            shot.speed.y = v;
            shot.gravity = -3;
            for (unsigned k = 1; k <= n; ++k) {
                step(k, n == 2, n);
                shotMove(&shot);
                const auto target = hybridReference::semiImplicitArc(0, v, -3, -100, double(k)/n);
                if (!onPath(shot.current.pos.y, shot.speed.y, target)) {
                    std::fprintf(stderr, "Octorok vy=%g step %u/%u: height %g vs %g, speed %g vs %g\n",
                                 v, k, n, shot.current.pos.y, target.position, shot.speed.y, target.velocity);
                    ++failures;
                }
            }
        }
    }
    return failures;
}

static void shotCapContacts() {
    // The pre-fix residual would reach -100.125 and break a surviving rock.
    for (float v : {-98.f, -99.f}) {
        assert(!onPath(-100.25f, -100, hybridReference::semiImplicitArc(0, v, -3, -100, 1)));
        for (float floor : {-49.f, -75.f, -100.f, -100.125f}) {
            world = {};
            oq_class a;
            a.speed.y = v;
            a.gravity = -3;
            a.mMode = 0x2a;
            for (unsigned k : {1u, 2u}) {
                step(k);
                shotMove(&a);
                auto free = hybridReference::semiImplicitArc(0, v, -3, -100, k * .5);
                assert(onPath(a.current.pos.y, a.speed.y, free));
                if (a.current.pos.y <= floor) {
                    assert(free.position <= floor);
                    a.current.pos.y = floor;
                    a.speed.y = 0;
                    a.mAcch.m_flags = dBgS_Acch::GROUND_HIT;
                    // Next execute reads the previous correction before moving.
                    step(3 - k);
                    action_tama_shoot(&a, false);
                    assert(world.particles == 1 && world.sounds == 1);
                    assert(a.mDeleted && world.deletes == 1 && a.current.pos.y == floor);
                    action_tama_shoot(&a, false);
                    assert(world.deletes == 1 && world.particles == 1);
                    break;
                }
                assert(free.position > floor);
            }
            assert(world.particles == (floor >= -100.f));
        }
    }
}

int main() {
    trajectoryControls();
    bait();
    rocks();
    drops();
    legacyCompatibility();
    if (shotCapErrors()) return 1;
    shotCapContacts();
    std::puts("Hybrid projectile fixture contracts passed");
}
