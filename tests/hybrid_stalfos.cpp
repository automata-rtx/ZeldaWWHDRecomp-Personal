// Run hybrid_stalfos.ps1. All guest addresses refer to synthetic memory.
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <unordered_map>
static bool fullPose;
#include "actor.inc"
#include "hybrid_st_pause.h"
extern "C" __declspec(dllimport) void* __stdcall VirtualAlloc(void*, size_t, unsigned long, unsigned long);
extern "C" __declspec(dllimport) unsigned __stdcall SetErrorMode(unsigned);
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr,"line %d, step %u: %s\n",__LINE__,t60_step_counter(),#x); std::exit(1); } } while (0)
void ppc_trap(Cpu*, u32) { std::abort(); }
void gmem_stack_fresh(u32 ea,u32 n,u32) { std::memset(PPC_MEM_BASE+ea,0,n); }
static unsigned marked;
extern "C" void wwhd_t60_whole_picture(u32) { ++marked; }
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

static st_class* a;
static float floorY, wallZ, sweepStart;
static unsigned checks, submitted, damage, sounds;
static constexpr u32 linkAddr = 0x10000, play = 0x20000, morf = 0x30000;
static bool moving, badSweep, duplicate;
static unsigned plays, calcs, lineChecks, rolls;
static bool staleJoint, blockWall;
static float wallFrom, wallTo;
#include "hybrid_stalfos_dispatch.h"
void gmem_call(Cpu* c, u32 addr, int, int, int) {
    const u32 x = c->r[3], y = c->r[4];
    auto& mat = *StalfosHD::stCalcMatrix().get();
    switch (addr) {
    case 0x027F2FC4: { // Native frame controller service for the controlled clip.
        CHECK(x==morf+0x98 && t60::dt()==1);
        auto& anim=StalfosHD::stMorf(morf);
        if (!staleJoint) anim.mFrame+=float(anim.mRate);
        if (anim.mFrame>=anim.mEnd) anim.mFrame-=float(anim.mEnd);
        break;
    }
    case 0x025E535C:
        if (x==morf) {
            ++plays;
            auto& anim=StalfosHD::stMorf(morf);
            anim.mFrame+=float(anim.mRate);
            CHECK(gabi::load<float>(morf+0xb0)==.25f);
            gabi::store<float>(morf+0xb0,.75f);
        }
        break;
    case 0x025E55A0: {
        if (x!=morf) break;
        ++calcs;
        const float frame=StalfosHD::stMorf(morf).mFrame;
        CHECK(t60::dt()==1);
        CHECK(gabi::load<float>(morf+0xb0)==(t60::tick30()?.75f:.5f));
        if (!t60::tick30()) CHECK(gabi::load<float>(morf+0xb4)==.25f);
        // A local joint excursion has identical endpoints. Any endpoint
        // blend or simple translation misses this intermediate pose.
        const float t=frame-30.f;
        const float excursion=640.f*t*(1.f-t);
        auto& base=StalfosHD::stModel(0x31000).mBaseTransform;
        for (unsigned j=0;j<26;++j) {
            auto& b=*gabi::at<Mtx34>(0x33000+48*j);
            const float dx=j==ST_JNT_BUKI_e?excursion:0.f;
            const float dz=j==ST_JNT_HEAD_e?16.f*t-4.f:0.f;
            for (int i=0;i<3;++i) {
                for (int k=0;k<3;++k) b.m[i][k]=float(base.m[i][k]);
                b.m[i][3]=base.m[i][3]+dx*b.m[i][0]+dz*b.m[i][2]+
                           (j==ST_JNT_HEAD_e?100.f:0.f)*b.m[i][1];
            }
        }
        for (auto addr:{0x34000u,0x35000u,0x36000u,0x37000u,0x39000u,0x39100u,0x39214u,0x104b4628u})
            gabi::store<float>(addr,frame);
        break;
    }
    case 0x0200FAD8: {
        float tx=c->f[1].ps0, ty=c->f[2].ps0, tz=c->f[3].ps0;
        if (!x) {
            std::memset((void*)&mat,0,sizeof mat);
            for (int i=0;i<3;++i) mat.m[i][i]=1;
        }
        for (int i=0;i<3;++i) mat.m[i][3]+=mat.m[i][0]*tx+mat.m[i][1]*ty+mat.m[i][2]*tz;
        break;
    }
    case 0x025F1C28: {
        double r=(s16)y*3.141592653589793/32768.;
        for (int i=0;i<3;++i) {
            float X=mat.m[i][0], Z=mat.m[i][2];
            mat.m[i][0]=float(X*std::cos(r)-Z*std::sin(r));
            mat.m[i][2]=float(X*std::sin(r)+Z*std::cos(r));
        }
        break;
    }
    case 0x025F1C5C: CHECK(s16(y)==0); break;
    case 0x0200FC74: CHECK(c->f[1].ps0==1 && c->f[2].ps0==1); break;
    case 0x024F1AFC:
        wallFrom=gabi::at<cXyz>(y)->x;
        wallTo=gabi::at<cXyz>(c->r[5])->x;
        break;
    case 0x02008860:
        ++lineChecks;
        c->r[3]=blockWall && wallFrom<150 && wallTo>=150;
        break;
    case 0x026066C4: c->r[3]=0x39000; break;
    case 0x025E4A98: break;
    case 0x020198D8: ++rolls; c->f[1].ps0=2; break;
    case 0x025D5218: c->r[3]=0x8000; break;
    case 0x02008FEC: case 0x02008B4C: break;
    case 0x025D9D24: CHECK(x==0x8000); break;
    case 0x020402C8: c->r[3] = 0; break;
    case 0x025A5F88: break;
    case 0x025D68EC: c->f[1].ps0 = std::fabs(StalfosHD::stActor(linkAddr).current.pos.z - a->current.pos.z); break;
    case 0x025E1A40: break;
    case 0x025200D4: c->r[3] = play; break;
    case 0x02008254: c->r[3] = 1; break;
    case 0x024EEABC: c->r[3] = moving; break;
    case 0x020195B0: c->r[3] = c->f[1].ps0 > 0 ? 0x4000 : 0; break;
    case 0x0200F428: {
        auto* p = gabi::at<be<s16>>(x);
        int limit = c->r[6];
        *p += std::clamp(int(s16(y-*p))/2,-limit,limit);
        break;
    }
    case 0x025F1884: {
        double angle = (s16)y * 3.141592653589793 / 32768.;
        std::memset((void*)&mat,0,sizeof mat);
        mat.m[0][0] = float(std::cos(angle));
        mat.m[1][1] = 1;
        mat.m[2][0] = -float(std::sin(angle));
        mat.m[0][2] = float(std::sin(angle));
        mat.m[2][2] = float(std::cos(angle));
        break;
    }
    case 0x0200FCD8: {
        auto& p = *gabi::at<cXyz>(x);
        auto row = [&](int i) { return mat.m[i][0]*p.x+mat.m[i][1]*p.y+mat.m[i][2]*p.z+mat.m[i][3]; };
        gabi::at<cXyz>(y)->set(row(0),row(1),row(2));
        break;
    }
    case 0x0200ED84: {
        CHECK(t60::dt() == 1.f);
        auto& v = *gabi::at<be<float>>(x);
        float limit = c->f[3].ps0;
        v += std::clamp(float(c->f[1].ps0) - v,-limit,limit);
        break;
    }
    case 0x0200EDC8:
        // Negative control: overwrite the saved origin before CrrPos.
        if (badSweep) a->old.pos.z = 0.f;
        break;
    case 0x024F08A8: {
        ++checks;
        sweepStart = a->old.pos.z;
        auto& ac = a->mAcch;
        auto& p = a->current.pos;
        ac.m_flags = 0;
        ac.m_ground_h = floorY;
        if (p.y < floorY) { p.y = floorY; a->speed.y = 0.f; ac.m_flags = 0x20; }
        if (p.z > wallZ) { p.z = wallZ; ac.m_flags |= 0x10; }
        break;
    }
    case 0x028E90D4: std::memcpy(PPC_MEM_BASE+y,PPC_MEM_BASE+x,48); break;
    case 0x0200E240:
        if (connected) { submit(y); break; }
        CHECK(y == gabi::ea(a)+0x668+0x12c*submitted);
        CHECK(!(gabi::at<dCcD_Sph>(y)->mObjCo.mSPrm & 1));
        ++submitted;
        break;
    case 0x02018C8C: gabi::at<cM3dGSph>(x)->mRadius = float(c->f[1].ps0); break;
    case 0x02018D40: gabi::at<cM3dGSph>(x)->mCenter.copy(*gabi::at<cXyz>(y)); break;
    case 0x025167C0: case 0x025167E4: {
        auto& s = *gabi::at<dCcD_Sph>(x);
        auto& p = *gabi::at<cXyz>(y);
        auto& old = s.mSph.mCenter;
        if (addr==0x025167C0) s.mGObjAt.mVec.set(0,0,0);
        else s.mGObjAt.mVec.set(p.x-old.x,p.y-old.y,p.z-old.z);
        old.copy(p);
        break;
    }
    case 0x02515E50: break;
    case 0x025162A4: {
        auto& s = *gabi::at<dCcD_Sph>(x);
        c->r[3] = s.mObjTg.mRPrm & 1;
        if (connected && c->r[3]) {
            auto* source = gabi::at<dCcD_GObjInf>(s.mObjTg.mHitObj);
            c->r[3] = source->mStts && source->mStts->mp_actor &&
                source->mStts->mp_actor->mBsPcId == s.mGObjTg.mApid;
        }
        break;
    }
    case 0x02516300: c->r[3] = gabi::at<dCcD_Sph>(x)->mObjTg.mHitObj; break;
    case 0x02518DB0: {
        auto* hit = gabi::at<Stalfos::AttackInfo>(x);
        hit->mpActor = gabi::at<void>(linkAddr);
        hit->mDamage = 3;
        hit->mResultingAttackType = 1;
        if (connected) {
            auto* obj = static_cast<dCcD_GObjInf*>(hit->mpObj.get());
            hit->mpActor = obj->mStts->mp_actor.get();
            hit->mDamage = obj->mAtp;
            if (hit->mpActor.get() != gabi::at<void>(linkAddr)) hit->mResultingAttackType = 0;
        }
        ++damage;
        break;
    }
    case 0x025E1AA4: ++sounds; break;
    case 0x025E1FD8: case 0x02518CC8: case 0x02520540: case 0x025E1D30: break;
    default: std::fprintf(stderr,"unexpected guest service %08x\n",addr); std::exit(1);
    }
}

