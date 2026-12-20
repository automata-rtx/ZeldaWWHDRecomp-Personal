// Actual bridge/stair execution, Helmaroc target selection, BG slot management
// and shared rate publication. Model the guest services without game assets.
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstdint>
#include <cstdlib>
#include <type_traits>
#include <unordered_map>
#include <utility>
using u32=unsigned; using s32=int; using f32=float; using s16=short; using u16=unsigned short;
using s8=signed char; using u8=unsigned char; using BOOL=int; using cPhs_State=int;
constexpr int TRUE=1,FALSE=0;
template<class T> using be=T;
template<class T> struct Ptr {
    T* p{};
    T* get() const { return p; }
    operator T*() const { return p; }
    T* operator->() const { return p; }
    void operator=(T* q) { p=q; }
};
struct cXyz { float x{},y{},z{}; void copy(const cXyz& v){*this=v;} };
struct csXyz { s16 x{},y{},z{}; };
struct Mtx34 { cXyz p; csXyz angle; cXyz scale{1,1,1}; } stack;
struct GXColor {};
struct fopAc_ac_c {
    u32 pad{}, mBsPcId=12, mParameters{}, model{}, cullMtx{}, actor_status=0x100;
    int mProcName{},health{};
    struct { cXyz pos; csXyz angle; s8 roomNo{}; } current;
    struct { GXColor mColorK0; } tevStr;
    csXyz shape_angle; cXyz eyePos,scale{1,1,1};
};
struct Metrics {
    int moves{}, registrations{}, releases{}, orders{}, animations{}, fades{}, on{}, off{};
    int breaks{}, rolls{}, fragments{}, particles{}, cylinders{}, swaps{}, timers{};
    bool sw{}, held{}, fail{};
    unsigned riders{};
} w;
unsigned mode=1,n=2,now=0;
bool closing,first;
float dt;
std::unordered_map<u32,u32> memory, tags;
namespace gabi {
template<class T> struct Local {
    T t{};
    T* get(){return &t;}
    T* operator->(){return &t;}
    operator T*(){return &t;}
};
unsigned ea(const void* p){return unsigned(reinterpret_cast<uintptr_t>(p));}
template<class T> T load(unsigned k){return memory.at(k);}
template<class T> T* at(unsigned k){
    if constexpr(std::is_same_v<T,u32>)return &memory[k];
    else if constexpr(std::is_same_v<T,float>){static float speed;return &speed;}
    else std::abort();
}
float fadds_ppc(float a,float b){return a+b;}
int ftoi(float v){return int(v);}
auto guest_fn(const void* f){return f;}
}
namespace t60 {
bool tick30(){return closing;}
bool first_step(){return first;}
unsigned steps(){return n;}
float dt(){return ::dt;}
}
bool t60pic_on(){return false;}
void wwhd_t60_pic_record(...){std::abort();}
bool t60_fs_read(u32,int,void*){return false;}
bool t60_held(unsigned){return w.held;}
float t60_set_dt(float f){return std::exchange(dt,f);}
unsigned t60_step_counter(){return now;}
void t60py_swap_begin(){++w.swaps;}
void t60py_swap_end(){--w.swaps;}
void wwhd_t60_latch_set(unsigned k,unsigned v){tags[k]=v;}
int wwhd_t60_latch_pending(unsigned k,unsigned v){
    auto i=tags.find(k);
    if(i==tags.end())return false;
    if(i->second==v)return true;
    tags.erase(i);return false;
}
#define GABI_GAME_BUILD 1
#define GABI_T60 1
#include "d/actor/d_a_bdkobj_t60.h"
#include "d/actor/d_a_tower_hybrid.h"
#include "d/actor/fork_surface.h"
#include "d/actor/fork_surface_rate.h"
extern "C" void wwhd_t60_whole_picture(u32){}
extern "C" unsigned wwhd_fork_hybrid(){return mode;}
extern "C" unsigned wwhd_fork_passengers(unsigned,unsigned){return w.riders;}
bool physical(fopAc_ac_c* a){return fork60::surface_rate::physical(gabi::ea(a));}
void phase(int k,int count=2,int m=1){
    assert(!w.swaps);
    mode=m;n=count;closing=k==count;first=k==1;dt=1.f/count;
    if(first && m!=2)++memory[0x101FF558];
    if(m!=2)++now;
}

