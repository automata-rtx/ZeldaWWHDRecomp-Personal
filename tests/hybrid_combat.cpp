// Real actor functions, simulated engine services. Positions, velocities
// and times in these tests are exactly representable binary fractions.
#include <cassert>
#include <bit>
#include <cmath>
#include <cstdio>
#include <unordered_map>
#include "true60.h"
using u32=unsigned; using u8=unsigned char; using s16=short; using s32=int; using f32=float;
using u16=unsigned short; using s8=signed char;
template<class T> using be=T;
float wwhd_t60_dt=.5f;
extern "C" { unsigned wwhd_fork_hit_stop_steps=0; }
u32 wwhd_t60_tick30,wwhd_t60_steps=2,wwhd_t60_first,wwhd_t60_step_counter,wwhd_t60_stepk;
unsigned hybrid=1, held;
extern "C" unsigned wwhd_fork_hybrid(){return hybrid;}
extern "C" int wwhd_t60_held(unsigned id){return held==id;}
std::unordered_map<u32,u32> tags, memory;
void wwhd_t60_latch_set(u32 key,u32 step){tags[key]=step;}
int wwhd_t60_latch_pending(u32 key,u32 step){return tags.count(key)&&tags[key]==step;}
void step(unsigned n) {
    wwhd_t60_step_counter=n;
    wwhd_t60_tick30=n%2;
    wwhd_t60_first=1-n%2;
}
struct cXyz {
    float x{},y{},z{};
    cXyz get()const{return *this;}
    void copy(const cXyz& p){*this=p;}
};
using Vec3f=cXyz;
struct fopAc_ac_c { unsigned mBsPcId=13; struct {cXyz pos;} current; int mProcName=0xa8; };
fopAc_ac_c link;
template<class T> struct Ptr {
    T* p{};
    T* get()const{return p;}
    T* operator->()const{return p;}
    operator T*()const{return p;}
};
struct Status { Ptr<fopAc_ac_c> mp_actor; unsigned m_apid; };
struct cCcD_Obj {
    Ptr<Status> mStts;
    struct { unsigned mRPrm{}; Ptr<cCcD_Obj> mHitObj; } mObjTg;
    struct { unsigned mSPrm=5; } mObjAt;
};
namespace gabi {
template<class T> struct Local {
    T v;
    T* get(){return &v;}
    T* operator->(){return &v;}
    operator T*(){return &v;}
};
struct AutoFrame { explicit AutoFrame(int){} ~AutoFrame(){} };
int current_function(){return 0;}
unsigned ea(const void* p){return unsigned(uintptr_t(p));}
template<class T> T load(unsigned a){return T(memory.at(a));}
template<class T> T* at(unsigned){return nullptr;}
template<class T> T* at(T* p){return p;}
int ftoi(float x){return int(x);}
float fmuls_ppc(float x,float y){return x*y;}
}
#include "d/actor/fork_enemy_attack.h"
#include "d/fork_enemy_server.h"
#include "d/actor/d_a_player_hybrid.h"
#include "d/actor/d_a_bk_athit_t60.h"
struct dCcD_Sph : cCcD_Obj {
    struct {cXyz mCenter; float r=100;} mSph;
    struct {cXyz mVec; unsigned mRPrm{},mSpl{},se{};} mGObjAt;
    int type{},power{};
    fopAc_ac_c* hit{};
    bool ChkAtHit(){return hit;}
    void SetAtSpl(int n){mGObjAt.mSpl=n;}
    void SetAtSe(int n){mGObjAt.se=n;}
    void SetAtType(int n){type=n;}
    void SetAtAtp(int n){power=n;}
    void SetR(float n){mSph.r=n;}
};
struct mo2_class {
    fopAc_ac_c actor;
    dCcD_Sph mWeaponSph,mWeapon2Sph;
    cXyz mAtPos,mAt2Pos,mPrevAtPos,mRightHandPos,mLeftHandPos,mSpearHeadPos,mSpearShaftPos;
    int m2940{},mAttackDir=1,mAttackKind=1,mAtWaitTimer{},mAtStarted{};
    float mAttackFrame{},mAtStartFrame=26,mAtEndFrame=34;
};
struct Mtx34 {float m[3][4]{};};
struct Body {
    Mtx34 mpAnmMtx[24]{};
    Body* mpMtxBuffer=this;
    Body* getModel(){return this;}
    u16 mFlags{};
    struct {float mFrame{},mRate=1;} mFrameCtrl;
    void setPlaySpeed(float rate){mFrameCtrl.mRate=rate;}
};
using J3DMtxBuffer_hd=Body;
using J3DModel=Body;
using mDoExt_McaMorf=Body;
enum {BK_JNT_SUNER2_e=10,BK_JNT_SIPPO3_e=14,BK_JNT_SIPPO4_e,BK_JNT_MUNE_e,BK_JNT_KUBI_e};
Mtx34* bk_getAnmMtx(Body* body,int i){return &body->mpAnmMtx[i];}
void PSMTXMultVec(const Mtx34* m,const cXyz* p,cXyz* out) {
    auto row=[&](int n){auto* r=m->m[n];return r[0]*p->x+r[1]*p->y+r[2]*p->z+r[3];};
    *out={row(0),row(1),row(2)};
}
struct bk_class : fopAc_ac_c {
    dCcD_Sph mWeaponSph;
    cXyz mAtPosOld,mAtPos,mWeaponTipPos,eyePos,mNeckPos,mChestPos;
    struct {cXyz mJntPos[21]; int mAction{},mMode{};}dr;
    Body* mpMorf{};
    int mSmokeTimer{},mHoldWeapon{},mDropWeapon{},mTimers[2]{};
    int m11F0{},mAttackDir=1,mAttackKind=0,mAtHitWait{},mAtStarted{},mHasMachete=1;
    float mAttackFrame{},mAtStartFrame=23,mAtEndFrame=26;
};
enum {CC_ACTION_NORMAL=0,CC_ACTION_ATTACK=2,AT_TYPE_UNK8=8,AT_TYPE_UNK800=0x800,fpcNm_PLAYER_e=0xa8,PLAY_CCMASS=0};
struct cc_class {
    fopAc_ac_c actor;
    int mCurrAction=2,mMode=0x21,mElectricState{},mStoneState{},mColorType{};
    struct : cCcD_Obj { struct {cXyz mCenter;}mCyl; } mCyl;
};
int starts,cues,masses,sets,reversePlays,bodyBounces,armorBounces;
struct Table {int values[6];};
Table moveAttackKind{{1,6}},moveAttackSoundKind{{2,4}},moveAttackSound{{40,41}};
struct { int mSmokeTimerBase=2; } tuning;
auto& l_bkHIO(){return tuning;}
bool daPy_checkPlayerGuard(fopAc_ac_c*){return false;}
float cM_rndF(float){assert(false);return 1;}
void bk_t60_play_frame(bk_class* bk){assert(bk->mpMorf->mFrameCtrl.mRate==-1);++reversePlays;}
u32 bk_t60_frame_tag(){return t60_step_counter()/t60::steps();}
bool bk_t60_at_grid(){return t60::dt()!=1;}
bool bk_t60_first(){return !bk_t60_at_grid()||t60::first_step();}
void bk_t60_wsph_note(bk_class*,int){}
bool mo2_t60_at_calc_before_move(mo2_class*){return true;}
void mo2_t60_at_frame_start(mo2_class*){}
struct dComIfG_inf_c { struct { int mCcS; } play; } game;
dComIfG_inf_c* dComIfGp_get(){return &game;}
unsigned dComIfGp_ea(){return 0;}
int fpcM_GetName(fopAc_ac_c* p){return p==&link?fpcNm_PLAYER_e:0;}
void* GetAtHitObj(dCcD_Sph* s){return s->hit;}
void* dCcD_GObjInf_GetAtHitObj(dCcD_Sph* s){return s->hit;}
fopAc_ac_c* hit_obj_actor(void* obj){return static_cast<fopAc_ac_c*>(obj);}
fopAc_ac_c* cCcD_Obj_GetAc(void* obj){return hit_obj_actor(obj);}
void dCcD_Sph_StartCAt(dCcD_Sph* s,cXyz* p){++starts;s->mSph.mCenter=*p;s->mGObjAt.mVec={};}
void dCcD_Sph_MoveCAt(dCcD_Sph* s,cXyz* p){
    auto old=s->mSph.mCenter;
    s->mGObjAt.mVec={p->x-old.x,p->y-old.y,p->z-old.z};
    s->mSph.mCenter=*p;
}
void dComIfG_Ccsp_Set(dCcD_Sph*){++sets;}
void dComIfG_Ccsp_SetMass(dCcD_Sph*,int){++masses;}
void dCcMassS_Mng_Set(void*,dCcD_Sph*,int){++masses;}
void fopAcM_monsSeStart(fopAc_ac_c*,int se,int){assert(se==41||se==18468||se==18470);++cues;}
bool lkT60_countStep(){return bk_t60_first();}
namespace LinkMotionConstants { enum {ModeFlg_DAMAGE=8, daPyItem_BOKO_e=100,
    JA_SE_OBJ_COL_N_BDY_MPLT, JA_SE_OBJ_COL_SWS_NMTLP, JA_SE_OBJ_COL_NWHP_NMTL,
    JA_SE_OBJ_COL_SWM_NSWL, daPyProc_CROUCH_DEFENSE_e}; }
