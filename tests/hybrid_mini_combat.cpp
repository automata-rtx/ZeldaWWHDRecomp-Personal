// Actor procedures linked against local collision, terrain and animation services.
#include "gc_api/gc_api.h"
#include "d/actor/d_a_wz.h"
#include "d/actor/d_a_wz_t60.h"
#include "d/actor/d_a_gm.h"
#include "d/actor/d_a_gm_t60.h"
#include "d/actor/d_a_bk_hybrid.h"
#include "d/actor/d_a_ks.h"
#include "d/actor/d_a_daiocta.h"
#include "d/actor/d_a_daiocta_eye_t60.h"
#include "d/actor/d_a_mini_hybrid.h"
#include "hybrid_checks.h"
#include <algorithm>
#include <cmath>
#include <cassert>
#include <cstring>
extern "C" __declspec(dllimport) unsigned __stdcall SetErrorMode(unsigned);
extern "C" __declspec(dllimport) void* __stdcall VirtualAlloc(void*,size_t,unsigned long,unsigned long);
static Cpu cpu;
static unsigned mode=1;
unsigned wwhd_t60_tick30, wwhd_t60_steps=2, wwhd_t60_first, wwhd_t60_step_counter, wwhd_t60_stepk;
float wwhd_t60_dt=.5f;
extern "C" unsigned wwhd_fork_hybrid() { return mode; }
extern "C" int wwhd_t60_held(unsigned) { return 0; }
static std::unordered_map<unsigned,unsigned> latches;
extern "C" void wwhd_t60_latch_set(unsigned key,unsigned stamp) { latches[key]=stamp; }
extern "C" int wwhd_t60_latch_pending(unsigned key,unsigned stamp) {
    auto it=latches.find(key);
    return it!=latches.end() && it->second==stamp;
}
extern "C" void wwhd_t60py_swap_begin() {}
extern "C" void wwhd_t60py_swap_end() {}
static int pictures;
extern "C" void wwhd_t60_whole_picture(unsigned) { ++pictures; }
extern "C" int wwhd_t60_pic_on() { return 0; }
extern "C" void wwhd_t60_pic_record(unsigned,const void*,int,const float*,
    void(*)(unsigned,const void*,const float*,int),void(*)(unsigned,const void*,float*)) { std::abort(); }
