// Production movement, action, result consumption, sword and clock branches.
// Services use cardinal motion and a floor with an optional wall.
#include "d/actor/d_a_gnd_main.h"
#include "d/actor/d_a_gnd_move.h"
#include "d/actor/d_a_gnd_hybrid.h"
#include "d/actor/d_a_gnd_t60.h"
#include "d/actor/d_a_gnd_step.h"
#include "hybrid_checks.h"
#include <cmath>
#include <cstdlib>
#include <initializer_list>
extern "C" __declspec(dllimport) void* __stdcall VirtualAlloc(void*, size_t, unsigned long, unsigned long);
extern "C" void ppc_trap(Cpu*, u32 x) { std::fprintf(stderr,"trap %x\n",x); std::abort(); }
void gmem_stack_fresh(u32 ea,u32 n,u32) { std::memset(PPC_MEM_BASE+ea,0,n); }
u32 wwhd_t60_steps=2, wwhd_t60_first, wwhd_t60_tick30, wwhd_t60_step_counter, wwhd_t60_stepk;
u32 wwhd_fork_hit_stop_steps;
float wwhd_t60_dt;
static unsigned mode=1, latch;
extern "C" unsigned wwhd_fork_hybrid(){return mode;}
extern "C" void wwhd_t60py_swap_begin(){}
extern "C" void wwhd_t60py_swap_end(){}
extern "C" void wwhd_t60_whole_picture(u32){}
extern "C" void wwhd_t60_latch_set(u32 k,u32 t){if(k==kingStep::commandKey) latch=t;}
extern "C" int wwhd_t60_latch_pending(u32 k,u32 t){
    if(k==kingStep::commandKey && latch==t) return 1;
    latch=~0u; return 0;
}
extern "C" int wwhd_t60_pic_on(){return 0;}
extern "C" void wwhd_t60_pic_record(u32,const void*,int,const float*,
    void (*)(u32,const void*,const float*,int),void (*)(u32,const void*,float*)){std::abort();}
extern "C" int wwhd_t60_fs_read(u32,int,void*){return 0;}
extern "C" void decomp_lcall(Cpu*,u32 addr,u32,uint64_t*){ppc_trap(nullptr,addr);}
void gmem_call(Cpu*,u32 addr,int,int,int){ppc_trap(nullptr,addr);}
static auto* a=gabi::at<gnd_class>(0x10000);
static auto* plr=gabi::at<fopAc_ac_c>(0x15000);
static auto* zelda=gabi::at<fopAc_ac_c>(0x20000);
static auto& l_moveHio=*gabi::at<GndMoveHioHD>(0x27000);
static auto& l_execHIO=*gabi::at<gndExecHIO>(0x27000);
static auto* src=gabi::at<dCcD_GObjInf>(0x28000);
static auto* owner=gabi::at<fopAc_ac_c>(0x29000);
static int counts, starts, swings, rolls, damageEvents, landings, shock, swordSets;
static bool guard, wall;
static float jointZ;
static short yaw;
static int l_swordJoints[2]={4,7},l_swordBaseJoints[2]={27,45},l_swordAttackTypes[16]={};
static float bound(float x,float lim){return std::fmax(-lim,std::fmin(lim,x));}
static void chase(be<f32>* f,float goal,float gain,float cap){ *f = *f + bound((goal-*f)*gain,cap); }
static void turn(be<s16>* f,s16 goal,int ratio,s16 cap){*f=short(*f+int(bound(short(goal-*f)/ratio,cap)));}
static s16 angle(float x,float z){return s16(std::atan2(x,z)*32768/3.14159265);}
static void matrix(const cXyz* in,cXyz* out){
    float sin=std::sin(yaw*3.141592653589793/32768),cos=std::cos(yaw*3.141592653589793/32768);
    out->set(in->x*cos+in->z*sin,in->y,jointZ+in->z*cos-in->x*sin);
}
static void add(const cXyz* p,const cXyz* q,cXyz* r){r->set(p->x+q->x,p->y+q->y,p->z+q->z);}
static void subtract(const cXyz* p,cXyz* r,const cXyz* q){r->set(p->x-q->x,p->y-q->y,p->z-q->z);}
static void terrain(gnd_class* g){
    ++counts;
    if(g->current.pos.y<0){g->current.pos.y=0; g->speed.y=0; ++landings;}
    if(wall && g->current.pos.z>2) g->current.pos.z=2;
    jointZ=g->current.pos.z+10*(g->mpMorf->mFrameCtrl.mFrame+t60::dt());
}
void anm_init(gnd_class* g,int,f32,u8,f32,int){
    ++starts; g->mpMorf->mFrameCtrl.mFrame=0; g->mpMorf->mFrameCtrl.mState=0;
}
void wait_set(gnd_class*){++starts;}
void splash_set(gnd_class*){++swings;}
void finish(gnd_class*){}
void demowait(gnd_class*){}
void yawait(gnd_class* g){g->current.pos.y=0;}

