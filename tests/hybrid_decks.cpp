// FORK: run hybrid_decks.ps1 to extract the actual movement, correction and ride
// functions. Synthetic rigid transforms, one vertex, no game libraries/assets.
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <initializer_list>
#include <algorithm>
#include "hybrid_reference.h"
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "failed at %d: %s\n", __LINE__, #x); std::exit(1); } } while (0)
using f32=float; using u8=uint8_t; using s16=int16_t; using u32=uint32_t; using s32=int32_t;
using u16=uint16_t; using s8=int8_t; using BOOL=int;
template<class T> using be=T;
struct cXyz {
    float x,y,z;
    void copy(cXyz p) { *this=p; }
    void set(float a,float b,float c){*this={a,b,c};}
    cXyz operator-(cXyz p)const{return {x-p.x,y-p.y,z-p.z};}
};
struct csXyz { s16 x,y,z; };
struct Mtx34 { union {float rows[3][4]; float m[3][4];}; };
using BgMtx=Mtx34;
template<class T> struct Ptr {
    T* p;
    u32 v=0;
    T* get() { return p; }
    T* operator->(){return p;}
    operator T*() { return p; }
};
namespace gabi {
template<class T> struct Local {
    T v{};
    ~Local() {} // like the guest stack slot, preserve linkage guards
    T* get(){return &v;} T& operator*(){return v;} T* operator->(){return &v;}
};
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
#include "cases.inc"

// Expose the same matrix storage under the game header's field names.
struct Carrier {
    u32 m_id=5, pm_base=1, m_flags=1, m_crr_func=0x024EE708;
    struct Matrix { float (&m)[3][4]; } mCurMtx,mOldMtx;
    s16& m_diff_shape_angle_y;
    Carrier(BgSystemHD::dBgW& bg) : mCurMtx{bg.mCurMtx.rows}, mOldMtx{bg.mOldMtx.rows},
        m_diff_shape_angle_y(bg.m_diff_shape_angle_y) {}
};
extern "C" {
u32 wwhd_t60_step_counter, wwhd_t60_tick30, wwhd_t60_exec_proc;
}
static s16 carrierYaw,profile=0x7B;
static u32 meshSlot=5,doorSlot=8;
static u32 attackKind=0;
namespace gabi {
u32 ea(Carrier*) { return 72; }
template<class T> T load(u32 p) {
    if(p==100+0x0e) return profile;
    if(p==72) return meshSlot;
    if(p==88) return doorSlot;
    if(p==0x4010) return attackKind;
    if(p==500+0x500) return 1;
    if(p==500+0x594) return 88;
    if(p==100+0x32a) return carrierYaw;
    CHECK(p==1004 || p==2004 || p==3004);
    return p/1000;
}
}
#include "d/fork_passenger_motion.h"

static float distance(cXyz a,cXyz b){return std::hypot(a.x-b.x,a.y-b.y,a.z-b.z);}
#include "hybrid_decks.h"

namespace doorTest {
constexpr int KNOB_PROCESS_SHIP=0x39;
struct KnobShip { u32 mBsPcId=7; int mProcName=KNOB_PROCESS_SHIP,mDoorVisible=1; } parent;
static int commands,registrations,checks,sStayRoom;
static fopAc_ac_c link;
fopAc_ac_c* dComIfGp_getPlayer(int){return &link;}
struct dDoor_info_c {
    Place current{};
    cXyz mAngleVec{0,0,1};
    u8 mFrontCheck=0;
    BOOL checkArea(f32,f32,f32);
};
struct dBgW { u32 m_id=9; int moves=0; void Move(){++moves;} } mesh;
struct daKnob00_c : dDoor_info_c {
    enum { ACTION_INIT,ACTION_WAIT,ACTION_DEMO,ACTION_TALK,ACTION_TALK_WAIT,ACTION_PASSWORD,
           ACTION_PASSWORD_TALK,ACTION_VILLA_TALK,ACTION_VILLA,ACTION_FIGURE_TALK,ACTION_FIGURE,FLAG_OPEN=1 };
    u32 parentActorID=7;
    u8 mAction=ACTION_WAIT,mHidden=0,mFlags=0,mEventKind=0,mRoomNo2=0;
    int mEventIdx[10]{},mToolId[10]{};
    struct { int mCommand=0,mCondition=0,mEventId=0,mMapToolId=0; } eventInfo;
    dBgW* mpBgW=&mesh;
    int getType2(){return 1;}
    void setEventPrm();
    BOOL execute();
    void actionWait(){++commands;setEventPrm();}
    void demoProc(){++commands;} void actionInit(){++commands;} void actionDemo(){++commands;}
    void actionTalk(){++commands;} void actionTalkWait(){++commands;} void actionPassward(){++commands;}
    void actionPassward2(){++commands;} void actionVilla(){++commands;} void actionFigure(){++commands;}
    void calcMtx(){} bool drawCheckShip(){return false;}
};
struct KnobGameInfo {int mBgS;} info;
KnobGameInfo* knobGameInfo(){return &info;}
void knobRegisterBg(int*,dBgW*,daKnob00_c*){++registrations;}
void knobAssert(const char*,int,const char*){CHECK(false);}
void knobStartDemo(daKnob00_c*){++commands;}
int knobCheckExecute(daKnob00_c*){++checks;return 2;}
KnobShip* knobSearchByID(u32,u32* key){return *key==parent.mBsPcId?&parent:nullptr;}
bool knobIsActor(KnobShip*){return true;}
bool knobCheckArea(daKnob00_c* d,float x,float z,float dist){return d->checkArea(x,z,dist);}
float doorZero;
constexpr int FALSE=0;
void cXyz_normalize(cXyz* p,cXyz* out){cXyz_normalizeRS(p);*out=*p;}
namespace gabi { using namespace ::gabi; float fmuls_ppc(float a,float b){return a*b;} }
#include "door.inc"
void run() {
    wwhd_t60_steps=2; wwhd_t60_dt=.5f;
    daKnob00_c d;
    d.mEventIdx[7]=123; d.mToolId[7]=45;
    link.current.angle.y=-32768;
    for(int phase : {0,1}) {
        commands=checks=mesh.moves=0;
        hybrid=1;
        for (int k=0;k<4;k++) {
            wwhd_t60_tick30=k%2;
            if (k%2) d.eventInfo.mCondition=0; // fopAc_Execute
            link.current.pos={0,0,k%2==phase?110.f:111.f};
            d.execute();
            CHECK(bool(d.eventInfo.mCondition&4)==(k%2==phase));
            if(k%2==phase) CHECK(d.eventInfo.mEventId==123 && d.eventInfo.mMapToolId==45);
            CHECK(commands==(k+1)/2 && mesh.moves==commands && !registrations);
        }
        CHECK(checks==4);
    }
    wwhd_t60_tick30=0;
    link.current.pos.z=75;
    d.eventInfo.mCondition=20;
    parent.mDoorVisible=0; d.execute(); CHECK(d.eventInfo.mCondition==16);
    parent.mDoorVisible=1; mesh.m_id=256; d.execute(); CHECK(d.eventInfo.mCondition==16);
    mesh.m_id=9; d.eventInfo.mCommand=dEvtCmd_INDOOR_e; d.execute(); CHECK(checks==4);
    d.eventInfo.mCommand=0; d.mAction=daKnob00_c::ACTION_PASSWORD;
    d.execute(); CHECK(d.mEventKind==9 && d.eventInfo.mCondition==20 && commands==2);
    link.current.angle.y=0; d.execute(); CHECK(d.eventInfo.mCondition==16);
    link.current.angle.y=-32768;
    for(auto m : {0,2}) { hybrid=m; d.execute(); CHECK(d.eventInfo.mCondition==16); }
    hybrid=0;
}
}

// Simultaneous translation and yaw through signed wrap. The slow rider
// misses the midpoint, the late rider boards there. Both orders must
// leave the mesh history intact for the next correction.
static void riders(bool reverse, bool attached=false) {
    fork60::passengers::Motion motion;
    BgSystemHD::dBgW bg{};
    Carrier mesh(bg);
    Mtx34 base{};
    bg.pm_base={&base};
    cXyz local{0,10,128},vertex{};
    cBgD_Mesh model{1,{&local}};
    bg.pm_bgd={&model}; bg.pm_vtx_tbl={&vertex};
    bg.m_diff_shape_angle_y=-7; // stale world value
    cXyz feet[3]{};
    csXyz facing[3]{},heading[3]{};
    constexpr double unit=3.141592653589793/32768;
    for(int k=0;k<=2;++k) {
        wwhd_t60_step_counter=k;
        wwhd_t60_tick30=k!=1;
        carrierYaw=s16(32752+32*k);
        const float angle=float(carrierYaw*unit), c=std::cos(angle), s=std::sin(angle);
        base={{{{c,0,s,4.f*k},{0,1,0,2.f*k},{-s,0,c,0}}}};
        bg.Move();
        const double turn=(32752+32*k)*unit;
        const cXyz expected{float(4*k+128*std::sin(turn)),float(10+2*k),float(128*std::cos(turn))};
        // Under 16 float ULPs at radius 128 for trig, inverse and two carries.
        constexpr float tolerance=0x1p-12f;
        CHECK(distance(vertex,expected)<tolerance);
        const auto old=bg.mOldMtx;
        for(int j=0;j<3;++j) {
            const int i=reverse ? 2-j : j;
            const int join=i==2 ? 1 : 0;
            if(k<join || (i==1 && k==1)) continue;
            const u32 rider=wwhd_t60_exec_proc=1000*(i+1), poly=rider+10;
            const u32 pos=rider+(attached && i==1?0x7C0:0x314);
            auto* prior=motion.previous(100,1,72,5,poly,pos,attached);
            if(k==join) {
                CHECK(!prior);
                feet[i]=vertex;
            } else {
                CHECK(prior);
                int calls=0;
                motion.correct(*prior,&mesh,[&] {
                    ++calls;
                    dBgS_MoveBGProc_TypicalRotY(&bg,nullptr,nullptr,1,&feet[i],&heading[i],&facing[i]);
                });
                CHECK(calls==1 && distance(feet[i],expected)<tolerance);
                CHECK(facing[i].y==32*(k-join) && heading[i].y==facing[i].y);
                CHECK(bg.m_diff_shape_angle_y==-7);
                for(int r=0;r<3;++r) for(int col=0;col<4;++col)
                    CHECK(bg.mOldMtx.rows[r][col]==old.rows[r][col]);
            }
            if (attached) {
                CHECK(motion.remember(100,1,&mesh,rider,poly,pos));
                CHECK(!motion.previous(100,1,72,5,poly,pos+4,true));
            } else {
                motion.probe(poly,rider+0x314);
                CHECK(motion.board(100,1,&mesh,rider,poly));
            }
        }
    }
}
static Mtx34 pose(float t,bool rocking){
    float a=t*0.024543693f, c=std::cos(a), s=std::sin(a);
    if(rocking) return {{{{1,0,0,0},{0,c,-s,3*t},{0,s,c,0}}}};
    return {{{{1,0,0,7*t},{0,1,0,3*t},{0,0,1,0}}}};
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
        const double fraction=double(k)/n;
        const double angle=fraction*0.024543693;
        const double seconds=fraction/hybridReference::designHz;
        const cXyz expected{
            float(hybridReference::linear(0,rocking?0:7,seconds)),
            float((rocking?100*std::cos(angle)-200*std::sin(angle):100)+3*fraction),
            float(rocking?100*std::sin(angle)+200*std::cos(angle):200)
        };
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
    // Negative controls deliberately supply the wrong starting matrix.
    if(n>1) CHECK(distance(slow,vertex)>1.f && distance(over,vertex)>1.f);
    std::printf("Negative control %3d Hz %-8s stale-matrix error %.4f, global rewind error %.4f\n",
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
        CHECK(selected.y==64*k/n);
        bg.m_diff_shape_angle_y=saved;
        previous=now;
    }
    CHECK(selected.y==64);
    std::printf("Unresolved live yaw integration, historical fixture %3d Hz: fast %d, slow %d, selected %d, ideal 64\n",
                30*n,fast.y,slow.y,selected.y);
}
int main(){
    riders(false);
    riders(true);
    for (s16 p : {0x39,0x44}) {
        profile=p;
        riders(false);
        riders(true);
        riders(false,true);
        riders(true,true);
    }
    deckActors();
    doorTest::run();
    for(int n=1;n<=4;++n){
        run(n,false);
        run(n,true);
        yaw(n);
    }
    fopAc_ac_c link{1,100}, bomb{fpcNm_BOMB_e,200};
    game.play.mpPlayerPtr[0].v=link.address;
    daObj_Ikada_c raft{};
    raft.mType=0;
    raft._ride(&bomb);
    raft.mType=1;
    restTime=2;
    raft._ride(&bomb);
    CHECK(!raft.initCount && !raft.mLinkRideRockAmpl && !raft.mbIsLinkRiding);
    raft._ride(&link);
    CHECK(raft.mbIsLinkRiding && !raft.initCount);
    restTime=1;
    raft._ride(&bomb);
    CHECK(raft.initCount==1 && raft.mLinkRideRockAmpl==300);
    for(int k=0;k<3;++k) raft._ride(&bomb);
    CHECK(raft.initCount==4); // original and True callback contract
    bombCrossings(raft,bomb);
    std::puts("Deck transform fixtures passed");
}
