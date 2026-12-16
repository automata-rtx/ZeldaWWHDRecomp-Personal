// Run tests/hybrid_projectile_actors.ps1. Real actor functions, synthetic engine calls.
#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <initializer_list>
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
    T *operator->() { return get(); }
};
template <class T> T *at(u32 addr) {
    assert(addr == 0x101FF558);
    return &frame;
}
u32 ea(const void *p) { return u32(uintptr_t(p)); }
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
    bool wall = false;
    int lines = 0, draws = 0, deletes = 0, particles = 0, splashes = 0, sounds = 0, registers = 0, moves = 0;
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
struct dBgS_LinChk {};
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
void dBgS_LinChk_Set(dBgS_LinChk *, cXyz *, cXyz *, void *) {}
bool cBgS_LineCross(BG *, dBgS_LinChk *) {
    ++world.lines;
    return world.wall;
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
void cMtx_YrotS(int, int) {}
void MtxPosition(cXyz *a, cXyz *r) { *r = *a; }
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
    void OnAtSPrmBit(int) {}
    void OffAtSPrmBit(int) {}
    void OffTgSPrmBit(int) {}
    bool ChkTgHit() { return false; }
    bool ChkAtHit() { return attack; }
    void *GetTgHitObj() { return nullptr; }
    void ClrTgHit() {}
};
struct dBgS_Acch {
    enum { WALL_HIT = 1, GROUND_HIT = 2, LINE_CHECK_HIT = 4, LINE_CHECK = 8 };
    int m_flags{};
};
struct fopAc_ac_c {};
struct oq_class : fopAc_ac_c {
    int mMode = 0x29, mTimer[1]{200}, mActionFlags[6]{}, mType = 6;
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
    void setParticle(int, cXyz *) { ++world.particles; }
};
void fopAcM_posMoveF(daFallRock_c *a, cXyz *push) {
    ++world.moves;
    float v = a->speed.y, dt = t60::dt();
    a->speed.y = std::fmax(v + dt * a->gravity, a->maxFallSpeed);
    a->current.pos.y += dt * a->speed.y;
    a->current.pos.y += .5f * (1 - dt) * (a->speed.y - v) + push->y * dt;
}
void fopAcM_seStart(void *, int, int) { ++world.sounds; }
void dComIfG_Ccsp_Set(void *) {
    assert(t60::tick30());
    ++world.registers;
}
void cLib_chaseAngleS(s16 *a, s16 b, int) { *a = b; }
#include "actors.inc"

