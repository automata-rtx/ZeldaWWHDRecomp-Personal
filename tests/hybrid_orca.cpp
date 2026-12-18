// Linked by hybrid_blade.ps1. Actor views of the same colliders used in
// the server translation unit. No assets, game process or renderer.
#define ProcFunc_l OrcaProcFunc
#include "d/actor/d_a_npc_ji1_teachsp.h"
#undef ProcFunc_l
#include "d/actor/d_a_player_main_04_collision.h"
#include "d/actor/d_a_player_main_08.h"
#include "d/actor/d_a_player_cut_hybrid.h"
#include "d/actor/d_a_player_at_t60.h"
#include "d/fork_blade.h"
#include "d/t60_npc.h"
#include "hybrid_checks.h"
#include <algorithm>

void lessonCollider(u32,u32,u32,u32,short);
void lessonBegin(bool);
void lessonSet(u32);
void lessonMove();
static auto* hero=gabi::at<daPy_lk_c>(0x28000);
static auto* teacher=gabi::at<daNpc_Ji1_c>(0x38000);
static int polls, callbacks, good, bad, allowance, orders, lastOrder;
static float pollDt;
static auto& hio=*gabi::at<daNpc_Ji1_HIO_c>(0x3a000);
// ChkTgHit uses the game collision view, including the actor lookup.
struct GuardHit {
    static constexpr u32 kHit=1, dCcG_TgRPrm_HitNoActor_e=1;
    cCcD_ObjCommon& mObjTg;
    struct Target {
        dCcD_GObjTg& tg;
        u32 mRPrm;
        u32 GetAc() const { return tg.mApid==hero->mBsPcId ? tg.mAc.v : 0; }
    } mGObjTg;
    u32 ChkTgHit();
};
u32 wwhd_t60_stepk, wwhd_fork_hit_stop_steps;
int wwhd_t60_test_convert,wwhd_t60_test_unconvert;
extern "C" int wwhd_t60_test_converted(int){return 0;}
extern "C" int wwhd_t60_test_unconverted(int){return 0;}
extern "C" void wwhd_t60_whole_picture(u32) {}
extern "C" void wwhd_t60py_swap_begin() {}
extern "C" void wwhd_t60py_swap_end() {}
extern "C" int wwhd_t60_pic_on() { return 1; }
extern "C" void wwhd_t60_pic_record(u32,const void*,int,const float*,void(*)(u32,const void*,const float*,int),
                                    void(*)(u32,const void*,float*)) {}
extern "C" void decomp_lcall(Cpu*,u32,u32,uint64_t*) { std::abort(); }
void gmem_stack_fresh(u32 ea,u32 n,u32) { std::memset(PPC_MEM_BASE+ea,0,n); }
void gmem_call(Cpu* c,u32 addr,int,int,int) {
    const u32 x=c->r[3], y=c->r[4];
    switch(addr) {
    case 0x020182E0: gabi::at<cM3dGCyl>(x)->mCenter.copy(*gabi::at<cXyz>(y)); break;
    case 0x025162A4: {
        auto* tg=gabi::at<dCcD_GObjInf>(x);
        c->r[3]=GuardHit{tg->mObjTg,{tg->mGObjTg,tg->mGObjTg.mRPrm}}.ChkTgHit();
        break;
    }
    case 0x0201ADE0:
    case 0x0201AD78: {
        auto a=gabi::at<cXyz>(x)->get(), b=gabi::at<cXyz>(c->r[5])->get();
        float sign=addr==0x0201ADE0 ? -1 : 1;
        gabi::at<cXyz>(y)->set(a.x+sign*b.x,a.y+sign*b.y,a.z+sign*b.z);
        break;
    }
    case 0x0201AE48: {
        auto a=gabi::at<cXyz>(x)->get();
        float scale=c->f[1].ps0;
        gabi::at<cXyz>(y)->set(a.x*scale,a.y*scale,a.z*scale);
        break;
    }
    default: std::fprintf(stderr,"Unknown lesson service %x\n",addr); std::exit(1);
    }
}
void LinkItemApi::SetStartEnd(void* ptr,const cXyz* a,const cXyz* b) {
    auto* v=static_cast<cXyz*>(ptr);
    v[0].copy(*a); v[1].copy(*b);
}
void LinkCollisionApi::ResetAtHit(dCcD_GObjInf* at) {
    at->mObjAt.mRPrm=0; at->mObjAt.mHitObj=0; at->mGObjAt.mEffCounter=0;
}
void LinkCollisionApi::StartCAt(dCcD_Cyl*,cXyz*) { std::abort(); }
void LinkCollisionApi::MoveCAt(dCcD_Cyl*,cXyz*) { std::abort(); }
void LinkCollisionApi::bgmNowKaitengiri() {}
void daPy_lk_c::setCutWaterSplash() {}
u32 daPy_lk_c::seStartSwordCut(u32) { return 0; }
#define lk_anmSetFrame(...) ((void)0)
#define LinkCollision_setCollider(c) lessonSet(gabi::ea(c))
#define LinkCollision_setMass(c) ((void)0)
#define lk_t60FrameStep() t60::tick30()
#define daPy_getPlayerActorClass() static_cast<fopAc_ac_c*>(hero)
#define dComIfG_Ccsp_Set(c) lessonSet(gabi::ea(c))
#define setAnm(...) ((void)0)
#define teachSubActionJumpInit() std::abort()
#define setHitParticle(...) (++good)
#define setGuardParticle() (++bad)
#define setParticle(...) ((void)0)
#define l_HIO() hio
#define l_HD_badCutOnce() allowance
#define mDoAud_changeBgmStatus(s) ((void)(s))
#define dComIfGs_isEventBit(...) false
#define ji1_orderOtherEventId(npc,idx) (++orders,lastOrder=int(idx))
#include "lesson.inc"

