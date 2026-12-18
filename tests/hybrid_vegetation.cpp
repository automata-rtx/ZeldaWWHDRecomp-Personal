// Real guest layouts in synthetic memory. Compile the packet, hit and cut
// paths against controlled overlap, item-table and effect services.
#include "d/d_cc_s.h"
#include "d/d_grass.h"
#include "d/d_cc_mass_s.h"
#include "d/fork_mass_blade.h"
#include "d/fork_mass_plants.h"
#include "d/fork_contact_server.h"
#include "d/fork_grass.h"
#include "pickup.inc"
#include <cstring>
#include <cassert>
#include <cstdio>
#include <unordered_map>
extern "C" __declspec(dllimport) void* __stdcall VirtualAlloc(void*, size_t, unsigned long, unsigned long);
void ppc_trap(Cpu*, uint32_t) { std::abort(); }
unsigned mode = 1;
extern "C" unsigned wwhd_fork_hybrid() { return mode; }
extern "C" int wwhd_t60_held(unsigned) { return 0; }
extern "C" { unsigned wwhd_fork_hit_stop_steps=0; }
unsigned wwhd_t60_steps=2, wwhd_t60_first=1, wwhd_t60_tick30=0, wwhd_t60_step_counter=12;
float wwhd_t60_dt=.5f;
#include "hybrid_plant_draw.h"
static std::unordered_map<unsigned,unsigned> tags;
void wwhd_t60_latch_set(unsigned k,unsigned t) { tags[k]=t; }
int wwhd_t60_latch_pending(unsigned k,unsigned t) { return tags.count(k) && tags[k]==t; }
namespace gabi {
static u32 scratch = 0x10000;
template<class T> struct FixtureLocal {
    u32 a = scratch;
    FixtureLocal() { scratch += (sizeof(T)+15)&~15u; }
    ~FixtureLocal() { scratch = a; }
    T* get() { return at<T>(a); }
    T* operator->() { return get(); }
};
}
using namespace GrassHD;
constexpr u32 packet=0x20000, playAddr=0x1000, attacker=0x9000, obj=0xa000;
int polls, particles, randoms, drops, sounds, pushes, recoveries, queries;
float bladeX;
unsigned mask;
namespace GrassHD::FixtureData {
enum : unsigned { zero=0x8100, one, monotone=0x8110, stageHyrule, windScale=0x8120,
 maxWind=0x8130, counterTimer=0x8140, sincosTable=0x8150, stayRoomNo=0x8160,
 cutSoundFlag=0x8170, bendRadius=0x8180, massHeight=0x8190, hitAssertFile, hitAssertCondition,
 angleGuard=0x81a0, cutAngle, cutParticleLift=0x81b0, roomControl, emptyString, safeStringVtable,
 matrixStack=0x8200, clipper=0x8300, originalFar=0x8600, farScale=0x8610, clipRadius=0x8620,
 viewMatrix=0x8700, opaqueDrawBuffer=0x8800, baseAnimationCount=0x8810 };
}
namespace GrassHD::FixtureSDK {
u32 dComIfGp_get() { return playAddr; }
void HitInfo_construct(HitInfo* h) { h->mpAtHitObj=0; }
u32 dCcMassS_Mng__Chk(u32, u32 p, be<u32>* actor, HitInfo* h) {
    ++polls;
    float x = at<Vector>(p)->x;
    // Horizontal swing at floor height. Pending blades start above it.
    if ((bladeX-x)*(bladeX-x)>1 || std::fabs(float(at<Vector>(p)->y))>1) return 0;
    *actor=(mask & 2) ? attacker+0x400 : attacker;
    at<dCcMassS_HitInf>(gabi::ea(h))->mpCoObj=at<MassCollisionObj>(obj+0x400);
    h->mpAtHitObj=obj;
    return mask;
}
void dGrass_data_c__WorkAt(u32 data,u32 actor,u32 flags,int room,HitInfo* h) {
    assert(actor==attacker);
    at<dGrass_data_c>(data)->WorkAt(actor,flags,room,gabi::ea(h));
}
void dGrass_data_c__WorkAt_NoCutAnim(...) { randoms+=2; }
void dGrass_data_c__WorkCo(u32,u32 actor,u32,int) { assert(actor==attacker+0x400); ++pushes; }
void dGrass_data_c__hitCheck(u32 data,int room) { at<dGrass_data_c>(data)->hitCheck(room); }
void JUTAssertion__getSDevice(...) { assert(false); }
void csXyz__csXyz(...) {}
int dComIfGp_getReverb(int) { return 0; }
void mDoAud_seStart(...) { ++sounds; }
void ParticleControl_setSimple(...) { ++particles; }
int ParticleControl_getEmitter(...) { return 0; }
void Emitter_setColor(...) {}
void setBatta(...) { ++randoms; }
void fopAcM_createItemFromTable(u32,int table,...) { assert(table==7); ++drops; }
int cLib_addCalcAngleS(...) { assert(t60::dt()==1); ++recoveries; return 1; }
int cLib_chaseAngleS(...) { return 0; }
void cM3dGCyl__SetR(...) {}
void cM3dGCyl__SetH(...) {}
float dKyw_get_wind_pow() { return 0; }
int fopOvlpM_IsPeek() { return 0; }
float checkGroundY(u32) { ++queries; return 0; }
float cM_rndF(float) { return 0; }
void dGrass_room_c__newData(u32 room,u32 data) { at<dGrass_room_c>(room)->newData(data); }
void mDoMtx_YrotS(...) {}
void mDoMtx_XrotM(...) {}
void mDoMtx_YrotM(...) {}
void PSMTXCopy(...) {}
void PSMTXTrans(...) {}
void J3DUClipper__calcViewFrustum(...) {}
int J3DUClipper__clip(...) { return plantDraw::offscreen; }
void J3DDrawBuffer__entryImm(...) {}
void buildShaders(...) {}
}
void grass60_recover_between(u32,u32) {}
void grass60_restore_all(u32,u32) {}
void grass_StringValidate(String*) {}
bool grass60_between() { return !t60::tick30(); }
float grass60_progress() { return .5f; }
float grass60_wind_time(u32,u32,float) { return 0; }
#define SDK FixtureSDK
#define Data FixtureData
#define Local FixtureLocal
#define PORT_CHEAPIB_SITE(...)
#include "grass.inc"
#undef PORT_CHEAPIB_SITE
#undef Local
#undef Data
#undef SDK

