// Real game-side shield, status and hit-vector methods. The decomp's
// dCcS and actor units use different names for the same guest layouts.
#pragma once
#include "d/fork_boss_guard.h"
namespace shieldFixture {
using cCcD_Obj = dCcD_GObjInf;
using cCcD_Stts = dCcD_Stts;
using dCcD_GStts = dCcD_Stts;
constexpr float kZeroEps = 0x1p-18f;
enum { dCcG_TgSPrm_Shield_e=1, dCcG_TgSPrm_ShieldFrontRange_e=8, noActor=1,
       dCcG_AtRPrm_ShieldHit_e=1, dCcG_TgRPrm_ShieldHit_e=2,
       dCcG_AtRPrm_HitNoActor_e=2, dCcG_TgRPrm_HitNoActor_e=1 };
static struct Arguments {
    dCcD_Stts *tgStts, *atGStts, *tgGStts;
    cXyz* hitPos;
} args;
static auto* stackArgsHD() { return &args; }
static auto* GetGObjInf(cCcD_Obj* o) { return o; }
static auto* GetAc(dCcD_Stts* s) { return s->mp_actor.get(); }
static auto* shieldAnglePointerHD(cCcD_Obj* o) {
    return gabi::at<be<s16>>(o->mGObjTg.mpShieldFrontRangeYAngle);
}
static bool dCcD_GObjInf_ChkAtNoGuardHD(cCcD_Obj* o) { return o->mGObjAt.mSpl >= 8; }
static void PSVECSubtract(cXyz* a,cXyz* b,cXyz* d) { d->set(a->x-b->x,a->y-b->y,a->z-b->z); }
static float PSVECMag(cXyz* d) { return std::sqrt(d->x*d->x+d->y*d->y+d->z*d->z); }
static void PSVECNormalize(cXyz* d,cXyz* out) {
    float n=PSVECMag(d);
    out->set(d->x/n,d->y/n,d->z/n);
}
static s16 cM_atan2s(float x,float z) { return s16(std::lround(std::atan2(double(x),z)*32768/3.141592653589793)); }
static int cLib_distanceAngleS(s16 a,s16 b) { return std::abs(int(s16(a-b))); }
static void dCcD_GAtTgCoCommonBase_SetEffCounterTimerHD(void*) {}
static void dCcS_ProcAtTgHitmarkStackHD(auto...) {}
struct Server {
#include "game-server.inc"
};
inline Server server;
}