// Virtual CrossAtTg service for a horizontal capsule at guard mid-height.
// The scenario oracle below uses prescribed tip travel, never these endpoints.
bool rallyCross(u32 capsule,u32 sphere,cXyz* point);
bool rallyHit(u32 at,u32 tg);
bool lessonCross(u32 capsule,u32 cylinder,cXyz* point) {
    if (cylinder!=gabi::ea(&teacher->mGuardCyl.mCyl)) return rallyCross(capsule,cylinder,point);
    auto a=gabi::at<cXyz>(capsule)->get(), b=gabi::at<cXyz>(capsule+12)->get();
    auto& cyl=*gabi::at<cM3dGCyl>(cylinder);
    auto c=cyl.mCenter.get();
    if (a.y!=b.y || a.y<c.y || a.y>c.y+cyl.mHeight) return false;
    float dx=b.x-a.x,dz=b.z-a.z,len=dx*dx+dz*dz;
    float t=len ? std::clamp(((c.x-a.x)*dx+(c.z-a.z)*dz)/len,0.f,1.f) : 0;
    point->set(a.x+dx*t,a.y,a.z+dz*t);
    return std::hypot(point->x-c.x,point->z-c.z)<cyl.mRadius+gabi::load<float>(capsule+24);
}
void lessonHit(u32 at,u32 tg) {
    if (rallyHit(at,tg)) return;
    auto* source=gabi::at<dCcD_GObjInf>(at);
    auto* target=gabi::at<dCcD_GObjInf>(tg);
    hybridCheck("sword-handoff",target==&teacher->mGuardCyl && source==&hero->mAtCps[1] &&
                source->mObjAt.mHitObj==tg && target->mObjTg.mHitObj==at &&
                (source->mObjAt.mRPrm&1) && (target->mObjTg.mRPrm&1),
                "wrong delivery at=%x tg=%x",at,tg);
    ++callbacks;
    target->mGObjTg.mAc=hero;
    target->mGObjTg.mApid=hero->mBsPcId;
    daJi1_TgHitCallback(teacher,target,hero,source);
}

