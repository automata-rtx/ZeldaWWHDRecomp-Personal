// Production collision lists and dispatch, controlled guest virtuals.
#include <tuple>
#include "SSystem/SComponent/c_cc_s.h"
#include "d/fork_beam_server.h"
#include "d/fork_projectile_server.h"
#include "d/fork_boss_contact.h"
#include "d/fork_enemy_server.h"
namespace sources {
#include "templates.inc"
}
struct Shield {
    dCcD_Cyl& mCyl;
    enum { dCcG_At_Spl_UNK8 = 8 };
    BOOL checkSuccessGuard(int);
};
#include "guard.inc"
#include "hybrid_stalfos_shield.h"

static bool connected, guard, reject;
static unsigned held, strikes, blocks, wounds;
extern "C" int wwhd_t60_held(unsigned id) { return held && id == held; }
static cCcSState& scene() { return *gabi::at<cCcSState>(play+0x26a4); }
static void resetScene() {
    auto& s = scene();
    s.mObjAtCount=s.mObjTgCount=s.mObjCoCount=s.mObjCount=0;
    s.__vtbl=gabi::at<CcServerVtable>(0x700);
}
static void submit(unsigned address) {
    auto* obj = gabi::at<cCcD_Obj>(address);
    obj->__vtbl=gabi::at<CcObjectVtable>(0x500);
    obj->__vtbl->ClrAtHit=1;
    obj->__vtbl->ClrTgHit=2;
    obj->mStts->__vtbl=gabi::at<CcStatusVtable>(0x600);
    scene().Set(obj);
}
static cCcD_GObjInf* getGObjInf(cCcD_Obj* o,CcObjectVtable*) { return o; }
static cCcD_GStts* getGStts(cCcD_Stts*,CcStatusVtable*) { return nullptr; }
static cCcD_ShapeAttr* getShapeAttr(cCcD_Obj* o) {
    auto* shape = gabi::at<cCcD_ShapeAttr>(gabi::ea(o)+0xf8);
    shape->__vtbl=gabi::at<CcShapeVtable>(0x400);
    return shape;
}
u32 cCcD_DivideInfo_Chk(cCcD_DivideInfo*,cCcD_DivideInfo*) { return 1; }
void cM3dGAab_CalcCenter(CcAab*,cXyz*) { CHECK(false); }
static constexpr float zero = 0;
struct TestCross { cXyz cross; unsigned initialized; };
#define crossState (*gabi::at<TestCross>(0x300))
template<class R,class... Args> static R service(u32 code,Args... args) {
    auto values=std::make_tuple(args...);
    if constexpr (sizeof...(Args)==1) {
        auto* obj=gabi::at<dCcD_GObjInf>(gabi::ea(std::get<0>(values)));
        if (code==1) obj->mObjAt.mRPrm=obj->mGObjAt.mRPrm=0;
        if (code==2) {
            obj->mObjTg.mRPrm=0;
            obj->mGObjTg.mRPrm=0;
            obj->mObjTg.mHitObj=0;
        }
    } else if constexpr (sizeof...(Args)==3) {
        unsigned at=gabi::ea(std::get<0>(values))-0xf8;
        unsigned tg=gabi::ea(std::get<1>(values))-0xf8;
        // Incoming axial segment vs sphere. For a mace, Link is a
        // stationary point at the center of a controlled guard volume.
        bool mace=at==gabi::ea(&a->mWeaponSph);
        auto& s=gabi::at<dCcD_Sph>(mace?at:tg)->mSph;
        auto& p=*gabi::at<cXyz>((mace?tg:at)+0x118);
        float end=mace?float(p.z):gabi::load<float>(at+0x12c);
        float z=std::clamp(float(s.mCenter.z),float(p.z),end);
        crossState.cross.set(p.x,p.y,z);
        float dx=p.x-s.mCenter.x, dy=p.y-s.mCenter.y, dz=z-s.mCenter.z;
        return dx*dx+dy*dy+dz*dz <= s.mRadius*s.mRadius;
    } else if constexpr (sizeof...(Args)==9) {
        return reject;
    } else if constexpr (sizeof...(Args)==12) {
        auto* at=std::get<3>(values);
        auto* tg=gabi::at<dCcD_GObjInf>(gabi::ea(std::get<4>(values)));
        tg->mGObjTg.mApid=at->mStts->m_apid;
        if (gabi::ea(at)==gabi::ea(&a->mWeaponSph)) {
            ++strikes;
            auto* w=&a->mWeaponSph;
            auto* status=tg->mStts.get();
            shieldFixture::args={status,w->mStts.get(),status,&crossState.cross};
            shieldFixture::server.SetAtTgGObjInf(1,1,w,tg,w,tg,w->mStts.get());
            Shield link{*gabi::at<dCcD_Cyl>(gabi::ea(tg))};
            if (link.checkSuccessGuard(a->mWeaponSph.mGObjAt.mSpl)) ++blocks;
            wounds+=status->m_dmg;
        }
    } else {
        static_assert(sizeof...(Args)==5);
        auto* tg=gabi::at<dCcD_GObjInf>(gabi::ea(std::get<2>(values)));
        if (gabi::ea(std::get<1>(values))==gabi::ea(&a->mWeaponSph))
            shieldFixture::server.CalcTgPlusDmg(&a->mWeaponSph,tg,&a->mStts,tg->mStts.get());
        if constexpr (!std::is_void_v<R>) return 0;
    }
}
#define call_ptr service
#include "server.inc"
#undef crossState
#undef call_ptr