static auto* sourceObj(){return src;}
static auto* deal(gnd_class* g,CcAtInfo_gnd* info){++damageEvents; g->health=g->health-4;info->mResultingAttackType=0;return owner;}
static unsigned hits;
#undef REG0_F
#undef REG0_S
#undef REG_S
#undef REGF
#undef REG_F
#define REG_F(x,y) 0.f
#define REG0_F(x) 0.f
#define cXyz_pl(a,b,c) add(a,c,b)
#define gndMoveChangeBgmStatus(...) ((void)0)
#define gndMoveEmitterTransform(...) ((void)0)
#define dComIfG_getObjectRes(...) nullptr
#define gnd_btkAnm_init(...) ((void)0)
#define REG0_S(x) 0
#define REGF(x) 0.f
#define REG_S(x,y) 0
#define mainHIO() gabi::at<gndMainHIO>(0x27000)
#define cLib_addCalc2 chase
#define cLib_addCalc0(x,y,z) chase(x,0,y,z)
#define cLib_addCalcAngleS2 ::turn
#define cM_atan2s ::angle
#define mDoMtx_YrotS(m,y) (yaw=(y),jointZ=0)
#define mDoMtx_YrotM(m,y) (yaw=(y))
#define MtxPosition matrix
#define MtxTrans(x,y,z,m) (jointZ=z)
#define PSMTXCopy(...) (yaw=0)
#define PSVECAdd add
#define cXyz_mi subtract
#define PSVECSquareMag(p) ((p)->x*(p)->x+(p)->y*(p)->y+(p)->z*(p)->z)
#define std_sqrtf std::sqrt
#define fpcM_Search(...) ((void*)nullptr)
#define dComIfGp_getPlayer(i) plr
#define dComIfGp_get() gabi::at<u8>(0x30000)
#define dComIfGp_ea() 0x70000
#define fopAcM_searchActorDistance(a,b) (std::abs((b)->current.pos.z-(a)->current.pos.z))
#define fopAcM_searchActorAngleY(a,b) angle((b)->current.pos.x-(a)->current.pos.x,(b)->current.pos.z-(a)->current.pos.z)
#define dComIfGp_getVibration() plr
#define gndMain_startShock(...) (++shock)
#define gnd_GetAtHitObj(s) src
#define gnd_morfIsStop(m) mv_isStop(m)
static inline bool mv_isStop(mDoExt_McaMorf*);
#define gnd_monsSeStart(...) ((void)0)
#define gnd_monsSeStart_noActorCheck(...) ((void)0)
#define gnd_def_se_set(...) ((void)0)
#define gnd_SordFlush_set(...) ((void)0)
#define gnd_JUTReport(...) ((void)0)
#define gnd_defenceAnm(i) 0
#define gnd_emitterColor(...) ((void)0)
#define gnd_cc_at_check deal
#define daPy_vfunc3C(p) guard
#define dComIfGp_particle_set(...) nullptr
#define cM_rndF(x) (++rolls, .9f*(x))
#define cM_rndFX(x) (++rolls,0.f)
#define mv_se_eye(...) ((void)0)
#define mv_se(...) ((void)0)
#define mv_mons_se(...) ((void)0)
#define mv_mons_se_eye(...) ((void)0)
#define Move() m_dmg=0
#define ChkTgHit() mObjTg.mRPrm
#define ChkAtHit() mObjAt.mRPrm
#define gndExec_move(g) (jointZ=0,gnd_move(g))
#define dComIfG_Ccsp_Set(s) (++swordSets)
#include "motion.inc"