using BOOL=int;
enum {FALSE,TRUE,dCcG_At_Spl_UNK8=8};
struct Cylinder { struct { unsigned mRPrm{}; } mGObjTg; unsigned se{}; };
namespace LinkMotionApi { unsigned getTgHitObjSe(Cylinder* c){return c->se;} }
struct daPy_lk_c {
    Cylinder mCyl;
    int mEquipItem{}, mCurProc{}, health=12, emitters{}, sounds{}, slips{};
    int reaction{}, sound{};
    bool LK_checkPlayerFly(){return false;}
    bool checkNormalDamage(unsigned d){return d!=0;}
    int procLargeDamage_init(int code,int,int,int){reaction=code;return 0;}
    int procDamage_init(){reaction=1;return 0;}
    void setDashDamage(){assert(false);}
    void freeRopeItem(){}
    void freeHookshotItem(){}
    void deleteEquipItem(int){}
    void setDamageEmitter(){++emitters;}
    void LK_changePlayer(){}
    void setDamagePoint(float hp){health+=int(hp);}
    void seStartOnlyReverb(unsigned se){
        sound=se;
        ++sounds;
    }
    int procCrouchDefenseSlip_init(){return 2;}
    int procGuardSlip_init(){return ++slips;}
    BOOL checkSuccessGuard(int);
    int receive(unsigned,unsigned);
};
namespace LinkCollisionConstants { enum {ModeFlg_DAMAGE=8,daPyProc_GUARD_SLIP_e=13,
    daPyProc_CROUCH_DEFENSE_SLIP_e=109,daPyProc_VOMIT_WAIT_e=15}; }
