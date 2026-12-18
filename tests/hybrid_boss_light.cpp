#include "SSystem/SComponent/c_cc_s.h"
#include "d/fork_beam_server.h"
#include "d/actor/d_a_bpw.h"
#include "d/actor/d_a_bwd_bpw_step.h"
#include "d/actor/d_a_pw.h"
#include "d/actor/d_a_pw_hybrid.h"
#include "d/actor/d_a_att.h"
#include "d/actor/d_a_fganon.h"
#include "d/actor/d_a_fganon_t60.h"
#include <unordered_map>
#include <cstdio>
#include <cstdlib>
using namespace gabi;
extern "C" __declspec(dllimport) void* __stdcall VirtualAlloc(void*, size_t, unsigned long, unsigned long);
extern "C" __declspec(dllimport) unsigned __stdcall SetErrorMode(unsigned);
void gmem_stack_fresh(u32 a,u32 n,u32) { std::memset(PPC_MEM_BASE+a,0,n); }
void ppc_trap(Cpu*, uint32_t) { std::abort(); }
unsigned mode = 1, held = 0;
unsigned wwhd_fork_hit_stop_steps=0;
extern "C" unsigned wwhd_fork_hybrid() { return mode; }
extern "C" int wwhd_t60_held(unsigned id) { return held == id; }
unsigned wwhd_t60_steps=2, wwhd_t60_first=1, wwhd_t60_tick30=0, wwhd_t60_step_counter=12;
float wwhd_t60_dt=.5f;
static std::unordered_map<unsigned,unsigned> tags;
void wwhd_t60_latch_set(unsigned key,unsigned value) { tags[key]=value; }
int wwhd_t60_latch_pending(unsigned key,unsigned value) {
    auto it=tags.find(key);
    if (it==tags.end()) return 0;
    if (it->second==value) return 1;
    tags.erase(it);
    return 0;
}
#define CHECK(e) do { if (!(e)) { std::fprintf(stderr,"failure at %d %s\n",__LINE__,#e); std::exit(1); } } while(0)
static auto* parent=at<bpw_class>(0x20000);
static auto* child=at<pw_class>(0x30000);
static auto* ball=at<fganon_class>(0x40000);
static constexpr unsigned link=0x1000;
static unsigned player_actor() { return link; }
int Pw_fopAcM_SearchByID(unsigned id,unsigned ptr) {
    store<unsigned>(ptr,ea(parent));
    return id==parent->actor.mBsPcId;
}
static unsigned native;
void BpwHD_dCcD_GStts_Move(unsigned) {}
int BpwHD_dCcD_GObjInf_ChkTgHit(unsigned) { return !!native; }
unsigned BpwHD_dCcD_GObjInf_GetTgHitObj(unsigned) { return native; }
static int freezes, freezeAnimations, freezeSounds, starts, releases;
static void se_start(unsigned,int id,int) { freezeSounds+=id==0x5961; }
static float add(float a,float b) { return a+b; }
void BpwHD_dCcD_GObjInf_ClrTgHit(unsigned a) {
    native=0; at<dCcD_GObjInf>(a)->mObjTg.mRPrm &= ~1u;
}
#define brk_init(...) (++freezes)
#define anm_init(p,id,...) (freezeAnimations+=((id)==dRes_INDEX_BPW_BCK_DOSUN1_e))
#define search_get_skull(...) (++starts)
#define next_status_clear(...) ((void)0)
#define fire_and_emitter_clear(...) ((void)0)
#define BpwHio(n) (*at<BpwHioBank>(0x65000))
#define BpwHD_getGameInfo() 0u
#define BpwHD_fopAcM_searchActorAngleY_2(...) 0
#define speed_tail() ((void)0)
#define next_att_wait_check(p) (++releases,0)
#define reg_ftoi(addr,val) s16(val)
static void mons_se(unsigned,int,int,bool) {}
template<class T> static void initBrk(T,int,int) {}
enum { ACTION_DAMAGE=3, ACTION_ATTACK_KOUGEKI=1 };
#include "readers.inc"


