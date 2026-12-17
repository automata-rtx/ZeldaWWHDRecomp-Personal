// Real flower packet, hit, cut, recovery and draw-update functions. The mass
// service samples a moving unit sphere against a stationary unit cylinder.
#include "d/fork_flower.h"
#include "d/d_grass_t60.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#undef assert
#define assert(expr) do { if (!(expr)) { std::fprintf(stderr,"Failed line %d %s\n",__LINE__,#expr); std::exit(1); } } while (0)
extern "C" __declspec(dllimport) void* __stdcall VirtualAlloc(void*, size_t, unsigned long, unsigned long);
void ppc_trap(Cpu*, uint32_t) { std::abort(); }
unsigned mode = 1;
extern "C" unsigned wwhd_fork_hybrid() { return mode; }
unsigned wwhd_t60_steps=2, wwhd_t60_first=1, wwhd_t60_tick30=0, wwhd_t60_step_counter=10;
float wwhd_t60_dt=.5f;
#include "hybrid_plant_draw.h"
using namespace gabi;
constexpr u32 play=0x1000, packet=0x20000, linkAddr=0x120000, body=0x121000, obj=0x122000;
static u32 scratch=0x130000;
template<class T> struct Scratch {
    u32 a=scratch;
    Scratch() { scratch += (sizeof(T)+15)&~15u; }
    ~Scratch() { scratch=a; }
    T* get() { return at<T>(a); }
    T* operator->() { return get(); }
    T& operator*() { return *get(); }
};
static int drops, sounds, polls, recoveries, timers;
static bool emit;
static f32 flowerZero, collisionDistanceSquared=4, cutDistance=2, particleRise=1,
           pinkParticleScale=1, collisionHeight=1, textureEpsilon=.001f;
static u32 flowerSafeStringVtable;
static unsigned effects[65536];
static u32 mask, particleAnglesReady, swayCounter=20, flowerDrawList;
static u8 cutSoundFlag;
static s8 flowerCurrentRoom;
static f32 particleOne=1, swayScale=0, collisionRadius=1, groundRaise=3, cullRadius=1;
static f32 bladeX, bladeZ;
static char flowerFrustum;
static csXyz flowerParticleAngles;
static Mtx34 flowerMatrixStack, flowerViewMatrix;
#define flowerCosineTable (*at<flower::CosineTable>(0x160000))
void flowerHitConstruct(void* p) { std::memset(p,0,sizeof(flower::HitInf)); }
u32 flowerCheckMass(void* ptr,void* pos,void* out,void* info) {
    auto& mass=*static_cast<flower::MassManager*>(ptr);
    assert(mass.mAttribute==11 && mass.mEnabled==2);
    ++polls;
    auto& hit=*static_cast<flower::HitInf*>(info);
    auto& center=*static_cast<cXyz*>(pos);
    const float dx=bladeX-center.x, dz=bladeZ-center.z;
    auto& actor=*static_cast<be<u32>*>(out);
    actor=0;
    if (dx*dx+dz*dz>4 || std::fabs(float(center.y))>1) return 0;
    if (mask&1) { hit.mpAtObject=at<dCcD_GObjInf>(obj); actor=linkAddr; }
    if (mask&2) { hit.mpCoObject=at<dCcD_GObjInf>(obj+0x400); actor=body; }
    return mask;
}
f32 flowerVectorSquareMagnitude(cXyz* v) {
    return v->x*v->x + v->z*v->z;
}
f32 flowerSquareRoot(float s) { return std::sqrt(s); }
void* flowerDCcD_GetGObjInf(void* p) { return p; }
void flowerEmitterSetColor(void*,void*) {}
void flowerMassSetRadius(void*,f32 r) { assert(r==1); }
void flowerMassSetHeight(void*,f32 h) { assert(h==3); }
void flowerCsXyz_csXyz(void*,u32,u32,u32) {}
void flowerApplyTexture(void*,Scratch<flower::EmitterColor>&,f32) {}
void* flowerDPa_control_c_set(void*,u32,u32 id,void*,void*,u32,u32,u32,s32,void*,void*,u32) {
    ++effects[id]; return emit ? at<void>(0x150000) : nullptr;
}
void* flowerDPa_control_c_set(void*,u32,u32 id,void*,u32,u32,u32,u32,s32,void*,void*,u32) {
    ++effects[id]; return emit ? at<void>(0x150000) : nullptr;
}
void flowerFopAcM_createItemFromTable(void*,s32 table,s32,s32,u32,u32,u32,u32) {
    assert(table==7); ++drops;
}
s32 flowerDComIfGp_getReverb(s32) { return 0; }
void flowerStartSound(u32 id,void*,u32,s32) { assert(id==0x282C); ++sounds; }
void flower_assert(void*,u32,void*) { std::abort(); }
s32 flowerCLib_addCalcAngleS(void*,s32,s32,s32,s32) { assert(t60::dt()==1); ++recoveries; return 1; }
s32 flowerCLib_chaseAngleS(void*,s32,s32) { return 0; }
s32 flowerAtan2(f32 x,f32 z) { return int(std::atan2(x,z)*10000); }
void flowerCXyzSubtract(void*,void*,void*) {}
void flowerCMtx_YrotS(void*,s32) {}
void flowerCMtx_YrotM(void*,s32) {}
void flowerCMtx_XrotM(void*,s32) {}
void flowerMatrixCopy(void*,void*) {}
void flowerCLib_calcTimer(void* p) { auto& t=*static_cast<u8*>(p); if(t) --t; ++timers; }
s32 flowerFrustumCheck(void*,void*,void*,f32) { return plantDraw::offscreen; }
void flowerDrawListEntry(void*,void*,u32) {}
void dFlower_packet_c::prepareGraphics() {}
static int queries;
static f32 normalAnimationRange=8;
f32 checkGroundY(void*) { ++queries; return 0; }
s32 flowerFopOvlpM_IsPeek() { return 0; }
f32 flowerCM_rndF(f32) { return 0; }
#define PORT_CHEAPIB_SITE(...)
#define flowerRoomColors (*at<flower::RoomColors>(0x140000))
#define Local Scratch
#define dComIfGp_get() at<u8>(::play)
#undef guest_str
#define guest_str(x) 0u
template<class R, class... Args> R unexpectedTextureLoad(Args...) { std::abort(); }
#define call_ptr unexpectedTextureLoad
#include "flower.inc"
#undef call_ptr
#undef Local
#undef dComIfGp_get