struct tn_class : fopAc_ac_c {
    Body* mpBodyMorf{};
    int mWeponAtStarted{},m13FC{},mAttackType{},mDemoMode{},mAttackState=1;
    int mRemainingEquipmentPieces{},mEquipmentType{},mKickLunge{},mWeponTurnWait{};
    dCcD_Sph mWeponSph,mWepon2Sph;
    cXyz mWeponSphMove,mPrevWeponSphMove,mWepon2SphMove,eyePos;
    float speedF{};
};
using dCcD_GObjInf=cCcD_Obj;
using dCcD_Stts=Status;
enum {EQUIPMENT_PIECE_BODY_ARMOR=1,dRes_INDEX_TN_BCK_AHAJIKI1_e,
      dRes_INDEX_TN_BAS_AHAJIKI1_e,dRes_INDEX_TN_BCK_YHAJIKI1_e};
namespace J3DFrameCtrl { enum {EMode_NONE}; }
// Distinct sentinels for both guest power tables. No game data.
struct Powers { int m[6]; } atp_0{{1,2,3,4,5,6}},atp_1{{7,8,9,10,11,12}};
float l_weaponRadius=0,l_weapon2Radius=0;
Mtx34 scratch;
Mtx34* calc_mtx(){return &scratch;}
void PSMTXCopy(Mtx34* from,Mtx34* to){*to=*from;}
void MtxPosition(cXyz* p,cXyz* out){PSMTXMultVec(&scratch,p,out);}
void tn_StartCAt(dCcD_Sph* at,cXyz* p){dCcD_Sph_StartCAt(at,p);}
void tn_MoveCAt(dCcD_Sph* at,cXyz* p){dCcD_Sph_MoveCAt(at,p);}
void tn_SetCollision(int*,dCcD_Sph* at){dComIfG_Ccsp_Set(at);}
dCcD_GObjInf* tn_GetAtHitObj(dCcD_Sph* at){
    static Status status;
    static cCcD_Obj target;
    status.mp_actor.p=at->hit;
    target.mStts.p=&status;
    return &target;
}
struct Word {
    float& v;
    operator u32()const{return std::bit_cast<u32>(v);}
    void operator=(u32 bits){v=std::bit_cast<float>(bits);}
};
Word damageWord(float& x){return {x};}
Body* activeBody;
template<> Body* gabi::at<Body>(unsigned addr){assert(addr==gabi::ea(activeBody));return activeBody;}
bool tn_checkPlayerGuard(fopAc_ac_c*){return false;}
float REG0_F(int){return 0;}
bool bk_t60_pending(Body** field){return wwhd_t60_latch_pending(gabi::ea(field),bk_t60_frame_tag());}
void cLib_addCalc0(float* v,float,float dec){*v=std::fmax(0,*v-dec*t60::dt());}
int jumpSounds;
void tn_playBombReactionSound(tn_class*,int id){assert(id==0x4889);++jumpSounds;}
namespace tn_abi {
void morfPlay(Body* b,cXyz*,int,int){
    assert(b->mFrameCtrl.mRate==-1 && t60::dt()==1);
    ++reversePlays;
}
}
void anm_init(tn_class*,int,float,int,float,int){++bodyBounces;}
void yoroi_anm_init(tn_class*,int,float,int,float){++armorBounces;}
#include "combat.inc"