void gmem_stack_fresh(unsigned a,unsigned n,unsigned) { std::memset(PPC_MEM_BASE+a,0,n); }
void ppc_trap(Cpu*,uint32_t) { std::abort(); }
extern "C" void decomp_lcall(Cpu*,u32,u32,uint64_t*) { std::abort(); }
static auto* impact=gabi::at<dCcD_GObjInf>(0x45000);
void gmem_call(Cpu* c,uint32_t addr,int,int,int) {
    if (addr==0x025162A4 || addr==0x02516300) {
        const bool hit=(gabi::at<dCcD_GObjInf>(c->r[3])->mObjTg.mRPrm & 1)!=0;
        c->r[3]=hit ? (addr==0x025162A4 ? 1 : gabi::ea(impact)) : 0;
        return;
    }
    if (addr==0x025e742c || addr==0x02515e50) { c->r[3]=0; return; }
    if (addr==0x025160dc) { c->r[3]=gabi::at<dCcD_GObjInf>(c->r[3])->mObjAt.mRPrm & 1; return; }
    if (addr==0x02018d40) { gabi::at<cM3dGSph>(c->r[3])->mCenter.copy(*gabi::at<cXyz>(c->r[4])); return; }
    if (addr==0x02018c8c) { gabi::at<cM3dGSph>(c->r[3])->mRadius=float(c->f[1].ps0); return; }
    std::fprintf(stderr,"unexpected guest call %08x\n",addr); std::abort();
}
static void phase(bool end) {
    ++wwhd_t60_step_counter;
    wwhd_t60_first=!end;
    wwhd_t60_tick30=end;
    wwhd_t60_stepk=end+1;
    wwhd_t60_dt=.5f;
}
template<class T> static T* reset(u32 addr) {
    auto* a=gabi::at<T>(addr);
    std::memset(static_cast<void*>(a),0,sizeof(T));
    a->mBsPcId=addr+17;
    return a;
}
static float wall=1e6f, ground=-1e6f;
static int probes, submits, shots, reactions, masses, eyes, plays;
static float angle, pitch, center, radius, anim;
static void rotateY(int y) { angle=float(y)*3.14159265f/32768.f; }
static void rotateX(int x) { pitch=float(x)*3.14159265f/32768.f; }
static void rotate(cXyz* v,cXyz* out) {
    out->set(v->z*std::sin(angle)*std::cos(pitch),-v->z*std::sin(pitch),v->z*std::cos(angle)*std::cos(pitch));
}
static void move(fopAc_ac_c* a) {
    a->current.pos.x+=a->speed.x*t60::dt();
    a->current.pos.y+=a->speed.y*t60::dt();
    a->current.pos.z+=a->speed.z*t60::dt();
}
static auto* info=gabi::at<dComIfG_inf_c>(0x60000);
static auto* linkActor=gabi::at<fopAc_ac_c>(0x50000);
#define dComIfGp_get() info
#define dComIfGp_getPlayer(i) linkActor
#define dComIfGs_isSwitch(...) false
#define dComIfGp_getParticle() nullptr
#define dPa_control_set(...) ((void)0)
#define cLib_addCalcAngleS2(...) ((void)0)
#define fopAcM_searchActorAngleY(...) 0
#define dComIfG_Bgsp() nullptr
#define calc_mtx() nullptr
#define mDoMtx_YrotS(m,y) rotateY(y)
#define mDoMtx_XrotM(m,x) rotateX(x)
#define MtxPosition(v,o) rotate(v,o)
#define fopAcM_posMove(a,p) move(a)
#define cM_ssin(a) std::sin(float(a)*3.14159265f/32768.f)
#define std_sqrtf(a) std::sqrt(a)
#define dBgS_ChkMoveBG_wz(...) false
#define daSea_ChkArea(...) false
#define daSea_calcWave(...) 0.f
#define fopAcM_delete(...) std::abort()
#define wz_se(...) ((void)0)
#define wz_followEnd2(...) ((void)0)
#define wz_cbEmitter(...) 0
#define dCcD_GObjInf_ChkAtHit_wz(p) 0
#define dCcD_GObjInf_ChkTgHit(p) ((p)->mObjTg.mRPrm & 1)
#define wz_setCylinderCenter(s,c) center=(c)->y
#define wz_setCylinderHeight(...) ((void)0)
#define wz_setCylinderRadius(...) ((void)0)
#define wz_setSphereCenter(s,c) center=(c)->z
#define wz_setSphereRadius(s,r) radius=(r)
#define cCcS_Set_wz(s) (++submits)
#define dCcMassS_Mng_Set_wz(...) (++masses)
#define wz_morfPlay(a) anim+=t60::dt()
#define wz_morfStopped(a) false
#define draw_SUB(a) ((void)0)
#define action_demo(...) std::abort()
#define action_summon_dousa(...) std::abort()
#define wz_rodEmitterMtx(...) ((void)0)
#define wz_stunSe(...) (++reactions)
#define wz_followEnd(...) ((void)0)
#define wz_monsSe(...) ((void)0)
#define rod_size_set(...) ((void)0)
#define wz_ccAtCheck(a,info) ((a)->health-=1)
#define weapon_shoot(a,k) (++shots)
#define dCcD_GObjInf_ClrTgHit(a) ((a)->mObjTg.mRPrm=0)
#define enemy_piyo_set_wz(...) ((void)0)
#define anm_init(...) ((void)0)
#define cLib_addCalc0(v,r,s) (*(v)=std::max(0.f,float(*(v))-(s)))
#define checkPass(f) mFrame == (f)
static auto& l_debug=*gabi::at<wz::DebugFields>(0x53000);
void BG_check(wz_class* a) {
    ++probes;
    if (a->current.pos.z >= wall) { a->current.pos.z=wall; wz::view<wz::GroundFields>(a)->mAcchFlags=0x10; }
}
#ifndef MINI_MOTHULA_ONLY
#include "wz.inc"
#undef checkPass
#undef draw_SUB
static void wizard() {
    auto* a=reset<wz_class>(0x10000);
    a->mBehaviorType=10; a->mAction=100; a->mMode=100;
    wz::state(a)->mTimers[2]=300;
    for(int i=0;i<12;++i) {
        phase(i%2); daWZ_Execute(a);
        hybridCheck("mini-flight",a->current.pos.z==22.5f*(i+1) && center==a->current.pos.z &&
            radius==25 && probes==i+1 && submits==i+1 && masses==(i+1)/2 &&
            wz::state(a)->mTimers[2]==300-(i+1)/2 && a->speed.z==45 && t60::dt()==.5f &&
            !pictures,"flight sample %d",i);
    }
    for(int side=0;side<2;++side) for(int kind=0;kind<5;++kind) {
        a=reset<wz_class>(0x10000);
        a->mBehaviorType=kind==4?11:10; a->mAction=100; a->mMode=101; a->speedF=45;
        a->mSummonPos.set(0,-300,side?71:49);
        wz::state(a)->mTimers[2]=60;
        for(int i=0;i<2;++i) {
            phase(i);
            if(i==side) {
                a->mBallSph.mGObjAt.mRPrm=kind==0||kind==2;
                a->mBallSph.mObjTg.mRPrm=kind==1||kind==2;
                a->mBallSph.mGObjAt.mHitPos.z=17;
                a->mBallSph.mGObjTg.mHitPos.z=19;
                if(kind==3) wz::view<wz::GroundFields>(a)->mAcchFlags=0x20;
            }
            daWZ_Execute(a);
        }
        hybridCheck("mini-impact",a->mMode==(kind>=3?102:104) && a->speedF==0 &&
            a->current.pos.z==side*22.5f && (kind>=3||a->mBallHitPos.z==(kind==1?19:17)),
            "kind %d phase %d",kind,side);
    }
    a=reset<wz_class>(0x10000);
    a->mBehaviorType=10; a->mAction=100; a->mMode=101; a->speedF=45;
    wall=19; wz::state(a)->mTimers[2]=6;
    phase(false); daWZ_Execute(a); phase(true); daWZ_Execute(a);
    hybridCheck("mini-wall",a->current.pos.z==19 && a->mMode==104 && a->mBallHitPos.z==19,"wall");
    wall=1e6f;
    a=reset<wz_class>(0x10000);
    a->mBehaviorType=1; a->mMode=5; a->mIsMiniBoss=1; a->mEnableSpawnSwitch=255;
    a->mpMorf.v=0x31000; a->mpMorf->mFrameCtrl.mFrame=35; a->mBaseY=100;
    phase(false); daWZ_Execute(a);
    assert(!shots && a->mFuwaAngle==1000 && anim==.5f && a->current.pos.y==center);
    phase(true); daWZ_Execute(a);
    hybridCheck("mini-cast",shots==1 && a->mFuwaAngle==2000 && anim==1 &&
        a->current.pos.y==center,"cast clock");
    for(int side=0;side<2;++side) {
        a=reset<wz_class>(0x10000);
        a->health=6; a->mMode=5; a->mEnableSpawnSwitch=255; a->mpMorf.v=0x31000;
        impact->mAtType=wz::AT_TYPE_BOOMERANG;
        int old=reactions;
        for(int i=0;i<2;++i) {
            phase(i); a->mBodyCyl.mObjTg.mRPrm=(i==side);
            daWZ_Execute(a);
        }
        hybridCheck("mini-interrupt",shots==1 && reactions==old+1 && a->mAction==1 &&
            a->mMode==10 && a->mHitKind==4,"interrupt phase %d",side);
        a->mBodyCyl.mObjTg.mRPrm=0;
        for(int i=0;i<30;++i) {
            phase(i%2); daWZ_Execute(a);
            const double t=(i+1)*.5;
            const double position=t<=1 ? 28*t : 28*t-t*(t-1);
            hybridCheck("mini-stun",a->current.pos.z==position && a->speedF==(t<=1?28:30-2*t) &&
                wz::state(a)->mTimers[0]==76-std::max(1,(i+1)/2),"t=%.1f z=%f",t,float(a->current.pos.z));
        }
    }
    phase(false); mode=2; int n=probes; daWZ_Execute(a); assert(n==probes);
    mode=0; daWZ_Execute(a); assert(pictures==1 && probes==n);
    mode=1;
}

