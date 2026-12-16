// Standalone Windows test. Only synthetic guest memory, no game or resources.
// clang++ -std=c++20 -static -O2 -ffp-contract=off -DGABI_GAME_BUILD=1 -DGABI_T60=1
//   -Iruntime/include -Idecomp/wwhd_src/include -Idecomp/tools/verify/include
//   tests/hybrid_body_contact.cpp -o build/hybrid_body_contact.exe
#include "d/d_cc_s.h"
#include "d/fork_contact_server.h"
#include "d/actor/d_a_player_posadd_t60.h"
#include "c/c_damagereaction_posadd_t60.h"
#include <cassert>
#include <cstdio>
extern "C" __declspec(dllimport) void* __stdcall VirtualAlloc(void*, size_t, unsigned long, unsigned long);

using namespace fork60::contact;
void ppc_trap(Cpu*, uint32_t) { std::abort(); }
unsigned owner = 1;
extern "C" unsigned wwhd_fork_hybrid() { return owner; }
unsigned wwhd_t60_steps = 2, wwhd_t60_first = 1, wwhd_t60_tick30 = 0, wwhd_t60_step_counter = 12;
float wwhd_t60_dt = .5f;
int dCcS::GetRank(unsigned w) { return w == 120 ? 5 : w == 50 ? 3 : 7; }
static void near(float x, float y) { assert(std::fabs(x - y) < .00001f); }
int main() {
    assert(VirtualAlloc(PPC_MEM_BASE, 65536, 0x3000, 4) == PPC_MEM_BASE);
    auto* s = gabi::at<dCcS>(0x1000);
    auto* a = gabi::at<dCcD_Cyl>(0x4000);
    auto* b = gabi::at<dCcD_Cyl>(0x4200);
    auto* u = gabi::at<dCcD_Stts>(0x4400);
    auto* v = gabi::at<dCcD_Stts>(0x4500);
    using Row = unsigned char[11];
    auto* ranks = gabi::at<Row>(0x4600);
    ranks[5][7] = 75;
    a->mStts = u;
    b->mStts = v;
    u->m_apid = 11;
    v->m_apid = 22;
    u->m_weight = 120;
    v->m_weight = 200;
    a->mObjCo.mSPrm = 0x73;
    a->mCyl.mRadius = 25.f;
    b->mCyl.mRadius = 55.f;
    a->mCyl.mHeight = 100.f;
    b->mCyl.mHeight = 100.f;
    b->mCyl.mCenter.x = 72.f;
    s->mpObjCo[0] = a;
    s->mObjCoCount = 1;
    s->mpObj[0] = a;
    s->mpObj[1] = b;
    s->mObjCount = 2;
    auto begin = [&](Kind kind, float owed = 0.f, Kind peer = Link) {
        ++wwhd_t60_step_counter;
        wwhd_t60_first = 1;
        wwhd_t60_tick30 = 0;
        b->mObjCo.mSPrm = kind == Chu ? 0x74 : 0x75;
        extra(0x4500, owed * .25f, 0);
        body(kind, b, v, &b->mCyl.mCenter);
        body(peer, a, u, &a->mCyl.mCenter);
        extra(0x4400, -owed * .75f, 0);
        if (kind == Moblin) {
            hit(a,b);
            hit(b,a);
            u->m_cc_move.x = -6.f;
            v->m_cc_move.x = 2.f;
        }
    };
    auto end = [&] {
        solve(s,ranks);
        ++wwhd_t60_step_counter;
        wwhd_t60_first = 0;
        wwhd_t60_tick30 = 1;
    };
    for (Kind kind : {Moblin, Bokoblin, Chu}) {
        begin(kind);
        end();
        owner = 2; // any number of display passes
        near(extra(0x4400,0,0).x,0);
        owner = 1;
        near(extra(0x4400,0,0).x,-6);
        near(extra(0x4500,0,0).x,2);
        near(extra(0x4500,0,0).x,0);
        near(credit(b,&b->mCyl.mCenter,a,&a->mCyl.mCenter,2),kind == Chu ? 0 : 2);
        begin(kind,4);
        end();
        near(extra(0x4400,-3,0).x,kind == Chu ? 0 : -3);
        near(extra(0x4500,1,0).x,kind == Chu ? 0 : 1);
        begin(kind,8);
        end();
        assert(!server.ready);
        begin(kind);
        b->mObjTg.mRPrm = 1;
        end();
        assert(!server.ready);
        b->mObjTg.mRPrm = 0;
        begin(kind);
        a->mObjAt.mSPrm = 1;
        end();
        assert(!server.ready);
        a->mObjAt.mSPrm = 0;
        begin(kind);
        hit(a,b); // second contact or mixed pair
        end();
        assert(!server.ready);
    }
    // Original push (-6,+2), half unspent, plus new travel (-3,+1).
    // Run both actual compensated writers with independent forward motion.
    begin(Moblin,4);
    float p[3]{100,0,0}, q[3]{}, part[3]{-3,0,0};
    const double half[3]{2,0,0}, full[3]{4,0,0};
    lkT60_posAdd(p,half,full,q);
    assert(lkT60_posAddCc(q,part,p));
    auto* dr = t60drPos::begin(1,20,172,0,0,0,0);
    float x = 174, z = 0;
    t60drPos::end(dr,1,8,0,true,2,0,x,z);
    end();
    part[0] += extra(0x4400,-3,0).x;
    lkT60_posAdd(p,half,full,q);
    assert(lkT60_posAddCc(q,part,p));
    near(p[0],95);
    dr = t60drPos::begin(1,20,x,z,0,0,0);
    t60drPos::end(dr,1,8,0,true,2 + extra(0x4500,1,0).x,0,x,z);
    near(x,177);
    begin(Moblin, 4, Moblin);
    end();
    near(extra(0x4500,1,0).x,1);
    near(extra(0x4400,-3,0).x,-3);
    begin(Bokoblin);
    b->mCyl.mCenter.y = 200.f;
    server.find(0x4500)->y = 200.f;
    end();
    assert(!server.ready);
    b->mCyl.mCenter.y = 0.f;
    // Actual rank combinations in addition to synthetic 75/25 contacts.
    ranks[5][3] = 10;
    ranks[5][7] = 90;
    v->m_weight = 50;
    begin(Chu);
    end();
    near(extra(0x4400,0,0).x, -.8f);
    near(extra(0x4500,0,0).x, 7.2f);
    auto remaining = [&] { return credit(b,&b->mCyl.mCenter,a,&a->mCyl.mCenter,8.f); };
    near(remaining(), .8f);
    wwhd_fork_contact_clip(0x4500, -4, 0);
    near(remaining(), 4.8f);
    wwhd_fork_contact_clip(0x4500, -9, 0);
    near(remaining(), 8);
    v->m_weight = 200;
    begin(Bokoblin);
    end();
    near(extra(0x4400,0,0).x,-7.2f);
    near(extra(0x4500,0,0).x,.8f);
    begin(Moblin);
    end();
    v->m_apid = 33;
    near(extra(0x4400,0,0).x,0);
    near(extra(0x4500,0,0).x,0);
    ++wwhd_t60_step_counter;
    near(extra(0x4400,0,0).x,0);
    begin(Bokoblin);
    end();
    owner = 0;
    near(extra(0x4400,0,0).x,0);
    owner = 1;
    wwhd_t60_steps = 4;
    near(extra(0x4400,0,0).x,0);
    std::puts("Hybrid body contact passed");
}