void bind(cCcD_Obj& c,Status& s,unsigned actor,unsigned id,short profile){
    s={{reinterpret_cast<fopAc_ac_c*>(uintptr_t(actor))},id};
    c.mStts.p=&s;
    memory[actor+4]=id;
    memory[actor+14]=profile;
}
void moblin(int phase,bool shield,bool miss) {
    using fork60::combat::Attack;
    mo2_class m;
    auto& a=m.mWeaponSph;
    auto& b=m.mWeapon2Sph;
    Status enemy{},player{},other{};
    cCcD_Obj tg,slow;
    bind(a,enemy,gabi::ea(&m),13,0xbd);
    b.mStts.p=&enemy;
    bind(tg,player,gabi::ea(&tg)-0x765c,21,0xa8);
    bind(slow,other,1000,77,0xce);
    starts=cues=masses=sets=0;
    int contacts=0,reads=0;
    daPy_lk_c victim;
    // Frame 26 seeds. The tip moves 320 units/frame, Link moves
    // -32. Relative distance at the adjacent samples is 176 (>125).
    static unsigned first=0;
    first+=10;
    for(int k=0;k<5;++k){
        step(first+k);
        m.mAttackFrame=25.5f+.5f*k;
        m.mSpearHeadPos.x=160.f*(k-1);
        m.mSpearShaftPos.x=m.mSpearHeadPos.x-64;
        auto* hit=yari_hit_check(&m,m.mAttackFrame-.5f,26+float(k/2));
        if(hit) {
            assert(hit==&link && k==phase+3);
            assert(fork60::enemy::blocked(a)==shield);
            victim.mCyl.mGObjTg.mRPrm=shield?2:0;
            victim.mCyl.se=a.mGObjAt.se;
            assert(victim.receive(a.mGObjAt.mSpl,3)==shield);
            ++reads;
            if(shield) {m.mAttackDir=-1; continue;}
        }
        if(k<2){assert(!sets);continue;}
        if(m.mAttackDir<0)continue;
        assert(a.mGObjAt.mVec.x==320 && b.mGObjAt.mVec.x==320);
        assert(a.type==8 && a.mGObjAt.mSpl==6 && a.mGObjAt.se==4 && b.mSph.r==62.5f);
        a.hit=nullptr;
        Attack attack(&a);
        assert(attack.allow(&slow)==bool(k%2));
        held=21;
        assert(attack.allow(&tg)==bool(k%2 && !contacts));
        held=0;
        float dx=160.f*(1+phase)-16.f*(k-2-phase)-a.mSph.mCenter.x;
        float dz=miss?125.5f:124.5f;
        if(attack.allow(&tg) && dx*dx+dz*dz<125*125){
            ++contacts;
            assert(k==2+phase);
            tg.mObjTg={1,{&a}};
            a.hit=&link;
            a.mGObjAt.mRPrm=shield;
            attack.accepted(&tg);
            assert(!Attack(&b).allow(&tg));
        }
    }
    assert(starts==2 && cues==1 && contacts==!miss && reads==!miss);
    assert(victim.health==12-3*(!miss&&!shield));
    assert(victim.emitters==(!miss&&!shield));
    assert(victim.sounds==(!miss&&shield)&&victim.slips==victim.sounds);
    if(victim.sounds)assert(victim.sound==LinkMotionConstants::JA_SE_OBJ_COL_NWHP_NMTL);
    assert(masses==((shield&&!phase&&!miss)?0:2));
}
void recovery(int phase,int duration){
    s16 wait=0;
    int cooldown=0;
    step(100+phase);
    recover(wait,21,0,duration);
    fork60::enemy::attackWait(cooldown,13);
    for(int i=1;i<=2*duration;++i){
        step(100+phase+i);
        recover(wait,21,0,0);
        fork60::enemy::countAttackWait(cooldown,13,bk_t60_first());
        assert(wait==duration-i/2);
        assert(eligible(0,0,wait)==(i==2*duration));
        assert(cooldown==(i<10?5-i/2:0));
    }
    assert(!eligible(13,0,0)&&!eligible(109,0,0)&&!eligible(0,8,0));
}
void otherAttacks(){
    cc_class cc;
    cc.actor.current.pos.y=11.375f; // 25 launch, -3 gravity, half tick
    step(301);
    assert(cc_jump_attack(&cc));
    step(302);
    cc.mCyl.mCyl.mCenter.y=22;
    assert(cc_jump_attack(&cc)&&cc.mCyl.mCyl.mCenter.y==11.375f);
    assert(jumpPoses[&cc].pos.y==22);
    step(303);
    assert(cc_jump_attack(&cc));
    ++cc.actor.mBsPcId;
    step(304);
    assert(!cc_jump_attack(&cc));
    unsigned n=305;
    for(int color:{2,4}){
        cc.mColorType=color;
        for(int charged:{0,1}){
            cc.mElectricState=charged;
            step(n++);assert(cc_jump_attack(&cc));
            step(n++);assert(cc_jump_attack(&cc)); // uncharged jump too
            step(n++);assert(cc_jump_attack(&cc));
            cc.mElectricState=!charged;
            step(n++);assert(!cc_jump_attack(&cc));
        }
    }
    cc.mMode=0;
    for(int action:{CC_ACTION_NORMAL,CC_ACTION_ATTACK}){
        cc.mCurrAction=action;
        cc.mElectricState=0;
        step(n++);assert(!cc_jump_attack(&cc));
        cc.mElectricState=1;
        step(n++);assert(!cc_jump_attack(&cc));
        cc.actor.current.pos.x=7;
        step(n++);assert(cc_jump_attack(&cc));
        cc.mCyl.mCyl.mCenter.x=-9;
        step(n++);assert(cc_jump_attack(&cc) && cc.mCyl.mCyl.mCenter.x==7);
        assert(jumpPoses[&cc].pos.x==-9);
        step(n++);assert(cc_jump_attack(&cc));
        n+=2;
        step(n++);assert(!cc_jump_attack(&cc)); // expired
        for(int flags:{1,4,5}){
            step(n++);assert(cc_jump_attack(&cc));
            cc.mCyl.mObjAt.mSPrm=flags;
            cc.mStoneState=flags==5;
            step(n++);assert(!cc_jump_attack(&cc));
            cc.mCyl.mObjAt.mSPrm=5;
            cc.mStoneState=0;
        }
    }
    cc.mCurrAction=99;
    step(n);assert(!cc_jump_attack(&cc));

    bk_class bk;
    starts=cues=masses=sets=0;
    for(int i=0;i<6;++i){
        step(360+i);
        bk.mAttackFrame=22.5f+.5f*i;
        bk.mWeaponTipPos.x=10.f*i;
        if(i==5) bk.mWeaponSph.hit=&link;
        auto* hit=yari_hit_check(&bk,bk.mAttackFrame-.5f,23+float(i/2));
        assert(bool(hit)==(i==5));
        if(i>=3){
            assert(bk.mWeaponSph.mSph.mCenter.x==10*(i-1));
            assert(bk.mWeaponSph.mGObjAt.mVec.x==20);
        }
    }
    assert(starts==1 && cues==1 && masses==2 && sets==4 && bk.mAtHitWait==5);
}
// A calc writes the next call's input matrix. At step 1, the closing
// execute can still see the calc at step 0. The axis turns back before
// the next close, so blending the two endpoints cannot pass this test.
constexpr float calcX[]={0,160,-32,-160,-288,-416};
void pose(Body& b,int joint,int k){
    auto& m=b.mpAnmMtx[joint].m;
    m[0][3]=calcX[k];
    m[1][1]=1;
    m[2][2]=1;
}
struct Exchange {
    Status source{},player{};
    cCcD_Obj target;
    daPy_lk_c victim;
    int contacts=0;
    dCcD_Sph* pending=nullptr;
    bool guarded=false;
    unsigned hitStep=0;
    Exchange(fopAc_ac_c& actor,dCcD_Sph& a,int profile){
        bind(a,source,gabi::ea(&actor),actor.mBsPcId,profile);
        bind(target,player,gabi::ea(&target)-0x765c,21,0xa8);
        starts=sets=cues=masses=reversePlays=bodyBounces=armorBounces=0;
    }
    void check(dCcD_Sph& a,int k,int phase,float z,bool shield,bool miss){
        using fork60::combat::Attack;
        Attack attack(&a);
        assert(attack.tagged);
        bool allowed=attack.allow(&target);
        // Independent XZ reference. Link travels -16 per half. His
        // 25-radius body grazes the sphere at one sample or misses by .5.
        float x=(phase ? -32.f : 160.f)-16.f*(k-2-phase);
        float dx=x-a.mSph.mCenter.x, dz=z-a.mSph.mCenter.z;
        if(!allowed || dx*dx+dz*dz >= (25+a.mSph.r)*(25+a.mSph.r))return;
        assert(!miss && k==phase+2 && contacts==0);
        ++contacts;
        target.mObjTg={1,{&a}};
        a.hit=&link;
        a.mGObjAt.mRPrm=shield;
        attack.accepted(&target);
        assert(!attack.allow(&target));
        pending=&a;
        guarded=shield;
        hitStep=t60_step_counter();
    }
    // Link consumes the previous Move before the enemy's next execute.
    void read(){
        if(!pending)return;
        assert(t60_step_counter()==hitStep+1);
        victim.mCyl.mGObjTg.mRPrm=guarded?2:0;
        victim.mCyl.se=pending->mGObjAt.se;
        assert(victim.receive(pending->mGObjAt.mSpl,pending->power)==guarded);
        pending=nullptr;
    }
    void verify(bool shield,bool miss,int damage,int reaction){
        assert(!pending && contacts==!miss && victim.health==12-(!shield&&!miss)*damage);
        assert(victim.emitters==(!shield&&!miss) && victim.reaction==(!shield&&!miss)*reaction);
        assert(victim.slips==(!miss&&shield) && victim.sounds==victim.slips);
    }
};