// The real mass loop chooses contact owners, displacement and camera
// callbacks. Provide two separate virtual shapes and controlled overlap.
namespace gabi {
template<class R, class T, class... Args>
R fixtureCall(u32,T* obj,Args...) {
    if constexpr (std::is_void_v<R>) std::abort();
    else return reinterpret_cast<R>(obj);
}
}
constexpr float l_zero=0,l_one=1,l_cameraHeightMargin=20,l_zeroTolerance=3.814697265625e-06f;
static int cameraChecks, corrections, bodyChecks;
s32 dCcS::GetRank(u32) { std::abort(); } // one submitted body
static MassObjectVtable* objectVtable(u32) { return at<MassObjectVtable>(0x18000); }
static MassShape* shape(MassCollisionObj*) { std::abort(); }
void massDivideCtor(MassDivideInfo*) {}
void massDivideDtor(MassDivideInfo*,s32) {}
void massAssert(const char*,u32,const char*) { std::abort(); }
void massSetCenter(MassCylinder*,cXyz*) {}
void massCalcCylinderAab(MassCylAttr*) {}
void massCalcDivideOverArea(dCcMassS_MngNative*,MassDivideInfo*,MassCylAttr*) {}
s32 massDivideChk(MassDivideInfo*,MassDivideInfo*) { return 1; }
s32 massCrossAtTg(MassCylAttr*,MassShape* s,cXyz*) { return gabi::load<float>(gabi::ea(s)+0x11c)==2; }
s32 massCrossCo(MassCylAttr*,MassShape*,be<f32>* len) { ++bodyChecks; *len=2; return 1; }
s32 massCrossCapsule(MassCylAttr*,MassCpsAttr*,be<f32>*) { ++cameraChecks; return 0; }
f32 massSquareDistance(cXyz*,cXyz*) { std::abort(); }
void massVecSubtract(cXyz* a,cXyz* b,cXyz* v) { v->x=a->x-b->x; v->z=a->z-b->z; }
f32 massVecMag(cXyz* v) { return std::sqrt(v->x*v->x+v->z*v->z); }
void massVecScale(cXyz* a,cXyz* b,f32 k) { b->x=a->x*k; b->z=a->z*k; }
void massPlusCcMove(MassStatus* status,float x,float y,float z) {
    assert(!y && !z);
    ++corrections;
    status->m_cc_move.x=status->m_cc_move.x+x;
}
#define call_ptr fixtureCall
#define Local FixtureLocal
#include "mass.inc"
#undef Local
#undef call_ptr