// Real Link cut window and capsule producer for the moving ball fixture.
void rallyBlade(int play) {
    if (play==11) {
        std::memset(static_cast<void*>(hero),0,sizeof(*hero));
        for (auto& part : hero->mAtCps) {
            lessonCollider(gabi::ea(&part),gabi::ea(&hero->mStts),gabi::ea(hero),201,0xa8);
            part.mObjAt.mSPrm=2;
            part.mAtType=2;
            gabi::store<float>(gabi::ea(part.mCps)+24,30);
        }
        hero->mEquipItem=0x103;
        hero->mProcName=0xa8;
        hero->mCurProc=0x42;
        hero->mCutType=2;
        hero->mSwordAtScale=2.5f;
        hero->mFrameCtrlUnder[0].mRate=1.2f;
    }
    hero->mOldSwordTopPos.copy(hero->mSwordTopPos);
    hero->mOldSwordRootPos.copy(hero->mSwordRootPos);
    hero->mSwordTopPos.set(0,0,-60);
    hero->mSwordRootPos.set(0,0,-100);
    hero->mResetFlg0=0;
    hero->mFrameCtrlUnder[0].mFrame=(80+12*play)/20.f;
    hero->procCutF();
    hero->setCollision();
}

enum class Path { Last, Miss, Late, Blocked, Wrong, Removed, Reenter };

