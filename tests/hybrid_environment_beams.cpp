// Guest-layout receiver probes. The virtual narrow phase is replaced by
// an analytic intersection with a plane on the x axis.
#include "SSystem/SComponent/c_cc_s.h"
#include "d/fork_beam_server.h"
#include "d/fork_poison_query.h"
// Weather and collision units have their own bindings for this shape.
#define cM3dGCyl WeatherCylinder
#include "d/d_kankyo_rain_kazanbai_move.h"
#undef cM3dGCyl
static_assert(sizeof(WeatherCylinder)==sizeof(cM3dGCyl));
#include <unordered_map>
#include <cstdio>
#include <cstdlib>
#include <string_view>
#define CHECK(q) do {if(!(q)){std::fprintf(stderr,"beam line %d: %s\n",__LINE__,#q);std::exit(1);}}while(0)
extern "C" __declspec(dllimport) void* __stdcall VirtualAlloc(void*,size_t,unsigned long,unsigned long);
void ppc_trap(Cpu*,uint32_t){std::abort();}
extern "C" void decomp_lcall(Cpu*, u32, u32, uint64_t*) { std::abort(); }
void gmem_stack_fresh(u32 a, u32 n, u32) { __builtin_memset(PPC_MEM_BASE+a,0,n); }
static unsigned queries;
void gmem_call(Cpu* c, uint32_t addr, int, int, int) {
    switch(addr) {
    case 0x0256C8BC: c->r[3]=1; return;
    case 0x02555D0C: c->r[3]=0x57000; return;
    case 0x02516C14: {
        unsigned m=c->r[3],n=gabi::load<unsigned>(m+0x40);
        if(n<5) {
            gabi::store<unsigned>(m+0x44+n*0x18,c->r[4]);
            gabi::store<unsigned>(m+0x40,n+1);
        }
        return;
    }
    case 0x0200C79C:
        CHECK(gabi::load<unsigned>(c->r[4]+0x1c)==0x1004B258);
        c->r[3]=1;
        return;
    case 0x02015CF0: {
        // Validate the actual guest argument order, particle and capsule.
        auto* cy=gabi::at<cM3dGCyl>(c->r[4]);
        CHECK(cy->mCenter.x==20 && cy->mCenter.y==8 && cy->mCenter.z==0);
        CHECK(cy->mRadius==.5f && cy->mHeight==4.f);
        CHECK(gabi::load<float>(c->r[3]+28)==.25f);
        ++queries;
        c->r[3]=gabi::load<float>(c->r[3]+12)>=19.25f;
        return;
    }
    default: std::abort();
    }
}
static bool weatherProbe(WeatherHelpers::POISON_EFF& e, bool light, float& x,float& y,float& z) {
    using namespace RainMotion;
    const u32 slot=gabi::ea(&e), state=e.mStatus, angle=0;
    const fork60::poison::Position from{6,2,0};
    const float random=.5f, ten=10, swirl=6, five=5, up=1, half=.5f;
    auto poisonSine=[](u32){return 1.f;};
    auto poisonCosine=[](u32){return 0.f;};
    bool clearedHalf=false;
#include "poison-half.inc"
    return clearedHalf;
}
static bool curseAtCentre(WeatherHelpers::POISON_EFF& e) {
    using namespace RainMotion;
    auto* frame=at<PoisonMotionWork>(0x5a000);
    const u32 slot=gabi::ea(&e), player=0x58000, link=player,current=player,hero=player;
    auto poisonDistance=[](u32,u32){return 0.f;};
    float distance=1;
    e.mAlpha=1.f;
    e.mSize=20.f;
    frame->playerRadiusScale.value=1;
    at<PoisonPlayer>(link)->mResetFlg0=0;
#include "poison-curse.inc"
    return (at<PoisonPlayer>(link)->mResetFlg0 & PoisonCurseFlag)!=0;
}
static void weatherTick(WeatherHelpers::POISON_EFF& e, bool clearedHalf) {
    using namespace RainMotion;
    u32 slot=gabi::ea(&e);
    float verticalAlpha=1,zero=0;
#include "poison-timer.inc"
    CHECK(verticalAlpha==0);
}
unsigned wwhd_t60_steps=2,wwhd_t60_first=1,wwhd_t60_tick30=0,wwhd_t60_step_counter=100;
float wwhd_t60_dt=.5f;
static unsigned held;
extern "C" unsigned wwhd_fork_hybrid(){return 1;}
extern "C" int wwhd_t60_held(unsigned id){return id==held;}
std::unordered_map<unsigned,unsigned> tags;
void wwhd_t60_latch_set(unsigned k,unsigned v){tags[k]=v;}
int wwhd_t60_latch_pending(unsigned k,unsigned v){
    if(tags.count(k)&&tags[k]==v)return 1;
    tags.erase(k);return 0;
}
static cCcD_Obj* collider(unsigned pos,unsigned status,unsigned actor,unsigned id,short profile) {
    auto* c=gabi::at<cCcD_Obj>(pos);
    gabi::store<short>(actor+14,profile);
    gabi::store<unsigned>(actor+4,id);
    c->mStts=gabi::at<cCcD_Stts>(status);
    c->mStts->mp_actor=gabi::at<void>(actor);
    c->mStts->m_apid=id;
    return c;
}
#undef assert
#define assert(q) CHECK(q)
extern "C" { unsigned wwhd_fork_hit_stop_steps=0; }
#include "hybrid_collision_dispatch.h"
void cCcSState::CalcArea(){divide=true;}
void cCcSState::ChkCo(){}
#define ccsT60_saveArea(...) ((void)0)
#define ccsT60_restoreArea(...) ((void)0)
#define call_ptr fixtureVirtual
#include "beam-move.inc"
#undef call_ptr
struct Scene : cCcSState {
    bool ChkNoHitAtTg(cCcD_Obj* a,cCcD_Obj* b) {
        return !(a->mObjAt.mSPrm & b->mObjTg.mSPrm & 14u) ||
               !(a->mObjAt.mType & b->mObjTg.mType);
    }
};
static cCcD_Obj* shape(unsigned a,unsigned offset,short profile) {
    auto* c=collider(a+offset,a+0x380,a,a+7,profile);
    c->__vtbl=gabi::at<CcObjectVtable>(0x500);
    c->__vtbl->ClrAtHit=1;
    c->__vtbl->ClrTgHit=2;
    c->mStts->__vtbl=gabi::at<CcStatusVtable>(0x600);
    c->mObjAt.mSPrm=0;
    c->mObjTg.mSPrm=9;
    c->mObjTg.mType=0x800000;
    return c;
}
// Use the real Move, registration, rejection and acceptance paths. The
// actor callbacks supply two oblique rays crossing a receiver at X=0.
static constexpr unsigned left=0x30000,right=0x32000,receiverRoom=0x34000,link=0x20000;
static float wallX,normalY;
static bool skipClip,omitFront;
static void rayPose(unsigned actor,float vertical) {
    unsigned base=actor+fork60::beam::mirror;
    gabi::store<float>(base+0x118,-30);
    gabi::store<float>(base+0x124,wallX);
    gabi::store<float>(base+0x7c,1);
    gabi::store<float>(base+0x80,vertical);
}
static int heldProbes;
extern "C" void wwhd_fork_held_light(){++heldProbes;}
extern "C" void wwhd_fork_room_light(unsigned actor) {
    if(actor==receiverRoom) gabi::store<float>(actor+0x4a4+0x11c,normalY);
    else if(!skipClip) rayPose(actor,actor==left && !omitFront?-1.f:1.f);
}
extern "C" void wwhd_fork_link_light(unsigned,float* n){n[1]=normalY;}
extern "C" void wwhd_fork_harp_light(unsigned actor,float* n){
    n[1]=normalY;
    if(!t60::tick30()) {
        gabi::store<float>(actor+fork60::beam::harp+0x124,wallX);
        gabi::store<float>(actor+fork60::beam::harp+0x7c,1);
    }
}
static void orderedChecks(Scene* scene,std::string_view fault) {
    using namespace fork60::beam;
    held=0;
    scene->__vtbl=gabi::at<CcServerVtable>(0x700);
    scene->mObjCount=scene->mObjTgCount=scene->mObjAtCount=scene->mObjCoCount=0;
    auto* target=shape(receiverRoom,0x4a4,0x110);
    auto* shield=shape(link,0x79ec,0xa8);
    constexpr unsigned medli=0x36000;
    auto* harpCyl=shape(medli,0xaac,0x16f);
    auto* harpRay=shape(medli,harp,0x16f);
    gabi::store<float>(medli+harp+0x124,44);
    gabi::store<float>(medli+harp+0x7c,9);
    for(bool closing:{false,true}) for(bool targetFirst:{false,true})
    for(bool backFirst:{false,true}) for(int control=0;control<6;++control) {
        ++wwhd_t60_step_counter;
        wwhd_t60_tick30=closing;
        wwhd_t60_first=!closing;
        deliveries=0;
        reject=closing && control==5;
        bool blocked=control==1;
        bool backOnly=control==2;
        normalY=control==3?-1:1;
        auto destinations=[&] {
            scene->Set(target);scene->Set(shield);
            if(closing) scene->Set(harpCyl);
            else probe(*harpCyl,medli+7,[&](auto* c){scene->Set(c);});
        };
        auto source=[&](unsigned actor) {
            if(actor==left && backOnly) return;
            auto* body=shape(actor,0x4a4,0x110);
            body->mObjTg.mSPrm=0;
            auto* ray=shape(actor,mirror,0x110);
            ray->mObjAt.mSPrm=15;
            ray->mObjAt.mType=0x800000;
            ray->mObjTg.mSPrm=0;
            rayPose(actor,actor==left?-1:1);
            scene->Set(body);
            if(closing) scene->Set(ray);
            else mark(actor+mirror+1,actor+7);
        };
        wallX=blocked?10:-2;
        if(targetFirst) destinations();
        source(backFirst?right:left);
        source(backFirst?left:right);
        if(!targetFirst) destinations();
        wallX=blocked?-2:control==4?0:10;
        skipClip=fault=="early-clip";
        omitFront=fault=="last-face" && !backFirst;
        scene->Move();
        CHECK(!scene->mObjCount && !scene->mObjAtCount);
        const bool body=!blocked && !reject;
        const bool face=body && !backOnly;
        CHECK(deliveries==(closing && body?(backOnly?3u:6u):0u));
        CHECK(gabi::load<float>(medli+harp+0x124)==44);
        CHECK(gabi::load<float>(medli+harp+0x7c)==9);
        ++wwhd_t60_step_counter;
        wwhd_t60_tick30=!closing;
        wwhd_t60_first=closing;
        CHECK(lit(receiverRoom,receiverRoom+7)==face);
        CHECK(incoming(*shield,link+7)==body && reflecting(*shield,link+7)==face);
        CHECK(incoming(*harpCyl,medli+7)==body && reflecting(*harpCyl,medli+7)==face);
        ++wwhd_t60_step_counter;
        CHECK(!lit(receiverRoom,receiverRoom+7) && !reflecting(*shield,link+7));
    }
    (void)harpRay;
}
namespace dispatch {
static int native, mid;
static bool live;
static bool dScnPlyAPI_checkPoisonCollision() { return live; }
static void beforeMove(bool midpoint) {
    struct { bool midpoint; } audio{midpoint};
#include "poison-receiver.inc"
}
static struct { struct { int mCcS; } play; } game;
static auto* dScnPly_gameInfo() { return &game; }
constexpr int kT60W_Poison=64;
static bool t60_world_runs(int) { return t60::tick30(); }
static float t60_world_dt(int) { return 1.f; }
static void dScnPlyAPI_calculatePoisonCollision() { ++native; }
static void wwhd_fork_poison(unsigned) { ++mid; }
static void run(bool simulate) {
#include "poison-dispatch.inc"
}
}
int main(int argc,char** argv){
    using namespace fork60::beam;
    std::string_view fault=argc>1?argv[1]:"";
    dispatch::beforeMove(true);
    dispatch::live=true;
    dispatch::beforeMove(false);
    CHECK(heldProbes==0);
    dispatch::beforeMove(true);
    CHECK(heldProbes==1);
    dispatch::run(false);
    CHECK(!dispatch::mid && !dispatch::native);
    dispatch::run(true);
    CHECK(dispatch::mid==1 && !dispatch::native);
    wwhd_t60_tick30=1;
    dispatch::run(true);
    CHECK(dispatch::mid==1 && dispatch::native==1);
    CHECK(VirtualAlloc(PPC_MEM_BASE,0x60000,0x3000,4)==PPC_MEM_BASE);
    CHECK(VirtualAlloc(PPC_MEM_BASE+0x10040000,0x10000,0x3000,4)==PPC_MEM_BASE+0x10040000);
    Cpu cpu{};
    gabi::cpu=&cpu;
    cpu.r[1]=0x5f000;
    auto* env=gabi::at<WeatherHelpers::EnvironmentPackets>(0x57000);
    env->mpPoisonPacket=0x48000;
    env->mPoisonCount=2;
    gabi::store<float>(WeatherHelpers::PoisonVerticalOffset,3.f);
    gabi::store<float>(WeatherHelpers::PoisonMassRadius,.5f);
    gabi::store<float>(WeatherHelpers::PoisonMassHeight,4.f);
    auto* scene=gabi::at<Scene>(0x40000);
    constexpr unsigned src=0x1000,lamp=0x10000,room=0x15000,det=0x18000,player=0x20000;
    auto* tri=shape(lamp,0x4bc,0x1e);
    auto* face=shape(room,0x4a4,0x110);
    auto* sphere=shape(det,0x464,0x1d5);
    auto* cyl=shape(player,0x79ec,0xa8);
    // An active shield uses Link's ordinary body registration. It must
    // have a published, enabled ray, and a slot surviving mass admission.
    for(int disabled:{0,1}) for(int paused:{0,1}) {
        using namespace fork60::poison;
        ++wwhd_t60_step_counter;wwhd_t60_tick30=0;held=0;
        const unsigned m=gabi::ea(scene)+0x2854;
        auto* body=shape(src,0x765c,0xa8);
        auto* ray=shape(src,capsule,0xa8);
        ray->mObjAt.mSPrm=disabled?14:15;
        ray->mObjAt.mType=0x800000;
        scene->mObjCount=scene->mObjTgCount=scene->mObjAtCount=scene->mObjCoCount=0;
        scene->Set(body);
        publish(src,src+7);
        sample(scene,[](auto*,auto*){return false;});
        CHECK(poisonRays.ready(gabi::ea(scene))==!disabled);
        gabi::store<unsigned>(m+0x40,1);
        gabi::store<unsigned>(m+0x44,src+capsule);
        if(!paused) wwhd_fork_poison(gabi::ea(scene));
        ++wwhd_t60_step_counter;wwhd_t60_tick30=1;
        CHECK(wwhd_fork_poison_ready(0x48000)==(!paused && !disabled));
        CHECK(!wwhd_fork_poison_ready(0x48000));
    }
    for(int profile:{0x110,0x16f,0xa8}) for(int reversed:{0,1}) for(int control=0;control<=7;control++){
        ++wwhd_t60_step_counter;wwhd_t60_tick30=0;wwhd_t60_first=1;
        held=profile==0xa8?src+7:0;
        unsigned offset=held?capsule:profile==0x110?mirror:harp;
        auto* anchor=shape(src,held?0x79ec:profile==0x110?0x4a4:0xaac,profile);
        auto* ray=shape(src,offset,profile);
        ray->mObjAt.mSPrm=profile==0x110?15:14;
        ray->mObjAt.mType=control==3?2:0x800000;
        gabi::store<unsigned>(src+offset+0x50,control==7 && fault!="poison-disabled"?8:0);
        ray->mObjAt.mRPrm=1;
        gabi::store<float>(src+offset+0x7c,1.f);
        gabi::store<float>(src+offset+0x118,0.f);
        gabi::store<float>(src+offset+0x134,.25f);
        gabi::store<float>(src+offset+0x124,control==1?19.f:20.f);
        gabi::store<float>(room+0x4a4+0x118,control==4?1.f:-1.f);
        const bool stale = argc>1 && argv[1][0]=='s' && held;
        if(control!=2 || stale)mark(src+offset+1,src+7);
        if(argc>1 && argv[1][0]=='w' && held)gabi::store<float>(src+offset+0x124,100.f);
        if(control==5)gabi::store<unsigned>(src+4,src+8);
        scene->mObjCount=scene->mObjTgCount=scene->mObjAtCount=scene->mObjCoCount=0;
        auto add=[&]{
            if(control==6)return;
            if(profile==0x110)scene->Set(anchor);
            else probe(*anchor,src+7,[&](auto* c){scene->Set(c);});
        };
        if(!reversed)add();
        for(auto* target:{tri,face,sphere,cyl})scene->Set(target);
        if(reversed)add();
        sample(scene,[](auto* a,auto*){return gabi::load<float>(gabi::ea(a)+0x118)<=20.f &&
            gabi::load<float>(gabi::ea(a)+0x124)>=20.f;});
        CHECK(!scene->mObjAtCount && ray->mObjAt.mRPrm==1 && !tri->mObjTg.mRPrm);
        // Real particle layout, world-space center and the clipped end point.
        auto* p=gabi::at<WeatherHelpers::dKankyo_poison_Packet>(0x48000);
        p->mBasePos.x=12.f; p->mBasePos.y=7.f;
        auto& e=p->mEff[0];
        e.mPos.x=8.f; e.mPos.y=4.f; e.mStatus=1; e.mWaitTimer=0;
        p->mEff[1].mStatus=2; p->mEff[1].mWaitTimer=23;
        const bool clear=profile!=0x110 && (control==0||control==4);
        CHECK(!poisonRays.ready(gabi::ea(scene)+4));
        auto previous=poisonRays;
        const unsigned m=gabi::ea(scene)+0x2854;
        gabi::store<unsigned>(m+0x40,0);
        if(fault=="poison-stale") ++poisonRays.stamp;
        queries=0;
        fork60::poison::wwhd_fork_poison(gabi::ea(scene));
        CHECK(!fork60::poison::wwhd_fork_poison_ready(0x48000));
        ++wwhd_t60_step_counter;wwhd_t60_tick30=1;wwhd_t60_first=0;
        CHECK(!fork60::poison::wwhd_fork_poison_ready(0x48030));
        bool ready=fork60::poison::wwhd_fork_poison_ready(0x48000);
        CHECK(ready==(clear || (profile!=0x110 && control==1)));
        CHECK(!fork60::poison::wwhd_fork_poison_ready(0x48000));
        if(ready) {
            using namespace fork60::poison;
            float x=10,y=6,z=0;
            bool crossed=weatherProbe(e,ready,x,y,z);
            CHECK(crossed==clear && queries==1);
            CHECK(x==(clear?11:10) && y==(clear?8.5f:6) && z==0);
            CHECK(curseAtCentre(e)==!clear);
            if(crossed) {
                CHECK(e.mWaitTimer==60 && e.mStatus==2 && e.mPos.y==y);
                CHECK(!weatherProbe(e,true,x,y,z) && queries==1);
                weatherTick(e,fault!="poison-early");
                CHECK(e.mWaitTimer==60);
                weatherTick(e,false);
                CHECK(e.mWaitTimer==59);
            }
        }
        CHECK(p->mEff[1].mWaitTimer==23);
        wwhd_t60_tick30=0;
        CHECK(!previous.ready(gabi::ea(scene)));
        wwhd_t60_tick30=1;
        bool hit=control==0||control==4||control==7;
        CHECK(lit(lamp,lamp+7)==hit && lit(det,det+7)==hit);
        CHECK(lit(room,room+7)==(control==0||control==7));
        CHECK(stamped(player+0x79ed,player+7,1)==hit);
        CHECK(!lit(lamp,lamp+8));
    }
    // The manager keeps its five slots and the last eligible intersection.
    // Both a live Link and a temporarily published Link use this path.
    for(int slot=0;slot<=5;++slot) for(bool blocked:{false,true}) {
        using namespace fork60::poison;
        wwhd_t60_tick30=0;
        const unsigned a=src+capsule, other=0x1a000, m=gabi::ea(scene)+0x2854;
        gabi::store<unsigned>(a,15);
        gabi::store<unsigned>(a+0x50,0);
        gabi::store<unsigned>(a+0x10,0x800000);
        gabi::store<float>(a+0x134,.25f);
        gabi::store<float>(a+0x124,20.f);
        gabi::store<unsigned>(other,1);
        gabi::store<unsigned>(other+0x114,0x1004B258);
        poisonRays.begin(gabi::ea(scene));
        poisonRays.add(a,false);
        gabi::store<unsigned>(m+0x40,5);
        for(int i=0;i<5;++i)
            gabi::store<unsigned>(m+0x44+i*0x18,i==slot?a:((i<slot||blocked)?other:0));
        wwhd_fork_poison(gabi::ea(scene));
        ++wwhd_t60_step_counter; wwhd_t60_tick30=1;
        bool ready=wwhd_fork_poison_ready(0x48000);
        CHECK(ready==(slot!=5));
        if(ready) CHECK(wwhd_fork_poison_cross(8,4,0)==(!blocked||slot==4));
    }
    for(float d:{-4.f,0.f,4.f}) for(float origin:{6.f,8.f,10.f}) {
        float x=origin+d,y=4,z=0;
        bool ok=fork60::poison::advance({origin,4,0},x,y,z,0,4,0,
            [](float x,float,float){return x==8;});
        CHECK(ok==(origin+.5f*d==8) && y==(ok?6:4));
    }
    orderedChecks(scene,argc>1?argv[1]:"");
    std::puts("Hybrid environment beams: both orders, moving wall, competing reflections and stale hits passed");
}
