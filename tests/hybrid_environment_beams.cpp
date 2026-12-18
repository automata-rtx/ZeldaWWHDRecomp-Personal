// Guest-layout receiver probes. The virtual narrow phase is replaced by
// an analytic intersection with a plane on the x axis.
#include "SSystem/SComponent/c_cc_s.h"
#include "d/fork_beam_server.h"
#include <unordered_map>
#include <cstdio>
#include <cstdlib>
#include <string_view>
#define CHECK(q) do {if(!(q)){std::fprintf(stderr,"beam line %d: %s\n",__LINE__,#q);std::exit(1);}}while(0)
extern "C" __declspec(dllimport) void* __stdcall VirtualAlloc(void*,size_t,unsigned long,unsigned long);
void ppc_trap(Cpu*,uint32_t){std::abort();}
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
extern "C" void wwhd_fork_held_light(){}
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
int main(int argc,char** argv){
    using namespace fork60::beam;
    CHECK(VirtualAlloc(PPC_MEM_BASE,0x60000,0x3000,4)==PPC_MEM_BASE);
    auto* scene=gabi::at<Scene>(0x40000);
    constexpr unsigned src=0x1000,lamp=0x10000,room=0x15000,det=0x18000,player=0x20000;
    auto* tri=shape(lamp,0x4bc,0x1e);
    auto* face=shape(room,0x4a4,0x110);
    auto* sphere=shape(det,0x464,0x1d5);
    auto* cyl=shape(player,0x79ec,0xa8);
    for(int profile:{0x110,0x16f,0xa8}) for(int reversed:{0,1}) for(int control=0;control<=6;control++){
        ++wwhd_t60_step_counter;wwhd_t60_tick30=0;wwhd_t60_first=1;
        held=profile==0xa8?src+7:0;
        unsigned offset=held?capsule:profile==0x110?mirror:harp;
        auto* anchor=shape(src,held?0x79ec:profile==0x110?0x4a4:0xaac,profile);
        auto* ray=shape(src,offset,profile);
        ray->mObjAt.mSPrm=profile==0x110?15:14;
        ray->mObjAt.mType=control==3?2:0x800000;
        ray->mObjAt.mRPrm=1;
        gabi::store<float>(src+offset+0x7c,1.f);
        gabi::store<float>(src+offset+0x118,0.f);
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
        ++wwhd_t60_step_counter;wwhd_t60_tick30=1;wwhd_t60_first=0;
        bool hit=control==0||control==4;
        CHECK(lit(lamp,lamp+7)==hit && lit(det,det+7)==hit);
        CHECK(lit(room,room+7)==(control==0));
        CHECK(stamped(player+0x79ed,player+7,1)==hit);
        CHECK(!lit(lamp,lamp+8));
    }
    orderedChecks(scene,argc>1?argv[1]:"");
    std::puts("Hybrid environment beams: both orders, moving wall, competing reflections and stale hits passed");
}
