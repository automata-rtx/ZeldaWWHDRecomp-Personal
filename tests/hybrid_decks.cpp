// FORK: run hybrid_decks.ps1 to extract the actual movement, correction and ride
// functions. Synthetic rigid transforms, one vertex, no game libraries/assets.
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "failed at %d: %s\n", __LINE__, #x); std::exit(1); } } while (0)
using f32=float; using u8=uint8_t; using s16=int16_t; using u32=uint32_t; using s32=int32_t;
struct cXyz { float x,y,z; void copy(cXyz p) { *this=p; } };
struct csXyz { s16 x,y,z; };
struct Mtx34 { float rows[3][4]; };
using BgMtx=Mtx34;
template<class T> struct Ptr {
    T* p;
    T* get() { return p; }
    operator T*() { return p; }
};
namespace gabi {
template<class T> struct Local { T v; T* get(){return &v;} T& operator*(){return v;} };
template<class T> T* ea(T* p){return p;}
template<class T> T* at(T* p){return p;}
float fsubs_ppc(float a,float b){return a-b;}
}
using gabi::fsubs_ppc;
void PSMTXCopy(Mtx34* a,Mtx34* b){*b=*a;}
void PSVECAdd(cXyz* a,cXyz* b,cXyz* c){*c={a->x+b->x,a->y+b->y,a->z+b->z};}
void PSMTXMultVec(Mtx34* m,cXyz* v,cXyz* out){
    auto dot=[&](float* a){return a[0]*v->x+a[1]*v->y+a[2]*v->z+a[3];};
    *out={dot(m->rows[0]),dot(m->rows[1]),dot(m->rows[2])};
}
void BgAPI_PSMTXMultVec(Mtx34* m,cXyz* v,cXyz* out){PSMTXMultVec(m,v,out);}
bool BgAPI_PSMTXInverse(Mtx34* m,Mtx34* out){
    for(int i=0;i<3;++i){
        out->rows[i][3]=0;
        for(int j=0;j<3;++j){
            out->rows[i][j]=m->rows[j][i];
            out->rows[i][3]-=m->rows[j][i]*m->rows[j][3];
        }
    }
    return true;
}
struct cBgD_Mesh { int m_v_num; Ptr<cXyz> m_v_tbl; };
struct cBgWMesh {
    enum {MOVE_BG_e=1, NO_CALC_VTX_e=2, LOCK_e=128, FLUSH=8};
    u8 mFlags=1,mMoveCounter=0,mbNeedsFullTransform=0;
    u32 mIgnorePlaneType=0;
    cXyz mTransVel{};
    Ptr<BgMtx> pm_base;
    Mtx34 mCurMtx,mOldMtx;
    Ptr<cBgD_Mesh> pm_bgd;
    Ptr<cXyz> pm_vtx_tbl;
    void GlobalVtx(); void CopyOldMtx(); void Move();
    void DispatchCalcPlane(){} void DispatchClassifyPlane(){} void MakeNodeTree(){}
};
struct ActorView { struct { struct {s16 v; s16 get(){return v;}} y; } shape_angle; };
namespace BgSystemHD {
struct cBgS_PolyInfo {};
struct dBgW : cBgWMesh { s16 m_old_shape_angle_y=0,m_diff_shape_angle_y=0; };
struct cBgS_ChkElm {
    Ptr<dBgW> m_bgw_base_ptr;
    ActorView* m_actor_ptr;
    bool ChkUsed(){return m_actor_ptr!=nullptr;}
};
struct dBgS { cBgS_ChkElm m_chk_element[256]; void Move(); };
}
void BgAPI_cBgS_Move(BgSystemHD::dBgS*){}
struct fopAc_ac_c { int mProcName; u32 address; };
namespace gabi { u32 ea(fopAc_ac_c* p){return p ? p->address : 0;} }
struct dComIfG_inf_c { struct { struct {u32 v;} mpPlayerPtr[1]; } play; } game;
dComIfG_inf_c* dComIfGp_get(){return &game;}
enum { fpcNm_BOMB_e=2,PROC_INIT_e,MODE_STOP_BOMB_TERRY_e };
int ikadaApi_daBomb_c_getBombRestTime(fopAc_ac_c*){return 1;}
struct daObj_Ikada_c {
    int mType=1,mbIsLinkRiding=0,mLinkRideRockAmpl=0,initCount=0;
    void modeProc(int,int){++initCount;}
    void _ride(fopAc_ac_c*);
};
#include "cases.inc"

