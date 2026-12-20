// Real sand execute, clock guard, filter, saved vertices and terrain planes.
#include "hybrid_checks.h"
#include "gc_api/gc_api.h"
#include "d/actor/d_a_bwdg.h"
#include "d/actor/d_a_bwdg_t60.h"
#include "d/actor/d_a_bwd.h"
#undef l_HIO
#undef eff_col
#undef hio_set
#undef SAFESTRING_VTBL
#define BWDS_STORAGE_OWNER
#include "d/actor/d_a_bwds.h"
#include "d/actor/d_a_bwds_t60.h"
#include "d/actor/d_a_bwd_hybrid.h"
#include "d/actor/d_a_bwd_bpw_step.h"
#include "d/actor/fork_surface_rate.h"
#include "d/d_bg_w_hf.h"
#include "d/d_bg_w_sv.h"
#include <cassert>
#include <cmath>
#include <unordered_map>
#undef assert
#define assert(ok) do { if (!(ok)) { std::fprintf(stderr,"fixture line %d: %s\n",__LINE__,#ok); std::exit(2); } } while(0)
extern "C" __declspec(dllimport) unsigned __stdcall SetErrorMode(unsigned);
extern "C" __declspec(dllimport) void* __stdcall VirtualAlloc(void*,size_t,unsigned long,unsigned long);
static Cpu cpu;
static unsigned mode=1;
unsigned wwhd_t60_tick30, wwhd_t60_steps=2, wwhd_t60_first, wwhd_t60_step_counter;
float wwhd_t60_dt=.5f;
static std::unordered_map<unsigned,unsigned> latches;
extern "C" unsigned wwhd_fork_hybrid() { return mode; }
static unsigned held=~0u;
extern "C" int wwhd_t60_held(unsigned id) { return id==held; }
extern "C" void wwhd_t60_latch_set(unsigned key,unsigned value) { latches[key]=value; }
extern "C" int wwhd_t60_latch_pending(unsigned key,unsigned value) {
    auto it=latches.find(key);
    if (it==latches.end()) return 0;
    if (it->second==value) return 1;
    latches.erase(it);
    return 0;
}
extern "C" int wwhd_t60_fs_read(unsigned,int,void*) { return 0; }
extern "C" void wwhd_t60py_swap_begin() {}
extern "C" void wwhd_t60py_swap_end() {}
extern "C" void wwhd_t60_whole_picture(unsigned) {}
extern "C" int wwhd_t60_pic_on() { return 0; }
extern "C" void wwhd_t60_pic_record(unsigned,const void*,int,const float*,
    void(*)(unsigned,const void*,const float*,int),void(*)(unsigned,const void*,float*)) { std::abort(); }