void darknut(int type,bool armor,int phase,bool shield,bool miss){
    static unsigned base=600;
    base+=20;
    Body body;
    tn_class tn;
    tn.mpBodyMorf=activeBody=&body;
    tn.mAttackType=type;
    tn.mEquipmentType=armor;
    tn.mRemainingEquipmentPieces=armor;
    auto& a=tn.mWeponSph;
    auto& b=tn.mWepon2Sph;
    Exchange exchange(tn,a,0xce);
    b.mStts=a.mStts;
    const int first[]={19,armor?19:14,7,20,20,0};
    const int last[]={26,armor?28:23,9,24,26,1000};
    const int power=type+1+6*armor;
    const int spl=type<=1?6:type>=4?7:0;
    const bool bounce=!miss && shield && type<=1;
    const bool armed=type!=2 && type!=3;
    int reads=0;
    for(int k=0;k<6;++k){
        step(base+k);
        exchange.read();
        body.mFrameCtrl.mFrame=first[type]+.5f*(k-1);
        if(type==5)body.mFrameCtrl.mFrame=k<3?8+.5f*k:.5f*(k-3); // animation wrap
        pose(body,type==3?5:23,k);
        body.mpAnmMtx[type==3?23:5].m[0][3]=900; // wrong joint
        int before=sets;
        auto* hit=type==5?wepon_hit_check(&tn):tnStrike(&tn,&link);
        if(hit){assert(hit==&link && k==phase+3);++reads;}
        a.hit=b.hit=nullptr;
        assert(t60::dt()==.5f);
        if(k<2 || (bounce && k>=phase+3)){
            assert(sets==before);
            continue;
        }
        assert(sets==before+2 && a.type==8 && b.type==8);
        assert(a.power==power && b.power==power && a.mGObjAt.mSpl==unsigned(spl) &&
               b.mGObjAt.mSpl==unsigned(spl) && a.mSph.r==60 && b.mSph.r==40);
        assert(a.mSph.mCenter.x==calcX[k-1] && b.mSph.mCenter.x==calcX[k-1]);
        assert(a.mSph.mCenter.z==(armed?150:0) && b.mSph.mCenter.z==(armed?150*.3333f:0));
        float impulse=k%2?calcX[k-1]-calcX[k-3]:2*(calcX[k-1]-calcX[k-2]);
        assert(a.mGObjAt.mVec.x==impulse && b.mGObjAt.mVec.x==impulse);
        float z=(armed?150:0)+(miss?85.5f:84.5f);
        exchange.check(a,k,phase,z,shield,miss);
        if(a.hit)assert(!fork60::combat::Attack(&b).allow(&exchange.target));
        exchange.check(b,k,phase,z,shield,miss);
    }
    assert(starts==2 && reads==!miss && reversePlays==bounce);
    assert(bodyBounces==bounce && armorBounces==bounce && tn.mAttackState==(bounce?-1:1));
    exchange.verify(shield,miss,power,spl==7?-6:spl==6?-1:1);
    if(type==5 || bounce)return;
    // Integer frame test includes the trailing half. Read its hit even
    // if the animation just passed the window, then reject stale results.
    step(base+6);
    int before=sets;
    body.mFrameCtrl.mFrame=last[type]+.5f;
    assert(!wepon_hit_check(&tn) && sets==before+2);
    b.hit=&link;
    step(base+7);
    body.mFrameCtrl.mFrame=last[type]+1;
    assert(wepon_hit_check(&tn)==&link && sets==before+2);
    step(base+8);
    assert(!wepon_hit_check(&tn) && sets==before+2);
}