static float distance(cXyz a,cXyz b){return std::hypot(a.x-b.x,a.y-b.y,a.z-b.z);}
static Mtx34 pose(float t,bool rocking){
    float a=t*0.024543693f, c=std::cos(a), s=std::sin(a);
    if(rocking) return {{{1,0,0,0},{0,c,-s,3*t},{0,s,c,0}}};
    return {{{1,0,0,7*t},{0,1,0,3*t},{0,0,1,0}}};
}
static void run(int n,bool rocking){
    BgSystemHD::dBgW bg{};
    Mtx34 base=pose(0,rocking), start=base;
    bg.mCurMtx=base; bg.pm_base={&base};
    cXyz local{0,100,200},vertex=local,fast=local,slow=local,over=local,reference=local;
    cBgD_Mesh model{1,{&local}};
    bg.pm_bgd={&model}; bg.pm_vtx_tbl={&vertex};
    auto carry=[&](cXyz& p){
        auto fn=rocking ? dBgS_MoveBGProc_Typical : dBgS_MoveBGProc_TypicalRotY;
        fn(&bg,nullptr,nullptr,1,&p,nullptr,nullptr);
    };
    cXyz boarding{},resumed=local;
    Mtx34 boarded{};
    for(int k=1;k<=n;++k){
        base=pose(float(k)/n,rocking);
        bg.Move();
        cXyz expected{};
        PSMTXMultVec(&base,&local,&expected);
        CHECK(distance(vertex,expected)<0.001f);
        carry(fast);
        CHECK(distance(fast,expected)<0.001f);
        if(k==1){ boarded=base; boarding=expected; }
        if(k==n){
            carry(slow);
            Mtx34 last=bg.mOldMtx;
            bg.mOldMtx=boarded;
            carry(boarding);
            bg.mOldMtx=start;
            carry(reference);
            bg.mOldMtx=last;
            // Try globally replacing the old matrix at tick30. This fixes
            // only the slow reader. Per-reader selection fixes both.
            carry(resumed);
            bg.mOldMtx=start;
        } else carry(resumed);
        carry(over);
    }
    CHECK(distance(reference,vertex)<0.001f);
    CHECK(distance(resumed,vertex)<0.001f);
    CHECK(distance(boarding,vertex)<0.001f);
    CHECK(n==1 ? distance(slow,vertex)<0.001f : distance(slow,vertex)>1.f);
    CHECK(n==1 ? distance(over,vertex)<0.001f : distance(over,vertex)>1.f);
    std::printf("%3d Hz %-8s slow error %.4f, global rewind fast error %.4f\n",
                30*n,rocking?"rock":"travel",distance(slow,vertex),distance(over,vertex));
}
// Scene before carrier, constant turn across signed wrap. World yaw sees
// the penultimate pose on tick30 and retains its previous value until then.
static void yaw(int n){
    BgSystemHD::dBgW bg{};
    BgSystemHD::dBgS world{};
    ActorView actor{};
    world.m_chk_element[0]={{&bg},&actor};
    constexpr int origin=32752;
    actor.shape_angle.y.v=origin;
    bg.m_old_shape_angle_y=origin-64;
    bg.m_diff_shape_angle_y=64;
    csXyz fast{},slow{},selected{};
    int previous=origin;
    for(int k=1;k<=n;++k){
        if(k==n) world.Move();
        s16 now=s16(origin+64*k/n);
        actor.shape_angle.y.v=now;
        auto apply=[&](csXyz& facing){
            dBgS_MoveBGProc_RotY(&bg,nullptr,nullptr,1,nullptr,nullptr,&facing);
        };
        apply(fast);
        if(k==n) apply(slow);
        s16 saved=bg.m_diff_shape_angle_y;
        bg.m_diff_shape_angle_y=s16(now-previous);
        apply(selected);
        bg.m_diff_shape_angle_y=saved;
        previous=now;
    }
    CHECK(selected.y==64);
    CHECK(slow.y==64+64*(n-1)/n);
    CHECK(fast.y==64*(n-1)+slow.y);
    std::printf("%3d Hz yaw      fast %d, slow %d, per-step %d, expected 64\n",
                30*n,fast.y,slow.y,selected.y);
}
int main(){
    for(int n=1;n<=4;++n){
        run(n,false);
        run(n,true);
        yaw(n);
    }
    fopAc_ac_c link{1,100}, bomb{fpcNm_BOMB_e,200};
    game.play.mpPlayerPtr[0].v=link.address;
    daObj_Ikada_c whole{},split{};
    // Only early contact with Link, no contact at tick30.
    split._ride(&link);
    CHECK(split.mbIsLinkRiding && !whole.mbIsLinkRiding);
    for(int k=0;k<4;++k) split._ride(&bomb);
    whole._ride(&bomb);
    CHECK(split.initCount==4 && whole.initCount==1);
    std::puts("PASS: reproduced mixed-cadence carry, repeated yaw and type 1 contact hazards.");
    std::puts("PASS: separate transforms for fast, slow and newly boarded riders, wrapped yaw.");
}