void gmem_stack_fresh(unsigned a,unsigned n,unsigned) { std::memset(PPC_MEM_BASE+a,0,n); }
void ppc_trap(Cpu*,uint32_t) { std::abort(); }
extern "C" void decomp_lcall(Cpu*,u32,u32,uint64_t*) { std::abort(); }
static constexpr unsigned attack=0x6e000;
void gmem_call(Cpu* c,uint32_t addr,int,int,int) {
    auto* part=gabi::at<dCcD_GObjInf>(c->r[3]);
    switch(addr) {
        case 0x02515E50: return;
        case 0x025162A4: c->r[3]=part->mObjTg.mRPrm&1; return;
        case 0x0251621C: part->mObjTg.mRPrm &= ~1u; return;
        case 0x02516300: c->r[3]=attack; return;
    }
    std::fprintf(stderr,"unexpected guest call %08x\n",addr); std::abort();
}
static auto* boss=gabi::at<bwd_class>(0x10000);
static auto* sand=gabi::at<bwdg_class>(0x20000);
static auto* control=gabi::at<bwdg_class>(0x40000);
static auto* mesh=gabi::at<dBgWHf>(0x60000);
static auto* back=gabi::at<cXyz>(0x61000);
static int moves, copies, planes;
static float slope;
void SetupPlane(cBgW_TriElm*,cXyz* n,cXyz*) {
    if (!(planes++%2)) slope=n->x;
}
using gabi::fmuls_ppc;
using gabi::fsubs_ppc;
using gabi::fadds_ppc;
#define assertion(...) std::abort()
#define cLib_addCalc2 sandChase
#include "terrain.inc"
static void dBgWSv_CopyBackVtx(dBgW*) { ++copies; gabi::at<dBgWSv>(0x60000)->CopyBackVtx(); }
static void dBgWHf_MoveHf(dBgW*) { ++moves; mesh->CalcPlane(); }
static void dBgWSv_SetVtx(dBgW*,cXyz* p) { mesh->pm_vtx_tbl=p; }
static bwd_class* liveBoss=boss;
#define bwdgSearchActors(...) liveBoss
static auto& waveNormal=*gabi::at<cXyz>(0x70400);
static u32 waveNormalInitialized;
constexpr double rad=3.14159265358979323846/32768.;
#define cM_ssin(x) float(std::sin(s16(x)*rad))
#define cM_atan2s(y,x) s16(std::atan2(y,x)/rad)
#define std_sqrtf(x) std::sqrt(x)
#define mDoMtx_XrotS(...)
#define calc_mtx() nullptr
#define MtxPosition(v,o) (o)->copy(*(v))
#define cXyz_mi(a,o,b) (o)->y=(a)->y-(b)->y
#include "sand.inc"
// The airborne branch never spends a random draw or starts an animation.
#define l_HIO (*gabi::at<daBwds_HIO_c>(0x8100))
#undef REG0_F
#undef REG18_F
#undef REG0_S
#define REG0_F(i) 0.f
#define REG18_F(i) 0.f
#define REG0_S(i) 0
#define dComIfGp_get() ((void)0)
#define bw_anm_init(...) std::abort()
#define cM_rndF(...) (std::abort(),0.f)
#define cM_rndFX(...) (std::abort(),0.f)
#define ftos(n) short(n)
#define cLib_addCalcAngleS2(...) ((void)0)
#define PSVECAdd(a,b,c) (c)->set((a)->x+(b)->x,(a)->y+(b)->y,(a)->z+(b)->z)
#include "bounce.inc"
#undef cXyz_mi
#undef MtxPosition
#undef cLib_addCalcAngleS2
#define cXyz_mi(a,o,b) (o)->set((a)->x-(b)->x,(a)->y-(b)->y,(a)->z-(b)->z)
static short yaw;
#define cMtx_YrotS(m,ang) (::yaw=short(ang))
#define MtxPosition(v,o) (o)->set((v)->z*float(std::sin(::yaw*rad)),(v)->y,(v)->z*float(std::cos(::yaw*rad)))
static void turn(be<s16>* angle,s16 goal,s16 divisor,s16 limit) {
    assert(t60::dt()==1);
    int d=s16(goal-*angle)/divisor;
    *angle+=std::max(-int(limit),std::min(int(limit),d));
}
#define cLib_addCalcAngleS2 turn
#define se_start(...) std::abort()
#include "jump.inc"
static int frames, blows, poses;
#undef se_start
#define se_start(...) ((void)0)
#define bd_seStart(...) ((void)0)
#define monsterSoundStart(...) ((void)0)
#define def_se_set(...) std::abort()
#define bw_def_se_set(...) std::abort()
#undef REG10_F
#undef REG10_S
#define REG10_F(i) 0.f
#define REG10_S(i) 0
#define cc_at_check(actor,info) (++blows,--(actor)->health)
#define bw_cc_at_check(actor,info) (++blows,--(actor)->health)
#define fopAcM_SearchByID(...) ((fopAc_ac_c*)nullptr)
#define fopAcM_searchPlayerAngleY(...) 0
#define fopAcM_delete(...) std::abort()
#define daPy_getPlayerActorClass() gabi::at<fopAc_ac_c>(0x6f000)
#define dComIfGp_getPlayer(...) daPy_getPlayerActorClass()
#define easy_bg_check2(...) ((void)0)
#define dBgS_GndChk_ct(...) ((void)0)
#define cBgS_GroundCross(...) 90.f
#define bw_GndChk_dt(...) ((void)0)
#define bwdsPose(...) (++poses)
#include "impact.inc"
static void impactPhase(bool close) {
    wwhd_t60_tick30=close;
    wwhd_t60_first=!close;
    ++wwhd_t60_step_counter;
}
static void impacts() {
    mode=1; wwhd_t60_steps=2; wwhd_t60_dt=.5f;
    auto* larva=gabi::at<bwds_class>(0x70000);
    auto* weapon=gabi::at<dCcD_GObjInf>(attack);
    for (bool late : {false,true}) {
        std::memset((void*)boss,0,sizeof(*boss));
        std::memset((void*)larva,0,sizeof(*larva));
        larva->mBsPcId=44+late;
        larva->mAction=ACTION_UG_MOVE; larva->mMode=2; larva->health=4;
        larva->mpMorf=gabi::at<mDoExt_McaMorf>(0x76000);
        larva->current.pos.y=400; larva->speed.y=10;
        boss->mBsPcId=55+late; boss->health=12;
        boss->mAction=3; boss->mMode=2; boss->mTonguePulledTimer=1;
        boss->mTongueHitCount=2;
        weapon->mAtType=2;
        impactPhase(false);
        if (late) {
            assert(daBwds_Execute(larva));
            assert(larva->current.pos.y==float(400.+5.-2.7*.375));
            impactPhase(true);
        }
        int n=blows;
        larva->mBodySph[0].mObjTg.mRPrm=1;
        boss->mTongueSph.mObjTg.mRPrm=1;
        molgeraHit(boss);
        assert(daBwds_Execute(larva)==!late);
        assert(blows==n+2 && boss->mTongueHitCount==3 && boss->health==11 &&
            boss->mTongueNoHitTimer==6 && boss->mTongueHitShakeTimer==20);
        assert(larva->health==3 && larva->mKnockbackDist==40 && larva->mNoDamageTimer==6);
        if (!late) assert(larva->current.pos.z==-20 && (larva->mBodySph[0].mObjAt.mSPrm&1));
        assert(!larva->mBodySph[0].mObjTg.mRPrm && !boss->mTongueSph.mObjTg.mRPrm);
        molgeraHit(boss);
        assert(blows==n+2);
        for (int half=1;half<=12;++half) {
            bool close=late ^ (half&1);
            impactPhase(close);
            larvaHit(larva,!close);
            sandStep::Timer::tick(boss->mBsPcId,boss->mTongueNoHitTimer,!close);
            assert(larva->mNoDamageTimer==6-half/2 && boss->mTongueNoHitTimer==6-half/2);
            assert(larva->mHitShakeTimer==15-half/2 && blows==n+2);
        }
        weapon->mAtType=0x8000;
        boss->mTongueSph.mObjTg.mRPrm=1;
        molgeraHit(boss);
        assert(boss->mTongueHooked && boss->mMode==0 && boss->mTongueHitCount==3 && blows==n+2);
    }
    assert(frames==2 && poses==2);
    std::puts("PASS sand impact phases");
}

