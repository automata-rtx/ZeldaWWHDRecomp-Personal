// Run hybrid_st_parts.ps1. All guest addresses refer to synthetic memory.
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <unordered_map>
#include "hybrid_checks.h"
#include "parts.inc"
#include "hybrid_st_pause.h"
#include "terrain.inc"
#include "damage.inc"
extern "C" __declspec(dllimport) void* __stdcall VirtualAlloc(void*, size_t, unsigned long, unsigned long);
extern "C" __declspec(dllimport) unsigned __stdcall SetErrorMode(unsigned);
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr,"line %d, step %u: %s\n",__LINE__,t60_step_counter(),#x); std::exit(1); } } while (0)
void ppc_trap(Cpu*, u32) { std::abort(); }
void gmem_stack_fresh(u32 ea,u32 n,u32) { std::memset(PPC_MEM_BASE+ea,0,n); }
extern "C" void wwhd_t60_whole_picture(u32) {}
extern "C" void wwhd_t60py_swap_begin() {}
extern "C" void wwhd_t60py_swap_end() {}
extern "C" int wwhd_t60_pic_on() { return 1; }
static unsigned pictures;
extern "C" void wwhd_t60_pic_record(u32,const void*,int n,const float*,void(*)(u32,const void*,const float*,int),
                                    void(*)(u32,const void*,float*)) { CHECK(!n); ++pictures; }
extern "C" void decomp_lcall(Cpu*, u32, u32, uint64_t*) { std::abort(); }
unsigned mode = 1, wwhd_t60_steps = 2, wwhd_t60_step_counter = 20, wwhd_t60_tick30, wwhd_t60_first;
float wwhd_t60_dt = .5f;
extern "C" unsigned wwhd_fork_hybrid() { return mode; }
static unsigned bodySamples;
extern "C" void wwhd_fork_sphere(unsigned kind, unsigned shape, unsigned status, float x, float y, float z, float r) {
    auto& s = *gabi::at<dCcD_Sph>(shape);
    CHECK(kind == fork60::contact::Skeleton && status == gabi::ea(s.mStts.get()));
    CHECK(s.mSph.mCenter.x == x && s.mSph.mCenter.y == y && s.mSph.mCenter.z == z);
    CHECK((s.mObjCo.mSPrm & 1) && r > 0 && s.mSph.mRadius == r);
    ++bodySamples;
}
static std::unordered_map<u32,u32> tags;
extern "C" void wwhd_t60_latch_set(u32 k,u32 v) { tags[k] = v; }
extern "C" int wwhd_t60_latch_pending(u32 k,u32 v) {
    if (tags.count(k) && tags[k]==v) return 1;
    tags.erase(k);
    return 0;
}