void bokoblin(int type,int phase,bool shield,bool miss){
    static unsigned base=3000;
    base+=30;
    Body body;
    bk_class bk;
    bk.mpMorf=&body;
    bk.mAttackKind=type;
    bk.mAtStartFrame=type==2?0:type==1?3:23;
    bk.mAtEndFrame=type==2?20:type==1?9:26;
    bk.mHasMachete=type!=2;
    auto& a=bk.mWeaponSph;
    a.SetR(type==2?25:60);
    a.SetAtSe(type==2?6:2);
    Exchange exchange(bk,a,0xbd);
    const bool bounce=type!=2 && shield && !miss;
    bk.eyePos.x=-80;
    for(int k=0;k<6;++k){
        step(base+k);
        exchange.read();
        fork60::enemy::countAttackWait(bk.mAtHitWait,bk.mBsPcId,bk_t60_first());
        bk.mAttackFrame=type==2?0:bk.mAtStartFrame+.5f*(k-1);
        bk.mWeaponTipPos.x=type==2?950:calcX[k];
        // joint_check[10] -> slot 14. Rotate +Y to +X and translate
        // by -25. The restored slot contains the earlier closing pose.
        auto& m=body.mpAnmMtx[10].m;
        m[0][1]=1;
        m[0][3]=calcX[k]-25;
        auto held=bk.dr.mJntPos[14];
        jointP(&bk,10);
        assert(bk.dr.mJntPos[14].x==calcX[k]);
        if(k%2)bk.dr.mJntPos[14]=held; // bk_t60_calc_restore
        int before=sets;
        bkStrike(&bk,&link,bk.mAttackFrame-.5f,bk.mAtStartFrame+float(k/2));
        a.hit=nullptr;
        assert(bk.mAtHitWait==((!miss && k>=phase+3)?5-(k-phase-3)/2:0));
        if(k<2){assert(sets==0 && (k==0 || a.mSph.mCenter.x==-80));continue;}
        if(k<phase+3 || miss)assert(sets==before+1);
        if(sets==before || bk.mAtHitWait)continue;
        assert(a.power==(type==1?2:1) && a.mGObjAt.mSpl==unsigned(type==1));
        assert(a.mSph.mCenter.x==calcX[k-1]);
        // The eye sets the first impulse, never the sphere midpoint.
        if(k<=3)assert(a.mGObjAt.mVec.x==48);
        float z=(type==2?50:85)+(miss?.5f:-.5f);
        exchange.check(a,k,phase,z,shield,miss);
    }
    assert(starts==1 && cues==(type!=2) && reversePlays==bounce && bk.mAttackDir==(bounce?-1:1));
    exchange.verify(shield,miss,type==1?2:1,type==1?-1:1);
    if(!miss && shield)assert(exchange.victim.sound==(type==2?LinkMotionConstants::JA_SE_OBJ_COL_N_BDY_MPLT:
                                                        LinkMotionConstants::JA_SE_OBJ_COL_SWS_NMTLP));
}

