// Hybrid blade suite. Real actor layouts and registration, synthetic guest services.
#include "d/actor/d_a_fganon.h"
#include "d/actor/d_a_fganon_t60.h"
#include "d/fork_blade.h"
#include "hybrid_checks.h"
#include <algorithm>
#include <cmath>

void lessonCollider(u32,u32,u32,u32,short);
void lessonBegin(bool);
void lessonSet(u32);
void lessonMove();
void rallyBlade(int);
extern unsigned mode;
static auto* boss=gabi::at<fganon_class>(0x40000);
static unsigned l_saveInfo=0x22000;
static u8 l_pauseTimer;
static auto& l_HIO=*gabi::at<daFganon_HIO_c>(0x42000);
static int contacts, events, effects, sound, calls;
static bool cancel, bottleSwing;
static float vectorLength(cXyz* delta) { return std::hypot(float(delta->x),float(delta->y),float(delta->z)); }
static float regFloat(int) { return 0; }
u32 fg_dComIfGp_getGameInfo() { return 0x10000; }
u32 fg_dComIfGp_getReverb(u32) { return 0; }
void fg_mDoAud_changeSubBgmStatus(u32) {}
void fg_mDoAud_seStart(u32 id,u32,u32,u32) { sound+=id==0x28a5; }
void fg_dSv_event_c_onEventBit(u32,u32 flag) { events+=flag==0x3f20; }
void fg_csXyz_csXyz(u32,u32,u32,u32) {}
u32 fg_cM_atan2s(float,float) { return 0; }
void fg_cCcS_Set(u32,u32 object) { lessonSet(object); }
u32 fg_dCcD_GObjInf_ChkTgHit(u32 p) { return gabi::at<dCcD_GObjInf>(p)->mObjTg.mRPrm&1; }
u32 fg_dCcD_GObjInf_ChkAtHit(u32 p) { return gabi::at<dCcD_GObjInf>(p)->mObjAt.mRPrm&1; }
static bool ball_bg_check(fganon_class*) { return false; }
u32 fg_dCcD_GObjInf_GetTgHitObj(u32 p) { return gabi::at<dCcD_GObjInf>(p)->mObjTg.mHitObj; }
void fg_at_power_check2(u32 p) {
    auto* info=gabi::at<FganonAttackInfo>(p);
    auto* at=gabi::at<dCcD_GObjInf>(info->mpObj);
    info->mResultingAttackType=at->mStts->mp_actor->mProcName==0xa8 && at->mAtType==2 ? 1 : 0;
}
void fg_cM3dGSph_SetC(u32 p,u32 c) { gabi::at<cM3dGSph>(p)->mCenter.copy(*gabi::at<cXyz>(c)); }
void fg_cM3dGSph_SetR(u32 p,float r) { gabi::at<cM3dGSph>(p)->mRadius=r; }
void fg_dCcD_Sph_MoveCAt(u32 p,u32 c) { fg_cM3dGSph_SetC(p+0x118,c); }
void fg_dCcD_Sph_StartCAt(u32 p,u32 c) { fg_cM3dGSph_SetC(p+0x118,c); }
void fg_PSVECAdd(u32 a,u32 b,u32 out) {
    auto x=gabi::at<cXyz>(a)->get(), y=gabi::at<cXyz>(b)->get();
    gabi::at<cXyz>(out)->set(x.x+y.x,x.y+y.y,x.z+y.z);
}
void fg_cXyz___mi(u32 a,u32 out,u32 b) {
    auto x=gabi::at<cXyz>(a)->get(), y=gabi::at<cXyz>(b)->get();
    gabi::at<cXyz>(out)->set(x.x-y.x,x.y-y.y,x.z-y.z);
}
static void aimEnergyBall(fganon_class* a,cXyz*,cXyz*) { a->mBallVelocity.set(-45,0,0); }
static void createParticle(int id,cXyz*,csXyz*) { effects+=id==0x81f0; }
static void execute_model(fganon_class* a) {
    ++calls;
    if (cancel && (a->mBallTgSph.mObjTg.mRPrm&1)) a->mBallState=35;
}
static void demo_camera(fganon_class*) {}
static void execute_collision(fganon_class*) {}
#include "rally.inc"

bool rallyCross(u32 capsule,u32 sphere,cXyz* point) {
    auto& s=boss->mBallTgSph.mSph;
    if (sphere!=gabi::ea(&s)) std::abort();
    auto p=gabi::at<cXyz>(capsule)->get(), q=gabi::at<cXyz>(capsule+12)->get(), c=s.mCenter.get();
    float x=q.x-p.x,y=q.y-p.y,z=q.z-p.z,len=x*x+y*y+z*z;
    float t=len ? std::clamp(((c.x-p.x)*x+(c.y-p.y)*y+(c.z-p.z)*z)/len,0.f,1.f) : 0;
    point->set(p.x+t*x,p.y+t*y,p.z+t*z);
    return std::hypot(c.x-point->x,c.y-point->y,c.z-point->z)<s.mRadius+gabi::load<float>(capsule+24);
}
bool rallyHit(u32 at,u32 tg) {
    if (tg!=gabi::ea(&boss->mBallTgSph)) return false;
    auto* source=gabi::at<dCcD_GObjInf>(at);
    hybridCheck("sword-handoff",source->mObjAt.mHitObj==tg && boss->mBallTgSph.mObjTg.mHitObj==at,
                "rally missing reciprocal hit");
    ++contacts;
    return true;
}

