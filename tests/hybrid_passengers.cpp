// FORK: the producer and consumer are compiled in separate translation units.
#include <cstdio>
#include <initializer_list>
#include <cstdlib>
#include "d/fork_passengers.h"
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr,"line %d: %s\n",__LINE__,#x); std::exit(1); } } while (0)
using u32=unsigned;
using s16=short;
extern unsigned frame, mode, held, calls;
void ride(unsigned slot, unsigned actor, unsigned id, short profile, bool callback=false);
void attachments();
void climbing();
#ifdef OBSERVER
struct fopAc_ac_c { short profile; };
static short rider;
short carrierProfile=0x7B;
static s16 carrierYaw;
struct cXyz { u32 address; float x; };
struct csXyz { s16 y; };
namespace gabi {
unsigned ea(cXyz* p) { return p->address; }
unsigned ea(fopAc_ac_c*) { return rider==0xA8 ? 800 : 400; }
template<class T> unsigned ea(T*) { return 92; }
template<class T> T load(unsigned p) {
    switch (p) {
    case 0x101FF558: return frame;
    case 0x1046F0B0+0x5B34: return static_cast<T>(800);
    case 804: return 17;
    case 404: return 18;
    case 500+0x0E: return carrierProfile;
    case 500+0xB4: return 0; // no lift vtable on the unsupported control
    case 500+0x32A: return carrierYaw;
    case 504: return 3;
    case 800+0x0E: return rider;
    case 800+0x65F0: return 0x3F;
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
    struct { float m[3][4]; } mCurMtx{},mOldMtx{};
    s16 m_diff_shape_angle_y=-7;
    u32 m_move_flag=0,__vtbl=2;
};
struct cBgS_ChkElm {
    unsigned m_actor_ptr,m_actor_id;
    bool ChkUsed(){return true;}
    struct { dBgW* mesh=nullptr; dBgW* get(){return mesh;} } m_bgw_base_ptr{};
};
struct dBgS {
    cBgS_ChkElm m_chk_element[256]{};
    dBgW mesh{};
    void RideCallBack(cBgS_PolyInfo*,fopAc_ac_c*);
};
dBgW* elm_bgw(dBgS* bg,unsigned) { return &bg->mesh; }
}
static unsigned wwhd_t60_exec_proc;
#include "d/fork_passenger_motion.h"
static fork60::passengers::Motion passengerMotion;
#include "ride.inc"
template<class T> struct be { T get(){return 1;} };
struct BgVtable { be<u32> mCrrPos,mTransPos; };
static BgSystemHD::dBgS world;
static BgSystemHD::cBgS_PolyInfo hit{9};
constexpr u32 grip=800+0xCE0, foot=800+0x314;
static cXyz linkPos{foot,10};
static csXyz facing{},shapeYaw{};
static bool safe=true;
u32 dComIfGp_ea(){return 0;}
bool BgAPI_cBgS_ChkPolySafe(BgSystemHD::dBgS*,BgSystemHD::cBgS_PolyInfo*){return safe;}
namespace t60wc { bool isWhole(u32){return false;} }
extern "C" int wwhd_t60_latch_pending(unsigned,unsigned){return 0;}
namespace gabi {
unsigned ea(BgSystemHD::cBgS_PolyInfo*) { return rider==0xA8 ? grip : 92; }
template<class T> T* at(u32 addr){
    static BgVtable table;
    if(addr==2) return reinterpret_cast<T*>(&table);
    if(addr==92 || addr==grip) return reinterpret_cast<T*>(&hit);
    if(addr==foot) return reinterpret_cast<T*>(&linkPos);
    if(addr==foot+12) return reinterpret_cast<T*>(&facing);
    if(addr==800+0x328) return reinterpret_cast<T*>(&shapeYaw);
    CHECK(addr==0x12A0);
    return reinterpret_cast<T*>(&world);
}
void call_ptr(u32,BgSystemHD::dBgW* bg,BgSystemHD::cBgS_PolyInfo*,u32,u32,cXyz* tip,csXyz* angle,csXyz* shape) {
    tip->x+=bg->mCurMtx.m[0][3]-bg->mOldMtx.m[0][3];
    if(shape) {
        shape->y+=bg->m_diff_shape_angle_y;
        if(angle) angle->y+=bg->m_diff_shape_angle_y;
    }
}
}
#include "move.inc"
void climbing() {
    using namespace fork60::passengers;
    rider=0xA8; wwhd_t60_exec_proc=800; carrierProfile=0x39;
    auto& bg=world.mesh;
    auto& entry=world.m_chk_element[9];
    entry={500,3,{&bg}};
    auto contact=[](unsigned op){return climb(grip,foot,op);};
    for(int closing : {0,1}) for(int after : {0,1}) {
        ++frame;
        passengerMotion.reset(9);
        held=0;
        bg={9,0};
        bg.m_crr_func=0x024EE708;
        bg.mOldMtx.m[0][3]=-4;
        bg.m_move_flag=1;
        carrierYaw=32760;
        linkPos.x=10; facing.y=shapeYaw.y=0;
        wwhd_t60_tick30=closing;
        CHECK(contact(0) && !contact(2) && contact(1) && linkPos.x==10);
        for(int k=1;k<=2;++k) {
            ++wwhd_t60_step_counter;
            wwhd_t60_tick30^=1;
            bg.mCurMtx.m[0][3]=4*k;
            bg.m_move_flag=!after;
            carrierYaw=s16(32760+10*k);
            held=k==1 ? 3 : 0;
            CHECK(bool(contact(0))==(k==2));
            CHECK(contact(2) && contact(2));
            CHECK(linkPos.x==10+4*k && facing.y==10*k && shapeYaw.y==10*k);
            CHECK(bg.mOldMtx.m[0][3]==-4 && bg.m_diff_shape_angle_y==-7);
            if(wwhd_t60_tick30) {
                ++frame; held=17;
                CHECK(state(500,3)==PlayerHeld);
                held=0;
                CHECK(state(500,3)==Clear);
            }
        }
        wwhd_t60_step_counter+=2;
        bg.mCurMtx.m[0][3]=12;
        CHECK(bool(contact(2))==bool(closing));
        CHECK(linkPos.x==(closing ? 22 : 18));
        contact(4);
        CHECK(!contact(2));
    }
    bg.mOldMtx.m[0][3]=9; bg.m_move_flag=1;
    CHECK(contact(3) && contact(3) && linkPos.x==25);
    ++wwhd_t60_step_counter;
    safe=false; CHECK(!contact(2)); safe=true;
    entry.m_actor_id=4; CHECK(!contact(2)); entry.m_actor_id=3;
    bg.m_flags=0x81; CHECK(!contact(2)); bg.m_flags=1;
    carrierProfile=0x200; CHECK(!contact(2)); carrierProfile=0x39;
    bg.m_crr_func=123; CHECK(!contact(2)); bg.m_crr_func=0x024EE708;
    for(mode=0; mode<=2; mode+=2) CHECK(!contact(3));
    mode=1;
    passengerMotion.reset(9);
    CHECK(!contact(2) && linkPos.x==25);
    wwhd_t60_tick30=1;
    MoveBgProc(&world,&hit,1,&linkPos,&facing,&shapeYaw,"",0,"",&BgVtable::mTransPos,true);
    ++frame; held=17;
    CHECK(state(500,3)==PlayerHeld && linkPos.x==28);
    held=0;
}
void attachments() {
    using namespace fork60::passengers;
    wwhd_t60_exec_proc=400;
    carrierProfile=0x39;
    auto& bg=world.mesh;
    world.m_chk_element[9]={500,3,{&bg}};
    for (short carrier : {0x39,0x5B,0x5C,0x5D})
    for (int profile : {0xA9,0x1D8}) for(int closing : {0,1}) {
        carrierProfile=carrier;
        passengerMotion.reset(9);
        rider=profile;
        bg={9,0};
        bg.m_crr_func=0x024EE708;
        bg.mOldMtx.m[0][3]=-1;
        carrierYaw=32760;
        cXyz tip{400u+(profile==0xA9?0x314u:0x7C0u),10};
        csXyz angle{},shape{};
        auto apply=[&] {
            MoveBgProc(&world,&hit,1,&tip,&angle,profile==0xA9?nullptr:&shape,
                       "",0,"",&BgVtable::mTransPos,true);
        };
        wwhd_t60_tick30=closing;
        attach(92,tip.address);
        for(int k=1;k<=2;k++) {
            ++wwhd_t60_step_counter;
            wwhd_t60_tick30^=1;
            carrierYaw=s16(32760+k*10);
            bg.mCurMtx.m[0][3]=4.f*k;
            bg.m_move_flag=k-1;
            if(profile==0x1D8 && !wwhd_t60_tick30) continue;
            apply(); apply();
            CHECK(tip.x==10+4*k && angle.y==10*k);
            CHECK(profile==0xA9 || shape.y==angle.y);
            CHECK(bg.mOldMtx.m[0][3]==-1 && bg.m_diff_shape_angle_y==-7);
        }
        ++frame;
        CHECK(state(500,3)==Clear);
        safe=false;
        bg.mCurMtx.m[0][3]=77;
        const float before=tip.x;
        apply();
        CHECK(tip.x==before);
        safe=true;
        passengerMotion.reset(9);
        CHECK(!passengerMotion.previous(500,3,92,9,92,tip.address,true));
        // Unrecognized correction and legacy calls retain the mesh's
        // native transform and the conservative whole-carrier fallback.
        wwhd_t60_tick30=1;
        if (closing) mode=0;
        else bg.m_crr_func=0x1234;
        apply();
        CHECK(tip.x==before+78);
        mode=1;
        ++frame;
        CHECK(state(500,3)==Mixed);
    }
}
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
    CHECK(calls==1); // a brief real contact can reach its callback immediately
    // Original-mode compatibility probe. The observer is shared between modes.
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
    ride(7,200,2,0xA8,true); // touch and leave before the next observation
    CHECK(calls==4);
    ++frame;
    // The one-shot callback was delivered. There is no continuing occupancy
    // to hold this carrier, and no contact should transfer to another actor.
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
    // One direct callback per observation, including a brief midpoint
    // touch. Only closing contact can hold a carrier in the next frame.
    held=17;
    for(int closing=0;closing<=1;++closing) {
        for(int visit=0;visit<2;++visit) {
            const unsigned before=calls;
            wwhd_t60_tick30=closing;
            ride(7,200,2,0xA8,true);
            CHECK(calls==before+1);
            ++frame;
            CHECK(state(200,2)==(closing ? PlayerHeld : Clear));
            CHECK(state(200,3)==Clear);
            ++frame;
            CHECK(state(200,2)==Clear && calls==before+1);
        }
    }
    extern short carrierProfile;
    for(short profile : {0x39,0x44,0x5B,0x5C,0x5D,0x6F,0x78,0x7B,0x200}) {
        carrierProfile=profile;
        ride(4,500,3,55);
        ++frame;
        CHECK(state(500,3)==(profile==0x200 ? Mixed : Clear));
        ++frame;
    }
    attachments();
    climbing();
    std::puts("Passenger fixtures passed: callbacks, attachment duration, wrapped yaw, reuse and holds");
}
#endif