void sample(int phase, float x, unsigned result) {
    ++wwhd_t60_step_counter;
    wwhd_t60_first = phase == 1;
    wwhd_t60_tick30 = phase == 2;
    bladeX=x; mask=result;
    at<dGrass_packet_c>(packet)->calc();
    assert(t60::dt()==.5f && gabi::scratch==0x10000);
}
void arc() {
    const unsigned link=0x1000, base=link+0x7b1c;
    gabi::store<short>(link+0xe,0xa8);
    auto* manager=at<dCcMassS_MngNative>(0x11000);
    auto* edge=at<MassCollisionObj>(base+0x138);
    manager->mMassObjs[0].mpObj=edge;
    manager->mMassObjCount=2;
    manager->mResultCamBit=1;
    manager->mFlag=massFlag::CAMERA_ENABLED;
    auto* body=at<MassCollisionObj>(0x13000);
    body->mCoSPrm=1;
    body->mStts=at<MassStatus>(0x13400);
    body->mStts->mp_actor=at<fopAc_ac_c>(0x14000);
    body->mStts->mp_actor->current.pos.x=5;
    manager->mMassObjs[1].mpObj=body;
    edge->mAtSPrm=1;
    edge->mStts=at<MassStatus>(0x12000);
    edge->mStts->mp_actor=at<fopAc_ac_c>(link);
    auto& sweep=fork60::mass::sweep;
    const unsigned start=gabi::ea(edge)+0x118;
    // Tip y goes 0 -> 2 -> 0. The half chord crosses y=1 at its
    // middle, the stock chord never reaches the target.
    for (bool restart : {false,true}) {
        bodyChecks=corrections=cameraChecks=0;
        body->mStts->m_cc_move.x=0;
        auto* owner=at<gptr<fopAc_ac_c>>(0x16000);
        auto* hit=at<dCcMassS_HitInf>(0x16010);
        auto* pos=at<cXyz>(0x16030);
        wwhd_t60_tick30=0;
        assert(fork60::mass::physicalPlant(1,1) && !fork60::mass::physicalPlant(19,1));
        ++wwhd_t60_step_counter;
        fork60::blade::mark(base,false,false);
        gabi::store<float>(base+0x128,2);
        sweep.prepare(manager);
        manager->mChkFlags=fork60::plants::flags();
        assert(!manager->Chk(pos,owner,hit) && !bodyChecks && !corrections && !cameraChecks);
        assert(!body->mStts->m_cc_move.x);
        gabi::store<short>(0x14000+14,0xa8);
        assert(!manager->Chk(pos,owner,hit) && bodyChecks==1 && !corrections && !cameraChecks);
        assert(!hit->mpCoObj && !owner->get()); // No displacement reader.
        bodyChecks=0;
        wwhd_t60_tick30=1;
        assert(fork60::mass::physicalPlant(19,1) && !fork60::mass::physicalPlant(1,1));
        ++wwhd_t60_step_counter;
        fork60::blade::mark(base,restart,false);
        sweep.prepare(manager);
        assert(bool(sweep.segment[0])==!restart);
        manager->mChkFlags=fork60::plants::flags();
        assert(manager->Chk(pos,owner,hit)==(restart ? 2u : 3u));
        assert(hit->mpAtObj.get()==(restart ? nullptr : edge) && hit->mpCoObj.get()==body);
        assert(bodyChecks==1 && corrections==1 && cameraChecks==1 && body->mStts->m_cc_move.x==2);
        gabi::store<short>(0x14000+14,0);
        assert(!edge->mStts->m_cc_move.x && owner->get()==body->mStts->mp_actor.get());
        if (!restart) assert(sweep.cross(sweep.segment[0],[&]{ return gabi::load<float>(start+4)*.5f==1; }));
        assert(gabi::load<float>(start+4)==0);
    }
}
// Feed the actual mass query into the displacement server. A two-unit
// penetration must reach both the packet and the actor, exactly once.
void trunk() {
    namespace co = fork60::contact;
    auto* scene=at<dCcS>(0x60000);
    auto* manager=at<dCcMassS_MngNative>(0x11000);
    auto* c=at<dCcD_Cyl>(0x13000);
    auto* st=at<dCcD_Stts>(0x13400);
    auto* owner=at<gptr<fopAc_ac_c>>(0x16000);
    auto* hit=at<dCcMassS_HitInf>(0x16010);
    auto* pos=at<cXyz>(0x16030);
    const unsigned char ranks[11][11]{};
    manager->mMassObjCount=1;
    manager->mMassObjs[0].mpObj=at<MassCollisionObj>(0x13000);
    manager->mChkFlags=1;
    c->mCyl.mRadius=25; c->mCyl.mHeight=60;
    for (auto kind : {co::Link,co::Moblin,co::Bokoblin}) for (bool live : {true,false}) {
        wwhd_t60_step_counter+=4; wwhd_t60_tick30=0; wwhd_t60_first=1;
        st->m_cc_move.set(0,0,0);
        st->m_weight=kind==co::Link ? 120 : 200;
        st->m_apid=11; gabi::store<unsigned>(0x14004,11);
        gabi::store<short>(0x1400e,kind==co::Link ? 0xa8 : kind==co::Moblin ? 0xbc : 0xbd);
        c->mObjCo.mSPrm=kind==co::Link ? 0x73 : 0x75;
        scene->mObjCount=1; scene->mpObj[0]=c;
        scene->mObjCoCount=kind==co::Bokoblin ? 0 : 1; scene->mpObjCo[0]=c;
        co::extra(0x13400,0,0);
        co::body(kind,c,st,&c->mCyl.mCenter,live);
        co::solve(scene,ranks);
        fork60::mass::sweep.prepare(manager);
        assert(manager->Chk(pos,owner,hit)==(live ? 2u : 0u));
        assert(!st->m_cc_move.x);
        if (live) assert(hit->mCoHitLen==2 && gabi::ea(hit->mpCoObj.get())==0x13000 && owner->get()==st->mp_actor.get());
        assert(!manager->Chk(pos,owner,hit)); // duplicate root
        ++wwhd_t60_step_counter; wwhd_t60_tick30=1;
        float whole[3]{};
        assert(co::extra(0x13400,0,0,whole).x==float(live) && whole[0]==float(live));
        co::close();
        ++wwhd_t60_step_counter; wwhd_t60_tick30=0;
        assert(co::extra(0x13400,0,0).x==float(live));
    }
}
void server() {
    auto collider=[](unsigned actor,unsigned offset,short profile) {
        auto* c=at<cCcD_Obj>(actor+offset);
        auto* st=at<cCcD_Stts>(actor+0x80);
        c->mStts=st;
        st->mp_actor=at<fopAc_ac_c>(actor);
        st->m_apid=actor+1;
        gabi::store<unsigned>(actor+4,actor+1);
        gabi::store<short>(actor+14,profile);
        return c;
    };
    using namespace fork60::pickup;
    const unsigned item=0xb0000, link=0xc0000;
    auto* drop=collider(item,0x614,0xff);
    auto* body=collider(link,0x120,0xa8);
    auto* enemy=collider(0xd0000,0x120,0xbc);
    auto* sword=collider(link,0x7b1c,0xa8);
    ++wwhd_t60_step_counter;
    wwhd_t60_tick30=0;
    fork60::blade::mark(link+0x7b1c,false,false);
    fork60::blade::Sweep sweep(sword);
    assert(!allowCo(drop,body) && !sweep.allow(drop));
    mark(item,item+1);
    assert(allowCo(drop,body) && allowCo(body,drop) && !allowCo(enemy,drop));
    assert(sweep.allow(drop) && allowTg(sword,drop,sweep.middle,false) &&
           !allowTg(sword,drop,false,false));
    gabi::store<unsigned>(item+4,item+2);
    assert(!allowCo(body,drop) && !sweep.allow(drop));
    wwhd_t60_tick30=1;
    assert(allowCo(enemy,drop) && !allowTg(sword,drop,false,false));
    gabi::store<unsigned>(item+4,item+1);
    assert(allowTg(sword,drop,false,false));
}
int main() {
    assert(VirtualAlloc(PPC_MEM_BASE,0x100000,0x3000,4)==PPC_MEM_BASE);
    at<Play>(playAddr)->mpGrassPacket=packet;
    for (unsigned delta : {0u,0x400u}) {
        auto* c=at<MassCollisionObj>(obj+delta);
        c->mStts=at<MassStatus>(obj+delta+0x100);
        c->mStts->mp_actor=at<fopAc_ac_c>(attacker+delta);
    }
    auto* p=at<dGrass_packet_c>(packet);
    for (int i=8;i<104;i++) assert(p->newAnm()==i);
    assert(p->newAnm()==-1);
    auto& g=p->mGrassData[0];
    p->mGrassRoom[0].mpData=gabi::ea(&g);
    g.mItemIdx=7;
    for (int phase : {1,2}) for (bool miss : {false,true}) {
        g.mAnimIdx=0;
        polls=particles=drops=sounds=randoms=0;
        for (int i=1;i<=4;++i) {
            sample(2-i%2, (i-phase)*4.f + (miss ? 1.125f : .875f), 1);
            const bool cut=!miss && i>=phase;
            assert((g.mAnimIdx<0)==cut && drops==cut && particles==cut && sounds==cut && randoms==cut);
            assert(polls==(cut ? phase : i));
        }
    }
    g.mAnimIdx=0;
    pushes=randoms=0;
    at<CollisionObject>(obj)->mAtType=0x4000;
    sample(1,0,3); sample(2,0,3);
    assert(pushes==1 && randoms==2 && g.mAnimIdx==0);
    at<CollisionObject>(obj)->mAtType=2;
    at<GrassHD::Actor>(attacker)->mProcName=0x1c5;
    sample(1,0,3); sample(2,0,3);
    assert(g.mAnimIdx==0 && !drops);
    at<GrassHD::Actor>(attacker)->mProcName=0xa8;
    sample(1,0,2); sample(2,0,1);
    assert(g.mAnimIdx==-1 && drops==1);
    for (int phase : {1,2}) {
        g.mAnimIdx=8;
        sample(phase,0,2);
        recoveries=0;
        sample(3-phase,4,0);
        assert(!recoveries);
        sample(phase,4,0);
        assert(recoveries==1);
        sample(3-phase,4,0);
        assert(recoveries==1);
    }
    g.mAnimIdx=0;
    mode=0;
    polls=0;
    sample(1,0,1); sample(2,4,1);
    assert(polls==1 && g.mAnimIdx==0);
    mode=1;
    arc();
    trunk();
    server();
    at<CollisionObject>(obj)->mAtType=2;
    plantDraw::check("grass-draw",31,30,[p](int count) {
        std::memset(static_cast<void*>(p),0,sizeof(*p));
        mode=1;
        queries=drops=0;
        for (int i=0;i<count;++i) {
            gabi::FixtureLocal<Vector> pos;
            pos->x=i*8.f; pos->y=32; pos->z=0;
            p->setData(gabi::ea(&p->mGrassData[i]),i,pos.a,0,7);
        }
    },[](int phase,float x) { sample(phase,x,1); },[p] { p->update(); },[p](int index) {
        int grounded=0;
        for (auto& data : p->mGrassData) grounded += data.mState==2;
        auto& target=p->mGrassData[index];
        return plantDraw::State{queries,grounded,drops,target.mAnimIdx<0,target.mPos.y};
    });
    return hybridResults();
}