#endif
#undef draw_SUB
#define gm_playerTarget() linkActor
#define GmGuest gabi::at
#define GmHD_cLib_addCalc2_Float(p,t,r,l) (*(p)+=std::clamp(float(t)-float(*(p)),-t60::dt()*(l),t60::dt()*(l)))
#define GmHD_cLib_addCalcAngleS2_ShortTargetStep(p,t,r,l) (*(p)+=std::clamp(int(short((t)-*(p))),-int(t60::dt()*(l)),int(t60::dt()*(l))))
#define GmHD_wing_ret_set(a) ((void)0)
#define GmHD_cLib_addCalcAngleS2_ShortTarget(...) ((void)0)
#define GmHD_cLib_addCalcAngleS2_IntTarget(...) ((void)0)
#define GmHD_cLib_distanceAngleS_IntTarget(...) 0
#define GmHD_cLib_distanceAngleS_ShortTarget(a,b) std::abs(int(a)-int(b))
#define GmHD_cM_atan2s_AngleResult(x,z) short(std::atan2(x,z)*32768.f/3.14159265f)
#define GmHD_sqrtf(v) std::sqrt(v)
#define gm_actionSound(...) ((void)0)
static bool clipEnded;
#define gm_animationStopped(a) clipEnded
#define gm_sin(x) 0.f
enum class GmRotation {YSet, XMultiply};
#define gm_rotate(m,t,a) ((t)==GmRotation::YSet?rotateY(a):rotateX(a))
#define GmHD_MtxPosition(v,o) rotate(v,o)
#define GmHD_fopAcM_posMove(a,p) move(a)
#define GmHD_PSVECAdd(a,b,c) (c)->set((a)->x+(b)->x,(a)->y+(b)->y,(a)->z+(b)->z)
#define GmHD_mDoExt_McaMorf_play(...) anim+=t60::dt()
#define GmHD_draw_SUB(a) (++plays)
void GmHD_BG_check(gm_class* a) {
    ++probes;
    if (a->current.pos.y<=ground) {
        a->current.pos.y=ground; a->speed.y=0; a->mAcch.m_flags=0x20;
    }
}
#define gm_play() (::info)
#define GmHD_cXyz_add(a,b,c) (b)->set((a)->x+(c)->x,(a)->y+(c)->y,(a)->z+(c)->z)
#define GmHD_cM3dGCyl_SetC(s,c) (s)->mCenter.copy(*(c))
#define GmHD_cM3dGSph_SetC(s,c) (s)->mCenter.copy(*(c))
#define GmHD_cM3dGSph_SetR(s,r) (s)->mRadius=(r)
#define GmHD_cM3dGCyl_SetR(s,r) (s)->mRadius=(r)
#define GmHD_cM3dGCyl_SetH(s,h) (s)->mHeight=(h)
#define GmHD_dCcD_GObjInf_ChkTgHit(o) dCcD_GObjInf_ChkTgHit(o)
static bool bodySubmitted;
#define GmHD_cCcS_Set_Cylinder(c,s) (bodySubmitted |= (s)==&actor->mBodyCyl, ++submits)
#define GmHD_cCcS_Set_Sphere(c,s) (++submits)
#define GmHD_dCcMassS_Mng_Set(...) (++masses)
#define GmHD_cosLookup(table,a) std::cos(float(a)*3.14159265f/32768.f)
#define GmHD_fopAcM_searchActorAngleY_StorageWide(a,p) (-32768)
#define GmHD_fopAcM_searchActorDistance(a,p) 450.f
#define gm_currentMatrix() 0
#define GmHD_Line_check(a,v) false
static int babies, childType;
#define GmHD_ks_set_rtn(a) ks_set_rtn(a)
#define GmHD_dComIfGp_getReverb(...) 0
#define GmHD_mDoAud_seStart_SignedID(...) ((void)0)
#define GmHD_fopAcM_createChild(id,parent,type,...) (childType=(type),++babies)
#define GmHD_J3DFrameCtrl_checkPass(c,f) (static_cast<J3DFrameCtrl*>(c)->mFrame==(f))
#define GmHD_cM_atan2s_WideResult(x,z) GmHD_cM_atan2s_AngleResult(x,z)
#define GmHD_cXyz_subtract(a,b,c) (b)->set((a)->x-(c)->x,(a)->y-(c)->y,(a)->z-(c)->z)
#define GmHD_anm_init(...) ((void)0)
#define GmHD_cLib_addCalc0(v,r,s) cLib_addCalc0(v,r,s)
#define dBgS_LinChk_ct(...) ((void)0)
#define gm_lineSet(...) ((void)0)
static unsigned lines;
static bool catchWall;
#define GmHD_cBgS_LineCross(bg,check) (++lines,catchWall && ((check)->mLin.mEnd.set(3,4,5),true))
static struct {float mX[3],mY[3],mZ[3];} l_probeCoordinates{};
static auto& diveHio=*gabi::at<GmHIOHD>(0x39000);
static auto& l_wingPose=*gabi::at<GmWingPose>(0x3a000);
static auto& l_larvaOffsets=*gabi::at<GmLarvaOffsets>(0x3a200);
static unsigned l_larvaOffsetsInitialized, created, damageCalls, draws, statusMoves;
#define gm_hitSound(...) ((void)0)
#define gm_hitParticle(...) ((void)0)
#define gm_groundProbe(...) false
#define gm_cos(x) 1.f
#define GmHD_cM_rnd() (++draws,.75f)
#define GmHD_cM_rndFX(v) (++draws,0.f)
#define GmHD_cM_rndF(v) (++draws,.5f*(v))
#define GmHD_dCam_getAngleY(...) 0
#define GmHD_dCcD_GStts_Move(...) (++statusMoves)
#define GmHD_dCcD_GObjInf_GetTgHitObj(c) impact
#define GmHD_cc_at_check(a,i) (++damageCalls,(a)->health-=1)
#define GmHD_enemy_fire_remove(...) ((void)0)
#define GmHD_fopAcM_create(...) (++created)
#define GmHD_fopAcM_delete(...) std::abort()
#define GmHD_fopAcM_searchActorAngleY_Angle(...) 0
#define GmHD_mDoMtx_YrotS(m,y) rotateY(y)
#define GmHD_enemy_piyo_set(...) ((void)0)
#define GmHD_fopAcM_getGroundAngle(...) ((void)0)
#define body_atari_check(...) (std::abort(),false)
#define GmHD_fopAcM_setGbaName(...) ((void)0)
#define gm_removeEmitter(...) ((void)0)
#define gm_wingEmitter(...) false
#define gm_spawnEmitter(...) 0u
#define gm_attachEmitter(...) ((void)0)
#define GmHD_enemy_ice(...) false
#define gm_copyMatrix(...) ((void)0)
#define GmHD_mDoExt_McaMorf_calc(...) ((void)0)
#define GmHD_mDoExt_baseAnm_play(...) ((void)0)
#define GmHD_dBgS_GetMtrlSndId(...) 0
#define GmHD_action_kabehari(...) std::abort()
#define GmHD_action_fly_damage(a) gm_flyDamage(a,false,false)
#define GmHD_action_ground_attack(...) std::abort()
#define GmHD_action_demo(...) std::abort()
#define GmHD_body_atari_check(a) gm_bodyHit(a,nullptr,true)
#define l_HIO diveHio
#include "gm.inc"
#undef l_HIO
static gm_class* mothFlight() {
    static unsigned process=200;
    auto* a=reset<gm_class>(0x20000);
    a->mBsPcId=++process;
    a->mpMorf.v=0x31000; a->mpBrkAnms[2].v=0x32800;
    a->health=6; a->mAction=GM_ACTION_FLY; a->mActionState=1;
    a->mTimers[0]=a->mTimers[1]=40; a->current.pos.y=250;
    impact->mAtType=GmCollision::AT_TYPE_NORMAL_ARROW;
    return a;
}
static void mothStep(gm_class* a,bool close,bool overlap=false) {
    phase(close);
    bodySubmitted=false;
    assert(daGM_Execute(a) && t60::dt()==.5f);
    // Only a registered body participates in this Move. Its result belongs
    // to the next execute. Omission must not clear an unread contact.
    if (bodySubmitted) a->mBodyCyl.mObjTg.mRPrm=overlap;
}
static void mothProtection() {
    for (bool late : {false,true}) for (bool pause : {false,true})
    for (int contact : {14,15,16,17,-1,-2,-3,-4}) {
        auto* a=mothFlight();
        const unsigned hits=damageCalls, wings=created;
        mothStep(a,false,late);
        if (!late) mothStep(a,true,true);
        assert(bodySubmitted);
        // Time zero is the damage read. The second arrow either crosses
        // for one sample, or stays on the original strike until separation.
        for (int t=0;t<=22;++t) {
            const bool close=late != bool(t%2);
            if (pause && (t==1 || t==15)) {
                wwhd_t60_step_counter+=2;
                wwhd_fork_hit_stop_steps+=2;
            }
            // Negative IDs: continuous through expiry, a second attack
            // spanning expiry after a clear Move, a protected graze only,
            // or separation on the first eligible Move then immediate re-entry.
            const bool overlap=contact==-1 ? (t<=16 || t==20) :
                               contact==-2 ? (t>=14 && t<=16) :
                               contact==-3 ? (t>=14 && t<16) :
                               contact==-4 ? (t<16 || t==17) : t==contact;
            mothStep(a,close,overlap);
            const int next=contact==-1 ? 21 : contact==-2 ? 17 : contact==-4 ? 18 :
                           contact<16 ? 99 : contact+1;
            const int count=1+(t>=next);
            const int timer=t>=next ? 8-(t-next)/2 : std::max(0,8-t/2);
            // The body is present on the native closes. No extra native
            // target during protection. A stale slot must not hide expiry.
            const bool continuous=contact==-1 || contact==-4;
            const bool nextOpens=(next%2==int(late));
            const int lastHeld=contact==-1 ? 17+int(late) : 16;
            const bool latched=t>=next ? t<=next+nextOpens :
                continuous ? t<=lastHeld : t<=int(!late);
            hybridCheck("mini-protection",a->mTimers[3]==timer &&
                bodySubmitted==(close || (!timer && !(contact==-1 && t==17))) &&
                bool(a->mHitLatched)==latched &&
                a->health==6-count && damageCalls==hits+count &&
                created==wings+count-(!close && (t==0 || t==next)) &&
                a->mActionState==51 && (t!=next || a->speedF==29.f),
                "late=%d pause=%d contact=%d t=%d timer=%d body=%d hp=%d latch=%d",
                late,pause,contact,t,int(a->mTimers[3]),bodySubmitted,int(a->health),int(a->mHitLatched));
        }
    }
    // A full step after a pause, or a closing execute without its opener,
    // can also own expiry. Reuse the prior native hit slot after a real gap.
    for (unsigned steps : {1u,2u}) {
        auto* a=mothFlight();
        const unsigned hits=damageCalls;
        mothStep(a,false,true);
        for (int t=0;t<=14;++t) mothStep(a,t%2==0,t==14);
        assert(a->mTimers[3]==1 && !a->mHitLatched && bodySubmitted);
        if (steps==2) ++wwhd_t60_step_counter;
        phase(true); wwhd_t60_steps=steps; wwhd_t60_dt=1.f/steps;
        bodySubmitted=false;
        assert(daGM_Execute(a));
        hybridCheck("mini-protection",bodySubmitted && !a->mTimers[3] && damageCalls==hits+1,
                    "protected contact replay on fallback N=%u",steps);
        a->mBodyCyl.mObjTg.mRPrm=1;
        wwhd_t60_steps=2;
        mothStep(a,false);
        hybridCheck("mini-protection",a->mTimers[3]==8 && damageCalls==hits+2,
                    "fresh contact after fallback N=%u",steps);
        mothStep(a,true);
    }
    for (int resetKind : {0,1,2}) {
        auto* a=mothFlight();
        mothStep(a,false,true); mothStep(a,true);
        assert(a->mTimers[3]==8);
        if (resetKind==0) ++a->mBsPcId;
        if (resetKind==1) a->mTimers[3]=4;
        if (resetKind==2) wwhd_t60_step_counter+=2;
        mothStep(a,false);
        hybridCheck("mini-protection",a->mTimers[3]==(resetKind==1?3:7),
                    "stale closing phase %d",resetKind);
    }
    auto* a=mothFlight();
    mothStep(a,false,true); mothStep(a,true);
    phase(true); wwhd_t60_steps=1; wwhd_t60_dt=1;
    assert(daGM_Execute(a) && a->mTimers[3]==7);
    wwhd_t60_steps=2;
    mothStep(a,false);
    assert(a->mTimers[3]==7);
    mothStep(a,true);
    assert(a->mTimers[3]==6);

    mode=0;
    for (unsigned steps : {1u,2u}) {
        a=mothFlight();
        a->mTimers[3]=3;
        wwhd_t60_steps=steps;
        if (steps==2) {
            mothStep(a,false);
            assert(!bodySubmitted && a->mTimers[3]==3);
        }
        phase(true); wwhd_t60_dt=1.f/steps;
        assert(daGM_Execute(a) && a->mTimers[3]==2 && wwhd_t60_dt==1.f/steps);
    }
    mode=1;
}
static void mothContacts() {
    mothProtection();
    linkActor->current.pos.set(0,0,0);
    for (int late : {0,1}) {
        auto* a=reset<gm_class>(0x20000);
        a->mpMorf.v=0x31000; a->mAction=GM_ACTION_DIVE; a->mActionState=34;
        a->current.pos.y=400; a->speedF=30;
        impact->mAtType=GmCollision::AT_TYPE_ICE_ARROW;
        a->mBodyCyl.mObjTg.mRPrm=!late;
        phase(false); GmStep s{}; assert(gm_begin(a,s));
        a->mBodyCyl.mObjTg.mRPrm=1;
        phase(true); gm_finish(a,s); gm_travel(a,s,false);
        hybridCheck("mini-damage",s.frozen && a->current.pos.z==15*late &&
            a->mEnemyIce.mFreezeDuration==200 && !gm_begin(a,s),"freeze %d",late);
    }
    {
        auto* a=reset<gm_class>(0x20000);
        a->mAction=GM_ACTION_FLY; a->mActionState=1; a->current.pos.y=250;
        a->mTimers[0]=1; a->mTimers[1]=10;
        unsigned rng=draws;
        phase(false); GmStep select{}; assert(gm_begin(a,select));
        phase(true); gm_finish(a,select); gm_travel(a,select,false);
        hybridCheck("mini-dive",a->mTimers[0]==30 && a->current.pos.z==10 &&
            draws==rng+2,"one random bearing");
        phase(false); GmStep turn{}; assert(gm_begin(a,turn));
        hybridCheck("mini-dive",a->current.angle.y==850 && a->current.pos.x>0,"half turn");
        phase(true); gm_finish(a,turn); gm_travel(a,turn,false);
        double bearing=1700*3.141592653589793/32768;
        hybridCheck("mini-dive",a->current.angle.y==1700 && draws==rng+2 &&
            std::abs(a->current.pos.x-10*std::sin(bearing))<.000001 &&
            std::abs(a->current.pos.z-10-10*std::cos(bearing))<.000004,"flight bearing");
    }
    {
        auto* a=reset<gm_class>(0x20000);
        a->mpMorf.v=0x31000; a->mAction=GM_ACTION_DIVE; a->mActionState=32;
        a->mTimers[0]=1; a->current.pos.set(0,400,450);
        phase(false); GmStep dive{}; assert(gm_begin(a,dive));
        hybridCheck("mini-dive",a->mActionState==34 && a->current.pos.z==470,"dive at expiry");
        phase(true); gm_finish(a,dive); gm_travel(a,dive,false);
        hybridCheck("mini-dive",a->current.pos.z==490 && a->current.pos.y==316 &&
            a->mAttackFrame==1 && a->mDiveCount==1,"single launch");
    }
    for (int late : {0,1}) for (int wind : {0,1}) {
        auto* a=reset<gm_class>(0x20000);
        a->mpMorf.v=0x31000; a->mpBrkAnms[2].v=0x32800;
        a->health=6; a->mAction=GM_ACTION_FLY; a->mActionState=1;
        a->mTimers[0]=a->mTimers[1]=10; a->current.pos.y=250;
        impact->mAtType=wind ? GmCollision::AT_TYPE_WIND : GmCollision::AT_TYPE_NORMAL_ARROW;
        a->mBodyCyl.mObjTg.mRPrm=!late;
        unsigned n=created, hits=damageCalls, rng=draws, moves=statusMoves;
        phase(false); GmStep s{}; assert(gm_begin(a,s));
        hybridCheck("mini-damage",created==n && a->current.pos.z==(late?0.f:wind?8.875f:14.25f) &&
            a->mTimers[3]==(late?0:8) && damageCalls==hits+(!late&&!wind) &&
            a->mWingFlags==(!late&&!wind),"hit opening late=%d wind=%d z=%g",late,wind,double(a->current.pos.z));
        a->mBodyCyl.mObjTg.mRPrm=1;
        phase(true); gm_finish(a,s); gm_travel(a,s,false);
        gm_emit(a,s.effects);
        hybridCheck("mini-damage",s.restart==bool(late) && created==n+!wind && a->health==5+wind &&
            a->mTimers[3]==8 && statusMoves==moves+1 && damageCalls==hits+!wind &&
            draws==rng+(wind?0:3) && a->mActionState==(wind?21:51) &&
            a->current.pos.z==(wind?(late?8.875f:17.f):(late?14.25f:28.f)) &&
            a->current.pos.y==(wind?(late?260.25f:270.f):250.f),
            "hit close late=%d wind=%d state=%d y=%g z=%g draws=%u wings=%u hp=%d",late,wind,
            int(a->mActionState),double(a->current.pos.y),double(a->current.pos.z),draws-rng,created-n,int(a->health));
    }
    auto* a=reset<gm_class>(0x20000);
    a->mAction=GM_ACTION_GROUND; a->mActionState=40;
    a->current.angle.y=-32768; a->current.pos.y=200;
    phase(false); GmStep wall{}; assert(gm_begin(a,wall));
    hybridCheck("mini-dive",a->current.pos.y==205 && a->current.pos.z==5,"wall approach");
    phase(true); gm_finish(a,wall); gm_travel(a,wall,false);
    hybridCheck("mini-dive",a->current.pos.y==210 && a->current.pos.z==10 &&
        a->mActionState==41 && a->mTimers[1]==50,"wall climb");
    a->mActionState=43; a->mTimers[0]=1;
    phase(false); GmStep release{}; assert(gm_begin(a,release));
    phase(true); gm_finish(a,release); gm_travel(a,release,false);
    hybridCheck("mini-dive",a->mActionState==33 && a->mTimers[1]==49 &&
        a->current.pos.y==210 && a->current.pos.z==10,"wall release");
    a=reset<gm_class>(0x20000);
    a->mAction=GM_ACTION_GROUND_ATTACK; a->mActionState=83; a->mTimers[2]=100;
    int n=babies;
    phase(false); GmStep launch{}; assert(gm_begin(a,launch) && babies==n);
    phase(true); gm_finish(a,launch); gm_travel(a,launch,false);
    hybridCheck("mini-dive",babies==n+1 && childType==5 && a->mKsCount==1 &&
        a->mTimers[0]==4 && a->mTimers[2]==99,"ground shot");
    a=reset<gm_class>(0x20000);
    a->mAction=GM_ACTION_GROUND_ATTACK; a->mActionState=75; a->mTimers[2]=100;
    clipEnded=true; phase(false); GmStep hop{}; assert(gm_begin(a,hop)); clipEnded=false;
    hybridCheck("mini-leap",a->current.pos.y==8.875f && a->current.pos.z==17.5f,"attack entry");
    phase(true); gm_finish(a,hop); gm_travel(a,hop,false);
    hybridCheck("mini-leap",a->current.pos.y==17 && a->current.pos.z==35 &&
        a->mActionState==76,"attack transition %d",int(a->mActionState));
}
static void moth() {
    info->play.mPlayerInfo[0].mpPlayer.v=gabi::ea(linkActor);
    for (int state : {32,37,38}) {
        auto* a=reset<gm_class>(0x20000);
        a->mpMorf.v=0x31000; a->mpMorf->mFrameCtrl.mFrame=4;
        a->mAction=GM_ACTION_DIVE; a->mActionState=state;
        a->mTimers[0]=20; a->mHomePos.z=50;
        a->current.pos.z=state==32 ? 478.f : 0.f;
        a->speedF=state==38 ? 20.f : 0.f;
        babies=0; GmStep s{}; phase(false); assert(gm_begin(a,s));
        hybridCheck("mini-dive",!babies && a->current.pos.z==(state==32?483.f:10.f),"approach %d",state);
        a->mpMorf->mFrameCtrl.mFrame=4.5f;
        phase(true); gm_finishDive(a,s); gm_travel(a,s,false);
        hybridCheck("mini-dive",babies==(state!=32) && (state==32 || childType==4) &&
            a->current.pos.z==(state==32?488.f:20.f) &&
            a->mActionState==(state==32?32:38),"return %d",state);
    }
    for (const int state : {33,34,50,80,84}) {
        auto* a=reset<gm_class>(0x20000);
        a->mpMorf.v=0x31000;
        a->current.pos.y=400;
        a->mActionState=state; a->mDamageType=1;
        a->mAction=state<50 ? GM_ACTION_DIVE : state==50 ? GM_ACTION_FLY_DAMAGE : GM_ACTION_GROUND_ATTACK;
        if (state==34) { a->mAttackCounter=1; a->speed.y=20; a->gravity=10; a->speedF=30; }
        a->mWeaponSph.mObjAt.mSPrm=1;
        lines=0; phase(false); GmStep step{}; assert(gm_begin(a,step));
        if (state<50) {
            hybridCheck("mini-dive",a->current.pos.z==15 && a->current.pos.y==(state==33?357.875f:409.375f) &&
                a->mAttackFrame==0 && lines==3 && a->mBodyCyl.mCyl.mRadius==375,"open %d",state);
            phase(true); gm_finishDive(a,step); gm_travel(a,step,false);
            hybridCheck("mini-dive",a->current.pos.z==30 && a->current.pos.y==(state==33?316.f:420.f) &&
                a->mAttackFrame==1 && lines==6 && a->mDiveCount==(state==33),"close %d",state);
        } else hybridCheck("mini-damage",!(a->mWeaponSph.mObjAt.mSPrm&1) &&
            a->current.pos.z==(state==50?14.25f:state==80?17.5f:10.f) &&
            a->current.pos.y==(state==80?408.875f:400.f),"entry %d",state);
    }
    for (int side=0;side<2;++side) {
        auto* a=reset<gm_class>(0x20000);
        a->mAction=GM_ACTION_DIVE; a->mActionState=34;
        a->current.pos.y=400; a->speedF=30; a->speed.y=-20; a->gravity=4;
        phase(false); GmStep step{}; catchWall=!side;
        assert(gm_begin(a,step));
        phase(true); catchWall=side; gm_finishDive(a,step); gm_travel(a,step,false);
        hybridCheck("mini-dive",a->mAction==GM_ACTION_GROUND && a->mActionState==40 &&
            a->current.pos.z==15*side && a->current.pos.y==400-8.5f*side &&
            !a->speed.y && !a->speedF && a->mAttackFrame==1,"wall %d",side);
        catchWall=false;
    }
    for (int pending=0;pending<4;++pending) {
        auto* a=reset<gm_class>(0x20000);
        a->mAction=GM_ACTION_GROUND_ATTACK; a->mActionState=73; a->mType=1;
        a->mWingPhases[1].x=10;
        a->mJointPositions[1].set(2,7,14); a->mBodyCenterY=5;
        a->mWeaponPos.set(0,0,57);
        a->mWeaponSph.mGObjAt.mRPrm=pending&1;
        a->mBodyCyl.mObjTg.mRPrm=(pending>>1);
        a->mHitLatched=pending>>1;
        linkActor->current.pos.z=401;
        int n=submits, m=masses;
        phase(false); GmStep s{}; assert(gm_begin(a,s));
        hybridCheck("mini-parts",a->current.pos.z==15 && a->mBodyCyl.mCyl.mCenter.y==12 &&
            a->mDiveCyl.mCyl.mCenter.z==15 && a->mWeaponSph.mSph.mCenter.z==57 &&
            a->mWeaponSph.mSph.mRadius==55 && submits==n+4-(pending&1)-(pending>>1) &&
            masses==m && a->mBodyCyl.mObjTg.mRPrm==unsigned(pending>>1) &&
            a->mWeaponSph.mGObjAt.mRPrm==unsigned(pending&1),"unread mask %d",pending);
    }
    linkActor->current.pos.z=0;
    for (int v : {-99,-7,20}) {
        auto* a=reset<gm_class>(0x20000);
        a->mAction=GM_ACTION_GROUND_ATTACK; a->mActionState=76;
        a->speedF=35; a->speed.y=v; a->gravity=-3;
        a->mStts.m_cc_move.x=4;
        int n=probes;
        phase(false); GmStep s{};
        assert(gm_begin(a,s));
        double g=std::max(-100,v-3)-v;
        hybridCheck("mini-leap",a->current.pos.y==.5*v+.375*g &&
            a->current.pos.z==17.5f && a->speed.y==v+.5*g && a->current.pos.x==0,
            "midpoint v=%d",v);
        phase(true); gm_travel(a,s,false);
        hybridCheck("mini-leap",a->current.pos.y==v+g && a->current.pos.z==35 &&
            a->speed.y==v+g && a->current.pos.x==4 && probes==n+2,"end v=%d",v);
    }
    auto* a=reset<gm_class>(0x20000);
    a->mAction=GM_ACTION_FLY; a->mActionState=4; a->speedF=50;
    a->mWeaponSph.mGObjAt.mRPrm=1; a->mWeaponSph.mObjAt.mSPrm=1;
    phase(false); GmStep s{}; assert(gm_begin(a,s));
    hybridCheck("mini-rebound",a->speedF==-22.5f && a->current.pos.z==-10.625f &&
        a->mAttackCounter && !(a->mWeaponSph.mObjAt.mSPrm&1),"first recoil");
    phase(true); gm_finish(a,s); gm_travel(a,s,false);
    hybridCheck("mini-rebound",a->speedF==-20.f && a->current.pos.z==-20.f,"double recoil");
    phase(false);
    hybridMini::pair(a,s,true);
    a->mBsPcId+=1; phase(true);
    assert(!hybridMini::pair(a,s));
    phase(false); hybridMini::pair(a,s,true); phase(true);
    assert(hybridMini::pair(a,s) && !hybridMini::pair(a,s));
    phase(false); hybridMini::pair(a,s,true); phase(false); phase(true);
    assert(!hybridMini::pair(a,s));
    mothContacts();
}