static void phase(bool closing) {
    ++wwhd_t60_step_counter;
    wwhd_t60_tick30=closing;
    wwhd_t60_first=!closing;
    wwhd_t60_dt=closing ? 1.f : .5f;
}
struct Scene {
    int mObjCount=0;
    gptr<cCcD_Obj> mpObj[6];
    bool reject=false;
    bool ChkNoHitAtTg(cCcD_Obj*,cCcD_Obj*) { return reject; }
    void add(unsigned address) { mpObj[mObjCount++]=at<cCcD_Obj>(address); }
};
static cCcD_Obj* object(unsigned actor,unsigned shape,unsigned status) {
    auto* c=at<cCcD_Obj>(shape);
    c->mStts=at<cCcD_Stts>(status);
    c->mStts->mp_actor=at<void>(actor);
    c->mStts->m_apid=load<unsigned>(actor+4);
    return c;
}
// Production capsule/sphere decision including the +0x1c radius.
// Only the SDK vector operations and unused hit-point output are stubbed.
#include <cmath>
#include "SSystem/SComponent/c_m3d_g_lin.h"
struct cM3dCapsuleView : cM3dGLin { be<float> mRadius; };
static_assert(sizeof(cM3dCapsuleView)==0x20);
static constexpr float l_zero=0, l_one=1, G_CM3D_F_ABS_MIN=1.e-6f;
static void* ptr(unsigned a) { return at<void>(a); }
static auto vec(const void* a) { return static_cast<const cXyz*>(a)->get(); }
static void cM3dSDK_PSVECSubtract(const void* a,const void* b,void* p) {
    auto v=vec(a), w=vec(b);
    static_cast<cXyz*>(p)->set(v.x-w.x,v.y-w.y,v.z-w.z);
}
static void cM3dSDK_PSVECAdd(const void* a,const void* b,void* p) {
    auto v=vec(a), w=vec(b);
    static_cast<cXyz*>(p)->set(v.x+w.x,v.y+w.y,v.z+w.z);
}
static void cM3dSDK_PSVECScale(const void* a,void* p,float f) {
    auto v=vec(a);
    static_cast<cXyz*>(p)->set(v.x*f,v.y*f,v.z*f);
}
static float cM3dSDK_PSVECDotProduct(const void* a,const void* b) {
    auto v=vec(a), w=vec(b);
    return v.x*w.x+v.y*w.y+v.z*w.z;
}
static float cM3dSDK_PSVECSquareDistance(const void* a,const void* b) {
    auto v=vec(a), w=vec(b);
    float x=v.x-w.x, y=v.y-w.y, z=v.z-w.z;
    return x*x+y*y+z*z;
}
static float cM3dSDK_PSVECDistance(const void* a,const void* b) {
    return std::sqrt(cM3dSDK_PSVECSquareDistance(a,b));
}
static float cM3dSDK_sqrtfHD(float x) { return std::sqrt(x); }
static void cM3d_Cross_CpsSph_CrossPos(void*,void*,void*,void*) {}
#include "geometry.inc"
static void illumination() {
    namespace beam=fork60::beam;
    using namespace fork60::jalhalla;
    auto& s=parent->mBodyCoSph;
    auto* target=object(ea(parent),ea(&s),ea(&parent->mStts));
    auto* ray=object(link,link+beam::capsule,link+0x500);
    auto* bodyObj=object(link,link+0x765c,link+0x500);
    CHECK(ea(&s)==ea(parent)+body && ea(&s.mSph.mCenter)==ea(&s)+0x118);
    ray->mObjAt.mType=0x800000;
    ray->mObjAt.mSPrm=15;
    s.mObjTg.mSPrm=3;
    s.mObjCo.mSPrm=1;
    // The actual registered sphere is authoritative even if the joint
    // scratch field differs. Averaging the two would admit x=265.
    s.mSph.mCenter.set(0,0,0);
    s.mSph.mRadius=260;
    parent->mCoSphCenter.set(800,0,0);
    parent->mpMorf=0x68000;
    auto reset=[&] {
        tags.clear();
        parent->mAlpha=220;
        parent->mBodyAction=0;
        parent->mActionState=5;
        parent->mHitType=parent->mIsLightFrozen=parent->mIsLightStunned=0;
        parent->mAttWaitTimer=1;
        parent->mBodyAtSph.mObjAt.mSPrm=1;
        parent->actor.speedF=10;
        parent->actor.gravity=-3;
        s.mObjTg.mRPrm=0;
        starts=releases=freezes=freezeAnimations=freezeSounds=0;
        native=0;
    };
    // Each collision Move is read on the very next actor turn. The
    // close executes the native timer loop, setup, and charge branch.
    auto turn=[&](bool close,bool on,bool blocked=false,bool pause=false) {
        wwhd_t60_tick30=!close;
        wwhd_t60_first=close;
        const unsigned id=parent->actor.mBsPcId;
        if (close) {
            beam::publish(link,load<unsigned>(link+4));
            beam::mark(ea(&s)+sample,id);
            Scene& scene=*at<Scene>(0x60000);
            scene.mObjCount=0;
            scene.reject=blocked;
            if (wwhd_t60_step_counter&2) scene.add(ea(bodyObj));
            scene.add(ea(&s));
            scene.add(ea(bodyObj));
            auto* line=at<cM3dCapsuleView>(ea(ray)+0x118);
            const float x=on ? 264.9f : 265.f;
            line->mStart.set(x,0,-500);
            line->mEnd.set(x,0,500);
            line->mRadius=5;
            beam::sample(&scene,[&](auto* source,auto* victim) {
                CHECK(source==ray && victim==target && s.mSph.mCenter.x==0);
                return cM3d_Cross_CpsSph(line,&s.mSph,nullptr)!=0;
            });
            CHECK(s.mSph.mCenter.x==0 && s.mObjTg.mSPrm==3 && s.mObjCo.mSPrm==1);
        } else if (on) {
            native=ea(ray);
            s.mObjTg.mRPrm=1;
            beam::accepted(ray,target);
            beam::accepted(ray,target);
        }
        if (pause) {
            wwhd_t60_step_counter+=4;
            wwhd_fork_hit_stop_steps+=4;
        }
        phase(close);
        wwhd_t60_dt=.5f;
        const bool response=bpwLightTurn(parent);
        if (close) {
            wwhd_t60_dt=1;
            timers(parent);
            if (parent->mBodyAction==3) updateLight(parent);
            body_atari_check(parent);
        }
        return response;
    };
    reset();
    CHECK(!turn(true,false) && !turn(true,true,true));
    s.mGObjTg.mSPrm=2;
    parent->mStts.mTgOldApid=load<unsigned>(link+4);
    CHECK(!turn(true,true));
    s.mGObjTg.mSPrm=0;
    for (bool firstClose : {false,true}) {
        reset();
        for (int n=1;n<=110;++n) {
            const bool close=firstClose ^ !(n&1);
            CHECK(turn(close,true,false,n==47));
            CHECK(parent->actor.speedF==0 && parent->actor.gravity==0);
            CHECK(parent->mAlpha==200+n/2 && !!parent->mIsLightFrozen==(n==110));
            CHECK(freezes==(n==110) && !releases && starts<=1);
            if (n==53) CHECK(!exposure(parent) && parent->mAlpha==226);
        }
        CHECK(starts==1 && freezeSounds==1 && freezeAnimations==1);
        CHECK(parent->mActionState==0x52 && parent->mAttWaitTimer==3);
        CHECK(!(parent->mBodyAtSph.mObjAt.mSPrm&1) && parent->mSomeCountdownTimers[0]==18);
        for (int n=1;n<=36;++n) {
            CHECK(!turn(firstClose ^ !(n&1),false));
            CHECK(parent->mSomeCountdownTimers[0]==18-n/2 && freezes==1 && freezeSounds==1);
        }
    }
    reset();
    for (int n=0;n<108;++n) CHECK(turn(n&1,true));
    CHECK(parent->mAlpha==254 && !turn(false,false) && parent->mAlpha==200);
    CHECK(turn(true,true) && starts==1 && parent->mAlpha==200);
    CHECK(turn(false,true) && parent->mAlpha==201 && !freezes);
    CHECK(!turn(true,false) && releases==1 && !parent->mIsLightStunned);
    CHECK(turn(false,true) && turn(true,true) && starts==2 && parent->mAlpha==201);
    reset();
    CHECK(turn(false,true) && turn(true,true) && parent->mAlpha==201);
    CHECK(turn(false,true) && !turn(true,false) && parent->mAlpha==200);
    CHECK(turn(false,true) && parent->mAlpha==200 && !freezes);
    reset();
    beam::accepted(ray,target);
    ++parent->actor.mBsPcId;
    phase(false);
    CHECK(!bpwLightTurn(parent));
    mode=0;
    native=ea(ray);
    CHECK(body_atari_check(parent) && parent->mHitType==10 && parent->mActionState==0x50);
    phase(true);
    updateLight(parent);
    CHECK(parent->mAlpha==201);
    mode=1;
}
static void walls() {
    auto& a=parent->actor;
    auto& bg=parent->mAcch;
    auto& c=parent->mAcchCir;
    parent->mBodyAction=3;
    parent->mWallHalfHeight=350;
    parent->mWallRadius=300;
    parent->mBgOffsetY=-120;
    bg.m_tbl_size=1;
    for (int n=0;n<11;++n) {
        phase(n!=8);
        mode=n==5 ? 0 : 1;
        parent->mActionState=n==3 ? 101 : n==4 ? 0x5b : 0x55;
        parent->mIsThrown=n!=3 && n!=4;
        bg.m_flags=n==6 ? dBgS_Acch::GROUND_HIT : 0;
        c.m_flags=0;
        a.gravity=-3;
        a.old.pos.set(0,200,0);
        a.speed.set(20,7,0);
        a.current.pos.set(n==7 ? 21 : 20,207,0);
        int queries=0, finishes=0;
        fork60::jalhalla::flight(parent,1800,[&](auto* tmp) {
            ++queries;
            CHECK(tmp!=&bg && tmp->pm_acch_cir.get()!=&c);
            CHECK(tmp->pm_pos->x==10 && tmp->pm_pos->y==323.875f);
            CHECK(tmp->pm_old_pos->y==320 && tmp->pm_speed->y==3.875f);
            CHECK(tmp->pm_acch_cir->m_wall_r==300 && tmp->pm_acch_cir->m_wall_h==350);
            CHECK(tmp->m_flags&dBgS_Acch::GRND_NONE);
            if (!n) return;
            tmp->pm_pos->x=8;
            tmp->m_flags|=dBgS_Acch::WALL_HIT;
            if (n==9) tmp->m_flags|=dBgS_Acch::LINE_CHECK_HIT;
            tmp->pm_acch_cir->m_flags=2;
            tmp->pm_acch_cir->mActorId=n==10 ? 42u : 0xffffffffu;
            tmp->pm_acch_cir->mPolyIndex=17;
        },[&] {
            ++finishes;
            CHECK(!c.ChkWallHit());
            c.m_flags=n==2 ? 2 : 0;
            c.mPolyIndex=33;
        });
        CHECK(queries==(n<5 || n>=9) && finishes==1);
        CHECK(a.current.pos.x==(n==7 ? 21 : (n>=1 && n<=4 ? 18 : 20)));
        CHECK(a.current.pos.y==207 && a.speed.y==7 && a.old.pos.y==200);
        CHECK(c.ChkWallHit()==(n==1 || n==2));
        CHECK(c.mPolyIndex==(n==1 || n==2 ? 17 : 33));
    }
}
static void deaths() {
    auto* second=at<pw_class>(0x33000);
    auto* third=at<pw_class>(0x36000);
    int n=0;
    for (auto* poe : {child,second,third}) {
        poe->mBehaviorType=3;
        poe->mBsPcId=101+n;
        parent->mChildPoeIds[n++]=poe->mBsPcId;
    }
    parent->mBodyAction=4;
    parent->actor.health=2;
    parent->mActionState=0x6f;
    parent->mSomeCountdownTimers[0]=3;
    child->mJalhallaID=parent->actor.mBsPcId;
    child->health=0;
    CHECK(Big_pow_down_check(child)==1 && child->health==4 && parent->actor.health==2);
    parent->mSomeCountdownTimers[0]=4;
    child->health=0;
    CHECK(!Big_pow_down_check(child) && parent->actor.health==1 && !child->mKilledJalhalla);
    CHECK(!Big_pow_down_check(child) && parent->actor.health==1);
    second->mJalhallaID=parent->actor.mBsPcId;
    CHECK(!Big_pow_down_check(second) && parent->actor.health==0 && second->mKilledJalhalla);
    third->mJalhallaID=parent->actor.mBsPcId;
    CHECK(!Big_pow_down_check(third) && parent->actor.health==0 && !third->mKilledJalhalla);
}
static void bottles() {
    auto* player=at<fopAc_ac_c>(link);
    ball->mBsPcId=21;
    // Both phases sample an already advanced flight. The preceding and
    // following positions miss the radius-100 sphere at z=99.
    for (bool closing : {true,false}) for (int n=0;n<10;++n) {
        phase(closing);
        ball->mBallState=n==6 ? 35 : 4;
        ball->mBallTgSph.mSph.mCenter.set(n==9 ? -20000 : -30,0,0);
        ball->mBallNoHitTimer=n==3;
        ball->mBallAtSph.mObjAt.mRPrm=n==4;
        ball->mBallHitSelf=n==5;
        player->eyePos.set(0,30,n==1 ? 100 : 99);
        held=n==8 ? unsigned(player->mBsPcId) : 0;
        store<short>(link+14,n==7 ? 0xf1 : 0xa8);
        for (int x : {-30,0,30}) {
            ball->mBallPos.set(x,0,0);
            CHECK(fganon_t60::inBottleRange(ball,link,n!=2,100)==(n==0 && x==0));
            CHECK(ball->mBallPos.x==x && !ball->mRallyCount);
        }
    }
}
static int sounds;
#define mDoAud_seStart(...) (++sounds)
#include "strings.inc"
#undef mDoAud_seStart
static void strings() {
    mode=1;
    auto* owner=at<bgn_att_view_c>(0x44000);
    auto* target=at<att_class>(0x61000);
    target->mBsPcId=17;
    target->mStringNo=0;
    owner->mBsPcId=39;
    auto& rope=owner->mMove[0];
    rope.mHitPoints=2;
    auto tick=[&](bool hit,bool active=true) {
        phase(false);
        phase(true);
        updateStrings(target,owner,hit,hit,active);
    };
    tick(false);
    tick(true);
    CHECK(rope.mHitPoints==1 && rope.mPluckTimer==15 && sounds==1);
    for (int n=0;n<9;++n) tick(true);
    CHECK(rope.mHitPoints==1 && target->mHitWaitTimer==1);
    owner->mMove[1].mCut=1;
    tick(true);
    CHECK(rope.mHitPoints==0 && rope.mCut && sounds==2 && owner->mTimers[2]==600);
    for (int n=0;n<10;++n) tick(true,false);
    CHECK(rope.mHitPoints==0 && sounds==2);
    rope.mHitPoints=2;
    rope.mCut=0;
    tick(true);
    CHECK(rope.mHitPoints==2);
    owner->mBsPcId=40;
    tick(true);
    CHECK(rope.mHitPoints==2);
    owner->mForm=1;
    tick(true,false);
    CHECK(rope.mHitPoints==2);
    owner->mForm=0;
    tick(false);
    tick(true);
    CHECK(rope.mHitPoints==1 && sounds==3);
}
int main() {
    SetErrorMode(3);
    CHECK(VirtualAlloc(PPC_MEM_BASE,0x80000,0x3000,4)==PPC_MEM_BASE);
    Cpu cpu{}; gabi::cpu=&cpu; cpu.r[1]=0x80000;
    store<unsigned>(link+4,55);
    store<short>(link+14,0xa8);
    parent->actor.mBsPcId=97;
    parent->actor.mProcName=0xd3;
    parent->actor.mProfName=0xd3;
    std::fprintf(stderr,"illumination\n"); illumination();
    walls();
    std::fprintf(stderr,"deaths\n"); deaths();
    std::fprintf(stderr,"bottles\n"); bottles();
    strings();
    std::puts("PASS hybrid_boss_light");
}