static auto* p=at<dFlower_packet_c>(packet);
static auto* blade=at<dCcD_GObjInf>(obj);
static void sample(int phase,float x,u32 flags=1,float z=0) {
    ++wwhd_t60_step_counter;
    wwhd_t60_first=phase==1;
    wwhd_t60_tick30=phase==2;
    bladeX=x; bladeZ=z; mask=flags;
    p->calc();
    assert(t60::dt()==.5f && scratch==0x130000);
}
extern "C" __declspec(dllimport) unsigned __stdcall SetErrorMode(unsigned);
int main() {
    SetErrorMode(3);
    assert(VirtualAlloc(PPC_MEM_BASE,0x200000,0x3000,4)==PPC_MEM_BASE);
    assert(VirtualAlloc(PPC_MEM_BASE+0x101f0000,0x10000,0x3000,4)==PPC_MEM_BASE+0x101f0000);
    auto& game=at<dComIfG_inf_c>(play)->play;
    game.mpFlowerPacket=packet;
    game.mPlayerInfo[0].mpPlayer=at<fopAc_ac_c>(linkAddr);
    for (u32 i : {0u,0x400u}) {
        auto* c=at<dCcD_GObjInf>(obj+i);
        c->mStts=at<dCcD_Stts>(obj+i+0x200);
        c->mStts->mp_actor=at<fopAc_ac_c>(i ? body : linkAddr);
    }
    auto& f=p->mData[0];
    p->mRoom[0].mpHead=&f;
    f.mItemTableIdx=7;
    using F=dFlower_data_c;
    blade->mAtType=2;
    // X travels 6 units per half-step, closest approach at 'phase'.
    // At z=0 the contact lasts 2/3 of a half-step. z>2 misses the entire path.
    for(int phase : {1,2}) for(float z : {0.f,2.f,2.125f}) {
        f.mFlags=F::FLAG_ACTIVE;
        drops=sounds=polls=effects[flower::PARTICLE_REGULAR]=0;
        for(int i=1;i<=4;++i) {
            sample(2-i%2,(i-phase)*6.f,1,z);
            const bool cut=z<=2 && i>=phase;
            assert(bool(f.mFlags&F::FLAG_CUT)==cut);
            assert(drops==cut && sounds==cut && effects[flower::PARTICLE_REGULAR]==cut);
        }
    }
    f.mFlags=F::FLAG_ACTIVE;
    sample(1,0,0); sample(2,8);
    assert(!drops);
    auto* attacker=at<fopAc_ac_c>(linkAddr);
    attacker->mProcName=fpcNm_TSUBO_e;
    sample(1,0,3); sample(2,0,3);
    assert(!drops && f.mAnmIdx==8 && p->mAnm[8].mBend==7853);
    attacker->mProcName=0xa8;
    blade->mAtType=flower::AT_TYPE_WIND;
    blade->mGObjAt.mVec.x=3;
    sample(1,0,3); sample(2,0,3);
    assert(!drops && f.mAnmIdx==8 && p->mAnm[8].mBend==12490);
    blade->mAtType=2;
    f.mFlags=F::FLAG_ACTIVE|F::FLAG_PINK;
    assert(f.mAnmIdx==8);
    p->mAnm[8].mAngleY=0x4000;
    auto& other=p->mData[1];
    other.mFlags=F::FLAG_ACTIVE|F::FLAG_PINK|F::FLAG_OASIS;
    other.mItemTableIdx=-1;
    other.mPosition.x=6;
    f.mpNext=&other;
    sample(1,0,3);
    assert(drops==1 && effects[flower::PARTICLE_PINK]==1);
    assert(f.mAnmIdx==2 && p->newAnm()==8);
    p->mAnm[8].mBend=701;
    sample(2,6);
    assert(drops==1 && sounds==1 && effects[flower::PARTICLE_OASIS]==1 &&
           effects[flower::PARTICLE_OASIS_EXTRA]==1);
    assert(!recoveries && p->mAnm[8].mBend==701 && p->mAnm[8].mActive);
    f.mpNext=nullptr;
    other.mFlags=0;
    f.mFlags=F::FLAG_ACTIVE;
    f.mParticleTimer=16;
    sample(1,0); p->update();
    assert(!timers && f.mParticleTimer==16 && drops==2 && sounds==2);
    sample(2,0); p->update();
    mode=2;
    for(int i=0;i<4;++i) p->update();
    assert(timers==1 && f.mParticleTimer==15 && drops==2 && sounds==2);
    mode=0;
    f.mFlags=F::FLAG_ACTIVE;
    polls=0;
    sample(1,0); sample(2,6);
    assert(polls==1 && drops==2);
    sample(1,6); sample(2,0);
    assert(polls==2 && drops==3);
    // Stock, legacy True 120, and a Hybrid single-step fallback.
    for(unsigned n : {1u,4u}) {
        wwhd_t60_steps=n;
        wwhd_t60_dt=1.f/n;
        f.mFlags=F::FLAG_ACTIVE;
        polls=0;
        for(unsigned i=1;i<n;++i) { wwhd_t60_tick30=0; ++wwhd_t60_step_counter; p->calc(); }
        assert(polls==0);
        wwhd_t60_tick30=1; ++wwhd_t60_step_counter; p->calc();
        assert(polls==1 && (f.mFlags&F::FLAG_CUT));
    }
    mode=1; wwhd_t60_steps=1; wwhd_t60_dt=1;
    f.mFlags=F::FLAG_ACTIVE;
    polls=0;
    ++wwhd_t60_step_counter; p->calc();
    assert(polls==1 && drops==6);
    // Both phases, cancellation before contact, re-entry and sustained hits.
    wwhd_t60_steps=2; wwhd_t60_dt=.5f;
    for(int phase : {1,2}) for(bool oasis : {false,true}) {
        f.mFlags=F::FLAG_ACTIVE|F::FLAG_PINK|(oasis ? F::FLAG_OASIS : 0);
        drops=sounds=0;
        effects[flower::PARTICLE_PINK]=effects[flower::PARTICLE_OASIS]=effects[flower::PARTICLE_OASIS_EXTRA]=0;
        for(int i=1;i<=6;++i) {
            sample(2-i%2,i==phase || i>=phase+2 ? 0.f : 6.f,i==phase ? 0 : 1);
            const bool cut=i>=phase+2;
            assert(drops==cut && sounds==cut);
            assert(effects[flower::PARTICLE_PINK]==(cut && !oasis));
            assert(effects[flower::PARTICLE_OASIS]==(cut && oasis));
            assert(effects[flower::PARTICLE_OASIS_EXTRA]==(cut && oasis));
        }
    }
    // No midpoint cut before a reliable position exists. A later valid
    // cut must still work after the flower returns to the visible list.
    for(int flag : {F::FLAG_CULLED,F::FLAG_GROUND_PENDING}) {
        f.mFlags=F::FLAG_ACTIVE|flag;
        drops=polls=0;
        sample(1,0);
        assert(!polls && !drops);
        f.mFlags=F::FLAG_ACTIVE;
        sample(2,0);
        assert(polls==1 && drops==1);
    }
    // A miss leaves the original recovery clock intact. The intermediate
    // bend is restored before the full chase (stubbed without displacement).
    f.mFlags=F::FLAG_ACTIVE;
    f.mAnmIdx=8;
    p->mAnm[8].mBend=3200;
    sample(1,6);
    assert(!recoveries && p->mAnm[8].mBend<3200);
    sample(2,6);
    assert(recoveries==1 && p->mAnm[8].mBend==3200);
    // Either brief force must bend immediately. Its first miss recovers
    // half a step, the second commits one full chase. Cutting preempts it.
    emit=true;
    at<fopAc_ac_c>(body)->speedF=4;
    for (int phase : {1,2}) for (u32 force : {1u,2u}) {
        ++wwhd_t60_step_counter;
        f.mFlags=F::FLAG_ACTIVE;
        f.mAnmIdx=f.mParticleTimer=0;
        p->mAnm[8].mActive=0;
        blade->mAtType=flower::AT_TYPE_WIND;
        drops=sounds=effects[flower::PARTICLE_REGULAR]=recoveries=0;
        sample(phase,0,force);
        auto& slot=p->mAnm[8];
        int bend=force==1 ? 12490 : 7853;
        assert(f.mAnmIdx==8 && slot.mBend==bend && f.mParticleTimer==16);
        sample(3-phase,6,force);
        assert(slot.mBend<bend && slot.mBend>0 && recoveries==0);
        sample(phase,6,force);
        assert(recoveries==1 && slot.mBend==bend);
        sample(3-phase,0,force);
        assert(slot.mBend==bend && recoveries==1 && effects[flower::PARTICLE_REGULAR]==1);
        blade->mAtType=2;
        sample(phase,0,3);
        sample(3-phase,0,3);
        assert(drops==1 && sounds==1 && effects[flower::PARTICLE_REGULAR]==2 && !slot.mActive);
    }
    // Full pool, sustained wind, and no early particle refresh.
    for(int phase : {1,2}) {
        for (auto& slot : p->mAnm) slot.mActive=1;
        f.mFlags=F::FLAG_ACTIVE;
        f.mAnmIdx=f.mParticleTimer=0;
        blade->mAtType=flower::AT_TYPE_WIND;
        drops=sounds=effects[flower::PARTICLE_REGULAR]=0;
        for(int i=0;i<=32;++i) {
            sample(i%2 ? 3-phase : phase,0);
            p->update();
            assert(!drops && !sounds && !f.mAnmIdx && effects[flower::PARTICLE_REGULAR]==1u+(i==32));
            assert(f.mParticleTimer==16-((i%32+1)/2));
        }
        p->mAnm[12].mActive=0;
        sample(3-phase,0);
        assert(f.mAnmIdx==12 && p->mAnm[12].mBend==12490);
    }
    assert(!queries);
    blade->mAtType=2;
    plantDraw::check("flower-draw",17,8,[](int count) {
        std::memset(static_cast<void*>(p),0,sizeof(*p));
        mode=1;
        queries=drops=0;
        // Room setup is already complete. A culled tail bypasses the
        // first texture load while preserving the native pending flags.
        p->mData[199].mFlags=F::FLAG_CULLED;
        p->mRoom[0].mpHead=&p->mData[199];
        for(int i=0;i<count;++i) {
            Scratch<cXyz> pos;
            pos->set(i*8.f,32,0);
            p->setData(&p->mData[i],i,1,pos.get(),0,7);
        }
    },[](int phase,float x) { sample(phase,x); },[] { p->update(); },[](int index) {
        int grounded=0;
        for (auto& data : p->mData)
            grounded += (data.mFlags & (F::FLAG_ACTIVE|F::FLAG_GROUND_PENDING)) == F::FLAG_ACTIVE;
        auto& target=p->mData[index];
        return plantDraw::State{queries,grounded,drops,bool(target.mFlags&F::FLAG_CUT),target.mPosition.y};
    });
    return hybridResults();
}