// Use the real slot allocator, including the full-table failure path.
constexpr u32 MAX_BG=256;
struct dBgW {
    unsigned m_id=MAX_BG;
    int mCrrFunc{};
    const void* mRideCallback{};
    enum {TypicalCorrection=1};
    Mtx34* source{};
    Mtx34 old,current;
    bool ChkUsed(){return m_id<MAX_BG;}
} mesh;
using BdkObjBgWorldView=dBgW;
using cBgWMesh=dBgW;
struct cBgS_ChkElm {
    enum {USED=1};
    unsigned m_flags{};
    fopAc_ac_c* actor{};
    void Regist2(dBgW*,u32,void* a){m_flags=USED;actor=static_cast<fopAc_ac_c*>(a);}
    void Release(){*this={};}
};
struct cBgS {
    cBgS_ChkElm m_chk_element[MAX_BG]{};
    bool Regist(cBgWMesh*,u32,void*);
    bool Release(cBgWMesh*);
} bg;
u32 l_SetCounter;
bool cBgW_ChkMemoryError(dBgW*){return w.fail;}
void assertion(...){std::abort();}
#include "world.inc"
using dBgS=cBgS;
dBgS* dComIfG_Bgsp(){return &bg;}
bool dBgS_Regist(dBgS* s,dBgW* b,fopAc_ac_c* a){
    ++w.registrations;
    return s->Regist(b,a->mBsPcId,a);
}
bool cBgS_Release(dBgS* s,dBgW* b){
    ++w.releases;
    assert(b->ChkUsed() && !physical(s->m_chk_element[b->m_id].actor));
    return s->Release(b);
}
void dBgW_Move(dBgW* b){
    ++w.moves;
    if(mode==1 && n==2 && !closing)
        assert(physical(bg.m_chk_element[b->m_id].actor));
    b->old=b->current;b->current=*b->source;
}
void MtxTrans(float x,float y,float z,int){stack={};stack.p={x,y,z};}
Mtx34* calc_mtx(){return &stack;}
void cMtx_XrotM(Mtx34* m,s16 a){m->angle.x=a;}
void cMtx_YrotM(Mtx34* m,s16 a){m->angle.y=a;}
void cMtx_ZrotM(Mtx34* m,s16 a){m->angle.z=a;}
void PSMTXCopy(Mtx34* src,Mtx34* dst){*dst=*src;}
namespace mDoMtx_stack_c {
void transS(float x,float y,float z){MtxTrans(x,y,z,0);}
void YrotM(s16 a){stack.angle.y=a;}
void scaleM(float x,float y,float z){stack.scale={x,y,z};}
Mtx34* get(){return &stack;}
}
struct J3DModel{} model;
J3DModel* actor_model(fopAc_ac_c*){return &model;}
void J3DModel_setBaseTRMtx(J3DModel*,Mtx34*){}
Mtx34* J3DModel_getBaseTRMtx(J3DModel*){return &stack;}
u32 fopAcM_GetParam(fopAc_ac_c* a){return a->mParameters;}
int fopAcM_GetRoomNo(fopAc_ac_c*){return 0;}
void dComIfG_resDelete(...){}
void* dComIfGp_getParticle(){return nullptr;}
void dPa_control_set(...){++w.particles;}
struct { int bytes{}; } appearEvent,disappearEvent,m_arcname;
struct LbridgeEmitter {
    u8 mGlobalAlpha{};
    void playCreateParticle(){}
    void playDrawParticle(){}
    void stopDrawParticle(){}
    void becomeInvalidEmitter(){}
};
LbridgeEmitter* dComIfGp_particle_set(...){++w.particles;return nullptr;}
struct Animation {
    struct { int mEnd=32,rate{},frame{};
        int getFrame(){return frame;}
        int getStart(){return 0;}
        void setRate(float r){rate=int(r);}
        void setFrame(float f){frame=int(f);}
    } mFrameCtrl;
    void play(){++w.animations;}
};
void mDoExt_baseAnm_play(Animation* a){a->play();}
struct daLbridge_c : fopAc_ac_c {
    enum { NO_DEMO, APPEAR_DEMO, DISAPPEAR_DEMO };
    J3DModel* mpModel=&::model; dBgW* mpBgW=&mesh; Mtx34 mMtx;
    LbridgeEmitter* mpEmitter{};
    Animation mBtkAnm,mBpkAnm,mBrkAnm;
    int mPhs{},mDemoState{},mSwitchNo{},mAppearEventIdx{},mDisappearEventIdx{};
    u8 mTimer{},mIsSw{};
    float cullSizeFar{};
    void* heap=this;
    struct {bool checkCommandDemoAccrpt(){return false;} void onCondition(int){} } eventInfo;
    void set_mtx(){}
    void set_on_se(){++w.on;}
    void set_off_se(){++w.off;}
    void CreateInit(); void setMoveBGMtx(); bool _execute(); void sw_check();
    void demo(); void appear_bridge(); void disappear_bridge();
};
namespace daLbridge_prm { u8 getSwitchNo(daLbridge_c* a){return a->mParameters&255;} }
enum { ID_IT_SN_RBRIDGE_FLSH00, ID_IT_SN_RBRIDGE_APP00, UNK_0E01, UNK_0F40, dEvtCnd_UNK2_e };
void fopAcM_setCullSizeBox(...){}
bool fopAcM_isSwitch(fopAc_ac_c*,int){return w.sw;}
int dComIfGp_evmng_getEventIdx(...){return 1;}
void fopAcM_offDraw(...){}
void lbridge_fopAcM_onDraw(...){}
void lbridge_cLib_calcTimer_u8(u8* v){++w.timers;if(*v)--*v;}
void lbridge_cLib_chaseUC(u8*,int,int){++w.fades;}
bool dComIfGp_evmng_startCheck(int){return false;}
bool dComIfGp_evmng_endCheck(int){return false;}
void dComIfGp_event_reset(){}
int dComIfGs_getEvent(){return 0;}
void dSv_event_onEventBit(int,int){}
bool dSv_event_isEventBit(int,int){return false;}
void fopAcM_orderOtherEventId(...){++w.orders;}
#include "light.inc"

