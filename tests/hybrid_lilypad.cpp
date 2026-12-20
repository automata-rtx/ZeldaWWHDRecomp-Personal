// Synthetic three-joint collision triangle. Run the game's SK2 execute,
// J3D playback, joint callback, skinning, copy-back and rider correction.
#include "hybrid_checks.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <unordered_map>
#include <utility>

using u32=uint32_t; using s32=int; using u16=uint16_t; using s16=int16_t;
using s8=int8_t; using u8=uint8_t; using f32=float; using f64=double; using BOOL=int;
template<class T> using be=T;
template<class T> struct Ptr {
    T* p{};
    T* get() const { return p; }
    operator T*() const { return p; }
    T* operator->() const { return p; }
    void operator=(T* v) { p=v; }
};
constexpr int TRUE=1, JA_SE_OBJ_SHOKU_LIFT_MOVE=0x3823;
static u32 mode=1, steps=2, stamp, id=11;
static bool closing, held;
static float dt=.5f;
static int moves, sounds, plays, releases;
static bool markedAtPlay;
static std::unordered_map<u32,u32> latches;
extern "C" unsigned wwhd_fork_hybrid() { return mode; }
void wwhd_t60_latch_set(u32 k,u32 v) { latches[k]=v; }
bool wwhd_t60_latch_pending(u32 k,u32 v) {
    if (latches.contains(k) && latches[k]==v) return true;
    latches.erase(k);
    return false;
}
bool t60_held(u32) { return held; }
u32 t60_step_counter() { return stamp; }
float t60_set_dt(float v) { return std::exchange(dt,v); }
namespace t60 {
bool first_step() { return !closing; }
bool tick30() { return closing; }
float dt() { return ::dt; }
int steps() { return ::steps; }
}
namespace t60objw { template<class T> struct Logic { static constexpr int kOps=0; }; }
namespace t60w {
template<class T> struct Guard {
    float saved=dt;
    bool skip=dt!=1 && !closing, model=false;
    Guard(T*,int) { dt=1; }
    ~Guard() { dt=saved; }
};
}
struct cXyz {
    float x,y,z;
    void copy(const cXyz& p) { *this=p; }
    bool operator==(const cXyz&) const = default;
};
alignas(32) static cXyz vertices[3], previous[3];
namespace gabi {
template<class T> struct Local { T v{}; T* get(){return &v;} T* operator->(){return get();} };
struct AutoFrame { explicit AutoFrame(int) {} };
int current_function(){return 0;}
int ftoi(float f){return int(f);}
u32 ea(const void* p) { return p==vertices ? 0x2000 : 0x1000; }
template<class T> T load(u32 a){ if(a!=0x1004) std::abort(); return id; }
template<class T> T* at(u32 a) {
    if (a<0x2000 || a>=0x2000+sizeof(vertices)) std::abort();
    return reinterpret_cast<T*>(reinterpret_cast<u8*>(vertices)+a-0x2000);
}
template<class T> void store(u32 a,T v) { *at<T>(a)=v; }
float fmuls_ppc(float a,float b) { return a*b; }
float fadds_ppc(float a,float b) { return a+b; }
float fsubs_ppc(float a,float b) { return a-b; }
float fnmsubs(float a,float b,float c) { return std::fma(-a,b,c); }
float fmadds(float a,float b,float c) { return std::fma(a,b,c); }
}
#include "d/actor/fork_surface_rate.h"
#include "j3d_animation_t60.h"
using gabi::fmuls_ppc;
using gabi::fsubs_ppc;
constexpr float l_frameEpsilon=.001f, normalEpsilon=.00001f, l_zero=0;
double J3DFrameCtrl_fmod(double a,double b){ return std::fmod(a,b); }
struct J3DFrameCtrl {
    enum { EMode_NONE, EMode_RESET, EMode_LOOP, EMode_REVERSE, EMode_LOOP_REVERSE };
    enum { STATE_STOP_E=1, STATE_LOOP_E=2 };
    float mRate=.5f,mFrame=0;
    s16 mStart=0,mEnd=36,mLoop=0;
    u8 mAttribute=EMode_LOOP,mState=0;
    void setFrame(float v){mFrame=v;}
    s32 checkPass(f32);
    void update();
};
#define T60_SMOOTH2(scale,cap) do { if(dt!=1) std::abort(); } while(0)
#include "frame.inc"