void lungeTiming(){
    Body body;
    tn_class tn;
    tn.mpBodyMorf=activeBody=&body;
    for(int type:{3,4})for(int jumping:{0,1}){
        tn.mAttackType=type;
        tn.mKickLunge=jumping;
        tn.speedF=jumpSounds=0;
        const int start=type==3?12:4, end=type==3?30:21;
        const float speed=type==3 && jumping?80:50;
        float travel=0;
        for(int k=0;k<2*(end-start+3);++k){
            step(4000+k);
            body.mFrameCtrl.mFrame=start-1.5f+.5f*k;
            lunge(&tn);
            if(k<2){assert(tn.speedF==0);continue;}
            if(k>=2*(end-start+2)){
                assert(tn.speedF==speed-10*(1+k%2));
                continue;
            }
            // tn_finishMovement facing straight ahead, then speed/4
            // per original interval in t60dr_speed_step.
            travel+=tn.speedF/8;
            assert(tn.speedF==speed && travel==(k-1)*speed/8);
        }
        assert(jumpSounds==(type==4));
    }
    step(4100);
    wwhd_t60_latch_set(gabi::ea(&tn.mpBodyMorf),bk_t60_frame_tag());
    body.mFrameCtrl.mFrame=12;
    tn.speedF=0;
    lunge(&tn);
    assert(tn.speedF==0); // pending replacement, old animation still visible
    step(4102);
    tn.mWeponTurnWait=1;
    body.mFrameCtrl.mFrame=3.5f;
    lunge(&tn);
    assert(tn.speedF==0);
    tn.mWeponTurnWait=0;
    tn.mDemoMode=1;
    lunge(&tn);
    assert(tn.speedF==0);
    tn.mDemoMode=0;
    lunge(&tn);
    assert(tn.speedF==50);
}

void specialCooldown(int phase){
    Body body;
    bk_class bk;
    bk.mpMorf=&body;
    bk.mAttackKind=2;
    bk.mAtStartFrame=0;
    bk.mAtEndFrame=20;
    bk.mHasMachete=0;
    sets=0;
    const int read=3+phase;
    fopAc_ac_c other;
    for(int k=0;k<=read+11;++k){
        step(4200+40*phase+k);
        fork60::enemy::countAttackWait(bk.mAtHitWait,bk.mBsPcId,bk_t60_first());
        // The attack frame holds while airborne, the physical joint moves.
        body.mpAnmMtx[10].m[0][3]=16*k;
        bk.dr.mJntPos[14].x=16*(k-k%2);
        if(k==read)bk.mWeaponSph.hit=&link;
        if(k==read+11)bk.mWeaponSph.hit=&other;
        int before=sets;
        auto* hit=yari_hit_check(&bk,0,0);
        bk.mWeaponSph.hit=nullptr;
        assert(hit==(k==read?&link:k==read+11?&other:nullptr));
        if(k<read || k>read+10)continue;
        assert(bk.mAtHitWait==5-(k-read)/2);
        if(k>=read+2 && k<read+10)assert(sets==before);
        if(k==read+10){
            assert(sets==before+1 && bk.mWeaponSph.mSph.mCenter.x==16*(k-1));
            assert(bk.mWeaponSph.mGObjAt.mVec.x==160);
        }
    }
}

void interruptions(){
    Body body;
    tn_class tn;
    tn.mpBodyMorf=activeBody=&body;
    tn.mAttackType=5;
    bk_class bk;
    bk.mpMorf=&body;
    bk.mAttackKind=2;
    bk.mAtStartFrame=0;
    for(int cancel:{0,1,2,3}){
        starts=sets=0;
        tn.mWeponAtStarted=bk.mAtStarted=0;
        tn.mAttackState=bk.mAttackDir=1;
        body.mFrameCtrl.mFrame=21;
        step(4401+cancel*10);
        assert(!wepon_hit_check(&tn) && !yari_hit_check(&bk,0,0));
        assert(starts==3 && sets==0);
        if(cancel==0){++tn.mBsPcId;++bk.mBsPcId;}
        if(cancel==1){tn.mAttackState=bk.mAttackDir=-1;}
        if(cancel==2){tn.mAttackType=3;bk.mAttackKind=1;}
        step(4402+cancel*10+(cancel==3?2:0));
        assert(!wepon_hit_check(&tn) && !yari_hit_check(&bk,0,0) && sets==0);
        tn.mAttackType=5;
        bk.mAttackKind=2;
    }
    // Reuse between the midpoint and the close cannot donate an old eye
    // or either retained matrix to the new actor's seed.
    step(4500);
    tn.mWeponAtStarted=bk.mAtStarted=0;
    bk.eyePos.x=-12;
    pose(body,23,1);
    assert(!wepon_hit_check(&tn) && !yari_hit_check(&bk,0,0));
    step(4501);
    ++tn.mBsPcId;
    ++bk.mBsPcId;
    bk.eyePos.x=17;
    pose(body,23,2);
    assert(!wepon_hit_check(&tn) && !yari_hit_check(&bk,0,0));
    assert(tn.mWeponSph.mSph.mCenter.x==-32 && bk.mWeaponSph.mSph.mCenter.x==17);

    // Mode 20 -> 21 does not reset mWeponAtStarted. An inherited
    // center is no evidence of an intervening pose, even with a hit bit.
    starts=sets=0;
    tn.mAttackState=0;
    tn.mWeponSph.hit=&link;
    step(4510);
    pose(body,23,0);
    assert(!wepon_hit_check(&tn) && sets==0);
    step(4511);
    pose(body,23,1);
    assert(!wepon_hit_check(&tn) && sets==2 && starts==0);
    assert(tn.mWeponSph.mSph.mCenter.x==0);
    tn.mWeponSph.hit=nullptr;
    step(4512);
    pose(body,23,2);
    assert(!wepon_hit_check(&tn) && sets==4 && tn.mWeponSph.mSph.mCenter.x==160);
    tn.mAttackState=-1;
    step(4513);
    assert(!wepon_hit_check(&tn) && sets==4);
    tn.mAttackState=1;
    step(4514);
    assert(!wepon_hit_check(&tn) && sets==4);
}