enum {fpcNm_PLAYER_e=0xa8, fpcNm_BDKOBJ_e=0xef, ID_IT_SN_DK_BRIDGE_L00,
    ID_IT_SN_DK_BRIDGE_S00,ID_IT_SN_DK_BRIDGE_TENITA00,ID_IT_ST_DK_BRIDGE_SMOKE00,
    JA_SE_OBJ_MJ_WBOARD_BRK,ID_IT_ST_DK_BLOCK_SMOKE00,ID_IT_SN_DK_BLOCK_S00,ID_IT_SN_DK_BLOCK_L00,
    ID_IT_ST_DK_POLE_SMOKE00,ID_IT_SN_DK_POLE_S00,ID_IT_SN_DK_POLE_L00,TEV_TYPE_BG0,
    dRes_INDEX_BDKOBJ_DZB_S_TOWER_BRIDGE_e,cBgW_MOVE_BG_e,fopAcCnd_INIT_e,cPhs_COMPLEATE_e,cPhs_ERROR_e};
struct dBgS_GndChk{}; struct dBgS_LinChk{}; struct dPa_levelEcallBack{};
struct dCcD_GObjInf{};
struct BdkObjAttackInfo {dCcD_GObjInf* mpObj;int mResultingAttackType;};
struct Status {void Init(...){}};
struct Shape {
    void Set(...){} void SetStts(Status*){} void SetH(float){} void SetR(float){} void SetC(cXyz*){}
    bool ChkTgHit(){return false;} void* GetTgHitObj(){return nullptr;}
};
struct bdo_eff_s {
    int mState{},mFrameCounter{}; float mScale{},mSpeedY{},mSpeedF{};
    cXyz mPos; csXyz mAngle,mAngleSpeed; J3DModel* mpModel{};
    Status mStts; Shape mSph;
};
struct bdkobj_class:fopAc_ac_c {
    Ptr<dBgW> pm_bgw;
    Mtx34 mMtx;
    int mPhase{},mType{},mBreakTimer{},mSmokeAlpha{};
    bdo_eff_s mEffs[3];
    struct {u32 mColor{}; int mFollowOff{};void end(){}void remove(){} } mSmokeCb;
    Shape mCyl; Status mStts;
};
struct {int mText{};} l_deleteArcName,l_createArcName,l_heapArcName,l_assertFile,l_assertExpression;
struct {int entries[3]{};} bdl_data,hahen_bdl_data;
struct Smoke {int mGlobalAlpha,mStatus;};
Smoke* BdkObj_getEmitter(bdkobj_class*){return nullptr;}
struct J3DModelData{}; struct cBgD_t{};
void* dComIfG_getObjectRes(...){return nullptr;}
J3DModel* mDoExt_J3DModel__create(...){return &model;}
void JUT_ASSERT_fail(...){std::abort();}
dBgW* new_dBgW(){return &mesh;}
bool cBgW_Set(dBgW* b,cBgD_t*,int,Mtx34* m){b->source=m;b->old=b->current=*m;return false;}
void fopAcM_SetMin(...){} void fopAcM_SetMax(...){}
bool fopAcM_CheckCondition(...){return true;} void fopAcM_OnCondition(...){}
void bdkobj_class_ct(bdkobj_class*){}
int dComIfG_resLoad(...){return cPhs_COMPLEATE_e;}
bool fopAcM_entrySolidHeap(fopAc_ac_c* a,BOOL(*fn)(fopAc_ac_c*),int){return fn(a);}
int fpcM_GetName(fopAc_ac_c* a){return a->mProcName;}
bool fopAcM_IsActor(fopAc_ac_c* a){return a!=nullptr;}
int dComIfGp_getReverb(int){return 0;}
void mDoAud_seStart(...){++w.breaks;}
float cM_rndF(float){++w.rolls;return 0;}
float cM_rndFX(float){++w.rolls;return 0;}
int dKy_getEnvlight(){return 0;} void settingTevStruct(...){}
float REG_F(int,int){return 0;}
fopAc_ac_c* BdkObj_powerCheck(BdkObjAttackInfo*){return nullptr;}
int l_angleGuard,cc_cyl_src,hahen_sph_src;
csXyz l_effAngle;
cXyz non_pos;
void dComIfG_Ccsp_Set(Shape*){++w.cylinders;}
void top_hahen_move(...){std::abort();}
void kaidan_hahen_move(bdkobj_class*,bdo_eff_s*,dBgS_GndChk*,dBgS_LinChk*){++w.fragments;}
#include "stair.inc"
#include "target.inc"