struct Mtx34 { float x,y,z; };
struct HdWeightVertex {
    cXyz mPosition;
    s8 mBones[8]={-1,-1,-1,-1,-1,-1,-1,-1};
    float mWeights[8]{};
};
struct HdWeightInput { u32 mCount=3; HdWeightVertex mVertices[3]{}; } input;
struct HdWeightResource { u16 mFlags=1; int mMatrixCount=2; Mtx34 mMatrixResource[4]; } rig;
struct HdWeightModel { HdWeightResource* mResource=&rig; int mBufferIndex=0,mMatrixTarget=0; };
struct HdVertexWeight {
    HdWeightInput* mpInput=&input;
    cXyz* mpOutput=vertices;
    void calc(HdWeightModel*);
};
constexpr int HdTail_MatrixLocked=1;
void hdTailUpdateMatrix(int*,u32 i){if(i!=1 || rig.mFlags) std::abort();}
Mtx34* hdTailGetMatrices(Mtx34 (*m)[4],u32){return *m;}
void hdTailTransform(Mtx34* m,cXyz* p,cXyz* v){*v={p->x+m->x,p->y+m->y,p->z+m->z};}
struct BgSvData { int m_v_num=3; } bgdata;
cXyz& vertexAt(cXyz* p,u32 i){return p[i];}
struct dBgWSv {
    Ptr<cXyz> mBackVtx{previous},pm_vtx_tbl{};
    Ptr<BgSvData> pm_bgd{&bgdata};
    void CopyBackVtx();
    BOOL CrrPosWork(cXyz*,u32,u32,u32);
};
namespace Sk2 {
struct dBgWDeform: dBgWSv {
    Ptr<cXyz> mpVtx;
    void MoveAfterAnmCalc(cXyz*);
    void Move(){pm_vtx_tbl=mpVtx; ++moves;}
};
struct JointData { int mJntNo; };
struct CpuVertices: HdVertexWeight { cXyz* mpVtx=vertices; };
}
void sk2CopyBackVertices(Sk2::dBgWDeform* bg){bg->pm_vtx_tbl=bg->mpVtx; bg->CopyBackVtx();}
struct J3DModel: HdWeightModel {
    void* user{};
    void* getUserArea(){return user;}
    Mtx34* getAnmMtx(int j){return &rig.mMatrixResource[j];}
} model;
void sk2CalcVertices(Sk2::CpuVertices* v,J3DModel* m){v->calc(m);}
using J3DNode=Sk2::JointData;
using J3DJoint=J3DNode;
J3DJoint* J3DNode_toJoint(J3DNode* p){return p;}
constexpr int J3DNodeCBCalcTiming_In=0, KSYLF_00_JNT_B1_e=3;
struct J3DSys {
    static inline Mtx34 temp;
    static inline Mtx34* mCurrentMtx=&temp;
    J3DModel* getModel(){return &model;}
} j3dSys;
Mtx34* calc_mtx(){static Mtx34 m; return &m;}
void PSMTXCopy(Mtx34* a,Mtx34* b){*b=*a;}
void mtx_copy(Mtx34* a,Mtx34* b){*a=*b;}
// Encode rotations on the synthetic rig as exact binary offsets. Each
// vertex exposes both the sampled clip time and its joint's sway.
void cMtx_XrotM(Mtx34* m,s16 x){m->x+=x/1024.f;}
void cMtx_YrotM(Mtx34* m,s16 y){m->x+=y/1024.f;}
void cMtx_ZrotM(Mtx34* m,s16 z){m->z+=z/1024.f;}
void MtxPosition(cXyz*,cXyz* p){auto& m=*calc_mtx(); *p={m.x,m.y,m.z};}
namespace mDoMtx_stack_c {
void transS(float,float,float){}
void YrotM(int){}
Mtx34* get(){return calc_mtx();}
}
void mDoMtx_XrotM(Mtx34*,int){}
void mDoMtx_ZrotM(Mtx34*,int){}
void J3DModel_setBaseScale(J3DModel*,cXyz*){}
void J3DModel_setBaseTRMtx(J3DModel*,Mtx34*){}
static BOOL nodeCallBack(J3DNode*,int);
struct Morf {
    J3DFrameCtrl mFrameCtrl;
    void setFrame(float f){mFrameCtrl.mFrame=int(f);}
    float getFrame(){return mFrameCtrl.mFrame;}
    void setPlaySpeed(float v){mFrameCtrl.mRate=v;}
    float getPlaySpeed(){return mFrameCtrl.mRate;}
    bool checkFrame(float f){return mFrameCtrl.checkPass(f);}
    void play(void*,int,int){
        markedAtPlay=fork60::surface_rate::physical(0x1000);
        ++plays;
        mFrameCtrl.update();
    }
    J3DModel* getModel(){return &model;}
    void calc(){
        for(int j=1;j<=3;j++){
            *model.getAnmMtx(j)={0,getFrame(),0};
            J3DNode joint{j};
            nodeCallBack(&joint,0);
        }
    }
};
struct Angle { s16 x,y,z; };
struct sk2_class {
    int mType=0,mPhase=0;
    s16 mMoveState=1,mWaitTimer=0,mSwayTimer=1;
    float mPlaySpeed=.5f,mStartFrame=0;
    Angle mJointAngle[4]{};
    cXyz mJointPos[4]{},scale{};
    struct {cXyz pos; Angle angle;} current{};
    Ptr<Morf> mpMorf;
    Ptr<Sk2::dBgWDeform> mpBgW;
    Sk2::CpuVertices mCvtx;
    void* heap=&model;
};
int REG_S(int,int){return 0;}
float REG_F(int,int){return 0;}
float cM_ssin(s16 a){return float(std::sin(a*3.141592653589793/32768));}
void fopAcM_seStart(sk2_class*,int sound,int){
    if (!closing || sound!=JA_SE_OBJ_SHOKU_LIFT_MOVE) std::abort();
    ++sounds;
}
void dComIfG_resDelete(int*,const char*){}
int dComIfG_Bgsp(){return 0;}
void cBgS_Release(int,Sk2::dBgWDeform*){++releases;}
#include "actor.inc"

