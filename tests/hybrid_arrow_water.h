// Included by hybrid_projectile_flight.cpp. Feed only submitted arrow
// capsules through the server's segment selection and the attack switch.
#pragma once
#include "d/fork_projectile_server.h"
#include "d/t60_objw.h"
#include "d/actor/fork_puzzle.h"

extern "C" void wwhd_t60py_swap_begin() {}
extern "C" void wwhd_t60py_swap_end() {}
extern "C" void wwhd_t60_whole_picture(u32) {}
extern "C" int wwhd_t60_pic_on() {return 0;}
extern "C" void wwhd_t60_pic_record(u32,const void*,int,const float*,
    void (*)(u32,const void*,const float*,int),void (*)(u32,const void*,float*)) {assert(false);}

enum {
    AT_TYPE_SWORD=2, AT_TYPE_BOMB=32, AT_TYPE_BOOMERANG=64, AT_TYPE_BOKO_STICK=128,
    AT_TYPE_MACHETE=0x400, AT_TYPE_SKULL_HAMMER=0x10000, AT_TYPE_FIRE_ARROW=0x4000,
    AT_TYPE_ICE_ARROW=0x40000, AT_TYPE_LIGHT_ARROW=0x80000, AT_TYPE_NORMAL_ARROW=0x100000,
    AT_TYPE_STALFOS_MACE=0x1000000, AT_TYPE_DARKNUT_SWORD=0x4000000
};
struct Target : dCcD_GObjInf {
    cCcD_Obj* source{};
    int registrations{};
    cXyz point;
    bool ChkTgHit(){return source!=nullptr;}
    void* GetTgHitObj(){return source;}
    void SetC(cXyz* p){point=*p;}
};
struct daSwAt_c : fopAc_ac_c {
    // t60w::Guard saves five words of old place at 0x300.
    u8 padding[0x300-sizeof(fopAc_ac_c)];
    u32 oldPlace[5];
    Place current,home;
    Target mCyl;
    int mSwitchNo=23,mAtType=4;
    bool _execute();
} attackSwitch;
void dComIfG_Ccsp_Set(Target* t){++t->registrations;t->source=nullptr;}
bool cCcD_Obj_ChkAtType(void* o,u32 mask){return (static_cast<cCcD_Obj*>(o)->mObjAt.mType & mask)!=0;}
bool dComIfGs_isSwitch(int sw,int room){return sw==23 && room==4 && world.writes;}
void dComIfGs_onSwitch(int sw,int room){assert(sw==23 && room==4);++world.writes;}
#include "switch.inc"

// Thin point target against the radius-five capsule, including its round
// ends. Only production Sweep::reached can reject a point in a clipped cap.
static bool crosses(const ArrowCapsuleGeometry& c,const cXyz& p) {
    const auto& a=c.mStart;
    const double x=c.mEnd.x-a.x,y=c.mEnd.y-a.y,z=c.mEnd.z-a.z;
    const double dx=p.x-a.x,dy=p.y-a.y,dz=p.z-a.z;
    const double len=x*x+y*y+z*z;
    const double t=len ? std::clamp((dx*x+dy*y+dz*z)/len,0.,1.) : 0;
    return (dx-t*x)*(dx-t*x)+(dy-t*y)*(dy-t*y)+(dz-t*z)*(dz-t*z)<=25;
}

static bool arrowContact(Target& target,fopAc_ac_c& owner) {
    auto& at=arrow.mAtCps;
    at.hit=false;
    fork60::projectile::Sweep sweep(&at);
    if (!sweep.allow(&target) || !sweep.cross([&]{return crosses(at.mCps[0],target.point);}) ||
        !sweep.reached(target.point)) return false;
    sweep.accepted();
    target.source=&at;
    hitOwner=&owner;
    at.hit=true;
    at.mGObjAt.mHitPos=target.point;
    arrow._atHit(&at,&owner,&target);
    return true;
}

