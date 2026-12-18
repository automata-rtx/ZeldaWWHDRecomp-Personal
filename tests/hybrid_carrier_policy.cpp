// Execute the two real support readers against a controlled ground query.
#include <cassert>
#include <type_traits>
#include <unordered_map>
#include <cstdio>
using u32=unsigned; using u16=unsigned short; using s16=short; using f32=float; using BOOL=int;
template<class T> using be=T;
struct fopAc_ac_c { u32 addr; s16 mProfName; };
static fopAc_ac_c enemy{100,7}, deck{200,0};
struct cBgS_PolyInfo { unsigned mBgIndex=1; };
struct dBgS_Acch {
    bool ground=true;
    float m_ground_h=10;
    cBgS_PolyInfo m_gnd;
    bool ChkGroundHit() const { return ground; }
};
struct damagereaction {
    fopAc_ac_c* mpEnemy=&enemy;
    dBgS_Acch mAcch;
    unsigned mBridgeRideTimer=0, mHangBridgeId=~0u, mBodyBgCheckDelay=0;
};
static unsigned requests, owner=1, deckId=8, savedId=0;
static bool moving=true, locked=false;
namespace gabi {
unsigned ea(const fopAc_ac_c* p) { return p->addr; }
unsigned ea(const void*) { return 1000; }
template<class T> T load(unsigned p) {
    if (p==104) return 42;
    if (p==204) return deckId;
    if (p==214) return deck.mProfName;
    assert(p==200+0xB4);
    return T(0x1002A048);
}
template<class T> T* at(unsigned p) {
    if constexpr (std::is_same_v<T,fopAc_ac_c>) { assert(p==200); return &deck; }
    else { static T value;
        value=T(p==104 ? 42 : p==1000+0x28 ? 32 : 1); return &value;
    }
}
template<class T> T call(unsigned fn,unsigned,unsigned) {
    if (fn==0x02008254) return 1;
    if (fn==0x024EEABC) return moving;
    assert(fn==0x02008438); return 200;
}
}
#include "d/actor/fork_lift_carrier.h"
#include "d/actor/fork_surface_rate.h"
static std::unordered_map<unsigned,unsigned> tags;
extern "C" {
unsigned wwhd_fork_hybrid(){return owner;}
u32 wwhd_t60_steps=2, wwhd_t60_tick30=0, wwhd_t60_step_counter=0;
float wwhd_t60_dt=.5f;
int wwhd_t60_held(unsigned id){ return id==deckId && locked; }
void wwhd_t60_latch_set(unsigned key,unsigned value){tags[key]=value;}
int wwhd_t60_latch_pending(unsigned key,unsigned id){
    if(key==200+0x3AF) return id==savedId;
    auto it=tags.find(key);
    if(it==tags.end()) return 0;
    if(it->second==id) return 1;
    tags.erase(it);
    return 0;
}
void wwhd_t60_hold30_request(unsigned id){ assert(id==42); ++requests; }
int wwhd_t60_test_convert=-2, wwhd_t60_test_unconvert=0;
int wwhd_t60_test_converted(int){return 0;}
int wwhd_t60_test_unconverted(int){return 0;}
}
namespace t60wc {
inline bool ranThisFrame(unsigned){return false;}
inline bool isWhole(unsigned){return true;}
inline unsigned frameTag(){return 1;}
}
static bool riderHoldNc(){return false;}
static void* dComIfG_Bgsp(){return &deck;}
static fopAc_ac_c* fopAcM_SearchByID(unsigned id){return id==deckId?&deck:nullptr;}
#include "carrier.inc"
namespace LinkPoseConstants { enum {daPyStts0_SHIP_RIDE_e=1}; }
static bool ship=false, safe=true;
static unsigned dComIfGp_getPlayerStatus0(){return ship;}
static fopAc_ac_c* dComIfGp_getShipActor(){return &deck;}
static int fpcM_GetName(fopAc_ac_c* p){return p->mProfName;}
namespace LinkUpdateApi { bool ChkPolySafe(void*,cBgS_PolyInfo*){return safe;} }
namespace LinkPoseApi {
bool ChkMoveBG(void*,cBgS_PolyInfo*){return moving;}
fopAc_ac_c* GetActorPointer(void*,unsigned){return &deck;}
}
#include "link_support.inc"
int main(){
    damagereaction dr;
    auto both=[&](bool expected){
        requests=0;
        t60drCarrier::check(&dr);
        assert(requests==unsigned(expected));
        riderHold(100,&dr.mAcch);
        assert(requests==2*unsigned(expected));
    };
    both(false); // contact only at midpoint
    wwhd_t60_tick30=1;
    moving=false; both(false);
    moving=true; both(true);
    moving=false; both(false); // no grace on static ground
    moving=true; savedId=8; both(false);
    locked=true; both(true);
    locked=false; ++deckId; both(true); // slot reused
    requests=0; dr.mAcch.ground=false;
    dr.mBridgeRideTimer=3; dr.mHangBridgeId=deckId;
    t60drCarrier::check(&dr); assert(requests==1);
    dr.mBridgeRideTimer=0; t60drCarrier::check(&dr); assert(requests==1);
    dr.mBodyBgCheckDelay=1; t60drCarrier::check(&dr,false); assert(requests==2);
    ++deckId; t60drCarrier::check(&dr,false); assert(requests==2);
    dr.mAcch.ground=true; owner=0; savedId=deckId; both(true);
    owner=1; savedId=0;
    for (s16 profile : {0x59,0x66,0x87,0xef,0x1ab}) {
        deck.mProfName=profile;
        tags.clear();
        auto all=[&](bool slow) {
            both(slow);
            requests=0;
            linkMove(false,true); // closing landing
            assert(requests==unsigned(slow));
            assert(lk_hybridPhysicalCarrier(&deck)==!slow);
            requests=0;
            linkMove(true,false); // closing departure
            linkMove(true,true,true); // already owned by climb
            safe=false; linkMove(true,true); safe=true;
            assert(!requests);
        };
        wwhd_t60_step_counter=~0u; // publication can span wrap
        all(true);
        fork60::surface_rate::publish(deck.addr,true);
        all(false);
        owner=2; fork60::surface_rate::publish(deck.addr,false); owner=1;
        ++wwhd_t60_step_counter;
        all(false); // rider executes before carrier
        ++wwhd_t60_step_counter;
        all(true); // stale publication
        fork60::surface_rate::publish(deck.addr,true);
        locked=true; all(true); locked=false;
        fork60::surface_rate::publish(deck.addr,false); all(true);
        fork60::surface_rate::publish(deck.addr,true);
        ++deckId; all(true);
        ship=true; requests=0; linkMove(false,false); assert(requests==1); ship=false;
        wwhd_t60_tick30=0; requests=0; linkMove(true,true); assert(!requests);
        wwhd_t60_tick30=1;
    }
    std::puts("Carrier support, bridge gaps, recycled IDs and legacy rates passed");
}
