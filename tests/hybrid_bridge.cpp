// Synthetic guest memory. Use the real actor, rope state machine, surface
// publication and collision packet. No archive, executable or game tables.
#include "d/actor/d_a_bridge.h"
#include "d/actor/fork_surface_rate.h"
#include "d/t60_objw.h"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <unordered_map>
#include <vector>
extern "C" __declspec(dllimport) void* __stdcall VirtualAlloc(void*,size_t,unsigned long,unsigned long);
static Cpu cpu;
static unsigned mode=1, held=0;
unsigned wwhd_t60_tick30, wwhd_t60_steps=2, wwhd_t60_first, wwhd_t60_step_counter;
float wwhd_t60_dt=.5f;
static std::unordered_map<unsigned,unsigned> latches;
extern "C" unsigned wwhd_fork_hybrid() { return mode; }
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
extern "C" int wwhd_t60_pic_on() {return 0;}
extern "C" void wwhd_t60_pic_record(unsigned,const void*,int,const float*,
    void(*)(unsigned,const void*,const float*,int),void(*)(unsigned,const void*,float*)) { std::abort(); }
void gmem_stack_fresh(unsigned a,unsigned n,unsigned) { std::memset(PPC_MEM_BASE+a,0,n); }
void ppc_trap(Cpu*,uint32_t) { std::abort(); }
extern "C" void decomp_lcall(Cpu*,u32 a,u32,uint64_t*) {
    std::fprintf(stderr,"unexpected local call %x\n",a); std::abort();
}
gptr<cXyz>& wind_vec=*gabi::at<gptr<cXyz>>(0x1000);
gptr<be<f32>>& wp=*gabi::at<gptr<be<f32>>>(0x1004);
be<s16>& wy=*gabi::at<be<s16>>(0x1008);
be<f32> (&ita_z_p)[11]=*gabi::at<be<f32>[11]>(0x1010);
static auto* player=gabi::at<fopAc_ac_c>(0x2000);
static auto* bridge=gabi::at<bridge_class>(0x10000);
static auto* other=gabi::at<bridge_class>(0x30000);
static auto* vertices=gabi::at<cXyz>(0x60000);
static auto* prior=gabi::at<cXyz>(0x62000);
static auto* power=gabi::at<be<float>>(0x1100);
static auto* flame=gabi::at<cXyz>(0x1200);
static bool torch;
static int copies,moves,shocks,breaks,hits,debris,fires,damage=1,bomb=5;
static std::vector<dCcD_Cyl*> targets;
static constexpr float rad=3.14159265358979323846f/32768;
static struct Transform {
    float x,y,z;
    short yaw,pitch,roll;
    void apply(float a,float b,float c,cXyz* out) const {
        float u=a*std::cos(rad*roll)-b*std::sin(rad*roll);
        float v=a*std::sin(rad*roll)+b*std::cos(rad*roll);
        float w=v*std::sin(rad*pitch)+c*std::cos(rad*pitch);
        out->set(x+u*std::cos(rad*yaw)+w*std::sin(rad*yaw),
                 y+v*std::cos(rad*pitch)-c*std::sin(rad*pitch),
                 z+w*std::cos(rad*yaw)-u*std::sin(rad*yaw));
    }
} matrix;
static void translate(float x,float y,float z,int compose) {
    if (!compose) { matrix={x,y,z}; return; }
    auto* p=gabi::at<cXyz>(0x1250);
    matrix.apply(x,y,z,p);
    matrix.x=p->x; matrix.y=p->y; matrix.z=p->z;
}
static void delta(cXyz* a,cXyz* dst,cXyz* b) { dst->set(a->x-b->x,a->y-b->y,a->z-b->z); }
static void add(cXyz* a,cXyz* b,cXyz* dst) { dst->set(a->x+b->x,a->y+b->y,a->z+b->z); }
static void chase(be<float>* p,float target,float scale,float limit) {
    assert(t60::dt()==1.f);
    *p=float(*p)+std::clamp((target-*p)*scale,-limit,limit);
}
static void turn(be<short>* p,int goal,int scale,int limit) {
    assert(t60::dt()==1.f);
    *p=short(*p+std::clamp(short(goal-*p)/scale,-limit,limit));
}
static void moved(dBgW* bg) {
    assert(copies==++moves);
    assert(gabi::ea(bg)==0x51000);
    if (mode==1 && t60::dt()==.5f)
        assert(fork60::surface_rate::physical(gabi::ea(bridge))==(bridge->mMoveProcMode==3));
}
static auto* particle(int type) {
    if (type==0x80EA) ++fires;
    return gabi::at<JPABaseEmitter>(0x74000);
}
void gmem_call(Cpu* c,uint32_t addr,int,int,int) {
    auto* a=gabi::at<cXyz>(c->r[3]);
    auto* b=gabi::at<cXyz>(c->r[4]);
    switch(addr) {
    case 0x0257DAA8: c->r[3]=0x1110; break;
    case 0x0257DB04: c->r[3]=gabi::ea(power); break;
    case 0x024F5B08:
        ++copies;
        std::memcpy(static_cast<void*>(prior),vertices,40*sizeof(cXyz));
        break;
    case 0x020182E0: gabi::at<cM3dGCyl>(c->r[3])->mCenter.copy(*b); break;
    case 0x025162A4: c->r[3]=gabi::at<dCcD_Cyl>(c->r[3])->mObjTg.mRPrm & 1; break;
    case 0x02516300: c->r[3]=0x78000; break;
    case 0x02518DB0: gabi::at<BridgeHD::SDK::CcAtInfo>(c->r[3])->mDamage=damage; break;
    case 0x020DFE7C: ++debris; break;
    case 0x020E0FAC: break;
    case 0x020CB648: c->r[3]=bomb; break;
    case 0x028F43F8: c->f[1].ps0=std::sin(c->f[1].ps0); break;
    case 0x025CB374: ++shocks; c->r[3]=1; break;
    case 0x028E8DAC: delta(a,gabi::at<cXyz>(c->r[5]),b); break;
    case 0x028249B0: break;
    case 0x02000100: b->copy(*flame); c->r[3]=torch; break;
    default: std::fprintf(stderr,"unexpected guest call %08x\n",addr); std::abort();
    }
}
#define dComIfGp_ea() 0x80000u
#define dComIfGp_getPlayer(slot) ::player
#define cM_ssin(x) std::sin(short(x)*rad)
#define cM_rndFX(x) 0.f
#define cM_atan2s(x,z) short(int(std::atan2(float(x),float(z))/rad))
#define std_sqrtf(x) std::sqrt(x)
#define MtxTrans(x,y,z,c) translate(x,y,z,c)
#define cMtx_YrotS(m,v) (matrix={},matrix.yaw=(v))
#define cMtx_YrotM(m,v) (matrix.yaw=(v))
#define cMtx_XrotM(m,v) (matrix.pitch=(v))
#define mDoMtx_ZrotM(m,v) (matrix.roll=(v))
#define MtxPosition(p,q) matrix.apply((p)->x,(p)->y,(p)->z,(q))
#define PSVECAdd(a,b,c) add(a,b,c)
#define PSVECSquareMag(p) ((p)->x*(p)->x+(p)->y*(p)->y+(p)->z*(p)->z)
#define cXyz_mi(a,b,c) delta(a,b,c)
#define cLib_addCalc2 chase
#define cLib_addCalc0(p,s,m) chase(p,0,s,m)
#define cLib_addCalcAngleS2 turn
#define dComIfGp_getVibration() gabi::at<dVibration_c>(0x90000)
struct ParticleMatrix {
    static void transS(float,float,float) {}
    static Mtx34* get() {return gabi::at<Mtx34>(0x99000);}
};
#define mDoMtx_stack_c ParticleMatrix
#define dComIfGp_particle_set(t,...) particle(t)
#define mDoAud_seStart(...) (++hits)
#define fopAcM_seStart(a,se,r) (++breaks)
#define fpcM_Search(a,b) other
#define dComIfG_Ccsp_Set(p) targets.push_back(p)
#define dBgW_Move moved
#define settingTevStruct(...)
#define J3DModel_setBaseTRMtx(...)
#include "../decomp/wwhd_src/d/actor/d_a_bridge_exec.cpp"
#include "ride.inc"