static void jointBeforeStone() {
    for (int half : {1,2}) {
        reset();
        world.stone=1;
        world.wall=100*half+10;
        player.jntHit=10;
        Status shot{{&arrow},arrow.mBsPcId},victim{{&player},player.id};
        arrow.mAtCps.mStts.ptr=&shot;
        arrow.mAtCps.mObjAt.mType=AT_TYPE_NORMAL_ARROW;
        Target joint{};
        joint.mStts.ptr=&victim;
        joint.point.z=world.wall-20;
        int hits=0;
        for (int step=1;step<=4;++step) {
            phase(1+(step-1)%2);
            const int prior=world.reg;
            if (!world.deletes && !proc_is(&arrow,A_procStop_BG)) arrowStep();
            if (world.reg!=prior && arrowContact(joint,player)) ++hits;
            hybridCheck("arrow-rebound",hits==int(step>=half) && !world.sounds && !world.particles &&
                        !world.reflect && !world.deletes && world.reg==std::min(step,half) &&
                        (step<=half ? proc_is(&arrow,A_procMove) :
                         proc_is(&arrow,A_procStop_Actor) && arrow.mHitJointOffset.z==joint.point.z),
                        "joint z=%g before stone z=%g step=%d hits=%d proc=%u sounds=%d particles=%d",
                        joint.point.z,world.wall,step,hits,arrow.mCurrProcFunc.f,world.sounds,world.particles);
        }
        player={};
    }
}