using namespace Stalfos;
using namespace StalfosHD;
static constexpr u32 hero=0x10000, play=0x20000, weapon=0x18000, child=0x9000, body=0x5000;
static const char* fault;
static bool bad(const char* s) { return !std::strcmp(fault,s); }
#define REQUIRE(key, x) do { if (!(x)) { std::fprintf(stderr,"detected %s at %d: %s\n",key,__LINE__,#x); std::exit(1); } } while (0)
static float ground, ceiling, wall;
static Vec3f from, to;
static bool upperLive, spin, timeoutDrop;
static int claims, releases, saved, switches, drops, deletes, spawns, draws, headHits, lines;
static unsigned mask, process;
static int kicks, plays;
static float jointShift;
static st_class* a;
static st_class* upper;
static constexpr double rad=3.141592653589793/32768.;
#include "hybrid_st_parts_services.h"
static void identity(Mtx34& m) {
    for(int i=0;i<3;i++) for(int j=0;j<4;j++) m.m[i][j]=float(i==j);
}
void gmem_call(Cpu* c, u32 addr, int, int, int) {
    unsigned x=c->r[3],y=c->r[4],z=c->r[5];
    float f=c->f[1].ps0,g=c->f[2].ps0,h=c->f[3].ps0;
    auto& m=*stCalcMatrix().get();
    switch(addr) {
    case 0x025200D4: c->r[3]=play; break;
    case 0x02008254: c->r[3]=1; break;
    case 0x020402C8: case 0x024EEABC: case 0x025A847C: case 0x025D6894:
    case 0x02520540: case 0x026066C4: case 0x02555D0C: c->r[3]=0; break;
    case 0x025E4A98: stMorf(x).mFrame=0; stMorf(x).mRate=1; stMorf(x).mState=0; break;
    case 0x027F2FC4: {
        auto& anim=stMorf(x-0x98);
        anim.mFrame+=float(anim.mRate);
        break;
    }
    case 0x025E535C:
        ++plays;
        stMorf(x).mFrame=std::fmod(stMorf(x).mFrame+1.f,60.f);
        if(x==0x40000 && a->mActionState==ST_ACTION_LOWER_BODY &&
           a->mMode==6 && stMorf(x).mFrame==5) stMorf(x).mState=1;
        if(x==0x50000 && upper->mMode==2 && stMorf(x).mFrame==5) stMorf(x).mState=1;
        break;
    case 0x025E55A0: {
        const auto& origin=stActor(x>=0x50000?child:body).current.pos;
        for (int i=0;i<26;i++) {
            auto& j=*gabi::at<Mtx34>(animation_matrix(x,i));
            identity(j);
            j.m[0][3]=origin.x;
            j.m[1][3]=origin.y+(i==15?150.f:80.f);
            j.m[2][3]=origin.z;
            if(stMorf(x).mpAnm && (i==15 || i==ST_JNT_ASIR_e || i==24 || i==4))
                j.m[0][3]+=float(stMorf(x).mFrame)*4;
            if(i==1) j.m[0][3]+=jointShift;
        }
        break;
    }
    case 0x02008FEC: case 0x02008B4C: case 0x025A5F88: case 0x02515E50:
    case 0x025E1AA4: case 0x025E1FD8: case 0x02518CC8: case 0x025E1D30:
    case 0x025E1A40: case 0x025626A4: break;
    case 0x025167C0: case 0x025167E4: {
        auto& s=stSphere(x);
        auto& p=*gabi::at<cXyz>(y);
        s.mGObjAt.mVec.x=p.x-s.mSph.mCenter.x;
        s.mSph.mCenter.copy(p);
        break;
    }
    case 0x025D68EC: c->f[1].ps0=std::fabs(stActor(y).current.pos.z-stActor(x).current.pos.z); break;
    case 0x020195B0: c->r[3]=s16(std::atan2(f,g)/rad); break;
    case 0x020198D8: case 0x02019918: ++draws; c->f[1].ps0=f*(addr==0x020198D8?.5:.125); break;
    case 0x0200F428: {
        auto& angle=*gabi::at<be<s16>>(x);
        int limit=c->r[6];
        angle+=std::clamp(int(s16(y-angle))/int(z),-limit,limit);
        break;
    }
    case 0x0200ED84: case 0x0200EDC8: {
        auto& v=*gabi::at<be<float>>(x);
        if(addr==0x0200EDC8){h=g;g=f;f=0;}
        v+=std::clamp((f-v)*g,-h,h);
        break;
    }
    case 0x025F1884: case 0x025F18EC: case 0x025F1BF4: case 0x025F1C28: case 0x025F1C5C: {
        if(addr==0x025F1884 || addr==0x025F18EC) identity(m);
        int i=addr==0x025F1C5C?0:(addr==0x025F1884||addr==0x025F1C28?2:1), j=(i+1)%3;
        float sn=std::sin(s16(y)*rad),cs=std::cos(s16(y)*rad);
        for(int k=0;k<3;k++){
            float p=m.m[k][i],q=m.m[k][j];
            m.m[k][i]=p*cs+q*sn; m.m[k][j]=q*cs-p*sn;
        }
        break;
    }
    case 0x0200FAD8:
        if(!x) identity(m);
        for(int i=0;i<3;i++) m.m[i][3]+=f*m.m[i][0]+g*m.m[i][1]+h*m.m[i][2];
        break;
    case 0x0200FC74: break; // unit scale
    case 0x0200FCD8: {
        auto v=gabi::at<cXyz>(x)->get();
        for(int i=0;i<3;i++) *gabi::at<be<float>>(y+4*i)=m.m[i][3]+v.x*m.m[i][0]+v.y*m.m[i][1]+v.z*m.m[i][2];
        break;
    }
    case 0x028E90D4: std::memcpy(PPC_MEM_BASE+y,PPC_MEM_BASE+x,48); break;
    case 0x0201A478: std::memset(PPC_MEM_BASE+x,0,6); break;
    case 0x0201A4DC: c->r[3]=c->r[4]=0; break;
    case 0x0201A554:
        for(int i=0;i<6;i+=2) *gabi::at<be<s16>>(x+i)+=gabi::load<s16>(y+i);
        break;
    case 0x028E8D88: case 0x0201ADE0: case 0x0201AD78: {
        if (addr==0x028E8D88) std::swap(y,z);
        float sign=addr==0x0201ADE0?-1.f:1.f;
        auto p=gabi::at<cXyz>(x)->get(),q=gabi::at<cXyz>(z)->get();
        gabi::at<cXyz>(y)->set(p.x+sign*q.x,p.y+sign*q.y,p.z+sign*q.z);
        break;
    }
    case 0x028E8DD0: {
        auto p=gabi::at<cXyz>(x)->get();
        c->f[1].ps0=p.x*p.x+p.y*p.y+p.z*p.z; break;
    }
    case 0x028F4384: c->f[1].ps0=std::sqrt(c->f[1].ps0); break;
    case 0x024F1AFC: from=gabi::at<cXyz>(y)->get(); to=gabi::at<cXyz>(z)->get(); break;
    case 0x02008860: {
        ++lines;
        bool up=to.y>from.y, horizontal=to.y==from.y;
        float level=up?ceiling:ground;
        bool hit=horizontal?(from.z<wall && to.z>=wall):
            std::min(from.y,to.y)<=level && level<=std::max(from.y,to.y);
        if(hit) gabi::at<dBgS_LinChk>(y)->mLin.mEnd.set(from.x,level,from.z);
        c->r[3]=hit; break;
    }
    case 0x024F08A8: {
        st_class* actor;
        if(x==gabi::ea(&a->mAcch)) actor=a;
        else {CHECK(x==gabi::ea(&upper->mAcch)); actor=upper;}
        checkFloor(actor);
        break;
    }
    case 0x02018C8C: gabi::at<cM3dGSph>(x)->mRadius=f; break;
    case 0x02018D40: gabi::at<cM3dGSph>(x)->mCenter.copy(*gabi::at<cXyz>(y)); break;
    case 0x0200E240:
        if (headCombat && y==gabi::ea(&a->mBodySph[0])) submit(y);
        if (!t60::tick30()) {
            if(y==gabi::ea(&a->mWeaponSph)) {
                CHECK(a->mWeaponSph.mObjAt.mSPrm&1);
                CHECK(wwhd_t60_latch_pending(y+5,t60_step_counter()));
                ++kicks;
                break;
            }
            unsigned base=(y>=child?child:body)+0x668;
            CHECK(y>=base && y<base+7*0x12c && !(stSphere(y).mObjCo.mSPrm & 1));
            mask|=1u<<((y-base)/0x12c);
        }
        break;
    case 0x025162A4: c->r[3]=stSphere(x).mObjTg.mRPrm & 1; break;
    case 0x02516300: c->r[3]=stSphere(x).mObjTg.mHitObj; break;
    case 0x02518DB0: case 0x025192A8: {
        if (headCombat) {
            auto* at=gabi::at<CcAtInfo>(addr==0x025192A8?y:x);
            if (addr==0x025192A8) {
                ++headHits;
                c->r[3]=gabi::ea(::cc_at_check(gabi::at<fopAc_ac_c>(x),at));
            } else c->r[3]=gabi::ea(::at_power_check(at));
            cutBit=at->mPlCutBit;
            attackType=at->mResultingAttackType;
            baseDamage=at->mDamage;
            break;
        }
        auto* info=gabi::at<Stalfos::AttackInfo>(y && addr==0x025192A8?y:x);
        info->mpActor=gabi::at<void>(hero); info->mDamage=4;
        info->mResultingAttackType=1; info->mPlCutBit=spin?0x80:1;
        if(addr==0x025192A8){++headHits; a->health-=4;}
        break;
    }
    case 0x025D5218: {
        unsigned id=gabi::load<unsigned>(y);
        c->r[3]=id==71?weapon:(id==72 && upperLive?child:0); break;
    }
    case 0x025D5834: CHECK(x==0xbe && y==14); ++spawns; upperLive=true; c->r[3]=72; break;
    case 0x025D57E0: if(x==child) upperLive=false; ++deletes; break;
    case 0x025D9D0C: CHECK(x==weapon); ++claims; stActor(x).actor_status|=0x2000; break;
    case 0x025D9D24: CHECK(x==weapon); ++releases; stActor(x).actor_status&=~0x2000u; break;
    case 0x025D99E8: CHECK(z==(timeoutDrop?10:5) && c->r[6]==0 && c->r[7]==255); ++drops; break;
    case 0x025B9E38: ++switches; break;
    case 0x025BA5D4: ++saved; break;
    default: std::fprintf(stderr,"unexpected service %08x step %u\n",addr,t60_step_counter());std::exit(2);
    }
}