static void step(bool close) {
    wwhd_t60_tick30=close;
    wwhd_t60_first=!close;
    if (mode!=2) ++wwhd_t60_step_counter;
    wwhd_t60_dt=wwhd_t60_steps==2 ? .5f : 1.f;
    const float incoming=wwhd_t60_dt;
    assert(daBwdg_Execute(sand) && t60::dt()==incoming && cpu.r[1]==0xfff00);
}
static bool physical() { return fork60::surface_rate::physical(gabi::ea(sand)); }
static void terrain() {
    sand->mBsPcId=72;
    boss->mBsPcId=90;
    boss->mInitState=2;
    sand->mpBgW=gabi::at<dBgW>(0x60000);
    sand->mWavePhase=32760;
    boss->mAction=1;
    boss->mWaveSpeed=251;
    boss->mSandBaseY=400;
    boss->mWaveStepRate=1;
    boss->mSandDentDepth=-.75f;
    mesh->m_id=9;
    mesh->__vtbl=gabi::at<HfVtable>(0x10044560);
    mesh->mFlags=0x33;
    mesh->pm_vtx_tbl=sand->getPos();
    mesh->mBackVtx=back;
    auto* data=gabi::at<HfData>(0x70000);
    mesh->pm_bgd=data;
    data->m_v_num=0x1081;
    // One cell of the grid is enough for the two plane orientations.
    mesh->m_gridx=mesh->m_gridz=1;
    mesh->mNormalY=130;
    mesh->mpTriMap=gabi::at<be<u16>>(0x70100);
    mesh->mpTriMap.get()[1]=1;
    data->m_t_num=2;
    auto* tri=gabi::at<cBgD_Tri_t>(0x70200);
    data->m_t_tbl=tri;
    mesh->pm_tri=gabi::at<cBgW_TriElm>(0x70300);
    tri[0].vtx1=1; tri[0].vtx2=65;
    tri[1].vtx0=1; tri[1].vtx1=66; tri[1].vtx2=65;
    auto* v=sand->getPos();
    for(int i=0;i<0x1081;++i) v[i].set(130*(i%65),400,130*(i/65));
    sand->mWaveHeight[1]=-650; v[1].y=-250;
    std::memcpy(static_cast<void*>(control),sand,sizeof(*control));
    for(int k=0;k<16;++k) {
        boss->mWaveSpeed=(k%2 ? -313 : 251);
        if(k==4) boss->mSandDentDepth=.35f;
        float old=v[0].y;
        int before=moves;
        step(false);
        hybridCheck("sand-mid",physical() && moves==before+1 && copies==moves && planes==moves*2 &&
            back[0].y==old && slope==v[1].y-v[0].y && sand->mFrameCounter==k,"mesh at %d",k);
        if(!k) {
            hybridCheck("sand-mid",v[0].y==395.5f,"half cap %.6f",float(v[0].y));
            const double want=400+(-650)+(1-std::sqrt(.5))*
                (650+std::sin(s16(32760+125+26000)*rad)*std::min(30.,10+2870*.00667)-.75*28.7*28.7);
            hybridCheck("sand-mid",std::abs(v[1].y-want)<.0002,"unclamped wave %.7f ref %.7f",float(v[1].y),want);
        }
        float mid=v[0].y;
        mode=2; step(false);
        hybridCheck("sand-mid",moves==before+1 && v[0].y==mid,"display changed terrain");
        mode=1;
        if(k==7) boss->mWaveStepRate=.2f;
        step(true);
        wwhd_t60_dt=1;
        wave_cont(control,0);
        hybridCheck("sand-close",back[0].y==mid && physical() && moves==before+2 &&
            sand->mFrameCounter==k+1 && sand->mWavePhase==control->mWavePhase &&
            !std::memcmp(sand->mWaveHeight,control->mWaveHeight,sizeof(sand->mWaveHeight)) &&
            !std::memcmp(v,control->getPos(),sizeof(sand->mBwdgPacket.mPos)),"end drift %d",k);
    }
    int before=moves;
    boss->mDemoMode=100; step(false);
    hybridCheck("sand-gate",!physical() && before==moves,"demo");
    boss->mDemoMode=0; mesh->mFlags=0xb3; step(false);
    hybridCheck("sand-gate",!physical() && before==moves,"locked");
    mesh->mFlags=0x33; liveBoss=nullptr; step(false);
    hybridCheck("sand-gate",!physical() && before==moves,"teardown retained old owner");
    liveBoss=boss; boss->mBsPcId=91; step(true);
    hybridCheck("sand-gate",!physical() && before==moves,"reused boss address");
    boss->mBsPcId=90; mode=0; step(false);
    hybridCheck("sand-gate",before==moves,"legacy midpoint");
    step(true);
    hybridCheck("sand-gate",before+1==moves,"legacy close");
    mode=1; wwhd_t60_steps=1; step(true);
    hybridCheck("sand-gate",!physical() && before+2==moves,"single step");
    boss=nullptr; liveBoss->mBsPcId=92;
    wwhd_t60_steps=2; step(false);
    hybridCheck("sand-gate",!physical() && before+2==moves,"unseeded floor");
    step(true);
    hybridCheck("sand-gate",physical() && boss==liveBoss && before+3==moves,"new scene binding");
}
static void contacts() {
    wwhd_t60_steps=2;
    wwhd_t60_dt=.5f;
    wwhd_t60_tick30=0;
    wwhd_t60_first=1;
    boss->mAction=3; boss->mMode=2;
    boss->mTonguePulledTimer=45;
    boss->mTongueTipPos.set(5,310,8);
    int probes=0;
    auto tip=[&] {
        hybridMolgera::tongue(boss,1200, [&](const cXyz& p) {
            ++probes;
            assert(p.x==5 && p.y==310 && p.z==8);
            return 350.f;
        },[](be<float>* y,float h) { sandChase(y,h+30,.1f,2.f); });
    };
    tip();
    hybridCheck("sand-tongue",boss->eyePos.y==311 && boss->attention_info.position.y==331 &&
        boss->mTongueSph.mSph.mCenter.y==311 && boss->mTonguePulledTimer==45 &&
        boss->mTongueTipPos.y==310,"pulled tongue or timer");
    boss->mTongueHooked=1; tip(); boss->mTongueHooked=0;
    boss->mTongueNoHitTimer=1; tip(); boss->mTongueNoHitTimer=0;
    boss->mTongueSph.mObjTg.mRPrm=1; tip(); boss->mTongueSph.mObjTg.mRPrm=0;
    boss->mTonguePulledTimer=1; tip(); boss->mTonguePulledTimer=2;
    boss->mTonguePulledPos.x=1201; tip(); boss->mTonguePulledPos.x=0;
    mode=0; tip(); mode=2; tip(); mode=1;
    hybridCheck("sand-tongue",probes==1,"held or ineligible tip stepped");
    auto* link=gabi::at<fopAc_ac_c>(0x90000);
    auto* hook=gabi::at<daHookshot_c>(0xa0000);
    link->mBsPcId=4;
    hook->mProfName=0xa9; hook->mBsPcId=55; hook->mInitState=2;
    hook->mParameters=daHookshot_c::Mode_Return; hook->mChainCnt=30;
    hook->current.pos.set(220,290,-55);
    boss->mTongueHooked=1; boss->mHitOwnerId=55; boss->mTongueNoHitTimer=5;
    auto track=[&]{ hybridMolgera::returning(boss,link,hook,50,sandChase); };
    track();
    gabi::store<u32>(0x96594,0xa0000);
    mode=0; track(); mode=2; track(); mode=1;
    held=4; track(); held=55; track(); held=~0u;
    boss->mTongueSegLength=51; track(); boss->mTongueSegLength=42;
    hook->mBsPcId=56; track(); hook->mBsPcId=55;
    hook->mChainCnt=9; track(); hook->mChainCnt=30;
    hook->current.pos.set(1,1,1); track(); hook->current.pos.set(220,290,-55);
    boss->mTongueNoHitTimer=1; track(); boss->mTongueNoHitTimer=5;
    hook->mParameters=daHookshot_c::Mode_Pull; track(); hook->mParameters=daHookshot_c::Mode_Return;
    hybridCheck("sand-hook",boss->eyePos.y==311,"invalid hook took ownership");
    track();
    hybridCheck("sand-hook",boss->eyePos.x==105 && boss->eyePos.y==290 && boss->eyePos.z==-55 &&
        boss->mTongueSph.mSph.mCenter.x==105 && boss->attention_info.position.y==310 &&
        boss->mTongueNoHitTimer==5 && boss->mTonguePulledTimer==2 &&
        boss->mTongueHooked && boss->mTongueTipPos.x==5,"return target, seed or protection");
    auto* a=gabi::at<bwds_class>(0x80000);
    a->mAction=ACTION_HOOK_CHANCE; a->mMode=1; a->mTimers[0]=70;
    a->mBsPcId=8;
    a->current.pos.set(30,400,40);
    a->speed.set(2,-10,6);
    auto& p=a->current.pos;
    auto advance=[&](bool closing,float sandY) {
        wwhd_t60_tick30=closing;
        wwhd_t60_first=!closing;
        ++wwhd_t60_step_counter;
        hybridMolgera::airborne(a,false,-5,100,-2.7f,pos_move,[&](float x,float y,float z) {
            assert(x==31 && y==395.625f && z==43);
            return sandY;
        });
    };
    advance(false,296);
    hybridCheck("sand-larva",p.y==400 && a->speed.y==-10,"crossed bounce floor");
    advance(false,-1.e9f);
    hybridCheck("sand-larva",p.y==400,"missing support");
    advance(false,295);
    hybridCheck("sand-larva",p.y==395.625f && a->speed.y==-12.5f && a->mTimers[0]==70,
                "move-before-gravity midpoint");
    advance(true,295);
    hybridCheck("sand-larva",p.x==30 && p.y==400 && p.z==40 && a->speed.y==-10 &&
                a->old.pos.y==400,"closing seed");
    advance(false,295);
    wwhd_t60_step_counter+=4; // frozen actor missed a closing pass
    advance(false,295);
    advance(true,295);
    hook_chance(a);
    hybridCheck("sand-larva",p.x==32 && p.y==390 && p.z==46 && a->speed.y==-15 &&
                a->mVulnerable==1 && a->mTimers[0]==70,"native close after pause");
    p.set(30,400,40); a->speed.y=-10;
    advance(false,295);
    a->actor_status=fopAcStts_HOOK_CARRY_e;
    p.set(200,250,300);
    advance(true,295);
    hybridCheck("sand-larva",p.x==200 && p.y==250 && p.z==300,"hook placement overwritten");
    advance(false,295);
    hybridCheck("sand-larva",p.y==250,"carried larva");
}
static void jumps() {
    auto* a=gabi::at<bwds_class>(0x84000);
    auto* ref=gabi::at<bwds_class>(0x88000);
    a->mBsPcId=41;
    auto& p=a->current.pos;
    auto& head=a->mBodySph[0];
    auto sample=[&](bool close) {
        wwhd_t60_tick30=close; wwhd_t60_first=!close;
        ++wwhd_t60_step_counter;
        wwhd_t60_dt=.5f;
        a->old.pos.copy(a->current.pos);
        hybridMolgera::airborne(a,false,-5,100,-2.7f,pos_move,[](float,float,float){return 180.f;});
        assert(t60::dt()==.5f);
        t60w::Guard<bwds_class> guard(a,bwds_t60::ops());
        assert(guard.skip==!close);
        if (!guard.skip) {
            assert(t60::dt()==1);
            activeJump(a);
            guard.model=true;
        }
    };
    for(int state : {2,3}) {
        a->mMode=state; a->mNoDamageTimer=6; a->mTimers[0]=8;
        a->mSandY=180; a->mTurnSpeed=2048; a->mTurnSpeedRate=.5f;
        a->current.angle.y=0; a->speedF=24; a->speed.set(-5,9,0);
        a->mTargetPos.set(2000,400,0); p.set(0,400,0);
        a->mVulnerable=0; head.mObjAt.mSPrm=0; head.mObjCo.mSPrm=0;
        mode=0; sample(false); mode=2; sample(false); mode=1;
        held=41; sample(false); held=~0u;
        head.mObjTg.mRPrm=1; sample(false); head.mObjTg.mRPrm=0;
        head.mObjAt.mRPrm=1; sample(false); head.mObjAt.mRPrm=0;
        a->actor_status=fopAcStts_HOOK_CARRY_e; sample(false); a->actor_status=0;
        hybridCheck("sand-jump",p.y==400 && a->speed.y==9,"held, hit or legacy motion");
        std::memcpy(static_cast<void*>(ref),a,sizeof(*a));
        for(int k=0;k<10;k++) {
            float x=p.x,y=p.y,z=p.z,vy=a->speed.y,rate=a->mTurnSpeedRate;
            short angle=a->current.angle.y;
            wwhd_t60_dt=1;
            activeJump(ref);
            sample(false);
            hybridCheck("sand-jump",p.x==x+.5f*ref->speed.x && p.z==z+.5f*ref->speed.z &&
                p.y==float(double(y)+.5*vy-.375*2.7) && a->speed.y==vy-1.35f &&
                a->current.angle.y==angle && a->mTurnSpeedRate==rate &&
                a->mNoDamageTimer==6 && a->mTimers[0]==8 &&
                !!(head.mObjAt.mSPrm&1)==(k>0 && state==2) &&
                !!(head.mObjCo.mSPrm&1)==(k>0 && state==2) && a->mVulnerable==(k>0),
                "midpoint state %d frame %d",state,k);
            sample(true);
            assert(a->old.pos.y==y && t60::dt()==.5f);
            hybridCheck("sand-jump",a->mMode==ref->mMode &&
                !std::memcmp(&a->current,&ref->current,sizeof(a->current)) &&
                !std::memcmp(&a->speed,&ref->speed,sizeof(a->speed)) &&
                a->mTurnSpeedRate==ref->mTurnSpeedRate && !!(head.mObjAt.mSPrm&1)==(state==2),
                "close state %d frame %d",state,k);
        }
    }
}
int main() {
    SetErrorMode(3);
    assert(VirtualAlloc(PPC_MEM_BASE,0x100000,0x3000,4)==PPC_MEM_BASE);
    for (auto addr : {0x101f0000u,0x10460000u})
        assert(VirtualAlloc(PPC_MEM_BASE+addr,0x20000,0x3000,4)==PPC_MEM_BASE+addr);
    gabi::cpu=&cpu; cpu.r[1]=0xfff00;
    terrain();
    contacts();
    jumps();
    impacts();
    return hybridResults();
}
extern "C" { unsigned wwhd_fork_hit_stop_steps=0; }