void legacyWeapons(){
    Body body;
    tn_class tn;
    tn.mpBodyMorf=activeBody=&body;
    tn.mAttackType=3;
    bk_class bk;
    bk.mAttackKind=2;
    bk.mAtStartFrame=0;
    bk.mHasMachete=0;
    for(int n:{1,2,4}){
        hybrid=0;
        wwhd_t60_dt=1.f/n;
        wwhd_t60_steps=n;
        starts=sets=0;
        tn.mWeponAtStarted=bk.mAtStarted=0;
        for(int k=0;k<2*n;++k){
            wwhd_t60_step_counter=4600+n*10+k;
            wwhd_t60_first=k%n==0;
            wwhd_t60_tick30=k%n==n-1;
            body.mFrameCtrl.mFrame=19+float(k+1)/n;
            body.mpAnmMtx[5].m[0][3]=100+k;
            bk.dr.mJntPos[14].x=50+k;
            assert(!wepon_hit_check(&tn) && !yari_hit_check(&bk,0,0));
            assert(starts==(k>=n-1?3:0) && sets==(k==2*n-1?3:0));
        }
        assert(tn.mWeponSph.mSph.mCenter.x==100+n && bk.mWeaponSph.mSph.mCenter.x==50+n);
    }
    wwhd_t60_dt=.5f;
    wwhd_t60_steps=2;
    hybrid=1;
}

void controls(){
    using fork60::combat::Attack;
    cCcD_Obj a,b,tg;
    Status one{},two{},player{};
    bind(a,one,0x2000,33,0xbd);
    bind(b,two,0x3000,34,0xce);
    bind(tg,player,gabi::ea(&tg)-0x765c,21,0xa8);
    step(380);
    fork60::enemy::mark(a);
    fork60::enemy::mark(b);
    Attack first(&a);
    assert(first.allow(&tg));
    first.accepted(&tg); // rejected by the collision service
    assert(first.allow(&tg));
    tg.mObjTg={1,{&a}};
    first.accepted(&tg);
    assert(!first.allow(&tg)&&Attack(&b).allow(&tg));
    step(381);
    fork60::enemy::mark(a);
    assert(!Attack(&a).allow(&tg));
    ++memory[gabi::ea(&tg)-0x765c+4];
    assert(!Attack(&a).allow(&tg));
    ++player.m_apid;
    assert(Attack(&a).allow(&tg)); // same address, new receiver
    step(382);
    fork60::enemy::mark(a);
    assert(Attack(&a).allow(&tg));
    s16 paused=0;
    recover(paused,21,0,20);
    for(unsigned i=383;i<=385;++i) {step(i); recover(paused,21,8,0);}
    step(386); recover(paused,21,0,0);
    assert(paused==20);
    step(387); recover(paused,21,0,0);
    assert(paused==19);
    mo2_class m;
    m.mAtStarted=1;
    m.mAttackFrame=34;
    m.mSpearHeadPos.x=30;
    sets=0;
    step(400);
    yari_hit_check(&m,33.5f,34.5f);
    assert(sets==2);
    m.mWeapon2Sph.hit=&link;
    step(401);
    m.mAttackFrame=34.5f;
    assert(yari_hit_check(&m,34,34.5f)==&link && sets==2); // last valid Move
    step(402);
    assert(!yari_hit_check(&m,34.5f,35.5f));
    m.mAttackFrame=30;
    step(403);
    assert(!yari_hit_check(&m,29.5f,30)); // stale on re-entry
    step(404);
    ++m.actor.mBsPcId;
    assert(!yari_hit_check(&m,29.5f,30)); // reused storage
    m.mWeapon2Sph.hit=nullptr;
    for(int mode:{0,1}){
        hybrid=mode;
        sets=0;
        step(500);
        yari_hit_check(&m,29.5f,30);
        assert(sets==(mode?2:0));
        step(501);
        yari_hit_check(&m,29.5f,30);
        assert(sets==(mode?4:2));
    }
    hybrid=0;
    s16 wait=0;
    recover(wait,1,0,20);
    step(502);
    recover(wait,1,0,0);
    assert(wait==19);
    wwhd_t60_dt=1;
    wwhd_t60_steps=1;
    sets=0;
    yari_hit_check(&m,29,30);
    assert(sets==2);
}
int main(){
    for(int phase:{0,1}){
        for(int d:{20,30}) recovery(phase,d);
        moblin(phase,false,false);
        moblin(phase,true,false);
        moblin(phase,false,true);
        for(int outcome:{0,1,2}){
            for(int kind=0;kind<6;++kind)
                for(bool armor:{false,true})darknut(kind,armor,phase,outcome==1,outcome==2);
            for(int kind:{0,1,2})bokoblin(kind,phase,outcome==1,outcome==2);
        }
    }
    otherAttacks();
    lungeTiming();
    interruptions();
    legacyWeapons();
    for(int phase:{0,1})specialCooldown(phase);
    controls();
    std::puts("PASS Hybrid combat");
}