static struct {
    float mAppearRiseStep=30, mSphRadius=48;
    float mSuckRange=100;
    short mSuckAngleOffset=0,mSuckAngle=1024;
    int mAppearTurnStep=512,mEyeRotScale=1,mEyeRotStep=8;
    short mRndRotMinX,mRndRotMinY,mRndRotMinZ,mEyeRndRotMaxX,mEyeRndRotMaxY,mEyeRndRotMaxZ;
} miniHio;
#ifndef MINI_MOTHULA_ONLY
#define l_HIO miniHio
#define fopAcM_searchActorDistanceXZ(a,b) std::abs(float((b)->current.pos.z-(a)->current.pos.z))
#define cLib_distanceAngleS(a,b) std::abs(int(a)-int(b))
static float root;
static void oct_pose(daDaiocta_c* a) { root=a->current.pos.y; }
#define A gabi::ea
#define DaioctaGuest gabi::at
#define fopAcM_SearchByID(id) gabi::at<daObjAuzu::Act_c>(0x38000)
#define DaioctaHD_mDoExt_McaMorf_play(...) anim+=t60::dt()
#define DaioctaHD_mDoExt_McaMorf_calc(...) (++plays)
#define DaioctaHD_cLib_addCalcPos2(...) std::abort()
#define dBgS_Acch_CrrPos(...) (++probes)
void daDaiocta_c::setWater() { mWaterY=0; }
void daDaiocta_c::setMtx() { ++eyes; }
void daDaiocta_c::setCollision() { ++submits; }
void daDaiocta_Eye_c::setMtx() {}
using namespace octoEyeHD;
using gabi::Local;
#define eyeEnemyDamage() ((void)0)
#define actorSound(...) ((void)0)
#define eyeParticleSet(...) ((void)0)
void daDaiocta_Eye_c::modeDamageInit() { ++reactions; mMode=MODE_DAMAGE; mbIsDamaged=1; }
void daDaiocta_Eye_c::modeDeathInit() { ++reactions; mMode=MODE_DEATH; mbIsDamaged=1; }
void daDaiocta_Eye_c::modeProcCall() { if (mMode==MODE_WAIT) checkTgHit(); }
#define eyeAddAngle(...) ((void)0)
#define eyeSetSphereRadius(...) ((void)0)
#define eyeSetSphereCenter(s,c) center=(c)->z
#define eyeSetCollision(...) (++submits)
#include "oct.inc"
static void octopus() {
    auto* a=reset<daDaiocta_c>(0x12000);
    auto* whirl=gabi::at<daObjAuzu::Act_c>(0x38000);
    a->mMode=daDaiocta_c::MODE_APPEAR; whirl->mScaleAnimFactor=1;
    for (float depth : {10.f,299.f,301.f,3000.f}) {
        a->current.pos.y=-depth;
        int n=submits;
        phase(false); oct_midpoint(a);
        double ref=depth>300 ? -depth+15 : -depth*std::sqrt(.9);
        hybridCheck("mini-rise",std::fabs(a->current.pos.y-ref)<=.000032 &&
            submits==n+1 && root==a->current.pos.y,"midpoint depth %.0f",depth);
        phase(true); oct_rise(a,gabi::at<cXyz>(0x34000));
        hybridCheck("mini-rise",a->current.pos.y==-depth+std::min(.1f*depth,30.f),"rise depth %.0f",depth);
    }
    a->mMode=daDaiocta_c::MODE_WAIT;
    for (int distance : {99,100,101}) {
        phase(false); linkActor->current.pos.z=distance; oct_midpoint(a);
        phase(true); linkActor->current.pos.z=200; OctMotion motion{};
        hybridCheck("mini-suction",hybridMini::pair(a,motion) && motion.suction==(distance<100),
            "range %d",distance);
    }
    for (int side=0;side<2;++side) for (int dmg : {1,2,4}) {
        auto* eye=reset<daDaiocta_Eye_c>(0x28000);
        int n=submits; reactions=0;
        eye->health=4;
        impact->mAtType=dmg==4 ? AT_TYPE_LIGHT_ARROW : dmg==1 ? AT_TYPE_BOOMERANG : AT_TYPE_ARROW_GROUP;
        phase(false); eye->mSph.mObjTg.mRPrm=1; eye->_execute(); assert(submits==n && !reactions);
        eye->mbAppear=1; eye->current.pos.z=77; eye->mSph.mObjTg.mRPrm=!side;
        eye->_execute();
        if (side) assert(submits==n+1 && center==77);
        phase(true); eye->mSph.mObjTg.mRPrm=1; eye->_execute();
        hybridCheck("mini-eye",eye->mbIsDamaged && reactions==1 && eye->health==4-dmg &&
            eye->mMode==(dmg==4 ? daDaiocta_Eye_c::MODE_DEATH : daDaiocta_Eye_c::MODE_DAMAGE),
            "phase %d damage %d",side,dmg);
    }
}
#endif
#undef body_atari_check
#undef cLib_addCalc0
#define cLib_addCalc0(v,r,s) (*(v)-=std::min(float(*(v))*(r),float(s)))
#define cMtx_YrotS(m,y) rotateY(y)
#define draw_SUB(a) (++plays)
#define dComIfG_Ccsp_Set(s) (++submits)
#define REG12_F(i) 0.f
#define fopAcM_GetID(a) ((a)->mBsPcId)
#define cLib_addCalc2(p,t,r,limit) (*(p)+=std::clamp(float(t)-float(*(p)),-.5f*(limit),.5f*(limit)))
void BG_check(ks_class*) { ++probes; }
#define PSVECAdd(a,b,c) GmHD_PSVECAdd(a,b,c)
#define dComIfGp_getLinkPlayer() linkActor
#define fopAcM_searchPlayerDistance(a) 600.f
#define fopAcM_searchPlayerAngleY(a) 0
#define clear_m2F0(a) ((void)0)
#define fopAcM_seStart_nn(...) ((void)0)
#define monsSeStart_nn(...) ((void)0)
#define fopAcM_seStart(...) ((void)0)
#define tyaku_check(a) ((a)->mAcch.ChkGroundHit())
#define KUTTUKU_ALL_COUNT 0
#define HEAVY_IN 0
#define dComIfGp_checkPlayerStatus0(...) false
#define ks_t60_link_decision(a,b) (b)
#define ks_t60_land(a,b,c) (c)
#define ks_t60_c2_late(...) false
#define ks_t60_c2_run_draws(...) (++draws)
#define ks_t60_catch_begin(...) std::abort()
#define speed_keisan(...) ((void)0)
#define cM_rndF(x) GmHD_cM_rndF(x)
#define ks_kuttuki_check(...) false
static int childHits;
BOOL body_atari_check(ks_class* a) {
    if (!a->mSph.ChkTgHit()) return false;
    ++childHits;
    a->mAction=KS_DEAD;
    return true;
}
namespace t60c {
    bool first(){return true;} bool end(){return true;}
    bool marked(int,void*){return false;} void mark(int,void*){}
    bool held(bool b,int,void*){return b;} int heldInt(int i,int,void*){return i;}
}
enum {KS_T60_G0,KS_T60_AIM_G0,KS_T60_AIM_OFS,KS_T60_CATCH,KS_T60_C2_DAMP,KS_T60_C2_RUN};
#define fopAcM_monsSeStart(...) ((void)0)
#define ks_t60_pic_add(...) ((void)0)
#include "ks.inc"
static void morth() {
    for (int mode : {20,21,22}) {
        auto* a=reset<ks_class>(0x36000);
        a->mType=5; a->mAction=KS_WIND; a->mMode=mode;
        a->mTimers[1]=7;
        a->mWindRiseStep=4; a->mWindRiseSpeed=15;
        a->speedF=10; a->speed.y=4; a->gravity=-1;
        unsigned rng=draws;
        phase(false); KsJump j{}; assert(ks_jumpBegin(a,j));
        const float dv=mode==21?1.f:-1.f; // Controlled approach service supplies +2.
        hybridCheck("mini-wind",a->shape_angle.z==0x280 && a->speed.y==4+.5f*dv &&
            a->current.pos.y==2+.375f*dv && a->current.pos.z==(mode==20?8.75f:mode==21?5.f:4.25f),"start %d",mode);
        phase(true); ks_jumpContact(a,j); ks_jumpLeg(a,j,false);
        hybridCheck("mini-wind",a->shape_angle.z==0x500 && a->current.pos.y==4+dv &&
            a->speed.y==4+dv && a->current.pos.z==(mode==20?17.5f:mode==21?10.f:8.f) &&
            a->mTimers[1]==(mode==20?50:6) && draws==rng+(mode==20?2:0),"end %d",mode);
    }
    for (int type : {4,5}) for (int run : {0,1}) {
        auto* a=reset<ks_class>(0x36000);
        a->mType=type; a->mAction=KS_MOVE; a->mMode=0;
        a->speedF=36; a->speed.y=24; a->mSphRadius=20;
        linkActor->speedF=run?15:0;
        unsigned rng=draws;
        phase(false); KsJump jump{}; assert(ks_jumpBegin(a,jump));
        hybridCheck("mini-morth",a->mMode==2 && draws==rng+1 && a->current.pos.y==10.875f &&
            std::abs(a->current.pos.z-(run?6.f:17.7f))<.000004f,"throw %d run %d",type,run);
        phase(true); ks_jumpLeg(a,jump,false);
        hybridCheck("mini-morth",draws==rng+1 && a->current.pos.y==21 && a->speed.y==21 &&
            std::abs(a->current.pos.z-(run?12.f:35.2f))<.000004f &&
            std::abs(a->speedF-(run?12.f:35.2f))<.000004f,"throw end %d run %d",type,run);
    }
    auto* child=reset<ks_class>(0x36000);
    child->mpStickJointMtx=0x3b000;
    auto* joint=gabi::at<Mtx34>(0x3b000);
    joint->m[0][3]=32;
    linkActor->current.pos.set(3,0,0); linkActor->old.pos.set(1,0,0);
    child->mSpinSpeed=80;
    KsRide ride{}; phase(false); ks_rideBegin(child,ride);
    hybridCheck("mini-ride",child->current.pos.x==6 && child->shape_angle.y==-10 &&
        ride.remaining==-10 && !ksPlayer(linkActor)->mHeavyStateCounter,"joint follow");
    for(int type : {3,4,5}) {
        auto* a=reset<ks_class>(0x36000);
        a->mType=type; a->mAction=KS_ATTACK; a->mMode=11; a->speedF=26;
        a->gravity=-4; a->speed.y=-18; a->current.pos.y=12;
        ksPlayer(linkActor)->mHeadTopPos.y=3;
        phase(false); KsJump j{};
        int n=submits; a->mSph.mObjTg.mRPrm=1;
        int hits=childHits;
        bool accepted=ks_jumpBegin(a,j);
        assert(accepted==(type!=3) && submits==n);
        if (type!=3) {
            ks_jumpContact(a,j);
            assert(a->mAction==KS_DEAD && childHits==hits+1);
        }
        a->mAction=KS_ATTACK;
        a->mSph.mObjTg.mRPrm=0;
        if (type==3) { assert(!ks_jumpBegin(a,j)); continue; }
        assert(ks_jumpBegin(a,j));
        hybridCheck("mini-morth",a->current.pos.y==2.25f && a->speed.y==-19 &&
            a->mSph.mSph.mCenter.z==13 && a->mSphRadius==60 && submits==n+1,"jump %d",type);
        phase(true); ks_jumpLeg(a,j,false);
        hybridCheck("mini-morth",a->current.pos.y==-8 && a->speed.y==-20 &&
            a->mSph.mSph.mCenter.z==26 && submits==n+2,"cap %d",type);
        phase(false); a->mMode=43; a->mAction=KS_ATTACHED;
        a->speed.y=26; a->gravity=-3; a->speedF=15;
        assert(ks_jumpBegin(a,j));
        hybridCheck("mini-morth",a->current.pos.y==3.875f && submits==n+2,"release %d",type);
        phase(true); ks_jumpLeg(a,j,false);
        hybridCheck("mini-morth",a->current.pos.y==15 && a->current.pos.z==41 && submits==n+3,"release end %d",type);
        a=reset<ks_class>(0x36000);
        a->mType=type; a->mAction=KS_ATTACK; a->mMode=10; a->mTimers[1]=2;
        phase(false); KsJump start{}; assert(ks_jumpBegin(a,start));
        hybridCheck("mini-morth",a->mMode==11 && a->current.pos.z==13 && a->current.pos.y==12.5f,
            "launch %d",type);
        phase(true); a->mSph.mGObjAt.mRPrm=1;
        ks_jumpContact(a,start); ks_jumpLeg(a,start,false);
        hybridCheck("mini-morth",a->speedF==-13 && a->current.pos.z==6.5f && a->current.pos.y==23.5f &&
            a->m2F0[1]==1 && a->mTimers[1]==1,"shield %d",type);
    }
}
int main() {
    SetErrorMode(3);
    assert(VirtualAlloc(PPC_MEM_BASE,0x100000,0x3000,4)==PPC_MEM_BASE);
    assert(VirtualAlloc(PPC_MEM_BASE+0x101f0000,0x20000,0x3000,4)==PPC_MEM_BASE+0x101f0000);
    gabi::cpu=&cpu; cpu.r[1]=0xfff00;
#ifdef MINI_MOTHULA_ONLY
    moth(); morth();
#else
    wizard(); moth(); octopus(); morth();
#endif
    assert(cpu.r[1]==0xfff00);
    return hybridResults();
}
extern "C" { unsigned wwhd_fork_hit_stop_steps=0; }