void reset(fopAc_ac_c& a,unsigned profile,unsigned param){
    w={};bg={};mesh={};tags.clear();l_SetCounter=0;
    a.mParameters=param;a.mProcName=profile;a.current.pos={64,128,-32};
    memory[gabi::ea(&a)+4]=a.mBsPcId;
    phase(1);
}
void light(daLbridge_c& a,bool on=false,unsigned sw=8){
    reset(a,0x1ab,sw);w.sw=on;
    a.scale.x=2;
    a.setMoveBGMtx();
    mesh.source=&a.mMtx;mesh.current=mesh.old=a.mMtx;
    a.CreateInit();
}
void tower(bdkobj_class& a,unsigned type=2){
    reset(a,fpcNm_BDKOBJ_e,type);
    assert(daBdkobj_Create(&a)==cPhs_COMPLEATE_e);
}
// Controlled horizontal DZB patch [-4,4] about its origin. Sample the
// actual registry, independently of the actor's switch or break command.
bool support(float x){
    if(!mesh.ChkUsed()) return false;
    assert(bg.m_chk_element[mesh.m_id].m_flags & cBgS_ChkElm::USED);
    return mesh.current.p.y==128 && std::abs(x-mesh.current.p.x)<=4*mesh.current.scale.x;
}
void lights(){
    for(bool initial:{false,true})for(int edge:{1,2}){
        daLbridge_c a;
        light(a,initial);
        if (edge==1) w.riders=fork60::passengers::Mixed;
        assert(physical(&a)==initial && support(64)==initial);
        for(int k=1;k<=2;++k){
            phase(k);w.sw=k<edge?initial:!initial;
            a._execute();
            assert(support(72)==w.sw && !support(72.01f) && physical(&a)==w.sw);
            assert(dt==.5f && !w.swaps && w.animations==3*(k==2));
            assert(w.orders==(k==2) && w.on==(!initial && k>=edge) && w.off==(initial && k>=edge));
        }
        assert(w.registrations==1 && w.releases==initial && w.moves==1);
        assert(a.mTimer==(initial?0:30));
        w.sw=initial; // delete between a switch change and the next turn
        daLbridge_Delete(&a);
        assert(!support(64) && !physical(&a) && w.releases==1);
    }
    daLbridge_c a;
    light(a);
    w.sw=true;a._execute();
    assert(support(64) && w.on==1 && a.mTimer==31 && !w.timers);
    phase(1,2,2);w.sw=false;a._execute();
    assert(support(64) && !w.off && !w.orders);
    phase(2);a._execute();
    assert(!support(64) && w.off==1 && w.orders==1 && a.mDemoState==a.DISAPPEAR_DEMO);
    phase(1);w.sw=true;a._execute();phase(2);a._execute();
    assert(support(64) && w.on==2 && w.off==1 && w.registrations==2 && w.releases==1);
    daLbridge_c fixed;
    light(fixed,false,0xff);
    fixed._execute();phase(2);fixed._execute();
    assert(support(64) && w.registrations==1 && !w.orders && !w.on && !w.off);
    daLbridge_c retry;
    light(retry);w.fail=w.sw=true;retry._execute();
    assert(!physical(&retry) && !support(64) && !w.moves);
    w.fail=false;phase(2);retry._execute();
    assert(physical(&retry) && support(64) && w.registrations==2 && w.on==1 && w.moves==1);
    daLbridge_c cancelled;
    light(cancelled);w.fail=w.sw=true;cancelled._execute();
    phase(2);w.sw=false;cancelled._execute();
    assert(!physical(&cancelled) && !support(64) && !w.moves && !w.releases && w.off==1);
    daLbridge_c busy;
    light(busy);w.sw=true;
    for(auto& slot:bg.m_chk_element)slot.m_flags=cBgS_ChkElm::USED;
    busy._execute();
    assert(!physical(&busy) && !support(64));
    bg.m_chk_element[47].Release();
    phase(2);busy._execute();
    assert(mesh.m_id==47 && physical(&busy) && support(64) && w.on==1);
}
void stairs(){
    fopAc_ac_c link;
    link.mProcName=fpcNm_PLAYER_e;
    bdkobj_class stair;
    tower(stair);
    fopAc_ac_c other;
    dBgW wrong;
    wrong.m_id=mesh.m_id;
    ride_call_back(&mesh,&stair,&other);
    ride_call_back(&wrong,&stair,&link);
    assert(!obj_s_sub(&stair,nullptr));
    phase(1,2,2);ride_call_back(&mesh,&stair,&link);
    assert(!stair.health);
    phase(1,2,0);ride_call_back(&mesh,&stair,&link);
    assert(!stair.health);
    phase(2,2,0);ride_call_back(&mesh,&stair,&link);
    assert(stair.health==10);
    for(int touch:{1,2})for(bool before:{false,true})for(bool miss:{false,true}){
        bdkobj_class a;
        tower(a);
        assert(support(64) && mesh.old.p.y==128 && physical(&a) && mesh.mRideCallback);
        for(int k=1;k<=2;++k){
            phase(k);
            if(!before)daBdkobj_Execute(&a);
            // Link passes over the edge at x=68 once, or misses by 1/4.
            float x=68.f+.25f*miss+8.f*std::abs(k-touch);
            if(support(x))ride_call_back(&mesh,&a,&link);
            if(before)daBdkobj_Execute(&a);
            assert((obj_s_sub(&a,nullptr)==&a)==(!miss && k>=touch));
            assert(w.moves==k && !w.rolls && physical(&a) && dt==.5f && !w.swaps);
        }
        int remaining=miss?0:10-int(before || touch==1);
        assert(a.health==remaining);
        for(int i=0;i<remaining;++i){
            phase(1);daBdkobj_Execute(&a);assert(a.health==remaining-i);
            phase(2);daBdkobj_Execute(&a);assert(a.health==remaining-i-1);
        }
        assert(!obj_s_sub(&a,nullptr));
    }
    for(int edge:{1,2})for(bool remove:{false,true}){
        bdkobj_class a;
        tower(a);
        for(int k=1;k<=2;++k){
            phase(k);
            if(k==edge)a.mParameters=15; // Helmaroc's peck
            daBdkobj_Execute(&a);
            assert(support(64)==(k<edge) && physical(&a)==(k<edge));
            if(k>=edge){
                ride_call_back(&mesh,&a,&link);
                assert(!obj_s_sub(&a,nullptr) && !a.health && w.releases==1);
                if(remove){daBdkobj_Delete(&a);break;}
            }
            if(k==1)assert(!w.rolls && !w.breaks && !a.mBreakTimer && !w.fragments);
        }
        if(!remove){
            assert(!a.model && a.mBreakTimer==99 && w.breaks==1 && w.rolls==18 && w.fragments==2);
            phase(1);daBdkobj_Execute(&a);
            assert(a.mBreakTimer==99 && w.fragments==4);
            phase(2);daBdkobj_Execute(&a);
            assert(a.mBreakTimer==98 && w.fragments==6 && w.rolls==18 && w.breaks==1);
            daBdkobj_Delete(&a);
        }
        assert(w.releases==1 && !physical(&a));
    }
}
void controls(){
    for(unsigned type:{0,1}){
        bdkobj_class a;tower(a,type);
        daBdkobj_Execute(&a);assert(w.cylinders==1 && !physical(&a));
        phase(2);daBdkobj_Execute(&a);assert(w.cylinders==2 && !w.registrations && !w.moves);
    }
    for(int rate:{1,2,4}){
        daLbridge_c a;light(a);w.sw=true;
        for(int k=1;k<=rate;++k){
            phase(k,rate,0);a._execute();
            assert(support(64)==(k==rate) && !physical(&a));
        }
        assert(w.orders==1 && w.animations==3 && w.on==1);
        bdkobj_class b;tower(b);
        b.mParameters=15;
        for(int k=1;k<=rate;++k){
            phase(k,rate,0);daBdkobj_Execute(&b);
            assert(support(64)==(k!=rate) && !physical(&b));
        }
        assert(w.releases==1 && w.breaks==1 && w.rolls==18);
    }
    bdkobj_class a;tower(a);
    a.current.pos.y+=4;daBdkobj_Execute(&a);
    assert(mesh.old.p.y==128 && mesh.current.p.y==132 && !support(64));
    phase(2);a.current.pos.y-=4;daBdkobj_Execute(&a);
    assert(mesh.old.p.y==132 && mesh.current.p.y==128 && support(64));
    phase(1,2,2);a.mParameters=15;daBdkobj_Execute(&a);
    assert(support(64) && !w.releases);
    phase(1);daBdkobj_Execute(&a);
    phase(1,1);daBdkobj_Execute(&a);
    assert(!support(64) && w.releases==1 && w.breaks==1 && !physical(&a));
    bdkobj_class b;tower(b);
    w.riders=fork60::passengers::Mixed;daBdkobj_Execute(&b);
    assert(!w.moves && !physical(&b) && t60wc::isWhole(gabi::ea(&b)));
    phase(2);daBdkobj_Execute(&b);assert(w.moves==1 && !physical(&b));
    phase(1);w.riders=0;daBdkobj_Execute(&b);assert(physical(&b) && !t60wc::isWhole(gabi::ea(&b)));
    ++memory[gabi::ea(&b)+4];assert(!physical(&b));
    bdkobj_class gone;tower(gone);
    w.riders=fork60::passengers::Mixed;gone.mParameters=15;
    daBdkobj_Execute(&gone);
    assert(!support(64) && w.releases==1 && !physical(&gone) && !w.breaks);
    phase(2);daBdkobj_Execute(&gone);
    assert(!support(64) && w.releases==1 && w.breaks==1 && w.rolls==18);
    bdkobj_class deleted;tower(deleted);
    daBdkobj_Execute(&deleted);daBdkobj_Delete(&deleted);
    assert(!support(64) && !physical(&deleted) && w.releases==1);
}
int main(){
    lights();stairs();controls();
    std::puts("Hybrid light bridge and Helmaroc stair collision checks passed");
}
extern "C" { unsigned wwhd_fork_hit_stop_steps=0; }