static void arrowWater() {
    assert(ea(&arrow.current.pos)==ea(&arrow)+0x314 && ea(&arrow.mAtCps)==ea(&arrow)+0x4b8);
    assert(ea(arrow.mAtCps.mCps)==ea(&arrow.mAtCps)+0x118);
    switchAddress=ea(&attackSwitch);
    enum Receiver { Joint, Switch, SlowJoint, BombSwitch, RecycledJoint };
    const char* names[]={"joint","switch","slow joint","bomb switch","recycled joint"};
    enum Route { Before, Beyond, Cap, Miss, Dry, Rising };
    for (bool fire : {false,true}) for (int half : {1,2})
    for (auto receiver : {Joint,Switch,SlowJoint,BombSwitch,RecycledJoint})
    for (auto route : {Before,Beyond,Cap,Miss,Dry,Rising}) {
        if (receiver==RecycledJoint && route!=Before) continue;
        if (route==Rising && receiver!=Joint && receiver!=SlowJoint) continue;
        reset();
        // z=200t, y=-100t. The tip leads by 1/4 tick. Choose water
        // beyond the previous tip (50 or 150) but inside this root move.
        // A two-unit overshoot still touches the rounded capsule.
        const float entry=100*half-25;
        const float z=entry+(route==Beyond?35:route==Cap?2:-12);
        const cXyz p{route==Miss?6.f:0.f,-z/2,z};
        const bool wet=route!=Dry;
        const bool contact=p.x<=5 && (!wet || z<entry);
        const bool sw=receiver==Switch || receiver==BombSwitch;
        const bool sticks=contact && !sw && receiver!=RecycledJoint;
        const int delivery=receiver==SlowJoint ? 2 : half;
        if (wet) world.water=-entry/2;
        const float crossingLevel=world.water;
        arrow.speed.y=-100;
        arrow.mArrowType=fire?daArrow_c::TYPE_FIRE:daArrow_c::TYPE_NORMAL;
        arrow.mDraw=true;
        arrow.mAtCps.mObjAt.mType=fire?AT_TYPE_FIRE_ARROW:AT_TYPE_NORMAL_ARROW;
        Status shot{{&arrow},arrow.mBsPcId};
        arrow.mAtCps.mStts.ptr=&shot;
        player={};
        player.jntHit=10;
        player.profile=receiver==SlowJoint?0x99:0xbd;
        attackSwitch={};
        attackSwitch.profile=0x136;
        attackSwitch.current.pos=p;
        attackSwitch.home.roomNo=4;
        if (receiver==BombSwitch) attackSwitch.mAtType=1;
        auto& owner=sw?static_cast<fopAc_ac_c&>(attackSwitch):player;
        Status victim{{&owner},owner.id};
        Target joint{};
        joint.point=p;
        auto& target=sw?attackSwitch.mCyl:joint;
        target.mStts.ptr=&victim;
        int hits=0;
        for (int step=1;step<=6;++step) {
            phase(1+(step-1)%2);
            const int prior=world.reg;
            if (!world.deletes && !proc_is(&arrow,A_procStop_BG)) arrowStep();
            if (sw) attackSwitch._execute();
            else joint.source=nullptr;
            if (world.reg!=prior) {
                const auto& end=arrow.mAtCps.mCps->mEnd;
                hybridCheck("arrow-water",world.reg==prior+1 && (!wet || end.y>=crossingLevel) &&
                            end.z<=100*step+50 && end.x==0 && end.y==-end.z/2,
                            "half=%d target z=%g step=%d water=%g capsule y/z=%g/%g",
                            half,z,step,crossingLevel,end.y,end.z);
                if (arrowContact(target,owner)) {
                    ++hits;
                    if (receiver==RecycledJoint) ++owner.id; // same address, new process before read
                }
            }
            // The wave now covers the joint. Neither the next arrow read
            // nor a slow target's closing Move may lose the earlier hit.
            if (route==Rising && step==half) world.water+=10;
            if (step<=half && (!wet || step<half)) {
                hybridCheck("arrow-water",arrow.current.pos.z==100*step && arrow.current.pos.y==-50*step &&
                            arrow.speed.z==200 && arrow.speed.y==-100 && world.reg==step &&
                            world.end.z==100*step+50 && proc_is(&arrow,A_procMove) && !world.splashes,
                            "half=%d dry approach step=%d y/z=%g/%g",half,step,arrow.current.pos.y,arrow.current.pos.z);
            }
            if (step<=delivery || step==6)
                hybridCheck("arrow-water",hits==int(contact && step>=delivery),
                            "half=%d %s z=%g step=%d expected deliveries=%d got=%d reg=%d",
                            half,names[receiver],z,step,int(contact && step>=delivery),hits,world.reg);
            if (sw)
                hybridCheck("arrow-water",target.registrations==step &&
                            world.writes==int(contact && receiver==Switch && step>delivery),
                            "half=%d switch type=%d z=%g step=%d writes=%d",
                            half,attackSwitch.mAtType,z,step,world.writes);
            if (sticks && step==delivery+1)
                hybridCheck("arrow-water",proc_is(&arrow,A_procStop_Actor) && arrow.mHitJointIndex==7 &&
                            arrow.mHitJointOffset.z==z && arrow.mHitJointOffset.y==p.y &&
                            world.jointSticks==1 && world.sounds==int(fire) && (!fire || world.soundId==0x69DA),
                            "half=%d %s z=%g proc=%u sticks=%u sounds=%d",
                            half,names[receiver],z,arrow.mCurrProcFunc.f,world.jointSticks,world.sounds);
            // One stock tick of water lifetime. The next closing poll
            // consumes the timer, the following one requests deletion.
            if (wet && !sticks && step>=3)
                hybridCheck("arrow-water",proc_is(&arrow,A_procWater) && arrow.mInWaterTimer==int(step==3) &&
                            world.splashes==1 && world.deletes==int(step==6) && world.reg==prior,
                            "half=%d %s z=%g step=%d splashes=%d timer=%d deletes=%d",
                            half,names[receiver],z,step,world.splashes,arrow.mInWaterTimer,world.deletes);
        }
        if (sticks) {
            hybridCheck("arrow-water",proc_is(&arrow,A_procStop_Actor) && !world.splashes &&
                        !world.particles && !world.deletes && !arrow.mInWaterTimer && world.sounds==int(fire),
                        "half=%d %s z=%g splashes=%d particles=%d deletes=%d",
                        half,names[receiver],z,world.splashes,world.particles,world.deletes);
        } else if (wet) {
            hybridCheck("arrow-water",proc_is(&arrow,A_procWater) && world.splashes==1 &&
                        world.particles==int(fire) && (!fire || (world.particleId==0x35A &&
                        world.particlePos.y==world.water && world.particlePos.z==entry)) &&
                        !world.sounds && !world.jointSticks &&
                        !arrow.mDraw && !arrow.mInWaterTimer && world.deletes==1,
                        "half=%d %s z=%g expected %d evaporations at z=%g got %d at %g deletes=%d",
                        half,names[receiver],z,int(fire),entry,world.particles,world.particlePos.z,world.deletes);
        } else {
            hybridCheck("arrow-water",!world.splashes && !world.deletes && !world.sounds &&
                        !world.particles && proc_is(&arrow,A_procMove) && arrow.current.pos.z==600,
                        "half=%d dry switch interrupted flight at z=%g",half,arrow.current.pos.z);
        }
    }
    player={};
}

