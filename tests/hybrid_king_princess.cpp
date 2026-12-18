// Zelda exercise. The line, hit flags, terrain and matrix are services.
#include "d/actor/d_a_pz.h"
#include "d/actor/d_a_pz_t60.h"
#include "d/actor/d_a_gnd_step.h"
#include "hybrid_checks.h"
#include <cmath>
#include <initializer_list>

static auto* pz=gabi::at<daPz_c>(0x32000);
static auto* source=gabi::at<PzArrowHD>(0x36000);
static auto* playerActor=gabi::at<PzPlayerHD>(0x38000);
daPz_HIO_c& l_HIO=*gabi::at<daPz_HIO_c>(0x3a000);
static auto* hitObject(){ return gabi::at<dCcD_GObjInf>(0x3b000); }
static int sets, order, corrections, reactions, modeAnimations;
static bool event;
static float submitted;
static void posMove(daPz_c* a){
    a->current.pos.z=a->current.pos.z+a->speedF*t60::dt();
    order=1;
}
static void add(cXyz* a,cXyz* b,cXyz* c){c->set(a->x+b->x,a->y+b->y,a->z+b->z);}
static void chase(be<f32>* f,float target,float gain,float cap){
    *f=*f+std::fmin(cap,std::fmax(-cap,(target-*f)*gain));
}
static void collision(daPz_c* a){
    if(order!=2)std::abort();
    ++sets;submitted=a->current.pos.z;
}
void daPz_c::modeProc(s32,s32 mode){ mMode=mode; ++reactions; }
static void correction(){ if(order!=1)std::abort(); ++corrections;order=2; }
static int count(be<s32>* t){ if(*t)*t=*t-1;return *t; }
#undef REG12_S
#define REG12_S(x) 1
#define REG12_F(x) 0.f
#define pzCheckActorInFan(...) false
#define pzDLib_setCirclePath(p) (mCircleAngle = mCircleAngle+mCircleAngleSpeed)
#define Move() m_dmg=0
#define ChkTgHit() mObjTg.mRPrm
#define ChkGroundHit() m_flags
#define ChkWallHit() m_flags
#define CrrPos(...) m_flags=0;correction()
#define setCollision(...) collision(this)
#define dComIfGp_getPlayer(i) playerActor
#define dComIfGp_getLinkPlayer() playerActor
#define pzCLib_calcTimer_u8(t) 0
#define pzCLib_calcTimer count
#define pzDef_se_set(...) ((void)0)
#define pzDKy_SordFlush_set(...) ((void)0)
#define dPa_control_set(...) ((void)0)
#define fopAcM_monsSeStart(...) ((void)0)
#define fopAcM_searchActorAngleY(...) 0
#define grappleDrop(...) std::abort()
#define cM_rndF(x) 90.f
#define cLib_targetAngleY(...) 0
#define cLib_addCalcAngleS2(...) ((void)0)
#define cLib_distanceAngleS(...) ((void)0)
#define mDoMtx_YrotS(...) ((void)0)
#define PSMTXMultVec(m,i,o) (o)->copy(*(i))
#define PSVECAdd add
#define cLib_addCalc0(s,g,c) chase(s,0,g,c)
#define cLib_addCalc2 chase
#define setSimpleLand(...) ((void)0)
#define pzLineSet(...) ((void)0)
#define cBgS_LineCross(...) 0
#define lookAtPlayer(...) ((void)0)
static float distXZ(cXyz* p,cXyz* q){return std::abs(p->z-q->z);}
#define cM_ssin(x) 0.f
#define cM_scos(x) 1.f
#define isNearForDodge(...) false
#define setAnm(...) (++modeAnimations)
#define fopAcM_posMoveF(a,b) posMove(a)
#define dComIfGp_event_runCheck() event
#include "princess.inc"
static void step(bool close){
    wwhd_t60_tick30=close;wwhd_t60_first=!close;wwhd_t60_stepk=close?2:1;
    ++wwhd_t60_step_counter;
    wwhd_t60_dt=.5f;
    pz->_execute();
    pz->mCyl.mObjTg.mRPrm=0;
}
static void reset(int m){
    static unsigned id=180;
    std::memset(PPC_MEM_BASE+0x32000,0,0xc000);
    pz->mBsPcId=++id;
    pz->mMode=m;
    pz->mModeTimer=20;
    pz->mAttackWaitTimer=10;
    pz->mFollowPos.z=800;
    pz->mGanondorfPosCurrent.z=800;
    l_HIO.mMoveSpeed=20;
    l_HIO.mHitCooldown=3;
    l_HIO.mGanondorfHitLimit=4;
    event=false;
    sets=corrections=modeAnimations=reactions=0;
}
void kingPrincess(){
    for(int dir:{-1,1}){
        reset(daPz_c::MODE_MOVE);
        pz->mCircleDir=dir;
        step(false);
        hybridCheck("king-circle",submitted==1.5f && pz->mCircleAngle==168*dir &&
            pz->mModeTimer==20 && !modeAnimations,"mid direction=%d",dir);
        step(true);
        hybridCheck("king-circle",submitted==4 && pz->mCircleAngle==337*dir &&
            pz->mModeTimer==19 && modeAnimations==1,"end direction=%d",dir);
    }
    reset(daPz_c::MODE_FOLLOW);
    for(int i=1;i<=4;++i){
        step(i%2==0);
        float t=.5f*i;
        hybridCheck("king-follow",pz->speedF==4*t && submitted==2*t*(t+1) && sets==i && corrections==i &&
            modeAnimations==i/2 && pz->mModeTimer==20-i/2 && pz->mAttackWaitTimer==10-i/2,
            "step=%d speed=%g z=%g",i,float(pz->speedF),submitted);
    }
    event=true;step(false);
    hybridCheck("king-follow",sets==4 && corrections==5,"event supplied cylinder");
    reset(daPz_c::MODE_DOWN);
    pz->mCyl.mObjTg.mRPrm=1;
    step(false);
    hybridCheck("king-unread",!sets && !reactions,"down cylinder resubmitted");
    reset(daPz_c::MODE_BACK_STEP);
    pz->mStepSpeed=12;
    step(false);
    hybridCheck("king-dodge",submitted==-6 && !reactions,"midpoint");
    step(true);
    hybridCheck("king-dodge",submitted==-12 && !reactions,"close");
    for(bool close:{false,true}){
        reset(daPz_c::MODE_ATTACK);
        if(close)step(false);
        source->mProcName=fpcNm_GND_e;
        hitObject()->mAtType=AT_TYPE_SWORD;
        pz->mCyl.mObjTg.mRPrm=1;
        step(close);
        hybridCheck("king-pz-hit",pz->mHitSlideSpeed==60 && reactions==1 &&
            pz->mMode==daPz_c::MODE_DEFEND && pz->mGanondorfHitCount==1,"phase=%d",close);
        for(int i=1;i<=6;++i){
            pz->mCyl.mObjTg.mRPrm=1;
            step(close^(i%2));
            double t=.5*i;
            hybridCheck("king-pz-hit",submitted==-60*t+3.5*t*(t-1) &&
                reactions==1+(i==6),"phase=%d step=%d z=%g",close,i,submitted);
        }
    }
    for(bool reflect:{false,true}){
        reset(daPz_c::MODE_ATTACK);
        source->mProcName=fpcNm_ARROW_e;
        source->mbInactive=1; source->mbReflected=reflect;
        hitObject()->mAtType=AT_TYPE_NORMAL_ARROW;
        pz->mCyl.mObjTg.mRPrm=1;step(false);
        hybridCheck("king-pz-hit",reactions==reflect,"own arrow reflection=%d",reflect);
    }
}
