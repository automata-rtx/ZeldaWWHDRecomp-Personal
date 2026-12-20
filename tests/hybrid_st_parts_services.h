// Flat static polygon. CrrPos supplies the pre-correction height to GroundCheck.
// At these speeds the 60-unit wall probe stays above the floor.
static int rides, probes;
static float sampleY;
f32 acch_cBgS_GroundCross(dBgS*,u32 probe) {
    if (probe==gabi::ea(&upper->mAcch.m_gnd)) ++probes;
    return ground;
}
u32 acch_cBgS_GetTriPla(dBgS*,u32,u32) { return 0; }
void acch_dBgS_RideCallBack(dBgS*,u32 poly,u32) {
    if (poly==gabi::ea(static_cast<cBgS_PolyInfo*>(&upper->mAcch.m_gnd))) ++rides;
}
static void checkFloor(st_class* actor) {
    auto& bg=reinterpret_cast<d_bg_s_acch_cpp::AcchRead&>(actor->mAcch);
    bg.pm_pos=&actor->current.pos;
    bg.pm_speed=&actor->speed;
    bg.m_ground_check_offset=60;
    bg.GroundCheckInit(nullptr);
    bg.field_0xb4=actor->current.pos.y;
    if(actor==upper) sampleY=bg.field_0xb4;
    bg.m_flags &= ~dBgS_Acch::GROUND_FIND;
    bg.GroundCheck(nullptr);
}

// d_cc_uty.cpp calls out for sound, angle and particle services.
static bool headCombat;
static unsigned cutBit, attackType, baseDamage, hitSound, sounds, notices;
dCcD_GObjInf* cc_getGObjInf(dCcD_GObjInf* o) { return o; }
u32 cc_getReverb(s32) { return 0; }
void cc_seStart(u32,cXyz*,u32,u32) {}
void cc_onEnemyDamage(fopAc_ac_c* p) { CHECK(gabi::ea(p)==hero); ++notices; }
void cc_speedSquared(cXyz* v) { gabi::cpu->f[1].ps0=v->x*v->x+v->y*v->y+v->z*v->z; }
f32 cc_sqrt(f64 v) { return std::sqrt(v); }
u16 cc_atan2s(f64 y,f64 x) { return s16(std::atan2(y,x)/rad); }
void mDoAud_bgmHitSound(u32 id) { hitSound=id; ++sounds; }
u32 cc_bombCheckState(fopAc_ac_c*,u32) { CHECK(false); return 0; }
u32 cc_tsuboGetType(fopAc_ac_c*,u32,u32) { CHECK(false); return 0; }
void cc_createStealItem(cXyz*,u32,s32,u32,u32) { CHECK(false); }
void cc_particleSet(dPa_control_c*,u32,u32,cXyz*,csXyz*,cXyz*,u32,u32,u32,u32,u32,u32) {}
u16 cc_searchPlayerAngleY(fopAc_ac_c*,cc_playerView*) { return 0; }
void cc_assert(const char*,u32,const char*) { CHECK(false); }

// As in hybrid_stalfos_dispatch.h, keep real collision lists, clearing,
// filtering and acceptance. Supply just the guest virtuals for this pair.
#include <tuple>
#include "SSystem/SComponent/c_cc_s.h"
#include "d/fork_beam_server.h"
#include "d/fork_projectile_server.h"
#include "d/fork_boss_contact.h"
#include "d/fork_enemy_server.h"
extern "C" int wwhd_t60_held(unsigned) { return 0; }
static constexpr unsigned sword=hero+0x7b1c, cylinder=hero+0x78bc;
static cCcSState& scene() { return *gabi::at<cCcSState>(play+0x26a4); }
static void resetScene() {
    auto& s=scene();
    s.mObjAtCount=s.mObjTgCount=s.mObjCoCount=s.mObjCount=0;
    s.__vtbl=gabi::at<CcServerVtable>(0x700);
}
static void submit(unsigned address) {
    auto* obj=gabi::at<cCcD_Obj>(address);
    obj->__vtbl=gabi::at<CcObjectVtable>(0x500);
    obj->__vtbl->ClrAtHit=1;
    obj->__vtbl->ClrTgHit=2;
    obj->mStts->__vtbl=gabi::at<CcStatusVtable>(0x600);
    scene().Set(obj);
}
static cCcD_GObjInf* getGObjInf(cCcD_Obj* obj,CcObjectVtable*) { return obj; }
static cCcD_GStts* getGStts(cCcD_Stts*,CcStatusVtable*) { return nullptr; }
static cCcD_ShapeAttr* getShapeAttr(cCcD_Obj* obj) {
    auto* s=gabi::at<cCcD_ShapeAttr>(gabi::ea(obj)+0xf8);
    s->__vtbl=gabi::at<CcShapeVtable>(0x400);
    return s;
}
u32 cCcD_DivideInfo_Chk(cCcD_DivideInfo*,cCcD_DivideInfo*) { return 1; }
void cM3dGAab_CalcCenter(CcAab*,cXyz*) { CHECK(false); }
static constexpr float zero=0;
struct TestCross { cXyz cross; unsigned initialized; };
#define crossState (*gabi::at<TestCross>(0x300))
template<class R,class... Args> static R service(u32 code,Args... args) {
    auto values=std::make_tuple(args...);
    if constexpr(sizeof...(Args)==1) {
        auto* o=gabi::at<dCcD_GObjInf>(gabi::ea(std::get<0>(values)));
        if(code==1) o->mObjAt.mRPrm=o->mObjAt.mHitObj=0;
        if(code==2) o->mObjTg.mRPrm=o->mObjTg.mHitObj=0;
    } else if constexpr(sizeof...(Args)==3) {
        const unsigned at=gabi::ea(std::get<0>(values))-0xf8;
        auto& s=gabi::at<dCcD_Sph>(gabi::ea(std::get<1>(values))-0xf8)->mSph;
        auto p=gabi::at<cXyz>(at+0x118)->get();
        // Axial capsule, or a vertical spin cylinder at the skull's height.
        float radius;
        if(at==sword) {
            p.z=std::clamp(float(s.mCenter.z),p.z,gabi::load<float>(at+0x12c));
            radius=gabi::load<float>(at+0x134);
        } else {
            auto& cyl=gabi::at<dCcD_Cyl>(at)->mCyl;
            p.y=std::clamp(float(s.mCenter.y),p.y,p.y+cyl.mHeight);
            radius=cyl.mRadius;
        }
        crossState.cross.set(p.x,p.y,p.z);
        float dx=p.x-s.mCenter.x,dy=p.y-s.mCenter.y,dz=p.z-s.mCenter.z;
        return dx*dx+dy*dy+dz*dz <= (radius+s.mRadius)*(radius+s.mRadius);
    } else if constexpr(sizeof...(Args)==12) {
        auto* tg=gabi::at<dCcD_GObjInf>(gabi::ea(std::get<4>(values)));
        tg->mGObjTg.mApid=std::get<3>(values)->mStts->m_apid;
        // SetAtTgGObjInf copies the impact vector during delivery, before
        // Sweep::deliver restores the attack object's original vector.
        auto* at=gabi::at<dCcD_GObjInf>(gabi::ea(std::get<5>(values)));
        if (std::get<1>(values)) tg->mGObjTg.mRVec.copy(at->mGObjAt.mVec);
    } else if constexpr(!std::is_void_v<R>) return 0;
}
#define call_ptr service
#include "parts-server.inc"
#undef call_ptr
#undef crossState