enum class Case { Last, Miss, Late, Cooldown, Blocked, Cancel, Legacy, Wrong, Expiry, Return, Bottle };
void rallyChecks() {
    Cpu cpu{};
    gabi::cpu=&cpu;
    cpu.r[1]=0x50000;
    hybridCheck("sword-handoff",t60_converted(0xf1),"rally profile gate");
    for (int phase : {0,1}) for (bool reverse : {false,true})
    for (auto path : {Case::Last,Case::Miss,Case::Late,Case::Cooldown,Case::Blocked,
                      Case::Cancel,Case::Legacy,Case::Wrong,Case::Expiry,Case::Return,Case::Bottle}) {
        std::memset(static_cast<void*>(boss),0,sizeof(*boss));
        auto& target=boss->mBallTgSph;
        for (auto* obj : {&target,&boss->mBallAtSph})
            lessonCollider(gabi::ea(obj),gabi::ea(&boss->mStts),gabi::ea(boss),205,0xf1);
        target.mObjTg.mSPrm=3; target.mTgType=0xff1dfeff;
        boss->mBallAtSph.mObjAt.mSPrm=15;
        boss->mBallAtSph.mAtType=0x800;
        boss->mBallState=path==Case::Return ? 5 : 4;
        boss->mBallNoHitTimer=path==Case::Cooldown ? 5 : path==Case::Expiry ? 1 : 0;
        boss->mBallSpeed=45;
        l_HIO.mBallSpeedUpType0=2;
        boss->mBallVelocity.set(45,0,0);
        auto* save=fgView<FganonSaveEquipment>(l_saveInfo);
        save->mSelectEquip=path==Case::Wrong ? 0x38 : 0x39;
        mode=path==Case::Legacy ? 0 : 1;
        cancel=path==Case::Cancel;
        const bool flask=path==Case::Bottle;
        if (flask) {
            auto* player=gabi::at<fopAc_ac_c>(0x44000);
            player->mBsPcId=77;
            player->mProcName=0xa8;
            player->mProfName=0xa8;
            player->eyePos.set(0,159,99);
            fgView<dComIfG_inf_c>(fg_dComIfGp_getGameInfo())->play.mPlayerInfo[0].mpPlayer=player;
        }
        contacts=events=effects=sound=calls=l_pauseTimer=0;
        // A radius-30 Master Sword tip at the origin. The radius-100 ball
        // passes at y=129, moving 22.5 each half. Adjacent samples are
        // sqrt(129^2+22.5^2)>130 away. Cut F ends between plays 13 and 14.
        int crossing=path==Case::Late ? 14 : 13;
        float y=path==Case::Miss ? 130.125f : 129;
        boss->mBallPos.set((10-phase-crossing)*22.5f,y,0);
        target.mSph.mCenter.copy(boss->mBallPos);
        target.mSph.mRadius=100;
        // Expiry is inclusive. Both directions now participate on either half.
        const bool reflect=flask || path==Case::Last || path==Case::Return ||
            ((path==Case::Legacy || path==Case::Expiry) && phase==1);
        for (int n=0;n<10;++n) {
            int play=11-phase+n;
            ++wwhd_t60_step_counter;
            wwhd_t60_stepk=1+(n&1);
            wwhd_t60_first=!(n&1); wwhd_t60_tick30=n&1;
            wwhd_t60_dt=.5f;
            if (t60::first_step()) gabi::store<u32>(0x101ff558,t60_step_counter());
            lessonBegin(path==Case::Blocked);
            if (!flask && play>=11 && !reverse) rallyBlade(play);
            bottleSwing=flask && play==13;
            daFganon_Execute(boss);
            if (!flask && play>=11 && reverse) rallyBlade(play);
            lessonMove();
            const int read=flask ? 13 : mode==1 ? 14 : (phase ? 15 : 14);
            const int expected=reflect && play>=read;
            const int age=(play-read)/2;
            // Two genuine 22.5 displacements, or a whole 45 in legacy.
            const float naturalX=(10-phase-crossing)*22.5f+(mode==1 ? 22.5f*(n+1) : 45.f*((n+1)/2));
            if (path==Case::Last && play<=13) {
                hybridCheck("sword-handoff",target.mSph.mCenter.x==(play-crossing)*22.5f &&
                    target.mSph.mCenter.y==y && target.mSph.mRadius==100,
                    "ball pose phase=%d play=%d x=%g",phase,play,float(target.mSph.mCenter.x));
            }
            hybridCheck("sword-handoff",calls==(mode==1 ? n+1 : (n+1)/2) && events==expected && effects==expected &&
                sound==expected && boss->mRallyCount==expected && l_pauseTimer==2*expected &&
                boss->mBallSpeed==45+2*expected && (boss->mBallState==5)==(expected || path==Case::Return) &&
                (!expected || boss->mBallNoHitTimer==4-age) &&
                (expected || cancel || boss->mBallPos.x==naturalX) &&
                (path!=Case::Last || contacts==int(play>=13)),
                "rally phase=%d order=%d case=%d play=%d contacts=%d rally=%d expected=%d",
                phase,reverse,int(path),play,contacts,int(boss->mRallyCount),expected);
        }
        if (flask) fgView<dComIfG_inf_c>(fg_dComIfGp_getGameInfo())->play.mPlayerInfo[0].mpPlayer=nullptr;
    }
    mode=1;
}