static void arrowWaterWalls() {
    // A moving wall can lie below the surface either inside the origin's
    // travel or in the last 50 units covered only by the tip. Its removal
    // during arbitration must not delete the shot or cancel a real entry.
    for (int half : {1,2}) for (float gap : {15.f,55.f}) for (float wave : {0.f,-8.f,8.f}) {
        reset();
        const float entry=100*half-25, level=-entry/2;
        world.water=level;
        world.wall=entry+gap;
        world.moving=true;
        world.stone=1;
        arrow.speed.y=-100;
        arrow.mArrowType=daArrow_c::TYPE_FIRE;
        for (int k=1;k<=2;++k) {
            phase(k); arrowStep();
            const float z=k<half ? 100 : entry;
            hybridCheck("arrow-water",proc_is(&arrow,A_procMove) && arrow.current.pos.z==z &&
                        arrow.current.pos.y==-z/2 && world.end.z==(k<half?150:entry) &&
                        world.reg==k && !world.attached && !world.carried && !world.deletes &&
                        !world.sounds && !world.particles && !world.splashes,
                        "submerged wall=%g half=%d step=%d z=%g tip=%g attached=%u carried=%u",
                        world.wall,half,k,arrow.current.pos.z,world.end.z,world.attached,world.carried);
            if (k==half) {
                world.water+=wave;
                world.removed=true;
            }
        }
        for (int k : {1,2}) {
            phase(k);
            if (!world.deletes && !proc_is(&arrow,A_procStop_BG)) arrowStep();
            hybridCheck("arrow-water",proc_is(&arrow,A_procWater) && arrow.mInWaterTimer==2-k &&
                        arrow.current.pos.z==entry && arrow.current.pos.y==level &&
                        world.particles==1 && world.particleId==0x35A &&
                        world.particlePos.z==entry && world.particlePos.y==level &&
                        world.splashes==1 && world.ripplePos.z==entry && world.ripplePos.y==world.water &&
                        !world.sounds && !world.attached && !world.carried && !world.deletes && world.reg==2,
                        "wall=%g water=%g wave=%g step=%d proc=%u ripple count/y=%d/%g fire y=%g",
                        world.wall,level,wave,k,arrow.mCurrProcFunc.f,world.splashes,world.ripplePos.y,
                        world.particlePos.y);
        }
    }
    // Only the tip has crossed the surface at midpoint. A submerged
    // wall cannot pull the origin ahead or cause a premature transition.
    reset();
    arrow.speed.y=-100;
    world.water=-62.5f;
    world.wall=140;
    world.moving=true;
    phase(1); arrowStep();
    hybridCheck("arrow-water",arrow.current.pos.z==100 && world.end.z==125 && !world.attached &&
                !world.splashes && proc_is(&arrow,A_procMove),
                "tip-only crossing z=%g tip=%g attached=%u",arrow.current.pos.z,world.end.z,world.attached);
    phase(2); arrowStep();
    phase(1); arrowStep();
    hybridCheck("arrow-water",arrow.current.pos.z==125 && world.end.z==125 && !world.attached &&
                world.splashes==1 && proc_is(&arrow,A_procWater),
                "late origin crossing z=%g tip=%g splashes=%d",arrow.current.pos.z,world.end.z,world.splashes);

    // Reverse the order. A wave covering a previously dry stone while
    // Move is pending cannot erase that impact. The return rises 14.25
    // in its first half and clears the new level 3 units above the root.
    for (int half : {1,2}) {
        reset();
        arrow.speed.y=-100;
        world.stone=1;
        world.wall=100*half-35;
        world.water=-.5f*(world.wall+10);
        const float y=-.5f*(world.wall-50);
        for (int k : {1,2}) {
            phase(k); arrowStep();
            if (k==half) world.water=y+3;
        }
        phase(1); arrowStep();
        hybridCheck("arrow-water",proc_is(&arrow,A_procReturn) && arrow.current.pos.y==y+14.25f &&
                    arrow.current.pos.z==world.wall-60 && world.sounds==1 && world.soundId==0x287A &&
                    world.particles==1 && world.particleId==0xC && !world.splashes,
                    "wave after dry wall=%g proc=%u y=%g sounds=%d splashes=%d",
                    world.wall,arrow.mCurrProcFunc.f,arrow.current.pos.y,world.sounds,world.splashes);
    }
}