static void bait() {
    for (int surface : {0, 1, 2, 3}) {
        world = {};
        world.floor = 0;
        esa_class a;
        a.current.pos.y = .5f;
        a.speed.y = -2;
        a.speedF = a.speed.z = 10;
        step(1);
        daEsa_Execute(&a);
        assert(a.current.pos.y == 3 && a.mState == 1 && world.draws == 0);
        if (surface == 0) world.floor = -100; // edge
        if (surface == 2) world.wave = 1;
        if (surface == 3) world.water = 1;
        step(2);
        daEsa_Execute(&a);
        assert(a.mState == surface && a.speed.y == -5 && a.current.pos.z == 10);
        assert(a.current.pos.y == (surface == 0 ? -1.5f : surface == 1 ? 3.f : 1.f));
        step(1);
        daEsa_Execute(&a);
        step(2);
        daEsa_Execute(&a);
        assert(world.draws == (surface == 0 ? 0 : surface == 1 ? 4 : 1));
        assert(world.splashes == (surface >= 2));
    }
    world = {};
    world.wall = true;
    esa_class a;
    a.speedF = a.speed.z = 12;
    step(1, 2);
    daEsa_Execute(&a);
    assert(!world.lines && !a.current.pos.z);
    step(1);
    daEsa_Execute(&a);
    assert(a.speedF == 6);
    step(2);
    daEsa_Execute(&a);
    assert(world.lines == 1 && a.current.pos.z == 0 && a.speedF == 6);
    world = {};
    world.floor = 0;
    a.current.pos.y = .5f;
    a.speed.y = -2;
    step(1);
    daEsa_Execute(&a);
    a.current.pos.y = 100;
    step(2);
    daEsa_Execute(&a);
    assert(a.current.pos.y > 90 && !a.mState);
    for (unsigned n : {1u, 2u, 4u}) {
        world = {};
        esa_class legacy;
        legacy.speed.z = 12;
        for (unsigned k = 1; k <= n; ++k) {
            step(k, 0, n);
            daEsa_Execute(&legacy);
            assert(world.lines == (k == n));
        }
    }
}
static void rocks() {
    oq_class rock;
    for (unsigned k : {1u, 2u}) {
        step(k);
        rock.mAcch.m_flags = 0;
        BG_check_(&rock);
        assert(rock.mAcch.m_flags == dBgS_Acch::LINE_CHECK_HIT);
    }
    step(1, 0);
    rock.mAcch.m_flags = 0;
    BG_check_(&rock);
    assert(!rock.mAcch.m_flags);
    for (int hit : {0, 1, 2, 4, 8, 16, 32, 64}) {
        world = {};
        oq_class a;
        if (hit == 16) a.mTamaAtSph.attack = true;
        if (hit == 32) a.mTamaTgSph.mGObjAt.mRPrm = 1;
        if (hit == 64) {
            a.mMode = 0x2a;
            a.scale.x = .11f;
        }
        step(1);
        action_tama_shoot(&a, false);
        assert(!oq_t60_cc_set() && world.deletes == 0);
        a.mAcch.m_flags = hit & 7;
        if (hit == 8 || hit == 16 || hit == 64) world.wave = 20;
        step(2);
        action_tama_shoot(&a, false);
        assert(oq_t60_cc_set());
        oq_t60_delete_due(&a);
        assert(world.deletes == (hit != 0 && hit != 32));
        assert(world.splashes == (hit == 8));
        assert(world.particles == (hit != 0 && hit != 8 && hit != 64));
        assert(world.sounds == world.particles && world.lines <= 1);
        if (hit == 32) assert(a.speedF == -40 && a.mActionFlags[0] == 1);
    }
}
static void drops() {
    for (int hit : {0, 1, 2, 3, 4, 5}) {
        world = {};
        daFallRock_c a;
        a.current.pos.y = 100;
        a.speed.y = -66;
        if (hit == 1) world.floor = 80;
        if (hit == 2) world.water = 80;
        if (hit == 3) world.lava = 200;
        if (hit == 4) world.floor = 40;
        if (hit == 5) {
            world.floor = 40;
            world.water = 41;
            world.lava = 190;
        }
        step(1, 2);
        daFallRock_Execute(&a);
        assert(!world.moves);
        a.old = a.current;
        step(1);
        daFallRock_Execute(&a);
        assert(world.moves == 1 && !world.deletes && !world.registers && a.shape_angle.x == 500);
        assert(a.current.pos.y == (hit == 1 ? 80 : 65.125f));
        a.old = a.current;
        step(2);
        daFallRock_Execute(&a);
        assert(world.moves == ((hit == 1 || hit == 2) ? 1 : 2));
        assert(a.field_0x614 == 1 && a.shape_angle.x == 1000 && world.registers == 1);
        assert(world.particles == (hit != 0) && world.sounds == world.particles &&
               world.deletes == world.particles);
        if (!hit) assert(a.current.pos.y == 30 && a.speed.y == -70 && a.mFallDist == 70);
    }
    for (unsigned n : {1u, 2u, 4u}) {
        daFallRock_c a;
        world = {};
        for (unsigned k = 1; k <= n; ++k) {
            step(k, 0, n);
            daFallRock_Execute(&a);
        }
        assert(world.moves == 1 && a.current.pos.y == -5 && world.registers == 1);
    }
    daFallRock_c a;
    world = {};
    a.mStts.m_cc_move.y = 3;
    step(1);
    daFallRock_Execute(&a);
    assert(!world.moves);
    step(2);
    daFallRock_Execute(&a);
    assert(world.moves == 1 && a.current.pos.y == -2);
    daFallRock_c late;
    world = {};
    step(1);
    step(2);
    daFallRock_Execute(&late);
    assert(world.moves == 1 && late.current.pos.y == -5 && world.registers == 1);
}
int main() {
    bait();
    rocks();
    drops();
    std::puts("Hybrid projectile actors passed");
}