static void exercise(int phase,Path path,bool reverse) {
    static u32 nextId=500;
    auto& guard=teacher->mGuardCyl;
    auto resetGuard=[&] {
        std::memset(static_cast<void*>(teacher),0,sizeof(*teacher));
        lessonCollider(gabi::ea(&guard),gabi::ea(&teacher->mGuardStts),gabi::ea(teacher),++nextId,0x13e);
        guard.mObjTg.mSPrm=3;
        guard.mTgType=2;
        guard.mCyl.mRadius=5;
        guard.mCyl.mHeight=60;
        ptmf_set(teacher->mAction,ACT_teachAction);
        teacher->mActionPhase=1;
        // Orca may now consume the hit while Link is still attacking.
        teacher->mpOrcaMorf=gabi::at<mDoExt_McaMorf>(0x3c000);
        teacher->mpOrcaMorf->mFrameCtrl.mEnd=20;
        teacher->mTeachStep=path==Path::Wrong ? 0 : 2; // lateral lesson vs thrust
        teacher->mTeachHitsLeft=9;
        teacher->field_0xC94=1; // continue training between correct strikes
        teacher->mEventIdx[3]=103;
    };
    resetGuard();
    std::memset(static_cast<void*>(hero),0,sizeof(*hero));
    const u32 id=++nextId;
    for (auto& part : hero->mAtCps) {
        lessonCollider(gabi::ea(&part),gabi::ea(&hero->mStts),gabi::ea(hero),id,0xa8);
        part.mObjAt.mSPrm=2;
        part.mAtType=2;
        gabi::store<float>(gabi::ea(part.mCps)+24,1);
    }
    hero->mEquipItem=0x103;
    hero->mCurProc=0x42;
    hero->mCutType=2;
    hero->mSwordAtScale=1;
    auto& fc=hero->mFrameCtrlUnder[0];
    fc.mRate=1.2f;
    polls=callbacks=good=bad=allowance=orders=lastOrder=0;
    const int passes=(path==Path::Reenter || path==Path::Wrong) ? 2 : 1;
    for (int pass=0;pass<passes;++pass) {
        // Controlled pose. A horizontal blade translates across a stationary
        // upright guard. At play 13 the tip sweeps x=-12 to +12 at y=30.
        // The root stays 50 behind the tip. Both end blades miss and the
        // diagonal stays >= 12*50/hypot(24,50) > 10 away. Only capsule 1
        // can cross. Play 14 crosses the exclusive animation end (12).
        const float gap=path==Path::Miss ? 6.125f : 0;
        const int crossing=path==Path::Late ? 14 : 13;
        // First possible overlap is when x reaches -6. Delay that point
        // until 13.5 (animation 12.1) in the inactive crossing control.
        const float from=path==Path::Late ? -24 : -12;
        const double first=crossing-1+(-6-from)/(12-from);
        const bool touches=gap<5+1 && 80+12*first<240;
        const bool accepted=touches && path!=Path::Blocked && path!=Path::Removed;
        const int priorCallbacks=callbacks, priorEffects=good+bad;
        int beforeRemoval=0;
        for (int i=0;i<20;++i) {
            ++wwhd_t60_step_counter;
            const int play=i+1-phase;
            wwhd_t60_first=!(i&1);
            wwhd_t60_tick30=i&1;
            wwhd_t60_stepk=1+(i&1);
            wwhd_t60_dt=t60_step_dt();
            if (t60::first_step()) gabi::store<u32>(0x101ff558,t60_step_counter()/2);
            lessonBegin(path==Path::Blocked);
            if (path==Path::Removed && play==14) {
                // The old owner may already have received the collision
                // callback. No pending response belongs to the replacement.
                beforeRemoval=callbacks;
                resetGuard();
                teacher->current.pos.x=100;
            }
            auto linkStep=[&] {
                hero->mOldSwordTopPos.copy(hero->mSwordTopPos);
                hero->mOldSwordRootPos.copy(hero->mSwordRootPos);
                float x=play<crossing ? from : 12;
                hero->mSwordTopPos.set(x,30,-gap);
                hero->mSwordRootPos.set(x,30,-50-gap);
                hero->mResetFlg0=0;
                fc.mFrame=(80+12*play)/20.f;
                hero->procCutF();
                hero->setCollision();
            };
            const int before=polls;
            if (!reverse) linkStep();
            teacher->_execute();
            if (reverse) linkStep();
            hybridCheck("sword-handoff",polls-before==(i&1) && (!(i&1) || pollDt==1) &&
                        t60::dt()==.5f && bool(hero->mNoResetFlg0&0x40)==(play>=2 && play<=13),
                        "phase=%d play=%d poll=%d dt=%g cut=%x",phase,play,polls-before,pollDt,u32(hero->mNoResetFlg0));
            if (play==13) {
                auto* edge=reinterpret_cast<cXyz*>(hero->mAtCps[1].mCps);
                hybridCheck("sword-handoff",t60::tick30()==bool(phase) && (hero->mAtCps[1].mObjAt.mSPrm&1) &&
                            edge[0].x==from && edge[1].x==(crossing==13 ? 12 : from) &&
                            edge[0].z==-gap && edge[1].z==-gap && guard.mCyl.mCenter.x==0 &&
                            lessonCross(gabi::ea(edge),gabi::ea(&guard.mCyl),gabi::at<cXyz>(0x3b000))==touches,
                            "phase=%d path=%d tip=%g..%g",phase,int(path),float(edge[0].x),float(edge[1].x));
            }
            lessonMove();
            if (play<13 || !touches || path==Path::Blocked)
                hybridCheck("sword-handoff",callbacks==priorCallbacks && good+bad==priorEffects,
                            "early/stale phase=%d path=%d play=%d callbacks=%d effects=%d",
                            phase,int(path),play,callbacks,good+bad);
            // A closing Move publishes to the next whole execute. Allow an
            // earlier handoff at close, but never a second lesson response.
            if (play==(phase ? 15 : 16) || play==19) {
                const int count=pass+accepted;
                const bool wrong=path==Path::Wrong;
                hybridCheck("sword-handoff",callbacks==count+beforeRemoval && beforeRemoval<=1 &&
                            good==(wrong ? 0 : count) &&
                            bad==(wrong ? count : 0) && teacher->mTeachHitsLeft==9-good &&
                            (!count || (teacher->mHitCutType==2 && teacher->mTeachCutType==2)) &&
                            allowance==int(wrong && count==1) && orders==int(wrong && count==2) &&
                            (!orders || (lastOrder==103 && teacher->mTeachResult==2)),
                            "last=%s path=%d reverse=%d pass=%d play=%d callbacks=%d/%d good=%d bad=%d left=%d allowance=%d orders=%d",
                            phase ? "close":"mid",int(path),reverse,pass,play,callbacks,count,good,bad,
                            int(teacher->mTeachHitsLeft),allowance,orders);
            }
        }
    }
}

void orcaChecks() {
    Cpu cpu{};
    gabi::cpu=&cpu;
    cpu.r[1]=0x50000;
    hybridCheck("sword-handoff",t60_converted(0xa8) && t60_converted(0x13e),"profile gate");
    hio.mTeachHitCount[0]=hio.mTeachHitCount[2]=9;
    for (auto path : {Path::Last,Path::Miss,Path::Late,Path::Blocked,Path::Wrong,Path::Removed,Path::Reenter})
        for (bool reverse : {false,true}) for (int phase : {0,1}) exercise(phase,path,reverse);
}