static void reset(int action,int m,int frame=0){
    static u32 id=40;
    std::memset(PPC_MEM_BASE+0x10000,0,0x21000);
    a->mBsPcId=++id;
    a->mpMorf=gabi::at<mDoExt_McaMorf>(0x13000);
    a->mpMorf->mFrameCtrl.mFrame=frame;
    a->mpMorf->mFrameCtrl.mRate=1;
    execFields(a)->mBgmParam=1;
    moveState(a).mAction=action; moveState(a).mMode=m;
    mainFields(a)->mTurnBlend=1;
    moveState(a).mTurnRate=2000;
    a->health=75;
    a->gravity=-5;
    plr->current.pos.z=600;
    mainFields(a)->mTargetPos.z=1000;
    plr->mProcName=0xa8;
    owner->mProcName=0xa8;
    src->mStts=gabi::at<dCcD_Stts>(0x2c000);
    src->mStts->mp_actor=owner;
    l_moveHio.mMoveSpeed=11; l_moveHio.mNearDistance=400; l_moveHio.mFarDistance=1000;
    l_moveHio.mJumpGravity=-2; l_moveHio.mJumpY=20; l_moveHio.mJumpSpeed=25;
    l_moveHio.mComboSwingSpeed=5; l_moveHio.mComboParryStart=6; l_moveHio.mComboParryEnd=10;
    mainHIO()->mDamageWait=70; mainHIO()->mFinishActive=1; mainHIO()->mFinishEnd=30;
    counts=starts=swings=rolls=damageEvents=landings=shock=swordSets=0;
    wall=guard=false; mode=1;
}
static void step(bool close,float dt=.5f){
    wwhd_t60_tick30=close; wwhd_t60_first=!close; wwhd_t60_stepk=close?2:1;
    wwhd_t60_dt=dt; ++wwhd_t60_step_counter;
    daGnd_Execute(a);
    for(auto* s:{&a->mWeponSph[0],&a->mWeponSph[1],&a->mHeadSph,&a->mChestSph}){
        s->mObjTg.mRPrm=0;s->mObjAt.mRPrm=0;
    }
    a->mCyl.mObjTg.mRPrm=0;
    if(wwhd_t60_dt!=dt)std::abort();
}
static void paths(){
    reset(0,3,12);
    for(int n=1;n<=39;++n){
        step(n%2==0);
        double t=n*.5;
        hybridCheck("king-arc",a->current.pos.y==40*t-2*t*(t-1) && a->speed.y==20-2*t &&
                    a->current.pos.z==25*t && swings==1 && counts==n,"step=%d y=%g",n,float(a->current.pos.y));
    }
    reset(0,1);
    step(false);
    hybridCheck("king-travel",a->speedF==3 && a->current.pos.z==2.25f && a->current.pos.y==0,"first stroke");
    step(true);
    hybridCheck("king-travel",a->speedF==6 && a->current.pos.z==6,"end");
    reset(0,1);wall=true;step(false);wall=false;step(true);
    hybridCheck("king-travel",a->current.pos.z==5.75f,"wall correction lost: z=%g",float(a->current.pos.z));
    reset(0,4,12); a->current.pos.y=2; a->speed.y=-6;
    step(false);step(true);
    hybridCheck("king-travel",a->current.pos.y==0 && landings==1,"landing y=%g",float(a->current.pos.y));
    reset(1,2,6);step(false);plr->current.pos.x=600;step(true);
    hybridCheck("king-travel",a->current.angle.y>0 && a->current.angle.y<=1000 &&
        a->current.pos.x>0 && a->current.pos.z<5,"yaw=%d x=%g",int(a->current.angle.y),float(a->current.pos.x));
    reset(0,1);step(false,1.f);
    hybridCheck("king-entry",a->current.pos.z==6 && a->speedF==6,"create");
    reset(0,1);step(true);
    hybridCheck("king-entry",a->current.pos.z==6 && a->speedF==6,"orphan close");
    reset(0,1);step(false);a->mBsPcId=998;step(true);
    hybridCheck("king-entry",a->current.pos.z==11.25f,"reuse z=%g",float(a->current.pos.z));
}
static void combat(){
    reset(1,3,6);
    for(int n=0;n<2;n++){
        step(n);
        hybridCheck("king-combo",a->mBtAttackType==1 && swordSets==2*(n+1) &&
            (a->mWeponSph[0].mObjAt.mSPrm&1) && (a->mWeponSph[1].mObjAt.mSPrm&1) &&
            a->mWeponSph[0].mSph.mCenter.z==65+5*n+2.5f*(n+1),
            "step=%d z=%g type=%d",n,float(a->mWeponSph[0].mSph.mCenter.z),int(a->mBtAttackType));
    }
    reset(5,2,6);step(false);step(true);
    hybridCheck("king-last",a->mBtAttackType==4 && (a->mWeponSph[1].mObjAt.mSPrm&1),"finisher");
    reset(5,2,6);step(false);
    mainPlayer(plr)->mNoResetFlg1=0x20000000;
    step(true);
    hybridCheck("king-last",moveState(a).mAction==30 && !a->mBtAttackType,"late type 4");
    reset(4,6,12);zelda->current.pos.z=500;
    step(false);
    hybridCheck("king-arc",a->current.pos.y==10.125f && a->speed.y==9.75f && swings==1,"Zelda launch");
    step(true);
    hybridCheck("king-arc",a->current.pos.y==20 && a->speed.y==9.5f && swings==1,"Zelda launch close");
    reset(4,11,2);zelda->current.pos.z=500;
    auto* request=reinterpret_cast<GndMoveZeldaHD*>(zelda);
    step(false);
    hybridCheck("king-entry",!request->mHitRequest && !moveState(a).mDemoMode,"early knockdown");
    step(true);
    hybridCheck("king-entry",request->mHitRequest==1 && moveState(a).mDemoMode==4 && shock==1,
        "knockdown handshake");
    reset(3,2,0); execFields(a)->mGuardTimerAlt=1;
    step(false);
    hybridCheck("king-combo",a->mBtAttackType==2 && execFields(a)->mGuardTimerAlt==1,"early expiry");
    step(true);
    hybridCheck("king-combo",a->mBtAttackType==2 && !execFields(a)->mGuardTimerAlt,"close lost");
    step(false);
    hybridCheck("king-combo",a->mBtAttackType!=2,"stale type");
    reset(1,3,11);step(false);
    hybridCheck("king-combo",!a->mBtAttackType,"late parry");
    reset(3,2,4);plr->current.pos.y=50;step(false);
    hybridCheck("king-cut",!(a->mWeponSph[0].mObjAt.mSPrm&1),"too high");
    plr->current.pos.y=49;step(true);
    hybridCheck("king-cut",(a->mWeponSph[0].mObjAt.mSPrm&1),"descended");
    reset(10,10,4);
    mainFields(a)->mWaitTimer=6;
    step(false);
    hybridCheck("king-block",!(a->mWeponSph[0].mObjAt.mSPrm&1) &&
       !(a->mHeadSph.mObjTg.mSPrm&1) && mainFields(a)->mInvulnerabilityTimer==10,"guard mid");
    step(true);
    hybridCheck("king-block",!(a->mWeponSph[1].mObjAt.mSPrm&1) &&
       !(a->mCyl.mObjTg.mSPrm&1) && mainFields(a)->mInvulnerabilityTimer==9,"guard close");
    reset(3,2,4); moveState(a).mFightPhase=1; a->health=27;
    a->mHeadSph.mObjTg.mRPrm=1; step(false);
    hybridCheck("king-damage",a->health==25 && moveState(a).mFightPhase==1,"premature phase");
    step(true);
    hybridCheck("king-damage",moveState(a).mFightPhase==2 && mainFields(a)->mDamageRequest==2,
       "phase missing");
    reset(3,2,4); moveState(a).mFightPhase=1; a->health=27;
    a->mHeadSph.mObjTg.mRPrm=1;step(false);
    ++wwhd_t60_step_counter;++wwhd_fork_hit_stop_steps;
    step(false);
    hybridCheck("king-damage",moveState(a).mFightPhase==2 && mainFields(a)->mDamageRequest==2,
        "stopped phase transition lost");
    reset(1,3,6);step(false);
    wwhd_t60_step_counter+=2;wwhd_fork_hit_stop_steps+=2;
    step(true);
    hybridCheck("king-entry",a->current.pos.z==5 && a->mBtAttackType==1,
        "stopped pair z=%g",float(a->current.pos.z));
    reset(1,3,6);step(false);wwhd_t60_step_counter+=2;
    moveState(a).mAction=3;moveState(a).mMode=2;a->mpMorf->mFrameCtrl.mFrame=0;
    step(true);
    hybridCheck("king-entry",!a->mBtAttackType && a->mWeponSph[0].mSph.mCenter.y==-9999,"interrupted swing");
    reset(1,3,6);step(false);a->mParameters=0x23;step(true);
    hybridCheck("king-entry",moveState(a).mAction==21 && execFields(a)->mCameraCut==20 &&
        !a->mBtAttackType && !a->mParameters,"reflection handoff");
    reset(1,3,6);a->mParameters=0x23;step(false);
    hybridCheck("king-entry",moveState(a).mAction==21 && !execFields(a)->mCameraCut &&
        !a->mBtAttackType && a->mParameters==0x23 && !swings,"early reflection stops swing");
    step(true);
    hybridCheck("king-entry",execFields(a)->mCameraCut==20 && !a->mParameters &&
        !a->mBtAttackType && !swings,"one camera request at close");
    execFields(a)->mCameraCut=0;step(false);step(true);
    hybridCheck("king-entry",!execFields(a)->mCameraCut,"no repeated reflection request");
    for(bool close:{false,true}){
        reset(1,2,6);guard=true;
        if(close)step(false);
        a->mWeponSph[0].mObjAt.mRPrm=1;
        step(close);
        hybridCheck("king-block",moveState(a).mCounterRequest==1 && shock==1,"phase=%d",close);
        reset(3,2,5);
        if(close)step(false);
        a->mWeponSph[0].mObjTg.mRPrm=1;
        step(close);
        hybridCheck("king-recoil",mainFields(a)->mGuardHits.value==1 && moveState(a).mKnockbackSpeed==26.5f &&
           a->current.pos.z==-15.875f,"phase=%d",close);
        step(!close);
        hybridCheck("king-recoil",mainFields(a)->mGuardHits.value==1 && moveState(a).mKnockbackSpeed==23 &&
           a->current.pos.z==-30,"phase=%d",close);
        reset(3,2,5);
        if(close)step(false);
        a->mHeadSph.mObjTg.mRPrm=1;
        step(close);
        hybridCheck("king-damage",a->health==71 && damageEvents==1 && moveState(a).mMode==6 && starts==1 &&
            moveState(a).mAction==11 && !a->mBtAttackType,"phase=%d",close);
        for(int i=1;i<=14;i++){
            a->mHeadSph.mObjTg.mRPrm=1;
            step(close^(i%2));
            hybridCheck("king-protection",damageEvents==1+(i==14),"phase=%d step=%d",close,i);
        }
    }
}
void kingPrincess();
extern "C" __declspec(dllimport) unsigned __stdcall SetErrorMode(unsigned);
int main(){
    SetErrorMode(3);
    for(auto ea:{0u,0x101f0000u}){
        auto* p=PPC_MEM_BASE+ea;
        if(VirtualAlloc(p,ea?0x10000:0x300000,0x3000,4)!=p)return 2;
    }
    Cpu cpu{};gabi::cpu=&cpu;cpu.r[1]=0x50000;
    paths();combat();kingPrincess();
    return hybridResults();
}