static void phase(bool closing) {
    ++wwhd_t60_step_counter;
    wwhd_t60_dt=.5f; wwhd_t60_first=!closing; wwhd_t60_tick30=closing;
    if (!closing) gabi::store<u32>(0x101ff558,t60_step_counter()/2);
    mask=kicks=bodySamples=0;
}
static void execute(st_class* who) {
    who->old.pos.copy(who->current.pos);
    CHECK(daSt_Execute(who) && t60::dt()==.5f);
}
static void frame() {
    phase(false); execute(a); phase(true); execute(a);
}
static void init(st_class* who, bool isUpper) {
    std::memset((void*)who,0,sizeof *who);
    who->mBsPcId=isUpper?72:++process; who->mProcName=who->mProfName=0xbe;
    who->mUpperBodyEntityId=0xfff;
    who->mHeldWeaponEntityId=isUpper?0:71;
    who->mWeaponState=isUpper?0:1;
    who->mPartsAttached=25; who->mBreakHealth=isUpper?5:16;
    who->health=who->max_health=16; who->mNoHitTimer=15; who->stealItemLeft=3;
    who->mEnemyIce.mpActor=who;
    who->mEnemyIce.mScaleY=who->mEnemyIce.mScaleXZ=1;
    who->scale.set(1,1,1);
    who->mAcch.m_gnd.mpBgW=0x4000; who->mAcch.m_flags=0x20;
    who->mDeathSwitch=9;
    who->mActionState=isUpper?ST_ACTION_UPPER_BODY:ST_ACTION_PATROL;
    who->mPartCommand=isUpper?20:0;
    unsigned base=isUpper?0x50000:0x40000;
    who->mpMorf=gabi::at<void>(base);
    who->mpMorf2=gabi::at<void>(base+0x1000);
    for(unsigned m:{base,base+0x1000}){
        stMorf(m).mpAnm=0;
        stMorf(m).mpModel.v=m+0x200;
        stModel(m+0x200).mpNodeData.v=m+0x400;
        stNodeData(m+0x400).mpAnmMtx.v=m+0x600;
        stMorf(m).mFrame=0; stMorf(m).mRate=1;
    }
    for(unsigned j=1;j<26;j++) if(j!=18)
        who->mParts[j].mpPartModel=gabi::at<void>(base+0x2000+j*512);
    for(auto& s:who->mBodySph) {
        s.mStts=&who->mStts; s.mObjTg.mSPrm=3; s.mObjCo.mSPrm=0x75;
    }
    who->mWeaponSph.mStts=&who->mStts;
    // First native execute from daSt_Create, before the first paired update.
    float dt=t60_set_dt(1.f);
    CHECK(daSt_Execute(who));
    t60_set_dt(dt);
}
static void setup() {
    jointShift=0; plays=0;
    phase(true); upperLive=false; spin=false;
    ground=0; wall=ceiling=1e6f;
    claims=releases=draws=saved=switches=drops=deletes=spawns=headHits=lines=0;
    stActor(weapon).actor_status=0; stActor(weapon).mBsPcId=71;
    stActor(weapon).mProfName=stActor(weapon).mProcName=0x1cf;
    stActor(weapon).mParameters=2;
    gabi::store<u8>(weapon+0x430,0);
    stActor(weapon).current.pos.set(0,0,0);
    stHeldWeapon(weapon).mpModel.v=0x19000;
    stActor(hero).current.pos.set(0,0,5000);
    init(a,false);
    CHECK(claims==1 && a->mWeaponState==10 && a->mNoHitTimer==14);
}
// Give Pose::sample distinct, non-null rig, blend, controller and joint
// buffers. The guest calc stub animates the foot, shin, arm and head.
static void rig(unsigned o) {
    unsigned buf=o+0x6000;
    stMorf(o).mpAnm=buf;
    gabi::store<u32>(o+0x400,buf+0x20);
    gabi::store<u16>(buf+0x28,26);
    gabi::store<u32>(o+0xa8,buf+0x100);
    gabi::store<u32>(o+0xac,buf+0x500);
    gabi::store<u32>(o+0x78,buf+0x800);
    gabi::store<u32>(o+4,buf+0x40);
    gabi::store<u32>(o+0x2ac,buf+0x60);
    gabi::store<u32>(buf+0x68,buf+0x80);
}
static void hit(unsigned index) {
    auto& t=a->mBodySph[index].mObjTg;
    t.mRPrm=1; t.mHitObj=0x14000;
}
static void dismember(bool split) {
    setup();
    for(int i=0;i<14;i++) frame();
    CHECK(a->mNoHitTimer==0);
    for(int i=0;i<4;i++) {
        if(i) for(int j=0;j<4;j++) frame();
        spin=split && i==3;
        phase(false); execute(a); hit(1);
        phase(true); execute(a);
        a->mBodySph[1].mObjTg.mRPrm=0;
        if(i<3) CHECK(a->mBreakHealth==12-4*i);
    }
    CHECK(a->mParts[11].mPartState==5);
    if(split) {
        CHECK(spawns==1 && a->mActionState==ST_ACTION_LOWER_BODY && a->mPartsAttached==9);
        stActor(hero).current.pos.z=300;
        init(upper,true);
        CHECK(upper->mPartsAttached==18 && upper->mParts[19].mPartState==11);
    } else {
        CHECK(!spawns && a->mPartsAttached==2 && a->mParts[15].mPartState==6);
    }
}
static void recovered(bool split) {
    dismember(split);
    if (split) {
        for(auto& m:hybrid::moves) {
            m.swung=true;
            m.weaponOrigin={77,99,123};
            m.redirected=m.landed=true;
        }
        phase(false); execute(a); execute(upper);
        skipPair();
        phase(true);
        for(auto* who:{a,upper}) {
            auto* m=hybrid::closing(who);
            CHECK(m && !m->swung && !m->weaponOrigin.z && !m->redirected);
        }
        CHECK(upper->current.pos.y==58.125f && upper->speed.y==32.5f);
        execute(a); execute(upper);
        CHECK(upper->current.pos.y==75 && upper->speed.y==30);
        CHECK(a->mTimers[1]==450);
        for(int i=0;i<449;i++) {
            phase(false);
            const float z=a->current.pos.z;
            execute(a);
            if (i==15) CHECK(mask==0x60 && a->current.pos.z==z+5.f);
            if (i==445) CHECK(mask==0x60);
            if (i==446) CHECK(mask==0);
            mask=0;
            execute(upper);
            if (i==35) CHECK(mask==0x1f);
            if (i==445 || i==448) skipPair();
            CHECK(a->mTimers[1]==450-i);
            phase(true); execute(a); execute(upper);
        }
        CHECK(a->mTimers[1]==1 && a->mUpperSeparate);
        stActor(hero).current.pos.z=5000;
        frame(); // deletion stub removes the upper immediately
        CHECK(!upperLive && deletes==1 && a->mParts[15].mPartState==1);
        CHECK(a->mParts[15].mPartPos.y==upper->mParts[15].mPartPos.y);
    } else {
        frame(); CHECK(a->mReassembleWait==200);
        for(int i=0;i<199;i++) frame();
        CHECK(a->mReassembleWait==1 && !a->mPartCommand);
        phase(false); execute(a); skipPair();
        CHECK(a->mReassembleWait==1 && a->mTimers[0]==1 && !a->mPartCommand);
        phase(true); execute(a);
        CHECK(a->mPartCommand==2 && a->mReassembleWait==0);
    }
    bool homing=false, docking=false;
    for(int i=0;i<499 && a->mActionState!=ST_ACTION_PATROL;i++) {
        auto& b=a->mParts[1];
        auto before=b.mPartPos.get();
        phase(false); execute(a);
        if(b.mPartPos.y!=before.y || b.mPartPos.z!=before.z) {
            homing|=b.mPartState==1;
            docking|=b.mPartState==2;
        }
        phase(true); execute(a);
    }
    CHECK(homing && docking && !drops && !saved && claims==2 && releases==1);
    CHECK(a->mPartsAttached==25 && a->mWeaponState==10 && a->mActionState==ST_ACTION_PATROL);
    CHECK(a->mUpperBodyEntityId==(split?72:0xfff) && a->mPartCommand==(split?0:2));
    for(int i=0;i<80 && a->speedF!=6.f;i++) frame();
    CHECK(a->speedF==6.f);
    const float x=a->current.pos.x, z=a->current.pos.z;
    auto travel=[&] { return std::hypot(a->current.pos.x-x,a->current.pos.z-z); };
    // Bound coordinate rounding by one ulp per axis, plus the float
    // rounding of the unit-vector components and their product.
    auto ulp=[](float v){return std::nextafter(std::fabs(v),INFINITY)-std::fabs(v);};
    const float tolerance=ulp(std::fabs(x)+6)+ulp(std::fabs(z)+6)+3*ulp(6);
    // Reintroduce each original gate independently on the recovered state.
    phase(false);
    if (!(bad("stale-upper") && a->mUpperBodyEntityId!=0xfff) &&
        !(bad("stuck-recall") && a->mPartCommand==2)) execute(a);
    REQUIRE(split?"stale-upper":"stuck-recall",std::fabs(travel()-3.f)<=tolerance && mask==127);
    phase(true); execute(a); CHECK(std::fabs(travel()-6.f)<=tolerance);
}
static st_p& detached(int j,int state,float y,float vy) {
    auto& b=a->mParts[j];
    b.mDetached=1; b.mPartState=state; b.mPartPos.set(0,y,0);
    b.mPartVelocity.set(0,vy,0);
    a->mActionState=ST_ACTION_BREAK_WAIT; a->mMode=1;
    a->mReassembleWait=a->mTimers[0]=200;
    a->mPartsAttached=24; a->mNoHitTimer=0;
    if(j==15) a->mHeadState=2;
    return b;
}
static void pausedFlight() {
    setup();
    auto& b=detached(1,5,300,40);
    b.mPartVelocity.z=9;
    b.mPartRotAdd.y=-37;
    const unsigned frameBefore=a->mFrameCounter;
    phase(false); execute(a);
    CHECK(b.mPartPos.z==4.5f && b.mPartPos.y==320.625f && b.mPartVelocity.y==37.5f);
    skipPair();
    CHECK(a->mTimers[0]==200 && a->mReassembleWait==200 && a->mFrameCounter==frameBefore);
    phase(true); execute(a);
    hybridCheck("paused-flight",b.mPartPos.z==9 && b.mPartPos.y==340 && b.mPartVelocity.y==35 &&
                b.mPartRot.y==-37 && a->mTimers[0]==199 && a->mReassembleWait==199 &&
                a->mFrameCounter==frameBefore+1,
                "z=%g y=%g vy=%g rot=%d timer=%d recall=%d",double(b.mPartPos.z),double(b.mPartPos.y),
                double(b.mPartVelocity.y),int(b.mPartRot.y),int(a->mTimers[0]),int(a->mReassembleWait));
    // Follow the next two legs too. Move before gravity gives
    // y(t) = 300 + 40t - 2.5t(t-1). All samples are exact dyadics.
    for (int i : {3,4}) {
        skipPair();
        phase(i==4); execute(a);
        const float t=.5f*i;
        hybridCheck("paused-flight",b.mPartPos.y==300+40*t-2.5f*t*(t-1) &&
                    b.mPartVelocity.y==40-5*t && b.mPartPos.z==9*t &&
                    a->mReassembleWait==200-i/2 && a->mTimers[0]==200-i/2,
                    "half=%d z=%g y=%g vy=%g",i,double(b.mPartPos.z),double(b.mPartPos.y),
                    double(b.mPartVelocity.y));
    }
    // Same raw gap, but either two live turns passed without this actor
    // or the slot now belongs to a new process. Neither inherits a leg.
    for (bool replacement : {false,true}) {
        setup();
        auto& part=detached(1,5,300,40);
        part.mPartVelocity.z=9;
        phase(false); execute(a);
        skipPair(replacement ? Gap::Menu : Gap::MissedLive);
        if (replacement) ++a->mBsPcId;
        phase(true);
        hybridCheck("paused-flight",!parts::current(a) && !hybrid::closing(a),
                    "stale body or leg, replacement=%d",replacement);
        part.mPartPos.set(0,200,0);
        part.mPartVelocity.set(0,10,6);
        execute(a);
        hybridCheck("paused-flight",part.mPartPos.z==6 && part.mPartPos.y==210 &&
                    part.mPartVelocity.y==5,"fresh close, replacement=%d z=%g y=%g vy=%g",
                    replacement,double(part.mPartPos.z),double(part.mPartPos.y),double(part.mPartVelocity.y));
        frame();
        hybridCheck("paused-flight",part.mPartPos.z==12 && part.mPartPos.y==215 &&
                    part.mPartVelocity.y==0,"re-entry, replacement=%d z=%g y=%g vy=%g",
                    replacement,double(part.mPartPos.z),double(part.mPartPos.y),double(part.mPartVelocity.y));
    }
}
static void ballistic() {
    for(float v:{40.f,0.f,-49.f,-50.f,-51.f}) {
        setup();
        auto& b=detached(1,5,300,v);
        b.mPartVelocity.z=9; b.mPartRotAdd.y=-37;
        phase(false); execute(a);
        if(bad("gravity")) b.mPartPos.y-=.625f;
        REQUIRE("gravity",b.mPartPos.y==300+v/2+(v>=-50?.625f:0.f));
        CHECK(b.mPartVelocity.y==v-(v>=-50?2.5f:0.f) && b.mPartPos.z==4.5f);
        CHECK(lines>=2 && b.mPartRot.y==-18);
        phase(true); execute(a);
        CHECK(b.mPartPos.y==300+v && b.mPartVelocity.y==v-(v>=-50?5.f:0.f));
        CHECK(b.mPartPos.z==9 && b.mPartRot.y==-37);
    }
    setup(); auto& b=detached(1,5,100,20); ceiling=110;
    phase(false); execute(a); CHECK(b.mPartPos.y==100 && b.mPartVelocity.y==-5);
    ceiling=1e5; phase(true); execute(a); CHECK(b.mPartPos.y==98.125f && b.mPartVelocity.y==-7.5f);
    setup(); auto& w=detached(1,5,100,0); wall=35; w.mPartVelocity.z=10;
    phase(false); execute(a); CHECK(w.mPartPos.z==0 && w.mPartVelocity.z==-3);
    skipPair();
    wall=1e5; phase(true); execute(a); CHECK(w.mPartPos.z==-1.5f);
    setup(); auto& bounce=detached(2,5,28,-45);
    int count=draws;
    phase(false); execute(a); CHECK(bounce.mPartPos.y==10 && bounce.mPartVelocity.y==25);
    phase(true); execute(a); CHECK(bounce.mPartPos.y==23.125f && draws==count+3);
    setup(); auto& resting=detached(1,5,10,0);
    for(int i=0;i<5;i++) {
        phase(false); execute(a); CHECK(resting.mPartPos.y==10);
        phase(true); execute(a); CHECK(resting.mPartPos.y==10 && !resting.mPartVelocity.y);
    }
}