struct Lift {
    Morf morf{};
    Sk2::dBgWDeform bg{};
    sk2_class a{};
    Lift(int variant, float frame) {
        ++id;
        mode=1; steps=2; dt=.5f; held=false;
        sounds=moves=plays=releases=0;
        a.mType=variant;
        a.mpMorf=&morf;
        a.mpBgW=&bg;
        model.user=&a;
        morf.mFrameCtrl.mFrame=frame;
        input.mVertices[0].mPosition={0,0,0};
        input.mVertices[1].mPosition={8,0,8};
        input.mVertices[2].mPosition={-8,0,8};
        for(int i=0;i<3;i++){
            input.mVertices[i].mBones[0]=s8(i+1);
            input.mVertices[i].mWeights[0]=1;
        }
    }
    void step(bool end){
        closing=end;
        if(mode!=2) ++stamp;
        float before=dt;
        int n=moves;
        if(!daSk2_Execute(&a) || dt!=before) std::abort();
        if(mode==1 && dt==.5f && steps==2)
            hybridCheck("lilypad-publication",markedAtPlay && moves==n+1 && plays==moves &&
                fork60::surface_rate::physical(0x1000),"phase=%d moves=%d",end,moves);
    }
};

// Analytic joint phases, independent of the game's timer and matrix writes.
static void pose(int type,int phase,float frame){
    for(int i=0;i<3;i++){
        int angle=phase+(i+1)*(type ? 1000 : 5000);
        float offset=int(500.f*float(std::sin(double(s16(angle))*std::acos(-1.)/32768)))/1024.f;
        cXyz v=input.mVertices[i].mPosition;
        v.x+=offset;
        v.y=frame;
        if(!type) v.z+=offset;
        hybridCheck("lilypad-skin",vertices[i]==v && rig.mFlags==1,
            "variant=%d joint=%d phase=%d expected=(%g,%g,%g) got=(%g,%g,%g)",type,i+1,phase,
            v.x,v.y,v.z,vertices[i].x,vertices[i].y,vertices[i].z);
    }
}
static cXyz center(const cXyz* v){
    return {v[0].x*.5f+(v[1].x+v[2].x)*.25f,v[0].y,v[0].z*.5f+(v[1].z+v[2].z)*.25f};
}
static double maxCarryError;
static void carry(Lift& p,cXyz rider,int t){
    // A new rider receives just this half's XZ displacement. Native
    // CrrPosWork leaves Y to the ground query. The measured peak is
    // 2^-21, one float spacing at the triangle's center Z of 4.
    float height=rider.y;
    bool corrected=!p.bg.CrrPosWork(&rider,0,1,2);
    cXyz expected=center(vertices);
    double error=std::max(std::abs(rider.x-expected.x),std::abs(rider.z-expected.z));
    maxCarryError=std::max(maxCarryError,error);
    hybridCheck("lilypad-rider",corrected && error<=0x1p-21 && rider.y==height,
        "variant=%d t=%d closing=%d xz error=%g",p.a.mType,t,closing,error);
}
static void route(int variant,float start){
    Lift p(variant,start);
    p.a.mSwayTimer=32766;
    float frame=start, speed=.5f;
    // Crossing occurs in the second half of the first *prospective* .5
    // update. Four geometric braking advances, then the fifth snaps to 0.
    for(int t=1;t<=106;t++){
        const int timer=32765+t;
        float next=t<=4 ? speed-speed*.3f : t<105 ? 0.f : .5f;
        // Sum of an exponentially damped post-update rate over half a tick.
        float partial=t<=4 ? float(speed*.7*(1.-std::sqrt(.7))/.3) : next*.5f;
        float mid=std::fmod(frame+partial,36.f);
        float end=std::fmod(frame+next,36.f);
        cXyz last[3]={vertices[0],vertices[1],vertices[2]};
        int priorSounds=sounds;
        p.step(false);
        pose(variant,timer*1000-500,mid);
        hybridCheck("lilypad-command",p.a.mSwayTimer==s16(timer) && sounds==priorSounds &&
            p.a.mPlaySpeed==speed && p.a.mWaitTimer==(t>5 && t<=105 ? 106-t : 0),
            "premature change t=%d wait=%d rate=%g",t,p.a.mWaitTimer,p.a.mPlaySpeed);
        for(int i=0;i<3;i++)
            hybridCheck("lilypad-history",previous[i]==(t==1 ? vertices[i] : last[i]),"mid t=%d i=%d",t,i);
        if(t>1) carry(p,center(last),t);
        cXyz rider=center(vertices);
        cXyz halfway[3]={vertices[0],vertices[1],vertices[2]};
        mode=2;
        int before=moves;
        p.step(false);
        hybridCheck("lilypad-render",moves==before && plays==before && sounds==priorSounds &&
            !fork60::surface_rate::physical(0x1000),"picture t=%d",t);
        mode=1;
        p.step(true);
        pose(variant,timer*1000,end);
        hybridCheck("lilypad-command",p.a.mSwayTimer==s16(timer+1) &&
            p.a.mPlaySpeed==next && p.a.mMoveState==(t<=4 ? 2 : t<105 ? 3 : 1) &&
            p.a.mWaitTimer==(t>=5 && t<105 ? 105-t : 0) && p.morf.getFrame()==end &&
            sounds==(t>=105),"close t=%d frame=%g rate=%g wait=%d sounds=%d",
            t,p.morf.getFrame(),p.a.mPlaySpeed,p.a.mWaitTimer,sounds);
        for(int i=0;i<3;i++)
            hybridCheck("lilypad-history",previous[i]==halfway[i],"end t=%d i=%d",t,i);
        carry(p,rider,t);
        frame=end;
        speed=next;
    }
}