static unsigned nextId=100;
static void setup(int type=0) {
    wwhd_t60_step_counter+=6;
    mode=1;
    targets.clear();
    std::memset(static_cast<void*>(bridge),0,sizeof(*bridge));
    auto& b=*bridge;
    b.mBsPcId=++nextId;
    b.mProcName=0x59;
    b.mBrCount=10;
    b.mActiveBrCount=type&2 ? 7 : 10;
    b.mTypeBits=type;
    b.mMoveProcMode=3;
    b.mEndPos.set(0,0,675);
    b.home.pos.set(0,0,0);
    b.mWaveStepH=1400;
    b.mWaveStepV=3000;
    b.mWavePhaseV=32000;
    b.mAnmPhase=32000;
    b.mpBgW=gabi::at<dBgW>(0x51000);
    auto* bg=gabi::at<BridgeHD::Background>(0x51000);
    bg->pm_vtx_tbl=vertices;
    bg->pm_bgd=gabi::at<BridgeHD::BackgroundData>(0x53000);
    bg->pm_bgd->m_v_num=40;
    b.mLineMat.mpLines=gabi::at<BridgeLine>(0x71000);
    for (int j=0; j<2; ++j) b.mLineMat.mpLines[j].mpSegments=gabi::at<cXyz>(0x71200+j*0x100);
    for (int i=0;i<10;++i) {
        auto& p=b.mBr[i];
        p.mpModel=gabi::at<J3DModel>(0xA0000+i*0x1000);
        p.mScale.set(1,1,1);
        p.mCtrlPos.set(0,0,i*75);
        p.mPosition.copy(p.mCtrlPos);
        p.mRotation.y=-32768;
        p.mSwayRate=1;
        p.mGroundY=-10000;
        p.mRope0Hp=p.mRope1Hp=3;
        p.mRopeFlags=i==3 || i==6 ? 7 : 0;
        p.mRopeTopTimer=type&1 ? 50 : -1;
        p.mLineMat1.mpLines=gabi::at<BridgeLine>(0x71400+i*0x40);
        for (int j=0;j<4;++j)
            p.mLineMat1.mpLines[j].mpSegments=gabi::at<cXyz>(0x75000+i*0x200+j*0x80);
    }
    player->mProcName=0xa8;
    player->mBsPcId=11;
    player->current.pos.set(10,0,225);
    player->old.pos.set(0,0,225);
    gabi::at<BridgeHD::PlayerFlags>(gabi::ea(player))->mResetFlg0=0;
    gabi::at<BridgeHD::PlayerFlags>(gabi::ea(player))->mNoResetFlg0=0;
    auto* v=gabi::at<BridgeHD::ActorVirtual>(gabi::ea(player));
    v->mVtable=gabi::at<BridgeHD::PlayerVtable>(0x4000);
    gabi::store<u32>(0x4074,0x02000100);
    torch=false;
    damage=1;
    *power=0;
    gabi::at<cXyz>(0x1110)->set(1,0,0);
    for (int i=0;i<11;++i) ita_z_p[i]=float(6-std::abs(i-5))/6;
    copies=moves=shocks=breaks=hits=debris=fires=0;
}
static void phase(bool mid) {
    ++wwhd_t60_step_counter;
    wwhd_t60_first=mid;
    wwhd_t60_tick30=!mid;
    wwhd_t60_dt=.5f;
}
static void run(bridge_class* b=bridge) {
    targets.clear();
    const float dt=t60::dt();
    assert(daBridge_Execute(b) && dt==t60::dt() && cpu.r[1]==0xfff00);
    for (auto* c:targets) c->mObjTg.mRPrm=0;
}
static void step(bool mid) { phase(mid); run(); }
static bool same(const cXyz& a,const cXyz& b) {
    return a.x==b.x && a.y==b.y && a.z==b.z;
}
static double distance(const cXyz& a,const cXyz& b) {
    return std::hypot(double(a.x)-b.x,double(a.y)-b.y,double(a.z)-b.z);
}
static void motion() {
    // A link is a rotated (0,0,75). The endpoint adds to coordinates
    // below 1024. Allow two float spacings there for projection + addition.
    const double ulp=std::nextafter(1024.f,1025.f)-1024.f;
    double maxError=0;
    for (int type : {0,1,2,3}) {
        setup(type);
        bridge->mBr[3].mSagY=-20;
        bridge->mBr[4].mDroopY=-12;
        bridge->mWaveAmpH=3;
        bridge->mWaveAmpV=5;
        bridge->mSwingAmp=2;
        bridge->mWavePower=4;
        bridge->mSwingPower=3;
        *power=.8f;
        std::memcpy(static_cast<void*>(other),bridge,sizeof(*bridge));
        other->mBsPcId=900;
        for (int n=0; n<64; ++n) {
            const int oldPhase=bridge->mAnmPhase;
            const short oldYaw=bridge->mBr[4].mRotation.y;
            const float oldY=bridge->mBr[3].mPosition.y;
            const int before=moves;
            step(true);
            assert(moves==before+1 && bridge->mFrameCounter==n && bridge->mAnmPhase==short(oldPhase+1500));
            assert(bridge->mBr[3].mPosition.y!=oldY);
            for (int i=1;i<10;++i) {
                auto& p=bridge->mBr[i];
                maxError=std::max(maxError,std::abs(distance(p.mCtrlPos,bridge->mBr[i-1].mCtrlPos)-75.));
                if (i<bridge->mActiveBrCount) {
                    assert(std::abs(distance(p.mSide0Pos[1],p.mSide1Pos[1])-198)<2*ulp);
                    assert(std::abs(distance(p.mSide0Pos[2],p.mSide0Pos[1])-30)<2*ulp);
                }
            }
            assert(maxError<2*ulp);
            assert(same(vertices[14],bridge->mBr[3].mSide0Pos[1]));
            assert(same(vertices[14],targets[0]->mCyl.mCenter));
            for (auto* target:targets)
                assert(fork60::rope::bridgeSubmitted(gabi::ea(bridge),bridge->mBsPcId,
                                                     gabi::ea(target)-gabi::ea(bridge)));
            if (type&2) {
                for (int i=28;i<40;++i) assert(same(vertices[i],vertices[27]));
                assert(same(bridge->mEndRopePos1,bridge->mBr[6].mSide0Pos[0]));
            }
            const short midYaw=bridge->mBr[4].mRotation.y;
            const float midY=vertices[14].y;
            step(false);
            assert(moves==before+2 && prior[14].y==midY);
            assert(bridge->mFrameCounter==n+1 && bridge->mAnmPhase==short(oldPhase+3000));
            auto& q=bridge->mBr[4];
            assert(std::abs(2*int(short(midYaw-oldYaw))-int(short(q.mRotation.y-oldYaw)))<=1);
            // Evaluate the uninterrupted stock solve at the same elapsed time.
            // Compare state feeding future motion, not just the visible mesh.
            mode=0; wwhd_t60_dt=1;
            run(other);
            mode=1;
            assert(bridge->mWavePhaseH==other->mWavePhaseH && bridge->mWavePhaseV==other->mWavePhaseV);
            assert(bridge->mWavePower==other->mWavePower && bridge->mSwingPower==other->mSwingPower);
            for (int i=0;i<10;++i) {
                auto& a=bridge->mBr[i]; auto& b=other->mBr[i];
                assert(same(a.mCtrlPos,b.mCtrlPos) && same(a.mPosition,b.mPosition));
                assert(a.mRotation.x==b.mRotation.x && a.mRotation.y==b.mRotation.y && a.mRotation.z==b.mRotation.z);
                assert(a.mSagY==b.mSagY && a.mDroopY==b.mDroopY && a.mRopeTopTimer==b.mRopeTopTimer);
                if (!(same(a.mSide0Pos[1],b.mSide0Pos[1]) && same(a.mSide1Pos[2],b.mSide1Pos[2]))) {
                    std::fprintf(stderr,"mismatch type=%d frame=%d plank=%d\n",type,n,i);
                    std::abort();
                }
            }
        }
    }
    std::printf("256 shared solves, maximum midpoint link error %.9g\n",maxError);
}
static void ride() {ride_call_back(bridge->mpBgW,bridge,player);}
static void loads() {
    for (bool early : {true,false}) for (bool first : {true,false}) {
        setup();
        auto& p=bridge->mBr[3];
        for (bool mid : {true,false}) {
            phase(mid);
            if (early==mid && first) ride();
            run();
            if (early==mid && !first) ride();
        }
        assert(player->speed.y==-5 && p.mRideSag==-31 && bridge->mWavePower>0);
        if (!first && !early) {
            assert(!p.mSagY);
            step(true); step(false);
        }
        assert(p.mSagY==-5 && p.mPlankRideTimer==1 && p.mRideRoll>0);
        step(true); step(false);
        assert(!p.mPlankRideTimer && p.mSagY==-10);
        step(true); step(false);
        assert(p.mSagY==-5);
    }
    setup();
    auto& p=bridge->mBr[3];
    phase(true); ride(); run();
    assert(bridge->mSwingPower==.5f && p.mPlankRideTimer==2);
    phase(false); ride();
    assert(bridge->mSwingPower==.5f);
    run();
    assert(p.mPlankRideTimer==1);
    setup(2);
    player->mProcName=0xbd;
    player->current.pos.set(10,0,670);
    step(true); ride();
    auto* bk=gabi::at<BridgeHD::BokoReaction>(gabi::ea(player));
    auto& joint=bridge->mBr[6];
    assert(bk->mpBridge.get()==&joint && bk->mBridgeRideTimer==8 && player->speed.y==-20);
    assert(bk->mpHangPos.get()==&joint.mSide1Pos[1]);
    step(false);
    assert(bk->mpHangPos.get()==&joint.mSide1Pos[1] && joint.mPlankRideTimer==1);
}
static void strike(int side,float lateral=0) {
    auto* c=targets.at(side);
    const auto& point=side ? bridge->mBr[3].mSide1Pos[1] : bridge->mBr[3].mSide0Pos[1];
    const float x=point.x+lateral;
    if (std::abs(x-c->mCyl.mCenter.x)<5 && std::abs(point.y-c->mCyl.mCenter.y)<2)
        c->mObjTg.mRPrm=1;
}
static void ropes() {
    for (bool early : {true,false}) {
        setup();
        auto& p=bridge->mBr[3];
        if (!early) step(true);
        step(early);
        strike(0,5.25f);
        step(!early);
        assert(!hits && p.mRope0Hp==3);
        step(early); strike(0);
        step(!early);
        assert(hits==1 && p.mRope0Hp==2 && p.mRopeHitTimer[0]==19 && debris==1);
        for (int h=1;h<=22;++h) {
            strike(0);
            step((h%2) ? early : !early);
            assert(hits==(h==22 ? 2 : 1));
        }
        assert(p.mRope0Hp==1 && p.mRope1Hp==3);
        setup();
        if (!early) step(true);
        step(early);
        damage=2; strike(0);
        step(!early);
        assert(!(p.mRopeFlags&1) && (p.mRopeFlags&2) && hits==1 && p.mCyl[0].mCyl.mCenter.y < -9000);
        step(early); step(!early);
        assert(p.mCutRoll!=0 && p.mSagY<0 && hits==1);
        for (int h=0;h<64;++h) step(h%2 ? !early : early);
        assert(p.mCutRoll<0 && !p.mRopeHitTimer[0]);
        setup(1);
        if (!early) step(true);
        step(early); damage=2; strike(0); step(!early);
        assert(p.mRopeFlags==7 && p.mRope0Hp==3 && hits==1 && debris==0);

        setup();
        if (!early) step(true);
        flame->set(-99,100,225);
        torch=true; step(early); torch=false;
        assert(fires==1 && p.mRope0FireTimer==30);
        for (int h=1;h<=60;++h) {
            step(h%2 ? !early : early);
            assert(p.mRope0FireTimer==30-h/2);
            assert(bool(p.mRopeFlags&1)==(h<60));
        }
        assert(fires==1 && !p.mpRope0FireEmitter && p.mCyl[0].mCyl.mCenter.y < -9000);
    }
}
static bool physical() {return fork60::surface_rate::physical(gabi::ea(bridge));}
static void breaking() {
    auto* flags=gabi::at<BridgeHD::PlayerFlags>(gabi::ea(player));
    for (bool early : {true,false}) {
        setup();
        auto& p=bridge->mBr[3];
        if (!early) step(true);
        step(early); damage=2; strike(0); strike(1); step(!early);
        assert(p.mRopeFlags==4 && hits==1 && debris==2 && !bridge->mBreakCount);
        if (!early) step(false);
        setup();
        p.mRopeFlags=5;
        for (bool mid : {true,false}) {
            phase(mid);
            flags->mResetFlg0=mid==early ? BridgeHD::BreakPlank : 0;
            ride(); run();
            if (mid) assert(physical() && bridge->mMoveProcMode==3);
        }
        assert(!physical() && bridge->mMoveProcMode==4 && bridge->mBreakBrNo==3);
        player->speed.y=7;
        ride();
        assert(player->speed.y==7);
    }
    for (bool heavy : {true,false}) {
        setup();
        bridge->mBr[3].mRopeFlags=4;
        flags->mNoResetFlg0=heavy ? BridgeHD::HeavyRider : 0;
        bridge->mBreakCount=heavy ? 90 : 98;
        phase(true); ride(); run();
        assert(bridge->mBreakCount==(heavy ? 90 : 98) && physical());
        step(false);
        assert(bridge->mBreakCount==99 && !shocks && physical());
        phase(true); ride(); run();
        assert(bridge->mBreakCount==99 && !shocks && physical());
        step(false);
        assert(shocks==1 && !physical() && bridge->mMoveProcMode==4 && !breaks);
        for (int i=0;i<40;++i) assert(vertices[i].y==10000);
        for (int h=1;h<=100;++h) {
            step(h%2);
            assert(!physical() && shocks==1 && breaks==(h>=2) && debris==(h>=2 ? 6 : 0));
            if (h>=2) assert(bridge->mBreakTimer==50-h/2);
            for (int i=1;i<10;++i) if (i!=bridge->mBreakBrNo)
                assert(std::abs(distance(bridge->mBr[i].mCtrlPos,bridge->mBr[i-1].mCtrlPos)-75)<.000245);
        }
    }
}
static void fallback() {
    setup(); mode=2; step(true); step(false);
    assert(!moves && !bridge->mFrameCounter);
    setup(); mode=0; step(true); assert(!moves);
    step(false); assert(moves==1 && bridge->mFrameCounter==1);
    setup(); bridge->mMoveProcMode=0;
    step(true); assert(!moves && !physical());
    step(false); assert(moves==1 && !physical() && bridge->mMoveProcMode==3);
    step(true); assert(physical());
    bridge->mBsPcId=++nextId;
    bridge->mAnmPhase=90;
    step(false); assert(!physical() && bridge->mAnmPhase==3090);
    setup(); bridge->mRideTimer=3;
    auto* event=gabi::at<BridgeHD::EventState>(0x80000);
    event->mRunning=1;
    step(true); step(false);
    assert(!moves && !physical() && bridge->mRideTimer==3);
    event->mRunning=0;
    step(true); step(false);
    assert(moves==2 && physical() && bridge->mRideTimer==2);
}
int main() {
    assert(VirtualAlloc(PPC_MEM_BASE,0x100000,0x3000,4)==PPC_MEM_BASE);
    for (auto addr : {0x101f0000u,0x10460000u,0x104a0000u})
        assert(VirtualAlloc(PPC_MEM_BASE+addr,0x20000,0x3000,4)==PPC_MEM_BASE+addr);
    for (int i=0;i<8192;i++) gabi::at<BridgeHD::SinCos>(0x104A44F8)[i].mCos=std::cos(i*8*rad);
    gabi::cpu=&cpu; cpu.r[1]=0xfff00;
    motion(); loads(); ropes(); breaking(); fallback();
    std::puts("Hybrid bridge checks passed");
}
