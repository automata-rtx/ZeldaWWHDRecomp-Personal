// Actor procedures linked against local collision, terrain and animation services.
#include "gc_api/gc_api.h"
#include "d/actor/d_a_wz.h"
#include "d/actor/d_a_wz_t60.h"
#include "d/actor/d_a_mini_hybrid.h"
#include "hybrid_checks.h"
#include "c/c_damagereaction.h"
#include "c/c_damagereaction_push_t60.h"
#include "d/fork_contact.h"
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
extern "C" void wwhd_t60_latch_set(unsigned key,unsigned frame) { latches[key]=frame; }
extern "C" int wwhd_t60_latch_pending(unsigned key,unsigned frame) {
    return latches.contains(key) && latches.at(key)==frame;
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
struct IceEvents {
    int probes, active, retired, poses, drops, switches, saved, releases, breaks, particles, special;
    float dropY, dropZ;
    unsigned table, room, deathSwitch, switchRoom, setId, homeRoom;
};
static IceEvents events;
static void (*onDrop)();
static float iceWall=1e6f, floorY=-1e6f;
static enemyice* block(wz_class* a) { return reinterpret_cast<enemyice*>(a->_A40); }
void gmem_call(Cpu* c,uint32_t addr,int,int,int) {
    if (addr==0x02515F14) {
        auto* st=gabi::at<dCcD_Stts>(c->r[3]);
        st->mp_actor=gabi::at<fopAc_ac_c>(c->r[6]);
        st->m_apid=st->mp_actor->mBsPcId;
        return;
    }
    if (addr==0x02516518 || addr==0x020184DC || addr==0x02018428 ||
        addr==0x024F06B4 || addr==0x024EFF44) return;
    if (addr==0x024F08A8) {
        auto* e=gabi::at<enemyice>(c->r[3]-0x1F4);
        auto& p=e->mpActor->current.pos;
        ++events.probes;
        e->mBgAcch.m_flags=0;
        if (p.z>=iceWall) { p.z=iceWall; e->mBgAcch.m_flags|=0x10; }
        if (p.y<floorY) { p.y=floorY; e->mBgAcch.m_flags|=0x20; }
        return;
    }
    if (addr==0x020182E0) {
        gabi::at<cM3dGCyl>(c->r[3])->mCenter.copy(*gabi::at<cXyz>(c->r[4]));
        return;
    }
    if (addr==0x0200E240) {
        auto* cyl=gabi::at<dCcD_Cyl>(c->r[4]);
        if (cyl->mCyl.mCenter.y==-20000) ++events.retired;
        else ++events.active;
        return;
    }
    if (addr==0x025D9154) {
        ++events.drops;
        events.table=c->r[4]; events.room=c->r[5];
        auto& p=*gabi::at<cXyz>(c->r[3]);
        events.dropY=p.y; events.dropZ=p.z;
        if (onDrop) { auto callback=onDrop; onDrop=nullptr; callback(); }
        return;
    }
    if (addr==0x025162A4 || addr==0x02516300) {
        const bool hit=(gabi::at<dCcD_GObjInf>(c->r[3])->mObjTg.mRPrm & 1)!=0;
        c->r[3]=hit ? (addr==0x025162A4 ? 1 : gabi::ea(impact)) : 0;
        return;
    }
    if (addr==0x0251621c) { gabi::at<dCcD_GObjInf>(c->r[3])->mObjTg.mRPrm=0; return; }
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
static float wall=1e6f;
static int probes, submits, shots, reactions, masses;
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
// Standalone Wizzrobe procedure tests. Mock the guest services, not the
// execution gate, timers, action switches, hit reader or physical tail.
static int icePoses, deletes, children, deaths, animations, hits, draws, randoms;
static bool stopped, water, moving, disabled;
static int fakeRandom() { assert(t60::tick30()); ++randoms; return 0; }
static void apply(wz_class* a,wz::CcAtInfo* i) {
    assert(i->mpObj.get()==impact);
    ++hits; a->health-=1;
}
#define enemy_fire_remove(...)
#define fopAcM_setGbaName_wz(...)
#define fopAcM_cancelCarryNow_wz(...)
#define fopAcM_SearchByID(...) nullptr
#define fopAcM_searchActorDistance(...) 200.f
#define fopAcM_createChild(...) (++children,123u)
#define fopAcM_createDisappear(...) (++deaths)
#define dComIfGs_onActor(id,r) (events.setId=(id), events.homeRoom=(r), ++events.saved)
#define dComIfGs_onSwitch(id,r) (events.deathSwitch=(id), events.switchRoom=(r), ++events.switches)
#define wz_demoSe(...)
#define wz_rodParticle(...) ((void)0)
#define wz_rodColor(...)
#define wz_isStartStage(...) false
#define dKy_arrowcol_chg_on_wz(...)
#define mDoAud_seStart(id,...) ((void)((id)==0x5902 && ++events.breaks))
#define cM_rndF(...) fakeRandom()
#define cM_rndFX(...) fakeRandom()
#define cM_atan2s(...) 0

#define dComIfGp_get() info
#define dComIfGp_getPlayer(i) linkActor
#define dComIfGs_isSwitch(...) (!disabled)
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
#define dBgS_ChkMoveBG_wz(...) moving
#define daSea_ChkArea(...) water
#define daSea_calcWave(...) 0.f
#define fopAcM_delete(...) (++deletes)
#define wz_se(...) ((void)0)
#define wz_followEnd2(...) ((void)0)
#define wz_cbEmitter(...) 0
#define dCcD_GObjInf_ChkAtHit_wz(p) ((p)->mObjAt.mRPrm&1)
#define dCcD_GObjInf_ChkTgHit(p) ((p)->mObjTg.mRPrm & 1)
#define wz_setCylinderCenter(s,c) center=(c)->y
#define wz_setCylinderHeight(...) ((void)0)
#define wz_setCylinderRadius(...) ((void)0)
#define wz_setSphereCenter(s,c) center=(c)->z
#define wz_setSphereRadius(s,r) radius=(r)
#define cCcS_Set_wz(s) (++submits)
#define dCcMassS_Mng_Set_wz(...) (++masses)
#define wz_morfPlay(a) anim+=t60::dt()
#define wz_morfStopped(a) stopped
#define draw_SUB(a) (++draws)
#define action_demo(...) std::abort()
#define action_summon_dousa(...) std::abort()
#define wz_rodEmitterMtx(...) ((void)0)
#define wz_stunSe(...) (++reactions)
#define wz_followEnd(...) ((void)0)
#define wz_monsSe(...) ((void)0)
#define rod_size_set(...) ((void)0)
#define wz_ccAtCheck(a,info) apply(a,info)
#define weapon_shoot(a,k) (++shots)
#define dCcD_GObjInf_ClrTgHit(a) ((a)->mObjTg.mRPrm=0)
#define enemy_piyo_set_wz(...) ((void)0)
#define anm_init(...) (++animations)
#define cLib_addCalc0(v,r,s) (*(v)=std::max(0.f,float(*(v))-(s)))
#define checkPass(f) mFrame == (f)
static auto& l_debug=*gabi::at<wz::DebugFields>(0x53000);
void BG_check(wz_class* a) {
    ++probes;
    if (a->current.pos.z >= wall) { a->current.pos.z=wall; wz::view<wz::GroundFields>(a)->mAcchFlags=0x10; }
}
// Real shared ice state machine. Only engine services are synthetic.
static auto& non_pos=*gabi::at<cXyz>(0x54000);
static void line_init(u32) { std::abort(); }
static void line_destroy(u32) { std::abort(); }
static void ice_particle(u32 id,u32,u32,u32) {
    if (id==0x273 || id==0x274) ++events.particles;
    if (id==0x10 || id==0xD) ++events.special;
}
static void ice_render(u32,u32,float,float,float) { ++events.poses; }
#define dComIfGp_ea() gabi::ea(info)
#define dComIfGp_getReverb(...) 0
#define fopAcM_cancelCarryNow(a) (++events.releases,(a)->actor_status&=~0x2000u)
#define cMtx_YrotS(m,y) rotateY(y)
#define cMtx_YrotM(...)
#define cMtx_XrotM(...)
#define cMtx_ZrotM(...)
#define PSMTXTrans(...)
#define mDoMtx_stack_c IceMatrix
struct IceMatrix { static void transM(float,float,float) {} static void scaleM(float,float,float) {} };

#define csXyz_ct(...)
#define cLib_addCalc2(...)
#define PSVECAdd(a,b,c) (c)->set((a)->x+(b)->x,(a)->y+(b)->y,(a)->z+(b)->z)
#undef REG0_F
#undef REG_F
#undef REG_S
#define REG0_F(...) 0.f
#define REG_F(...) 0.f
#define REG_S(...) 0
#include "ice.inc"
#define enemy_ice_wz(i) enemy_ice(gabi::ea(i))
#include "wizard.inc"

static wz_class* init(int action,int state) {
    auto* a=reset<wz_class>(0x10000);
    a->mpMorf.v=0x31000;
    events={}; onDrop=nullptr; iceWall=1e6f; floorY=-1e6f; pitch=0;
    block(a)->mpActor=a;
    assert(!enemy_ice(gabi::ea(a->_A40)) && block(a)->mMode==1);
    assert(block(a)->mStts.m_apid==a->mBsPcId);
    a->mEnableSpawnSwitch=255;
    a->mDisableSpawnOnDeathSwitch=255;
    a->health=8;
    a->mAction=action;
    a->mMode=state;
    a->mpMorf->mFrameCtrl.mFrame=35;
    a->mBehaviorType=action==100 ? 10 : 1;
    a->mBodyCyl.mObjTg.mSPrm=1;
    a->mBaseY=100;
    a->current.pos.y=115;
    probes=submits=masses=draws=shots=hits=animations=deaths=deletes=children=randoms=icePoses=0;
    anim=0;
    stopped=water=moving=disabled=false;
    return a;
}
static void step(wz_class* a,bool close) {
    phase(close);
    daWZ_Execute(a);
    if (close) *gabi::at<be<u32>>(0x101FF558)+=1;
    assert(t60::dt()==.5f && !pictures);
}
static void pairSteps(wz_class* a) { step(a,false); step(a,true); }

static void elements() {
    for (int side : {0,1}) for (u32 type : {wz::AT_TYPE_FIRE_ARROW,wz::AT_TYPE_LIGHT,wz::AT_TYPE_ICE_ARROW}) {
        auto* a=init(0,5);
        impact->mAtType=type;
        for (int n=0;n<2;n++) {
            a->mBodyCyl.mObjTg.mRPrm=n==side;
            step(a,n);
        }
        hybridCheck("interrupt",!shots && a->mMode==10 && a->mAction==1 && hits==(type!=wz::AT_TYPE_ICE_ARROW),
                    "type %x side %d",type,side);
        a->mBodyCyl.mObjTg.mRPrm=0;
        if (type==wz::AT_TYPE_FIRE_ARROW) {
            assert(wz::view<wz::FirePrefix>(a->mEnemyFire)->mFireDuration==100);
            pairSteps(a);
            hybridCheck("burn",a->health==7 && a->current.pos.z==32 && animations==1 && hits==1,
                        "launch phase %d",side);
        } else {
            bool light=type==wz::AT_TYPE_LIGHT;
            assert(light ? a->mLightShrinkTimer==1 : a->mFreezeDuration==200);
            const int old=submits;
            for (int t=1;t<=4;t++) {
                step(a,t%2==0);
                hybridCheck("ice-service",icePoses==t && submits==old && a->current.pos.x==0 && events.active==(light ? 0 : t) &&
                    (light ? a->mLightShrinkTimer==1+t/2 : a->mIceTimer==200-t/2),
                    "light=%d step=%d",light,t);
            }
        }
    }
}
static wz_class* frozenBlock() {
    auto* a=init(1,10);
    auto* e=block(a);
    e->mMode=2;
    e->mFreezeTimer=60;
    e->mSpeedF=16;
    e->mDeathSwitch=9;
    a->itemTableIdx=7; a->current.roomNo=3; a->home.roomNo=4; a->setID=81;
    *gabi::at<u8>(0x101EACB7)=0;
    return a;
}
static bool unspent(wz_class* a) {
    return !events.drops && !events.switches && !events.saved && !events.releases &&
           !events.breaks && !events.particles && !events.special && !deletes &&
           a->health==8 && !*gabi::at<u8>(0x101EACB7);
}
static bool spent(wz_class* a,bool special=false) {
    return events.table==7 && events.room==3 && events.deathSwitch==9 && events.switchRoom==3 &&
           events.setId==81 && events.homeRoom==4 &&
           events.drops==1 && events.switches==1 && events.saved==1 && deletes==1 &&
           events.breaks==1 && events.particles==2 && events.special==(special ? 2 : 0) &&
           *gabi::at<u8>(0x101EACB7)==(special ? 8 : 0) &&
           a->health==-128 && !a->mIceTimer && block(a)->mMode==1;
}
static void strike(wz_class* a,u32 type) {
    impact->mAtType=type;
    block(a)->mCyl.mObjTg.mRPrm=1;
}
static void shatter() {
    // Unimpeded explicit fall from y=115, vy=0. z(t)=16t, y(t)=115-5t(t-1)/2.
    for (float stop : {6.f,14.f,17.f}) {
        auto* a=frozenBlock();
        iceWall=stop;
        step(a,false);
        hybridCheck("ice-wall",unspent(a) && a->current.pos.z==std::min(8.f,stop) &&
            a->current.pos.y==115.625f && events.probes==1 &&
            events.active==(stop>8) && events.retired==(stop<=8) &&
            (stop<=8 ? a->mIceTimer==-1 && !probes && !block(a)->mSpeedF &&
                           !block(a)->mSpeed.y && !block(a)->mSpeed.z && !(block(a)->mCyl.mObjAt.mSPrm&1) : block(a)->mSpeed.y==-2.5f),
            "wall=%g midpoint",stop);
        iceWall=stop<=8 ? 1e6f : stop; // the wall can leave before close
        step(a,true);
        hybridCheck("ice-wall",stop>16 ?
            unspent(a) && a->mIceTimer==59 && a->current.pos.z==16 && a->current.pos.y==115 &&
            block(a)->mSpeed.y==-5 && events.active==2 && !events.retired :
            spent(a) && a->current.pos.z==stop && events.dropZ==stop &&
            events.dropY==(stop<=8 ? 195.625f : 195.f) &&
            events.probes==(stop<=8 ? 1 : 2) && events.active==(stop>8) && events.retired==1,
            "wall=%g close",stop);
    }
    // At the first ground correction vy is -40 or -41. Only the latter breaks.
    for (int v : {-40,-41}) {
        auto* a=frozenBlock();
        floorY=100;
        block(a)->mSpeed.y=v+2.5f;
        block(a)->mStts.m_cc_move.z=4;
        step(a,false);
        hybridCheck("ice-ground",unspent(a) && a->current.pos.y==100 &&
            (v==-40 ? a->mIceTimer==60 && a->current.pos.z==10 :
                      a->mIceTimer==-1 && a->current.pos.z==8),"v=%d mid",v);
        floorY=-1e6f;
        step(a,true);
        hybridCheck("ice-ground",v==-40 ? unspent(a) && a->mIceTimer==59 :
            spent(a) && events.probes==1 && events.dropZ==8 && events.dropY==180,"v=%d close",v);
    }
    for (bool close : {false,true}) for (bool special : {false,true}) {
        auto* a=frozenBlock();
        if (close) step(a,false);
        // The previous collision pass already hit this position.
        float z=a->current.pos.z;
        strike(a,special ? 0x10000 : 0x20);
        onDrop=[] { enemy_ice(0x10a40); }; // nested poll during item creation
        step(a,close);
        if (!close) {
            hybridCheck("ice-hit",unspent(a) && a->current.pos.z==z && !events.active &&
                events.retired==1 && a->mIceTimer==(special ? -2 : -1),
                "mid special=%d",special);
            strike(a,special ? 0x20 : 0x10000);
            step(a,true);
        }
        hybridCheck("ice-hit",spent(a,special) && events.dropZ==z && events.active==int(close) &&
            events.retired==1 && events.probes==int(close) && !submits,
            "phase=%d special=%d",close,special);
        enemy_ice(gabi::ea(a->_A40));
        hybridCheck("ice-repeat",spent(a,special),"phase=%d special=%d",close,special);
    }
    auto* a=frozenBlock();
    a->mEnableSpawnSwitch=1;
    a->actor_status|=0x2000;
    strike(a,0x10000);
    step(a,false);
    disabled=true;
    step(a,true);
    disabled=false;
    // Miss a closing execute, then a hit stop, then resume at a midpoint.
    wwhd_t60_step_counter+=4;
    wwhd_fork_hit_stop_steps+=4;
    block(a)->mCyl.mObjTg.mRPrm=0;
    a->mLightShrinkTimer=1; // a late request cannot supersede a terminal hit
    step(a,false);
    hybridCheck("ice-interrupt",unspent(a) && !events.probes && events.retired==1 &&
        a->mIceTimer==-2 && (a->actor_status&0x2000),"resumed mid");
    step(a,true);
    hybridCheck("ice-interrupt",spent(a,true) && !a->mLightShrinkTimer &&
        events.releases==1 && !(a->actor_status&0x2000) &&
        events.retired==1 && !events.probes,"resumed close");

    a=frozenBlock();
    strike(a,0x20);
    step(a,false);
    auto id=u32(a->mBsPcId);
    a=frozenBlock();
    a->mBsPcId=id+1;
    block(a)->mStts.m_apid=id+1;
    step(a,true);
    hybridCheck("ice-reuse",unspent(a) && a->mIceTimer==59 && events.active==1,"replacement");
    strike(a,0x20);
    pairSteps(a);
    hybridCheck("ice-reuse",spent(a),"new owner's hit");

    a=frozenBlock();
    strike(a,0x20);
    step(a,false);
    a->mBsPcId+=1; // stale cylinder, even before the replacement initializes it
    phase(true);
    enemy_ice(gabi::ea(a->_A40));
    hybridCheck("ice-reuse",unspent(a) && !a->mIceTimer && !block(a)->mMode,"stale process");

    a=frozenBlock();
    a->mIceTimer=23;
    strike(a,0x20|0x200); // melt takes priority over shatter
    pairSteps(a);
    hybridCheck("ice-thaw",unspent(a) && !a->mIceTimer && events.retired==1,"mixed flags");

    a=frozenBlock();
    a->mIceTimer=22;
    strike(a,0x20);
    pairSteps(a);
    hybridCheck("ice-thaw",unspent(a) && a->mIceTimer==21 && events.active==2,"late attack");
    a->mIceTimer=1;
    step(a,false);
    hybridCheck("ice-thaw",a->mIceTimer==1 && !events.retired && unspent(a),"expiry mid");
    step(a,true);
    hybridCheck("ice-thaw",!a->mIceTimer && events.retired==1 && unspent(a),"expiry close");

    for (int n : {1,2,4}) {
        a=frozenBlock();
        mode=0;
        phase(n==1);
        wwhd_t60_steps=n;
        wwhd_t60_dt=1.f/n;
        strike(a,0x20);
        enemy_ice(gabi::ea(a->_A40));
        hybridCheck("ice-legacy",spent(a) && events.dropZ==16.f/n && events.active==1 &&
            events.retired==1,"steps=%d",n);
    }
    mode=1; wwhd_t60_steps=2;
}
static void transitions() {
    for (int state : {0,1,2,3,4,5,6,7,8}) {
        auto* a=init(0,state);
        a->mAlpha=255;
        wz::state(a)->mTimers[0]=1;
        step(a,false);
        hybridCheck("transition",a->mMode==state && !shots && !randoms && anim==.5f && submits==1,
                    "first mode %d",state);
        if (state==7) assert(a->current.angle.y==-0x380);
        step(a,true);
        hybridCheck("transition",anim==1 && probes==2 && shots==(state==5) &&
                    (state!=7 || a->shape_angle.y==-0x700) && (state!=8 || randoms==2),"close mode %d",state);
    }
    auto* a=init(1,13);
    wz::state(a)->mTimers[0]=1;
    step(a,false);
    assert(a->mMode==13 && wz::state(a)->mTimers[0]==1);
    step(a,true);
    assert(a->mMode==6 && !(a->mBodyCyl.mObjTg.mSPrm&1));
    a=init(1,10);
    a->mHitKind=7;
    pairSteps(a);
    assert(a->mMode==20 && animations==1);
    stopped=true;
    pairSteps(a);
    assert(a->mMode==21 && animations==2);
    a=init(1,11);
    a->speedF=2;
    step(a,false);
    assert(a->speedF==1 && a->current.pos.z==.25f);
    step(a,true);
    assert(a->speedF==0 && a->current.pos.z==0 && a->mMode==6);
    a=init(1,12);
    stopped=true;
    a->speedF=18;
    pairSteps(a);
    assert(a->current.pos.z==0 && a->mMode==6);
    a=init(1,40);
    a->health=0;
    a->speed.y=0;
    a->gravity=-4;
    for (int i=1;i<=16;i++) {
        step(a,i%2==0);
        double t=i*.5;
        hybridCheck("death-flight",a->current.pos.z==40*t-t*(t+1) &&
              a->current.pos.y==115-2*t*(t+1) && a->speedF==40-2*t &&
              a->speed.y==-4*t && animations==1 && !deaths,"t=%g",t);
    }
    stopped=true;
    step(a,false);
    assert(!deaths && !deletes);
    step(a,true);
    assert(deaths==1 && deletes==1);
    a=init(1,10);
    a->health=0; a->mIsMiniBoss=1;
    step(a,false);
    assert(a->mAction==1);
    step(a,true);
    assert(a->mAction==3 && a->mMode==70 && !deletes);
}
static void magic() {
    auto* a=init(100,101);
    a->speedF=45;
    wz::state(a)->mTimers[2]=1;
    a->mBallSph.mObjAt.mRPrm=1;
    a->mBallSph.mGObjAt.mHitPos.z=98;
    step(a,false);
    assert(a->mMode==101 && !submits);
    step(a,true);
    assert(a->mMode==104 && a->mBallHitPos.z==0 && !submits);
    a=init(100,101);
    wz::state(a)->mTimers[2]=3;
    water=true; a->current.pos.y=40;
    pairSteps(a);
    assert(deletes==1 && !submits);
    a=init(100,101);
    wz::state(a)->mTimers[2]=100;
    moving=true;
    wz::view<wz::GroundFields>(a)->mAcchFlags=0x20;
    pairSteps(a);
    assert(a->mMode==104 && submits==0);
    a=init(100,102);
    a->mBehaviorType=11;
    step(a,false);
    assert(!children);
    step(a,true);
    assert(children==1 && a->mMode==103);
    pairSteps(a);
    assert(children==1);
    a=init(100,103);
    wz::state(a)->mTimers[0]=80;
    wz::state(a)->mBallRadius=40;
    for (int i=1;i<=6;i++) {
        step(a,i%2==0);
        hybridCheck("ground-fire",a->shape_angle.y==128*i && radius==40 &&
                    submits==i && wz::state(a)->mTimers[0]==80-i/2 && randoms==2*(i/2),
                    "i=%d rng=%d",i,randoms);
    }
}
int main() {
    SetErrorMode(3);
    assert(VirtualAlloc(PPC_MEM_BASE,0x100000,0x3000,4)==PPC_MEM_BASE);
    assert(VirtualAlloc(PPC_MEM_BASE+0x101e0000,0x30000,0x3000,4)==PPC_MEM_BASE+0x101e0000);
    gabi::cpu=&cpu; cpu.r[1]=0xfff00;
    non_pos.set(-20000,-20000,20000);
    info->play.mPlayerInfo[0].mpPlayer=linkActor;
    elements(); transitions(); magic(); shatter();
    assert(cpu.r[1]==0xfff00);
    return hybridResults();
}
extern "C" { unsigned wwhd_fork_hit_stop_steps=0; }