static void contacts(int variant){
    Lift p(variant,7.5f);
    p.step(true); // First eligible execution can be a closing step.
    float initial=center(vertices).y;
    // The fixture's clip lifts its entire triangle by .5/tick. A descending
    // point at its center reaches it at exactly .5 or 1, or remains clear.
    auto reaches=[](float floor,float time,float gap){return 8+gap-time*.5f<=floor;};
    for(int phase=1;phase<=2;phase++){
        p.step(phase==2);
        float time=phase*.5f;
        float height=center(vertices).y;
        for(float gap : {.5f,1.f,1.125f}){
            hybridCheck("lilypad-crossing",reaches(height,time,gap)==(time>=gap),
                "phase=%d gap=%g height=%g",phase,gap,height);
        }
    }
    // Holding the floor or using the endpoint early inverts a decision.
    float mid=center(previous).y, end=center(vertices).y;
    hybridCheck("lilypad-controls",initial==8 && !reaches(initial,.5f,.5f) &&
        reaches(mid,.5f,.5f),"stale floor should miss midpoint landing");
    hybridCheck("lilypad-controls",reaches(end,.5f,.625f) &&
        !reaches(mid,.5f,.625f),"early endpoint should invent midpoint landing");
    ++stamp;
    hybridCheck("lilypad-publication",fork60::surface_rate::physical(0x1000),"earlier rider");
    ++stamp;
    hybridCheck("lilypad-publication",!fork60::surface_rate::physical(0x1000),"culled");
    p.step(false);
    ++id;
    hybridCheck("lilypad-publication",!fork60::surface_rate::physical(0x1000),"reused process");
    p.step(true);
    daSk2_Delete(&p.a);
    hybridCheck("lilypad-publication",releases==1 && !fork60::surface_rate::physical(0x1000),"delete");
}
static void controls(){
    Lift p(0,17.5f);
    // checkPass excludes the upper bound, exactly 18. No early braking.
    p.step(false); p.step(true);
    hybridCheck("lilypad-boundary",p.morf.getFrame()==18 && p.a.mMoveState==1,"exact 18");
    p.step(false);
    dt=1;
    p.step(true);
    hybridCheck("lilypad-fallback",p.morf.getFrame()==18.35f && p.a.mSwayTimer==3 &&
        !fork60::surface_rate::physical(0x1000),"whole step after half");
    Lift q(1,35.5f);
    mode=0;
    q.step(false);
    hybridCheck("lilypad-legacy",moves==0 && plays==0,"legacy midpoint");
    q.step(true);
    hybridCheck("lilypad-legacy",moves==1 && q.morf.getFrame()==0 && q.a.mMoveState==1,"exact loop");
    steps=1; dt=1;
    q.step(true);
    hybridCheck("lilypad-legacy",moves==2 && q.morf.getFrame()==.35f && q.a.mMoveState==2,"stock stop");
}
int main(){
    for(int type : {0,1}){
        route(type,17.625f);
        route(type,35.625f);
        contacts(type);
    }
    controls();
    std::printf("Peak absolute rider XZ error %.9g\n",maxCarryError);
    return hybridResults();
}
