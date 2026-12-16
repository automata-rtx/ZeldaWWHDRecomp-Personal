// FORK: the producer and consumer are compiled in separate translation units.
#include <cstdio>
#include <cstdlib>
#include "d/fork_passengers.h"
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr,"line %d: %s\n",__LINE__,#x); std::exit(1); } } while (0)
using u32=unsigned;
using s16=short;
extern unsigned frame, mode, held, calls;
void ride(unsigned slot, unsigned actor, unsigned id, short profile, bool callback=false);
#ifdef OBSERVER
struct fopAc_ac_c { short profile; };
static short rider;
namespace gabi {
unsigned ea(fopAc_ac_c*) { return rider==0xA8 ? 800 : 400; }
template<class T> unsigned ea(T*) { return 92; }
template<class T> T load(unsigned p) {
    switch (p) {
    case 0x101FF558: return frame;
    case 0x1046F0B0+0x5B34: return 800;
    case 804: return 17;
    case 404: return 18;
    case 500+0x0E: return 0x7B;
    case 500+0x32A: return 0;
    case 800+0x0E: return rider;
    case 400+0x0E: return rider;
    default: std::abort();
    }
}
template<class... A> void call_ptr(A...) { ++calls; }
}
namespace sead { template<class T> T* elementPtr(T* p,unsigned i){return p+i;} }
void JUT_ASSERT_fail(const char*,int,const char*) { std::abort(); }
namespace BgSystemHD {
struct cBgS_PolyInfo { unsigned m_bg_index; };
struct dBgW {
    unsigned m_id, m_ride_callback;
    unsigned pm_base=1, m_flags=1, m_crr_func=0x024EE658;
    struct { float m[3][4]; } mCurMtx{};
};
struct Entry { unsigned m_actor_ptr,m_actor_id; bool ChkUsed(){return true;} };
struct dBgS {
    Entry m_chk_element[256]{};
    dBgW mesh{};
    void RideCallBack(cBgS_PolyInfo*,fopAc_ac_c*);
};
dBgW* elm_bgw(dBgS* bg,unsigned) { return &bg->mesh; }
}
static unsigned wwhd_t60_exec_proc;
#include "d/fork_passenger_motion.h"
static fork60::passengers::Motion passengerMotion;
#include "ride.inc"
void ride(unsigned slot,unsigned actor,unsigned id,short profile,bool callback) {
    BgSystemHD::dBgS world;
    world.m_chk_element[slot]={actor,id};
    world.mesh={slot,callback};
    BgSystemHD::cBgS_PolyInfo hit{slot};
    rider=profile;
    fopAc_ac_c ac{profile};
    ++wwhd_t60_step_counter;
    wwhd_t60_exec_proc=gabi::ea(&ac);
    if (actor==500)
        passengerMotion.probe(gabi::ea(&hit),wwhd_t60_exec_proc+0x314);
    world.RideCallBack(&hit,&ac);
}
#else
unsigned frame=42, mode=1, held=0, calls=0;
extern "C" { unsigned wwhd_t60_tick30=0, wwhd_t60_steps=2, wwhd_t60_step_counter=0; }
extern "C" unsigned wwhd_fork_hybrid() { return mode; }
extern "C" int wwhd_t60_held(unsigned id) { return held==id; }
struct cXyz { float x,y,z; };
#include "d/actor/d_a_player_carry_t60.h"
static int carries;
extern "C" void wwhd_t60_link_carry(unsigned actor,float dx,float dy,float dz,int yaw) {
    CHECK(actor==800 && dx==0 && dz==0);
    if (!carries) CHECK(dy==0 && yaw==0);
    else CHECK(dy==4 && yaw==6);
    ++carries;
}
int main() {
    using namespace fork60::passengers;
    lkT60Carry::mark({1,2,3},10);
    lkT60Carry::report(800,{1,2,3},10,true);
    CHECK(carries==0);
    lkT60Carry::report(800,{1,6,3},16,true);
    lkT60Carry::report(800,{1,6,3},16);
    CHECK(carries==2);
    ride(0,100,1,0xA8,true);
    mode=0; wwhd_t60_tick30=1; ride(1,300,1,55,true);
    wwhd_t60_tick30=0;
    mode=2; ride(2,100,1,55);
    mode=1; ++frame;
    CHECK(calls==2 && state(100,1)==Clear && state(300,1)==Mixed);
    ride(255,100,1,55); // no registered callback
    ride(255,100,1,0xA8);
    CHECK(state(100,1)==Clear);
    ++frame;
    ride(255,200,2,55,true); // another occupant before the old actor runs
    CHECK(state(100,1)==Mixed && state(100,2)==Clear && state(200,2)==Clear);
    ride(255,100,1,55); // reuse within one frame must retain both identities
    CHECK(state(100,1)==Mixed && calls==3);
    ++frame;
    held=17;
    CHECK(state(100,1)==Mixed && state(200,2)==Mixed);
    ride(7,200,2,0xA8); // midpoint only
    ++frame;
    CHECK(state(100,1)==Clear && state(200,2)==Clear);
    wwhd_t60_tick30=1;
    ride(3,100,1,0xA8);
    ride(4,500,3,55); // ordinary Acch rider has its own saved transform
    ++frame;
    CHECK(state(100,1)==PlayerHeld);
    CHECK(state(100,2)==Clear && state(200,2)==Clear && state(500,3)==Clear);
    ride(7,200,2,0xA8);
    CHECK(state(100,1)==PlayerHeld && state(200,2)==Clear);
    ++frame;
    CHECK(state(100,1)==Clear && state(200,2)==PlayerHeld);
    held=0;
    CHECK(state(200,2)==Clear);
    frame=~0u; ride(4,100,1,12); ++frame;
    CHECK(state(100,1)==Mixed);
    ++frame;
    CHECK(state(100,1)==Clear);
    std::puts("PASS: cross-unit contacts, callbacks, prior-frame isolation, reuse, hold release and wrap");
}
#endif