static void phase(bool close) {
    wwhd_t60_first = !close;
    wwhd_t60_tick30 = close;
    wwhd_t60_dt = close ? 1.f : .5f; // Guard's dt for the action
    ++wwhd_t60_step_counter;
}
static void setup() {
    std::memset((void*)a,0,sizeof *a);
    a->mBsPcId = 42;
    a->mProfName = 0xbe;
    a->mUpperBodyEntityId = 0xfff;
    a->mPartsAttached = 25;
    a->mTimers[0] = 1000;
    a->mWeaponState = 10;
    a->mpMorf = gabi::at<void>(morf);
    a->speedF = 6.f;
    a->mSpeedStep = 1.f;
    a->mBreakHealth = 16;
    a->mAcch.m_gnd.mpBgW = 0x4000;
    a->mAcch.m_flags = 0x20;
    for (auto& s : a->mBodySph) {
        s.mStts = &a->mStts;
        s.mObjTg.mSPrm = 3;
        s.mObjCo.mSPrm = 0x75;
        s.mSph.mRadius = 25.f;
    }
    a->mBodySph[0].mSph.mRadius = 45.f;
    StalfosHD::stMorf(morf).mFrame = 12.f;
    StalfosHD::stActor(linkAddr).current.pos.set(0,0,5000);
    checks = damage = submitted = sounds = 0;
    moving = false;
    floorY = 0;
    wallZ = 100000;
    phase(false);
}
static void mid() { hybrid::midpoint(a,l_HIO,cc_j_no); }
static void closeWalk() {
    phase(true);
    const auto* m = hybrid::closing(a);
    CHECK(m);
    if (a->speedF == m->midForward) a->speedF = m->forward;
    m->middle.write(a->old.pos);
    a->mTargetSpeed = 6.f; a->mSpeedStep = 5.f;
    a->mTurnStep = 0x800;
    a->mPlayerPos.copy(StalfosHD::stActor(linkAddr).current.pos);
    speed_pos_calc(a);
    CHECK(!hybrid::closing(a) && t60::dt() == 1.f);
}
#include "hybrid_stalfos_combat.h"
#include "hybrid_stalfos_pose.h"
#include "hybrid_stalfos_handoff.h"
int main(int argc, char** argv) {
    SetErrorMode(3);
    badSweep = argc > 1 && !std::strcmp(argv[1],"stale-origin");
    duplicate = argc > 1 && !std::strcmp(argv[1],"double-damage");
    for (u32 page : {0u,0x10000u,0x20000u,0x30000u,0x10180000u,0x101f0000u,0x10470000u,0x104a0000u,0x104b0000u})
        CHECK(VirtualAlloc(PPC_MEM_BASE+page,65536,0x3000,4) == PPC_MEM_BASE+page);
    Cpu cpu{};
    gabi::cpu = &cpu;
    cpu.r[1] = 0x40000;
    a = gabi::at<st_class>(0x5000);
    StalfosHD::stCalcMatrix() = gabi::at<Mtx34>(0x1000);
    StalfosHD::at<StGameInfoView>(play)->mpPlayer.v = linkAddr;
    StalfosHD::stActor(linkAddr).mProcName = 0xa8;
    StalfosHD::stMorf(morf).mpModel.v = 0x31000;
    StalfosHD::stModel(0x31000).mpNodeData.v = 0x32000;
    StalfosHD::stNodeData(0x32000).mpAnmMtx.v = 0x33000;
    l_HIO.mPatrolSpeed = 6.f;
    l_HIO.mStepStartFrame1 = 9; l_HIO.mStepEndFrame1 = 21;
    l_HIO.mStepStartFrame2 = 44; l_HIO.mStepEndFrame2 = 53;
    setup(); mid();
    CHECK(bodySamples == 7);
    CHECK(submitted == 7 && a->current.pos.z == 3.f);
    closeWalk();
    CHECK(checks == 2 && a->current.pos.z == 6.f);
    setup();
    a->mNoHitTimer = 4;
    for (int i = 0; i < 80; ++i) {
        gabi::store<u32>(0x101ff558,100+i);
        phase(false);
        submitted = 0;
        a->old.pos.copy(a->current.pos);
        CHECK(daSt_Execute(a));
        CHECK(a->current.pos.z == i*6+3 && a->current.pos.y == 0);
        CHECK(a->mFrameCounter == unsigned(i) && a->mTimers[0] == 1000-i);
        CHECK(submitted == (i < 4 ? 0u : 7u));
        if (i==2 || i==4) skipPair();
        phase(true);
        wwhd_t60_dt = .5f;
        a->old.pos.copy(a->current.pos);
        CHECK(daSt_Execute(a));
        CHECK(sweepStart == i*6+3 && a->current.pos.z == i*6+6);
        CHECK(a->current.pos.y == 0 && a->speed.y == (i%2 ? 0 : -5));
        CHECK(a->mFrameCounter == unsigned(i+1) && a->mTimers[0] == 999-i);
        CHECK(a->mNoHitTimer == std::max(3-i,0) && t60::dt() == .5f);
    }
    CHECK(!pictures && !marked);
    // Independent move-first sums. All expected values are exact dyadics.
    for (int frame : {8,9,21,22,43,44,53,54}) {
        setup();
        StalfosHD::stMorf(morf).mFrame = float(frame);
        a->speedF = 4.f;
        const bool walk = frame==9 || frame==21 || frame==44 || frame==53;
        mid();
        CHECK(a->current.pos.z == (walk ? 1.75f : 2.5f));
        CHECK(a->speedF == (walk ? 5.f : 2.f));
        phase(true); wwhd_t60_dt = .5f;
        CHECK(daSt_Execute(a));
        CHECK(a->current.pos.z == 4.f && a->speedF == (walk ? 6.f : 0.f));
    }
    for (int behavior : {3,8,13,18,22,27}) {
        setup();
        a->mActionState = ST_ACTION_FIGHT;
        a->mFightBehavior = behavior;
        a->speedF = behavior < 10 ? -1.f : 8.f;
        mid();
        CHECK(a->current.pos.z == (behavior < 10 ? -.375f : 3.875f));
        CHECK(a->speedF == (behavior < 10 ? -1.5f : 8.5f));
        phase(true); wwhd_t60_dt = .5f;
        CHECK(daSt_Execute(a));
        CHECK(a->current.pos.z == (behavior < 10 ? -1.f : 8.f));
        CHECK(a->speedF == (behavior < 10 ? -2.f : 9.f));
    }
    setup(); StalfosHD::stActor(linkAddr).current.pos.x = 100;
    mid();
    const float halfX = float(std::sin(3.141592653589793/16)) * 3.f;
    CHECK(a->current.pos.x == halfX);
    closeWalk();
    CHECK(a->current.angle.y == 0x800 && a->current.pos.x == 2.f*halfX);
    for (float v : {20.f,-10.f,-45.f,-50.f}) {
        setup(); a->mAcch.m_flags = 0; a->current.pos.y = 128; a->speed.y = v;
        mid();
        CHECK(a->current.pos.y == 128.f + v/2 + (v==-50 ? 0.f : .625f));
        CHECK(a->speed.y == std::max(-50.f,v-2.5f));
        closeWalk();
        CHECK(a->current.pos.y == 128.f + v && a->speed.y == std::max(v-5,-50.f));
    }
    for (float height : {4.f,7.f,11.f}) {
        setup(); a->mAcch.m_flags = 0; a->current.pos.y = height; a->speed.y = -10;
        mid();
        CHECK(a->current.pos.y == std::max(0.f,height-4.375f));
        CHECK(a->speed.y == (height==4 ? 0.f : -12.5f));
        closeWalk();
        CHECK(a->current.pos.y == std::max(0.f,height-10.f));
        CHECK(a->speed.y == (height==11 ? -15.f : 0.f));
        CHECK(bool(a->mAcch.m_flags & 0x20) == (height<10));
    }
    for (float wall : {2.f,4.f,7.f}) {
        setup(); wallZ = wall; mid();
        CHECK(a->current.pos.z == std::min(wall,3.f));
        CHECK(a->mBodySph[0].mSph.mCenter.z == a->current.pos.z);
        if (wall < 3) wallZ = 100; // transient obstruction, cannot recover the lost unit
        closeWalk();
        CHECK(a->current.pos.z == (wall==2 ? 5.f : std::min(6.f,wall)));
    }
    setup(); mid(); a->speed.y = 10.f; a->current.pos.z += 2;
    closeWalk(); CHECK(a->current.pos.z == 8 && a->current.pos.y == 5.625f && a->speed.y == 7.5f);
    setup(); mid(); a->speedF = -4.f;
    phase(true); wwhd_t60_dt = .5f; CHECK(daSt_Execute(a));
    CHECK(a->current.pos.z == 1.f);
    setup(); mid(); phase(true);
    StalfosHD::stActor(linkAddr).current.pos.z = 281;
    CHECK(player_distance(a) == 281 && a->current.pos.z == 3);
    setup(); a->mActionState = ST_ACTION_FIGHT_UNARMED; mid();
    CHECK(!submitted && a->speedF == 5.5f && a->current.pos.z == 3.125f);
    // Blade tip moves past two coincident body spheres. Both reports
    // reach the real reader, which must spend only one damage response.
    for (int contact : {1,2,3}) {
        setup();
        mid();
        CHECK(fork60::stalfos::registered(gabi::ea(a),42));
        for (auto& s : a->mBodySph) CHECK(s.mObjCo.mSPrm == 0x75);
        for (int sample = 1; sample <= 2; ++sample) {
            if (sample == 2) {
                phase(true); wwhd_t60_dt = .5f;
                CHECK(daSt_Execute(a));
                if (duplicate && contact == 1) {
                    // Negative control: replay the unread hit without protection.
                    a->mNoHitTimer = 0;
                    damage_check(a);
                }
                CHECK(damage == unsigned(contact==1));
                CHECK(fork60::stalfos::registered(gabi::ea(a),42));
                for (auto& s : a->mBodySph) {
                    s.mObjTg.mRPrm = 0;
                    s.mSph.mCenter.z = a->current.pos.z;
                }
            }
            const float tip = 3.f*contact + 40.f*(contact-sample);
            for (int i : {1,2}) {
                auto& s = a->mBodySph[i];
                if (std::fabs(tip-s.mSph.mCenter.z) < s.mSph.mRadius) {
                    s.mObjTg.mRPrm = 1;
                    s.mObjTg.mHitObj = 0x14000;
                }
            }
        }
        phase(false); submitted = 0; mid();
        CHECK(submitted == (contact==3 ? 7u : 0u));
        phase(true); wwhd_t60_dt = .5f;
        CHECK(daSt_Execute(a));
        CHECK(damage == unsigned(contact!=3) && sounds == damage);
        CHECK(a->mBreakHealth == (contact==3 ? 16 : 13));
        CHECK(a->mNoHitTimer == (contact==1 ? 4 : contact==2 ? 5 : 0));
    }
    setup(); mid(); phase(true); ++a->mBsPcId;
    CHECK(!hybrid::closing(a) && !fork60::stalfos::registered(gabi::ea(a),43));
    setup(); mid(); phase(false); phase(true);
    CHECK(!hybrid::closing(a) && !fork60::stalfos::registered(gabi::ea(a),42));
    for (bool replacement : {false,true}) {
        setup(); mid();
        skipPair(replacement ? Gap::Menu : Gap::MissedLive);
        if (replacement) ++a->mBsPcId;
        phase(true);
        CHECK(!hybrid::closing(a) && !hybrid::published(a));
        a->current.pos.z=100;
        wwhd_t60_dt=.5f;
        CHECK(daSt_Execute(a) && a->current.pos.z==106);
        phase(false); submitted=0; mid(); CHECK(a->current.pos.z==109 && submitted==7);
        closeWalk(); CHECK(a->current.pos.z==112);
    }
    for (int i=0;i<10;++i) {
        setup();
        switch(i) {
        case 0: a->mActionState = ST_ACTION_BREAK_WAIT; break;
        case 1: a->mActionState = ST_ACTION_UPPER_BODY; break;
        case 2: a->mEnemyIce.mFreezeDuration = 1; break;
        case 3: moving = true; break;
        case 4: mode = 0; break;
        case 5: mode = 2; break;
        case 6: wwhd_t60_dt = 1.f; break;
        case 7: a->mHeadState = 1; break;
        case 8: a->mDeleteRequest = 1; break;
        case 9: a->speed.y = -48.f; break;
        }
        mid(); CHECK(!checks && !submitted && !a->current.pos.z);
        mode = 1;
    }
    combatChecks(argc > 1 ? argv[1] : "");
    poseChecks(argc > 1 ? argv[1] : "");
    handoffChecks(argc > 1 ? argv[1] : "");
    std::puts("Hybrid Stalfos checks passed");
}