static void skull() {
    setup(); auto& h=detached(15,6,100,-10);
    const auto before = bodySamples;
    phase(false); execute(a);
    CHECK(bodySamples == before + 1);
    CHECK(mask==1 && h.mPartPos.y==95.625f && a->mBodySph[0].mSph.mCenter.y==95.625f);
    hit(0); phase(true); execute(a);
    CHECK(headHits==1 && h.mPartState==7 && h.mPartPos.y==90.f && a->health==12);
    CHECK(a->mBodySph[0].mSph.mCenter.y==90.f);
    a->mBodySph[0].mObjTg.mRPrm=0;
    for(int i=0;i<4;i++) {
        phase(false); execute(a); CHECK(!mask);
        phase(true); execute(a);
    }
    phase(false); execute(a); CHECK(mask==1);
    phase(true); execute(a); hit(0);
    phase(false); execute(a); CHECK(mask==0 && headHits==1);
    phase(true); execute(a); CHECK(headHits==2 && a->health==8);
    setup(); auto& landing=detached(15,6,4,-15);
    phase(false); execute(a); CHECK(landing.mWaitTimer==7 && landing.mPartPos.y==0);
    skipPair();
    phase(true); execute(a); CHECK(landing.mWaitTimer==7 && landing.mPartVelocity.y==0);
    for(int i=0;i<5;i++) frame();
    CHECK(landing.mWaitTimer==2 && landing.mPartVelocity.y==0);
    phase(false); execute(a);
    if (bad("late-jump")) landing.mPartVelocity.y=0;
    REQUIRE("late-jump",landing.mWaitTimer==1 && landing.mPartVelocity.y==37.5f);
    phase(true); execute(a);
    CHECK(landing.mPartPos.y==19.375f && landing.mPartVelocity.y==35.f);
    setup(); auto& second=detached(15,6,12,-15);
    phase(false); execute(a); CHECK(second.mPartPos.y>0 && !second.mWaitTimer);
    phase(true); execute(a); CHECK(second.mPartPos.y==0 && second.mWaitTimer==7);
    for(int i=0;i<5;i++) frame();
    phase(false); execute(a); CHECK(!second.mPartVelocity.y && second.mWaitTimer==2);
    phase(true); execute(a); CHECK(second.mWaitTimer==1 && second.mPartVelocity.y==37.5f);
    for(float y:{23.f,29.f}) {
        setup(); detached(15,8,y,-10);
        a->mWeaponState=0;
        phase(false); execute(a); CHECK(drops==int(y==23));
        phase(true); execute(a);
        if(bad("duplicate")) {
            // Replay a death impact after losing the deletion latch.
            a->mCountdownToDeath=0;
            a->mParts[15].mPartVelocity.y=-10;
            frame();
        }
        if(bad("carry")) fopAcM_cancelCarryNow(gabi::at<void>(weapon));
        REQUIRE("duplicate",drops==1 && switches==1 && saved==1);
        REQUIRE("carry",releases==0 && (stActor(weapon).actor_status&0x2000));
        for(int i=0;i<4;i++) frame();
        CHECK(!deletes);
        phase(false);
        if (bad("death-phase")) tags.erase(gabi::ea(&a->mParts[15])+7);
        execute(a);
        REQUIRE("death-phase",deletes==int(y==23));
        skipPair();
        phase(true); execute(a);
        CHECK(deletes==1 && drops==1 && switches==1 && saved==1);
    }
}
static void lastHead() {
    for(int lane:{0,1,2,3,4}) {
        dismember(false);
        for(int i=0;i<200;i++) frame();
        auto& h=a->mParts[15];
        CHECK(a->mReassembleWait==1 && !a->mNoHitTimer && h.mPartState==6);
        if(lane==0) hit(0); // accepted by the preceding closing Move
        if(lane==3) a->mNoHitTimer=2;
        if(lane==2) a->health=4;
        if(lane==4) gabi::store<unsigned>(0x14010,0x100000);
        phase(false); execute(a);
        CHECK(mask==unsigned(lane!=0 && lane!=3) && bodySamples==1);
        CHECK(a->mBodySph[0].mSph.mCenter.y==h.mPartPos.y);
        if(lane && !bad("last-hit")) hit(0);
        if(lane==1 || lane==2) skipPair();
        phase(true); execute(a);
        gabi::store<unsigned>(0x14010,0);
        if(lane==4) {
            CHECK(!headHits && a->mEnemyIce.mLightShrinkTimer && !a->mPartCommand);
        } else if(lane==2) {
            CHECK(headHits==1 && !a->health && h.mPartState==8 && !a->mPartCommand);
            a->mBodySph[0].mObjTg.mRPrm=0;
            for(int i=0;i<80 && !deletes;i++) frame();
            CHECK(deletes==1 && saved==1 && switches==1 && drops==1 && claims==1);
        } else {
            REQUIRE("last-hit",headHits==int(lane!=3) && a->health==(lane==3?16:12));
            CHECK(a->mPartCommand==2 && a->mBodySph[0].mSph.mRadius<0);
            hit(0); frame(); CHECK(headHits==int(lane!=3));
        }
    }
}
static void animatedSplit() {
    dismember(true); rig(0x40000); rig(0x50000);
    const int before=plays;
    phase(false); execute(upper);
    CHECK(plays==before && stMorf(0x50000).mFrame==1);
    CHECK(upper->eyePos.x==upper->current.pos.x+6.f &&
          upper->mParts[4].mPartPos.x==upper->eyePos.x);
    CHECK(upper->eyePos.y==208.125f && upper->attention_info.position.y==238.125f);
    CHECK(bodySamples==5 && !mask);
    execute(a);
    phase(true); execute(upper); execute(a);
    CHECK(plays==before+4 && upper->eyePos.x==upper->current.pos.x+8.f);
    stActor(hero).current.pos.z=100;
    for(int i=0;i<100 && a->mMode!=7;i++) {
        stActor(hero).current.pos.copy(a->current.pos);
        stActor(hero).current.pos.z+=100;
        frame();
    }
    CHECK(a->mMode==7 && !a->mAtStarted);
    for(int i=1;i<=10;i++) {
        int n=plays;
        CHECK(stMorf(0x40000).mFrame==i);
        phase(false); execute(a);
        CHECK(plays==n && stMorf(0x40000).mFrame==i);
        CHECK(bodySamples==2 && mask==0x60);
        auto& w=a->mWeaponSph;
        if(i<10) {
            if (bad("kick")) w.mSph.mCenter.x-=2;
            REQUIRE("kick",kicks==1 && w.mSph.mCenter.x==a->current.pos.x+4*i+2);
            CHECK(w.mSph.mRadius==30 && !w.mGObjAt.mSpl);
            CHECK(a->mBodySph[6].mSph.mCenter.x==w.mSph.mCenter.x);
        } else CHECK(!kicks);
        phase(true); execute(a);
        CHECK(a->mAtStarted==int(i<10) && plays==n+2);
        if(i<10) CHECK(w.mSph.mCenter.x==a->current.pos.x+4*i+4);
    }
}
static void docking() {
    setup(); auto& waiting=detached(1,1,80,0);
    waiting.mWaitTimer=5;
    phase(false); execute(a);
    CHECK(waiting.mWaitTimer==5 && waiting.mPartRot.y==128);
    skipPair();
    phase(true); execute(a);
    CHECK(waiting.mWaitTimer==4 && waiting.mPartRot.y==256);
    phase(false); execute(a);
    CHECK(waiting.mWaitTimer==4 && waiting.mPartRot.y==128);
    phase(true); execute(a);
    CHECK(waiting.mWaitTimer==3 && waiting.mPartRot.y==0);
    setup(); auto& b=detached(1,2,80,0);
    a->mMode=2;
    b.mPartPos.x=20; b.mPartRotAdd.y=-37;
    phase(false); execute(a);
    CHECK(b.mPartPos.x==17.5f && b.mPartRot.y==-18);
    jointShift=60; // joint reverses direction between calculations
    skipPair();
    phase(true); execute(a);
    if (bad("replay")) b.mPartPos.x=25;
    REQUIRE("replay",b.mPartPos.x==20 && b.mPartRot.y==-37 && b.mDetached);
    b.mPartPos.x=53;
    phase(false); execute(a);
    CHECK(!b.mDetached && !b.mPartState && a->mPartsAttached==25);
    skipPair();
    phase(true); execute(a); CHECK(b.mPartPos.x==60 && a->mMode==2 && a->mPartsAttached==25);
    frame(); CHECK(a->mMode==100 && a->mTimers[0]==10 && a->mPartsAttached==25);
    setup(); auto& fly=detached(1,1,80,0);
    fly.mPartPos.z=-200; fly.mFlySpeed=.5f;
    phase(false); execute(a);
    CHECK(fly.mPartPos.z>-200 && fly.mFlySpeed==.505f);
    auto xyz=fly.mPartPos.get();
    fly.mPartVelocity.set(-8,10,-14);
    skipPair();
    phase(true); execute(a);
    CHECK(fly.mPartPos.x==xyz.x-4 && fly.mPartPos.y==xyz.y+5 &&
          fly.mPartPos.z==xyz.z-7 && fly.mFlySpeed==.51f);
}
static void upperLaunch() {
    dismember(true);
    for(int i=0;i<60 && upper->mMode!=3;i++) {
        phase(false); execute(upper); phase(true); execute(upper);
    }
    CHECK(upper->mMode==3);
    stActor(hero).current.pos.copy(upper->current.pos);
    stActor(hero).current.pos.z+=100;
    int n=draws;
    phase(false); execute(upper);
    CHECK(draws==n+1 && mask==0x1f && upper->mMode==3);
    skipPair();
    phase(true); execute(upper);
    CHECK(draws==n+1 && upper->mMode==4 && upper->mTimers[0]==20);
    stActor(hero).current.pos.z+=800;
    phase(false); execute(upper); phase(true); execute(upper);
    CHECK(upper->mMode==5);
    stActor(hero).current.pos.copy(upper->current.pos);
    for(int i=0;i<10;i++){phase(false); execute(upper); phase(true); execute(upper);}
    CHECK(upper->mMode==-1 && upper->current.pos.y==0);
    phase(false); execute(upper);
    if(bad("launch")) upper->speed.y=0;
    REQUIRE("launch",upper->current.pos.y==15.625f && upper->speed.y==27.5f);
    skipPair();
    phase(true); execute(upper);
    CHECK(upper->mMode==1 && upper->current.pos.y==30 && upper->speed.y==25);
    // Upper executes last on the midpoint, then first on the closing
    // step. Removal is immediate, so the final pose has to survive it.
    frame(); a->mTimers[1]=1;
    phase(false); execute(a); execute(upper);
    float mid=upper->mParts[15].mPartPos.y;
    skipPair();
    phase(true); execute(upper); execute(a);
    CHECK(deletes==1 && !upperLive && a->mParts[15].mPartState==1);
    CHECK(a->mParts[15].mPartPos.y!=mid && a->mParts[15].mPartPos.y==upper->mParts[15].mPartPos.y);
}
static void ownership() {
    // All three teardown routes still hold an entity ID after Link picks
    // up the mace. A matching ID alone must never cancel Link's carry.
    for (int route : {0,1,2}) for (unsigned held : {2u,3u}) {
        if (route==2) {
            dismember(true);
            frame();
            upper->mCountdownToDeath=5;
        } else setup();
        const int before=releases;
        gabi::store<u8>(weapon+0x430,held);
        stActor(weapon).actor_status|=0x2000;
        if (route==0) {
            a->mMode=1;
            a->mTimers[0]=5;
            a->mDisappearTimer=1;
            timeoutDrop=true;
            st_break_wait(a);
            timeoutDrop=false;
            CHECK(deletes==1 && drops==1 && saved==1);
        } else if (route==1) {
            a->mNoHitTimer=0;
            hit(1);
            gabi::store<unsigned>(0x14010,0x100000);
            damage_check(a);
            gabi::store<unsigned>(0x14010,0);
            CHECK(a->mEnemyIce.mLightShrinkTimer==1);
        } else {
            phase(true); execute(a);
            CHECK(deletes==1);
        }
        CHECK(releases-before==int(held==2));
        CHECK(bool(stActor(weapon).actor_status&0x2000)==(held==3));
    }
    setup();
    auto& mace=detached(11,5,14,-15);
    gabi::store<u8>(weapon+0x430,2);
    phase(false); execute(a);
    const auto& model=*gabi::at<Mtx34>(0x19000+0xc8);
    CHECK(a->mWeaponState==0 && releases==1 && model.m[1][3]==10);
    phase(true); execute(a); CHECK(releases==1);
    a->mPartCommand=2;
    stActor(weapon).actor_status|=0x2000;
    for (unsigned state:{3u,6u,1u}) {
        gabi::store<u8>(weapon+0x430,state);
        frame();
        CHECK(claims==1 && releases==1 && !a->mWeaponState && mace.mPartState==5);
    }
    stActor(weapon).actor_status=0;
    frame(); CHECK(claims==1); // MOVE still owns the weapon
    gabi::store<u8>(weapon+0x430,0);
    stActor(weapon).current.pos.set(90,12,13);
    frame();
    CHECK(claims==2 && mace.mPartState==1 && a->mWeaponState==2);
    CHECK(mace.mPartPos.x==90 && mace.mPartPos.y==12 && mace.mPartPos.z==13);
    frame(); CHECK(claims==2);
    phase(false); execute(a);
    CHECK(a->mWeaponState==2 && stActor(weapon).current.pos.y==mace.mPartPos.y);
    gabi::store<u8>(weapon+0x430,3);
    stActor(weapon).current.pos.set(91,83,74);
    skipPair();
    phase(true); execute(a);
    if (bad("stolen")) a->mWeaponState=10;
    REQUIRE("stolen",!a->mWeaponState && a->mMode==2 && mace.mPartState==5 && mace.mDetached);
    CHECK(stActor(weapon).current.pos.y==83 && claims==2 && releases==1);
    frame(); CHECK(a->mWeaponState==0 && claims==2 && releases==1);
}
static void interruptions() {
    dismember(true); frame(); CHECK(a->mUpperSeparate);
    upperLive=false;
    frame(); CHECK(deletes==1 && !drops && !saved && !switches && !a->mPartCommand);
    dismember(true); frame(); a->mTimers[1]=1;
    upper->mEnemyIce.mLightShrinkTimer=1;
    frame(); CHECK(!deletes && !a->mPartCommand && a->mUpperSeparate);
    upperLive=false;
    frame(); CHECK(deletes==1 && !drops && !saved && !switches);
    dismember(true);
    frame();
    upper->mCountdownToDeath=5;
    const float z=a->current.pos.z, y=a->mParts[11].mPartPos.y;
    phase(false); execute(a);
    CHECK(!mask && a->current.pos.z==z && a->mParts[11].mPartPos.y==y);
    phase(true); execute(a);
    CHECK(deletes==1 && !drops && !saved && !switches);
    for(unsigned which:{0u,1u,2u,3u,4u}) {
        setup(); auto& b=detached(1,5,300,20);
        if(which==0) mode=0;
        if(which==1) mode=2;
        if(which==2) a->mEnemyIce.mFreezeDuration=5;
        if(which==3) a->mEnemyIce.mLightShrinkTimer=1;
        if(which==4) a->mDeleteRequest=1;
        phase(false); execute(a);
        CHECK(!lines && b.mPartPos.y==300 && b.mPartVelocity.y==20);
        if(which==0) {
            // Legacy performs one whole move on the closing step.
            phase(true); execute(a);
            CHECK(b.mPartPos.y==320 && b.mPartVelocity.y==15);
        } else if(which==1) {
            // Render-only never advances simulation, even on a tick30
            // phase. Resume with a fresh physical pair and no catch-up.
            const u32 counter = a->mFrameCounter;
            phase(true); execute(a);
            CHECK(!lines && b.mPartPos.y==300 && b.mPartVelocity.y==20);
            CHECK(a->mFrameCounter==counter);
            mode=1;
            phase(false); execute(a);
            CHECK(b.mPartPos.y==310.625f && b.mPartVelocity.y==17.5f);
            phase(true); execute(a);
            CHECK(b.mPartPos.y==320 && b.mPartVelocity.y==15);
            CHECK(a->mFrameCounter==counter+1);
        }
        mode=1;
    }
    setup(); auto& b=detached(1,5,300,20);
    phase(false); execute(a);
    CHECK(b.mPartPos.y==310.625f);
    ++a->mBsPcId;
    phase(true); CHECK(!parts::current(a));
}
#include "hybrid_st_parts_cases.h"
int main(int argc,char** argv) {
    SetErrorMode(3);
    fault=argc>1?argv[1]:"";
    for(unsigned page:{0u,0x10000u,0x20000u,0x30000u,0x40000u,0x50000u,0x10180000u,0x101e0000u,0x101f0000u,
                       0x10470000u,0x104a0000u,0x104b0000u})
        CHECK(VirtualAlloc(PPC_MEM_BASE+page,65536,0x3000,4)==PPC_MEM_BASE+page);
    Cpu cpu{}; gabi::cpu=&cpu; cpu.r[1]=0x40000;
    stCalcMatrix()=gabi::at<Mtx34>(0x1000);
    gabi::at<StGameInfoView>(play)->mpPlayer.v=hero;
    stActor(hero).mProcName=0xa8;
    a=gabi::at<st_class>(body); upper=gabi::at<st_class>(child);
    for(int i=0;i<8192;i++) {
        stSinCosTable()[i].mCos=std::cos(8*i*rad);
        stSinCosTable()[i].mSin=std::sin(8*i*rad);
    }
    int js[]={15,2,1,4,9,21,24};
    for(int i=0;i<7;i++) cc_j_no.values[i]=js[i];
    l_HIO.mPatrolSpeed=6; l_HIO.mStepStartFrame1=9; l_HIO.mStepEndFrame1=21;
    l_HIO.mStepStartFrame2=44; l_HIO.mStepEndFrame2=53; l_HIO.mReassembleTime=200;
    pausedFlight(); ballistic(); skull(); lastHead(); animatedSplit(); upperLaunch(); docking();
    ownership(); interruptions(); recovered(false); recovered(true);
    headDamage();
    upperLanding();
    return hybridResults();
}
