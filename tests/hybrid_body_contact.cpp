// Run tests/hybrid_body_contact.ps1. All colliders, positions, actor IDs
// and rank entries below are synthetic. No game, data or guest calls.
#include "d/d_cc_s.h"
#include "d/actor/d_a_cc.h"
#include "d/fork_contact_server.h"
#include "d/actor/d_a_player_posadd_t60.h"
#include "c/c_damagereaction_posadd_t60.h"
#include "c/c_damagereaction_push_t60.h"
#include <cstdio>
extern "C" __declspec(dllimport) unsigned __stdcall SetErrorMode(unsigned);
extern "C" __declspec(dllimport) void* __stdcall VirtualAlloc(void*, size_t, unsigned long, unsigned long);

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "check failed at line %d: %s\n", __LINE__, #x); std::exit(1); } } while (0)
using namespace fork60::contact;
void ppc_trap(Cpu*, uint32_t) { std::exit(1); }
unsigned owner = 1, held = 0;
extern "C" unsigned wwhd_fork_hybrid() { return owner; }
extern "C" int wwhd_t60_held(unsigned id) { return id == held; }
unsigned wwhd_t60_steps = 2, wwhd_t60_first = 1, wwhd_t60_tick30 = 0, wwhd_t60_step_counter = 12;
float wwhd_t60_dt = .5f;
static unsigned t60dr_frame() { return wwhd_t60_step_counter/2; }
static unsigned bk_t60_frame_tag() { return t60dr_frame(); }
static unsigned calls;
namespace gabi {
static void correctionCallback(u32, dCcS*, dCcD_GObjInf*, dCcD_GObjInf*) { ++calls; }
}
static void addCenter(const cXyz* p, const cXyz* d, cXyz* out) {
    out->set(p->x+d->x, p->y+d->y, p->z+d->z);
}
void cCcD_Stts_PlusCcMoveHD(cCcD_Stts* st, float x, float y, float z) {
    auto& p = st->m_cc_move;
    p.set(p.x+x,p.y+y,p.z+z);
}
using Ranks = unsigned char[11][11];
#define rank_tbl (*gabi::at<Ranks>(0x7000))
#define call_ptr correctionCallback
#define PSVECAdd addCenter
#define std_sqrtf std::sqrt
#include "body.inc"
#undef call_ptr
#undef PSVECAdd
#undef std_sqrtf

// One ulp at 128 (the largest path here lies in [128,256)). The exact
// dyadic cases below also use equality. Reject nonfinite coordinates.
static void near(float got, float expected) {
    const float ulp = std::nextafter(128.f,129.f)-128.f;
    if (!(std::fabs(got-expected) <= ulp)) {
        std::fprintf(stderr,"got %.9g expected %.9g\n",got,expected);
        std::exit(1);
    }
}
static void check(XZ got, float x = 0, float z = 0) { near(got.x,x); near(got.z,z); }
static dCcS* s;
static void phase(bool closing, unsigned skip = 1) {
    wwhd_t60_step_counter += skip;
    wwhd_t60_tick30 = closing;
    wwhd_t60_first = !closing;
    s->mObjCount = 0;
    s->mObjCoCount = 0;
}
static void fresh() {
    phase(false, 6 + (wwhd_t60_step_counter & 1));
    calls = 0;
}
struct Actor {
    dCcD_Cyl* c;
    dCcD_Stts* st;
    Kind kind;
    Actor(unsigned i, Kind k, float x, float z = 0) :
        c(gabi::at<dCcD_Cyl>(i < 8 ? 0x4000 + i*0x200 : 0x10000 + i*0x200)),
        st(gabi::at<dCcD_Stts>(i < 8 ? 0x5000 + i*0x100 : 0x40000 + i*0x100)), kind(k) {
        c->mObjAt.mSPrm = c->mObjAt.mRPrm = c->mObjTg.mRPrm = 0;
        c->mStts = st;
        st->m_apid = 11*(i+1);
        st->mp_actor = gabi::at<fopAc_ac_c>(i < 8 ? 0x6000 + i*0x100 : 0x60000 + i*0x100);
        gabi::store<unsigned>(gabi::ea(st->mp_actor.get())+4,st->m_apid);
        st->m_weight = k == Link ? 120 : 200;
        c->mObjCo.mSPrm = k == Link ? 0x73 : k == Chu ? 0x74 : 0x75;
        c->mCyl.mRadius = k == Link ? 25.f : 55.f;
        c->mCyl.mHeight = 100;
        c->mCyl.mCenter.set(x,0,z);
        clear();
    }
    void clear() { st->m_cc_move.set(0,0,0); }
    XZ raw() const { return {st->m_cc_move.x,st->m_cc_move.z}; }
    XZ move(XZ owed = {}, float* whole = nullptr) {
        return extra(gabi::ea(st),owed.x,owed.z,whole);
    }
    void publish(bool eligible = true) {
        body(kind,c,st,&c->mCyl.mCenter,eligible);
        int n = s->mObjCount;
        s->mpObj[n] = c;
        s->mObjCount = n+1;
        if (kind == Link || kind == Moblin) {
            n = s->mObjCoCount;
            s->mpObjCo[n] = c;
            s->mObjCoCount = n+1;
        }
    }
    void start(XZ owed = {}) { check(move(owed)); publish(); }
};
// Independent cylinder overlap from the current centers. No callbacks or
// movement are fabricated for a miss. SetPosCorrect advances both centers.
static void collide(Actor& a, Actor& b) {
    auto& u = a.c->mCyl;
    auto& v = b.c->mCyl;
    const double d = std::hypot(double(u.mCenter.x)-v.mCenter.x,double(u.mCenter.z)-v.mCenter.z);
    const double depth = double(u.mRadius)+v.mRadius-d;
    if (depth <= 0) return;
    s->SetPosCorrect(a.c,&u.mCenter,b.c,&v.mCenter,float(depth));
    if (!t60::tick30()) { hit(a.c,b.c); hit(b.c,a.c); }
}
static void finish() {
    const auto before = calls;
    s->MoveAfterCheck();
    s->MoveAfterCheck();
    CHECK(before == calls);
    phase(true);
}

static void isolated() {
    for (Kind kind : {Moblin, Bokoblin, Darknut, Chu}) {
        fresh();
        Actor a(0,Link,0), b(1,kind,72);
        b.start(); a.start();
        if (kind == Moblin) collide(a,b);
        finish();
        owner = 2;
        check(a.move());
        owner = 1;
        check(a.move(),-3);
        check(b.move(),1);
        check(b.move());
        // Exit before the next Move doesn't erase valid displacement.
        b.c->mCyl.mCenter.x = 100;
        phase(false);
        check(b.move(),1);
        check(a.move(),-3);
        check(a.move());
        phase(true);
        check(a.move()); check(b.move());
        for (int control = 0; control < 5; ++control) {
            fresh();
            b.c->mCyl.mCenter.x = 72;
            a.c->mCyl.mCenter.x = 0;
            a.start(); b.start();
            if (kind == Moblin) collide(a,b);
            if (control == 0) b.c->mObjTg.mRPrm = 1;
            if (control == 1) a.c->mObjAt.mRPrm = 1;
            if (control == 2) hit(a.c,b.c); // unmatched second hit
            if (control == 3) b.c->mObjCo.mSPrm = b.c->mObjCo.mSPrm | 0x100;
            if (control == 4) held = 22;
            finish();
            check(a.move()); check(b.move());
            held = 0;
            b.c->mObjTg.mRPrm = a.c->mObjAt.mRPrm = 0;
            b.c->mObjCo.mSPrm = b.c->mObjCo.mSPrm & ~0x100u;
        }
    }
    for (Kind k : {Bokoblin,Darknut,Chu}) {
        for (float d : {80.125f,80.f,75.f,81.f,75.f}) {
            fresh();
            Actor a(0,Link,0), b(1,k,d == 75 ? 45.f : d,d == 75 ? 60.f : 0);
            a.start(); b.start();
            finish();
            const bool overlap = d < 80;
            check(a.move(),overlap ? -1.125f : 0,overlap ? -1.5f : 0);
            check(b.move(),overlap ? .375f : 0,overlap ? .5f : 0);
            phase(false);
            check(a.move(),overlap ? -1.125f : 0,overlap ? -1.5f : 0);
            check(b.move(),overlap ? .375f : 0,overlap ? .5f : 0);
        }
    }
    fresh();
    Actor a(0,Link,0), b(1,Bokoblin,72);
    b.c->mCyl.mCenter.y = 101;
    a.start(); b.start(); finish();
    check(a.move()); check(b.move());

    // Shallow, deep and coincident cylinder centers. Both implementations
    // should retain the 90/10 split and the native +X coincident fallback.
    rank_tbl[5][7] = 90;
    for (Kind k : {Moblin,Bokoblin,Darknut}) {
        for (float gap : {79.875f,72.f,8.f,0.f}) {
            fresh();
            Actor link(0,Link,0), enemy(1,k,gap);
            link.start(); enemy.start();
            if (k == Moblin) collide(link,enemy);
            finish();
            check(enemy.move(),.05f*(80-gap));
            check(link.move(),-.45f*(80-gap));
        }
    }
    rank_tbl[5][7] = 75;
}

static void chain() {
    // AB depth 8 -> -6,+2. The correction changes BC depth 2 to 4
    // before BC is sampled. B's zero total cannot identify either pair.
    for (Kind k : {Moblin,Bokoblin,Darknut}) {
        fresh();
        Actor a(0,Link,0), b(1,Moblin,72), c(2,k,180);
        a.start(); b.start(); c.start();
        collide(a,b);
        CHECK(b.c->mCyl.mCenter.x == 74);
        if (k == Moblin) collide(b,c);
        finish();
        CHECK(calls == (k == Moblin ? 2u : 1u));
        check(b.raw(), k == Moblin ? 0 : 2);
        check(c.raw(), k == Moblin ? 2 : 0);
        check(c.move(),1); check(b.move()); check(a.move(),-3);
        check(c.move()); check(a.move());
        phase(false);
        check(a.move(),-3); check(b.move()); check(c.move(),1);
        phase(true);
        check(c.move()); check(b.move()); check(a.move());
    }
    // All Moblins. A stale C cancels only BC. AB must still move B.
    fresh();
    Actor a(0,Moblin,0), b(1,Moblin,102), c(2,Moblin,210);
    a.start(); b.start(); c.start();
    collide(a,b); collide(b,c); finish();
    c.st->m_apid = 99;
    check(a.move(),-2); check(b.move(),2); check(c.move());
    c.st->m_apid = 33;
    phase(false);
    check(c.move()); check(b.move(),2); check(a.move(),-2);
    fresh();
    Actor link(0,Link,0), left(1,Bokoblin,-72), right(2,Bokoblin,72);
    link.start(); left.start(); right.start();
    finish();
    // The left probe displaces Link +6. Right depth is then 14.
    check(link.move(),-2.25f); check(left.move(),-1); check(right.move(),1.75f);
    CHECK(link.c->mCyl.mCenter.x == 0 && calls == 0);
    check(link.raw()); check(right.raw()); check(left.raw());

    // AC is initially clear. A simultaneous hit on B disqualifies the
    // correction that would have moved A into C. Keep the native write.
    fresh();
    Actor u(0,Link,0), v(1,Moblin,72), w(2,Bokoblin,-82);
    u.start(); v.start(); w.start();
    collide(u,v);
    v.c->mObjTg.mRPrm = 1;
    finish();
    check(u.move()); check(v.move()); check(w.move());
    check(u.raw(),-6); check(v.raw(),2); check(w.raw());
    v.c->mObjTg.mRPrm = 0;

    // Missing cylinders in actor order. AB at 102 pushes B to 106,
    // making BC six deep. A group mask can forbid both contacts.
    for (bool masked : {false,true}) {
        fresh();
        Actor first(0,Bokoblin,0), mid(1,Bokoblin,102), last(2,Bokoblin,210);
        if (masked) mid.c->mObjCo.mSPrm = 1;
        first.start(); mid.start(); last.start(); finish();
        check(mid.move(),masked ? 0 : .5f);
        check(last.move(),masked ? 0 : 1.5f);
        check(first.move(),masked ? 0 : -2);
        CHECK(first.c->mCyl.mCenter.x == 0 && mid.c->mCyl.mCenter.x == 102 &&
              last.c->mCyl.mCenter.x == 210 && calls == 0);
    }
}

static void crossing() {
    // Relative path (x, -40 + 80t), t in stock ticks. At x=72 the
    // analytic interval is (0.0641,0.9359). Only the midpoint is inside.
    // At x=80.125 even the closest point misses. Re-enter after exit.
    for (float x : {72.f,80.125f,72.f}) {
        fresh();
        Actor link(0,Link,0), enemy(1,Moblin,x,-40);
        CHECK(std::hypot(x,40.f) > 80.f);
        link.start(); enemy.start();
        enemy.c->mCyl.mCenter.z = 0;
        collide(link,enemy);
        finish();
        const bool touch = x < 80;
        CHECK(calls == unsigned(touch));
        const float dx = touch ? -3.f : 0, ex = touch ? 1.f : 0;
        check(link.move(),dx); check(enemy.move(),ex);
        link.c->mCyl.mCenter.set(dx,0,0);
        enemy.c->mCyl.mCenter.set(x+ex,0,40);
        link.clear(); enemy.clear();
        collide(link,enemy);
        check(link.raw()); check(enemy.raw());
        phase(false);
        check(enemy.move(),ex); check(link.move(),dx);
        phase(true);
        check(link.move()); check(enemy.move());
    }
}

static void debts() {
    // Closing-only contact starts on the original path. AB owes (-3,+1)
    // next midpoint. AC's independent Z correction must remain intact.
    fresh();
    Actor a(0,Link,0), b(1,Moblin,72), c(2,Moblin,-6,72);
    a.start(); b.start(); c.start(); finish();
    check(a.move()); check(b.move()); check(c.move());
    collide(a,b); collide(a,c);
    check(a.raw(),-6,-6); check(b.raw(),2); check(c.raw(),0,2);
    phase(false);
    a.start({-3,-3}); b.start({1,0}); c.start({0,1});
    a.clear(); b.clear(); c.clear();
    // Same depth in X, exactly the outstanding depth in Z. Reverse AB.
    a.c->mCyl.mCenter.set(0,0,0);
    b.c->mCyl.mCenter.set(72,0,0);
    c.c->mCyl.mCenter.set(-6,0,76);
    collide(b,a); collide(a,c); finish();
    check(a.move({-3,-3}),-1.5f); check(b.move({1,0}),.5f); check(c.move({0,1}));
    // Closing depth 2 is fully covered by the second installment. Keep
    // the center correction for the next Co query, but no new push.
    a.clear(); b.clear(); c.clear();
    a.c->mCyl.mCenter.set(0,0,0); b.c->mCyl.mCenter.x = 78;
    collide(a,b);
    check(a.raw()); check(b.raw());
    near(a.c->mCyl.mCenter.x,-1.5f);
    phase(false);
    check(a.move(),-1.5f); check(b.move(),.5f); check(c.move());
    // Unknown nonzero push has no trusted pair history. It stays native.
    fresh();
    a.start({-3,0}); b.start({1,0});
    a.c->mCyl.mCenter.x = 0; b.c->mCyl.mCenter.x = 72;
    collide(a,b); finish();
    check(a.move()); check(b.move());
    check(a.raw(),-6); check(b.raw(),2);

    // A separate closing source pushes Link in the same direction as
    // the contact. Debiting the aggregate would erase 2 units of AB.
    fresh();
    Actor link(0,Link,0), mob(1,Moblin,72), other(2,Moblin,74-16.f/3.f);
    link.start(); mob.start(); finish();
    check(link.move()); check(mob.move());
    collide(link,mob);
    collide(link,other);
    check(link.raw(),-10);
    phase(false);
    link.start(link.raw()*.5f); mob.start(mob.raw()*.5f);
    link.clear(); mob.clear();
    link.c->mCyl.mCenter.x = 0;
    mob.c->mCyl.mCenter.x = 72;
    collide(link,mob); finish();
    check(link.move({-5,0}),-1.5f); check(mob.move({1,0}),.5f);
}

static void clipping() {
    fresh();
    Actor a(0,Link,0), b(1,Chu,72);
    b.st->m_weight = 50;
    a.start(); b.start(); finish();
    check(a.move(),-.4f); check(b.move(),3.6f);
    auto remainingDepth = [&] {
        return credit(b.c,&b.c->mCyl.mCenter,a.c,&a.c->mCyl.mCenter,8);
    };
    near(remainingDepth(),4.4f);
    wwhd_fork_contact_clip(0x5100,3,0);
    near(remainingDepth(),4.4f);
    wwhd_fork_contact_clip(0x5100,-9,0);
    near(remainingDepth(),8);
    wwhd_fork_contact_clip(0x5100,-2,0);
    near(remainingDepth(),6.4f);
    // Link moved .4. Chu's stale cylinder omits 1.6 of actual travel.
    // Depth 7.6 - 1.6 - 4 outstanding = 2 owed by the closing Move.
    a.c->mCyl.mCenter.x = -.4f;
    b.c->mObjCo.mSPrm = 0x75;
    collide(a,b);
    check(a.raw(),-.2f); check(b.raw(),1.8f);
    phase(false);
    check(a.move({-.1f,0}),-.4f); check(b.move({.9f,0}),3.6f);

    for (float clip : {0.f,-1.f,-4.f,1.f}) {
        fresh();
        Actor link(0,Link,0), chu(1,Chu,72);
        link.start(); chu.start(); finish();
        check(link.move(),-3); check(chu.move(),1);
        phase(false);
        // The second installment runs before the actor publishes its
        // checked center. The closing shape still holds the starting 73.
        check(link.move(),-3); check(chu.move(),1);
        wwhd_fork_contact_clip(0x5100,clip,0);
        link.c->mCyl.mCenter.x = -6;
        chu.c->mCyl.mCenter.x = 74 + clip;
        link.publish(); chu.publish();
        // At the clipped position a new contact is possible. Suppress
        // that independent sample to isolate the prior paid travel.
        chu.c->mObjTg.mRPrm = 1;
        finish();
        chu.c->mObjTg.mRPrm = 0;
        check(link.move()); check(chu.move());
        chu.c->mCyl.mCenter.x = 73;
        chu.c->mObjCo.mSPrm = 0x75;
        collide(link,chu);
        check(link.raw(),clip < 0 ? -.75f : 0);
        check(chu.raw(),clip < 0 ? .25f : 0);
    }
}

static void registration() {
    // A windup by itself is harmless. Test actual source and victim hits
    // on both shared and distinct statuses, including a reused owner.
    for (int mode = 0; mode < 6; ++mode) {
        fresh();
        Actor link(0,Link,0), mob(1,Moblin,72), guard(2,Moblin,200);
        link.c->mObjAt.mSPrm = 1;
        link.st->m_dmg = 3;
        mob.st->m_dmg = 7;
        link.start(); mob.start();
        link.publish(); mob.publish();
        if (mode == 1 || mode == 2) guard.c->mStts = mob.st;
        else {
            guard.st->mp_actor = mob.st->mp_actor;
            if (mode != 5) guard.st->m_apid = mob.st->m_apid;
        }
        guard.c->mObjAt.mSPrm = 1;
        if (mode == 1 || mode == 3 || mode == 5) guard.c->mObjAt.mRPrm = 1;
        if (mode == 2 || mode == 4) guard.c->mObjTg.mRPrm = 1;
        s->mpObj[4] = guard.c;
        s->mObjCount = 5;
        collide(link,mob);
        finish();
        const bool valid = mode == 0 || mode == 5;
        check(link.move(),valid ? -3 : 0); check(mob.move(),valid ? 1 : 0);
        check(link.raw(),-6); check(mob.raw(),2);
        CHECK(calls == 1 && link.st->m_dmg == 3 && mob.st->m_dmg == 7);
        CHECK(guard.c->mObjAt.mSPrm == 1 && link.c->mObjAt.mSPrm == 1);
        phase(false);
        check(mob.move(),valid ? 1 : 0); check(link.move(),valid ? -3 : 0);
    }
    // Duplicate Link registration must not repeat the left probe after
    // the right probe moved Link back across it. A different publication
    // on the same status is ambiguous and must not replace the owner.
    for (bool conflict : {false,true}) {
        fresh();
        Actor a(0,Link,0), b(1,Bokoblin,-72), c(2,Bokoblin,72), d(3,Link,0);
        a.start(); b.start(); c.start(); a.publish();
        if (conflict) body(Link,d.c,a.st,&d.c->mCyl.mCenter);
        finish();
        check(a.move(),conflict ? 0 : -2.25f);
        check(b.move(),conflict ? 0 : -1);
        check(c.move(),conflict ? 0 : 1.75f);
        CHECK(!calls);
    }
    // Repeating AB after a third shape moves B back into A is a real
    // second native contribution, not another claim on the same tail.
    {
        fresh();
        Actor a(0,Moblin,0), b(1,Moblin,102), other(2,Moblin,210);
        a.start(); b.start(); collide(a,b); finish();
        check(a.move(),-2); check(b.move(),2);
        a.clear(); b.clear();
        a.c->mCyl.mCenter.x = 0; b.c->mCyl.mCenter.x = 102;
        collide(a,b);     // 8 deep, 4 still coming. A=-4 B=106.
        collide(b,other); // B moves back by 3.
        collide(b,a);     // 3 deep in reverse order.
        check(a.raw(),-3.5f); check(b.raw(),.5f); check(other.raw(),3);
        s->MoveAfterCheck();
        phase(false);
        check(a.move({-1.75f,0}),-2); check(b.move({.25f,0}),2);
        a.clear(); b.clear();
        a.c->mCyl.mCenter.x = 0; b.c->mCyl.mCenter.x = 102;
        a.publish(); b.publish(); collide(a,b); finish();
        // AB owes 3.5, including both contributions but excluding BC.
        check(a.move({-1.75f,0}),-1.125f); check(b.move({.25f,0}),1.125f);
        CHECK(calls == 5);
    }
    // A nonparticipant advances a center between two native pairs.
    // Preserve AB. Never replay the BC contact implied by that advance.
    fresh();
    Actor a(0,Moblin,0), b(1,Moblin,102), other(2,Moblin,4), c(3,Moblin,218);
    a.start(); b.start(); c.start();
    collide(a,b); // B = 106
    collide(other,b); // B = 110
    collide(b,c); // B = 109
    finish();
    check(a.move(),-2); check(b.move(),2); check(c.move());
    check(a.raw(),-4); check(other.raw(),-4); check(b.raw(),7); check(c.raw(),1);
    CHECK(calls == 3);
}

static void external() {
    // X and Z additions outside the server must stay in the writer.
    // AB had no prior contact. A displacement of unknown provenance on
    // a recorded pair instead precludes a reliable second installment.
    for (int priorTouch : {0,1,2}) {
        fresh();
        Actor a(0,Link,0), b(1,Bokoblin,90);
        a.start(); b.start(); finish();
        check(a.move()); check(b.move());
        if (priorTouch == 1) {
            b.c->mCyl.mCenter.x = 72;
            collide(a,b);
        }
        if (priorTouch != 2) s->MoveAfterCheck();
        phase(false);
        a.c->mCyl.mCenter.x = 0; b.c->mCyl.mCenter.x = 72;
        a.start({-5,4}); b.start({1,-2});
        finish();
        float whole[3]{-10,7,8}, other[3]{2,6,-4};
        check(a.move({-5,4},whole),priorTouch ? 0 : -3);
        check(b.move({1,-2},other),priorTouch ? 0 : 1);
        CHECK(whole[0] == (priorTouch ? -10 : -13) && whole[1] == 7 && whole[2] == 8);
        CHECK(other[0] == (priorTouch ? 2 : 3) && other[1] == 6 && other[2] == -4);
        phase(false);
        check(b.move(),priorTouch ? 0 : 1); check(a.move(),priorTouch ? 0 : -3);
    }
}

static void transitions() {
    // Old halves are fixed. A new 90/10 rank must only divide the two
    // units left after the outstanding four, in either actor order.
    for (bool reverse : {false,true}) {
        fresh();
        Actor link(0,Link,0), enemy(1,Bokoblin,72);
        link.start(); enemy.start(); finish();
        enemy.st->m_weight = 50;
        enemy.c->mObjCo.mSPrm = 0x79; // still a valid Co group
        check(enemy.move(),1); check(link.move(),-3);
        link.c->mCyl.mCenter.x = -3;
        enemy.c->mCyl.mCenter.x = 71;
        rank_tbl[3][5] = 90;
        if (reverse) collide(enemy,link); else collide(link,enemy);
        check(link.raw(),-.2f); check(enemy.raw(),1.8f);
        s->MoveAfterCheck();
        phase(false);
        check(link.move({-.1f,0}),-3); check(enemy.move({.9f,0}),1);
    }
    // A disabled closing body cancels the tail even if it immediately
    // re-enters. A new probe may then separate the new overlap.
    {
        fresh();
        Actor a(0,Link,0), b(1,Bokoblin,72);
        a.start(); b.start(); finish();
        check(a.move(),-3); check(b.move(),1);
        b.c->mObjCo.mSPrm = 0x74;
        s->MoveAfterCheck();
        b.c->mObjCo.mSPrm = 0x75;
        phase(false);
        a.start(); b.start(); finish();
        check(b.move(),1); check(a.move(),-3);
    }
    // A 3D closing correction is native-only even if both shapes
    // become planar again. Don't infer an unrelated external write.
    {
        fresh();
        Actor a(0,Link,0), b(1,Bokoblin,90);
        a.start(); b.start(); finish();
        check(a.move()); check(b.move());
        b.c->mCyl.mCenter.x = 72;
        a.c->mObjCo.mSPrm = 0xf3; b.c->mObjCo.mSPrm = 0xf5;
        collide(a,b); check(a.raw(),-6); check(b.raw(),2);
        s->MoveAfterCheck();
        phase(false);
        a.c->mObjCo.mSPrm = 0x73; b.c->mObjCo.mSPrm = 0x75;
        a.c->mCyl.mCenter.x = 0; b.c->mCyl.mCenter.x = 72;
        a.start({-3,0}); b.start({1,0}); finish();
        check(a.move({-3,0})); check(b.move({1,0}));
    }
    // Chu switched out of ordinary movement after the first payment.
    // Only identity and BG correction remain available for the tail.
    for (int control = 0; control < 4; ++control) {
        fresh();
        Actor link(0,Link,0), chu(1,Chu,72);
        link.start(); chu.start(); finish();
        check(chu.move(),1); check(link.move(),-3);
        phase(false);
        check(link.move(),-3); check(chu.move(),1);
        const float clip = control == 1 ? -.5f : 0;
        wwhd_fork_contact_clip(gabi::ea(chu.st),clip,0);
        link.c->mCyl.mCenter.x = -6;
        chu.c->mCyl.mCenter.x = 73; // stale before the tail
        link.publish(false); chu.publish(false);
        finish();
        check(link.move()); check(chu.move());
        chu.c->mObjCo.mSPrm = 0x75;
        if (control == 2) chu.st->m_apid = 33;
        if (control == 3) phase(true,2);
        collide(chu,link);
        const float unpaid = control >= 2 ? 1 : -clip;
        check(link.raw(),-.75f * unpaid); check(chu.raw(),.25f * unpaid);
    }
    // Cancellation between consumers cannot undo the first one's
    // travel. Retain its clip credit, cancel both unconsumed halves.
    fresh();
    Actor link(0,Link,0), chu(1,Chu,72);
    link.start(); chu.start(); finish();
    check(chu.move(),1);
    link.c->mObjCo.mSPrm = 0x173;
    check(link.move());
    link.c->mObjCo.mSPrm = 0x73;
    chu.c->mObjCo.mSPrm = 0x75;
    collide(link,chu);
    check(link.raw(),-5.25f); check(chu.raw(),1.75f);
    phase(false);
    check(chu.move()); check(link.move());
}

static void mixed() {
    for (Kind k : {Moblin,Bokoblin,Darknut,Chu}) {
        for (bool reverse : {false,true}) {
            fresh();
            Actor a(0,k,0), b(1,Chu,102);
            if (reverse) { b.start(); a.start(); } else { a.start(); b.start(); }
            finish();
            check(b.move(),2); check(a.move(),-2);
            // Non-Chu shapes already show the first half. Chu shapes
            // omit both moves and lose one unit to each opposing clip.
            const bool both = k == Chu;
            if (!both) a.c->mCyl.mCenter.x = -2;
            else wwhd_fork_contact_clip(gabi::ea(a.st),1,0);
            wwhd_fork_contact_clip(gabi::ea(b.st),-1,0);
            b.c->mObjCo.mSPrm = a.c->mObjCo.mSPrm = 0x75;
            if (reverse) collide(b,a); else collide(a,b);
            const float residual = both ? 1.f : .5f;
            check(b.raw(),residual); check(a.raw(),-residual);
            CHECK(calls == 1);
            phase(false);
            check(a.move(),-2); check(b.move(),2);
        }
    }
    // Closing-only overlap with Chu: both native halves reach the actor
    // before its stale center catches up. Count them exactly once.
    fresh();
    Actor a(0,Link,0), b(1,Chu,90);
    a.start(); b.start(); finish();
    check(a.move()); check(b.move());
    b.c->mCyl.mCenter.x = 72;
    b.c->mObjCo.mSPrm = 0x75;
    collide(a,b);
    check(a.raw(),-6); check(b.raw(),2);
    s->MoveAfterCheck();
    phase(false);
    a.clear(); b.clear();
    a.c->mCyl.mCenter.x = -3;
    b.c->mCyl.mCenter.x = 73;
    b.c->mObjCo.mSPrm = 0x74;
    a.start({-3,0}); b.start({1,0}); finish();
    check(b.move({1,0})); check(a.move({-3,0}));
    a.c->mCyl.mCenter.x = -6;
    b.c->mCyl.mCenter.x = 72;
    b.c->mObjCo.mSPrm = 0x75;
    collide(a,b);
    check(a.raw()); check(b.raw());
}

static void chuClosing() {
    rank_tbl[3][3]=50;
    enum { crossing, tangent, miss, high, heldActor, disabled, impactHit,
           missing, changed, electric, attacking, maskedAttack, noStep, legacy,
           native, midOnly, both, last };
    for (bool reverse : {false,true}) for (int test=crossing; test<last; ++test) {
        fresh();
        auto* a=gabi::at<cc_class>(0xa000);
        auto* b=gabi::at<cc_class>(0xc000);
        const bool midHit=test==midOnly || test==both;
        auto spend=[](cc_class* i) {
            auto* v=gabi::at<cXyz>(0x7600);
            cc_t60_push_step(i,v);
            auto extraStep=extra(gabi::ea(&i->mStts),.5f*v->x,.5f*v->z);
            return .5f*v->x + extraStep.x;
        };
        for (auto* i : {a,b}) {
            auto& st=i->mStts;
            auto& c=i->mCyl;
            st.m_apid = i==a ? 11 : 22;
            i->actor.mBsPcId=st.m_apid;
            st.mp_actor=&i->actor;
            st.m_weight=50;
            st.m_cc_move.set(0,0,0);
            c.mStts=&st;
            c.mCyl.mRadius=35;
            c.mCyl.mHeight=100;
            c.mObjCo.mSPrm=0x74;
            c.mObjAt.mSPrm=c.mObjAt.mRPrm=c.mObjTg.mRPrm=c.mObjCo.mRPrm=0;
            c.mGObjCo.mSPrm=0;
            c.mCyl.mCenter.set(i==a ? 0 : test==native ? 69 : 71,0,0);
            i->actor.current.pos.set(i==a ? .375f : midHit ? 69.875f : 70.625f,0,0);
            i->mCurrAction=CC_ACTION_NORMAL;
            i->mElectricState=i->mStoneState=0;
            near(spend(i),0);
            s_ccT60AtMasked[gabi::ea(i)]=i==b && test==maskedAttack ? 3 : 2;
            cc_publish_walk(i);
        }
        finish();
        for (auto* i : {a,b}) {
            auto& c=i->mCyl;
            c.mObjCo.mSPrm=0x75;
            if (i!=b || test!=noStep) near(spend(i),midHit ? (i==a ? -.125f : .125f) : 0);
            i->actor.current.pos.set(i==a ? .75f : test==tangent ? 70.75f :
                test==miss || test==midOnly ? 71.f : 70.25f,i==b && test==high ? 101 : 0,0);
            if (i==b && test==electric) i->mElectricState=1;
            if (i==b && test==attacking) c.mObjAt.mSPrm=1;
            if (test==legacy) owner=0;
            s_ccT60AtMasked.erase(gabi::ea(i));
            cc_publish_walk(i);
        }
        s->mpObjCo[reverse]=&a->mCyl;
        s->mpObjCo[!reverse]=&b->mCyl;
        s->mObjCoCount=test==missing ? 1 : 2;
        if (test==heldActor) held=b->mStts.m_apid;
        if (test==disabled) b->mCyl.mObjCo.mSPrm=0x74;
        if (test==impactHit) b->mCyl.mObjTg.mRPrm=1;
        if (test==changed) b->actor.mBsPcId=999;
        // Only the native control has intersecting frame-start cylinders.
        if (test==native)
            s->SetPosCorrect(&a->mCyl,&a->mCyl.mCyl.mCenter,&b->mCyl,&b->mCyl.mCyl.mCenter,1);
        s->MoveAfterCheck();
        s->MoveAfterCheck();
        owner=1;
        const float share=test==native ? .5f : test==crossing ? .25f : test==both ? .125f : 0;
        near(a->mStts.m_cc_move.x,-share);
        near(b->mStts.m_cc_move.x,share);
        CHECK(calls==unsigned(test==native));
        if (test!=native) {
            near(a->mCyl.mCyl.mCenter.x,0);
            near(b->mCyl.mCyl.mCenter.x,71);
            CHECK(!a->mCyl.mObjCo.mRPrm && !b->mCyl.mObjCo.mRPrm);
        }
        held=0;
        phase(false);
        const float next=.5f*share+(midHit ? .125f : 0);
        near(spend(a),-next); near(spend(b),next);
        a->mStts.m_cc_move.set(0,0,0);
        b->mStts.m_cc_move.set(0,0,0);
        phase(true);
        near(spend(a),-.5f*share); near(spend(b),.5f*share);
    }
    // Link's registered center has advanced since the midpoint. Only
    // the walker uses a separate closing position. Check unequal ranks.
    for (bool reverse : {false,true}) {
        fresh();
        Actor link(0,Link,0), chu(1,Chu,61);
        chu.c->mCyl.mRadius=35;
        chu.st->m_weight=50;
        rank_tbl[3][5]=90;
        link.start(); chu.start(); finish();
        check(link.move()); check(chu.move());
        link.c->mCyl.mCenter.x=.5f;
        chu.c->mObjCo.mSPrm=0x75;
        auto* point=gabi::at<cXyz>(0x7600);
        point->set(58.5f,0,0);
        body(Chu,chu.c,chu.st,point);
        s->mpObjCo[reverse]=link.c;
        s->mpObjCo[!reverse]=chu.c;
        s->mObjCoCount=2;
        collide(link,chu);
        s->MoveAfterCheck();
        check(link.raw(),-.2f); check(chu.raw(),1.8f);
        CHECK(!calls);
    }
}
static void capacity() {
    fresh();
    // 90 isolated triples, 270 bodies and 270 contacts. In each triple
    // (0,8,16) -> (-51,59,16) -> (-72.5,59,37.5) -> (-72.5,103.25,-6.75).
    std::vector<Actor> crowd;
    for (unsigned i = 0; i < 270; ++i) {
        crowd.emplace_back(i+8,Bokoblin,float((i/3)*400 + (i%3)*8));
        crowd.back().start();
    }
    finish();
    constexpr float half[] = {-36.25f,47.625f,-11.375f};
    for (unsigned i = 270; i-- > 0;) {
        CHECK(crowd[i].move().x == half[i%3]);
        check(crowd[i].raw());
    }
    phase(false);
    for (unsigned i = 0; i < 270; ++i) CHECK(crowd[i].move().x == half[i%3]);
    CHECK(!calls);
}

static void writers() {
    fresh();
    Actor a(0,Link,100), b(1,Moblin,180);
    float p[3]{100,0,0}, q[3]{}, x = 180, z = 0;
    auto step = [&](double speed, float expectedA, float expectedB) {
        const double half[3]{speed/2,0,0}, full[3]{speed,0,0};
        lkT60_posAdd(p,half,full,q);
        lk_ccMoveStep(&a.st->m_cc_move,.5f);
        float part[3]{a.raw().x + a.move(a.raw()).x,0,0};
        CHECK(lkT60_posAddCc(q,part,p));
        auto* dr = t60drPos::begin(1,t60dr_frame(),x,z,0,0,0);
        float push[3]{}, whole[3]{};
        t60dr_push_step(&b.st->m_cc_move,push,whole);
        auto d = b.move({push[0],push[2]},whole);
        x += push[0] + d.x;
        t60drPos::end(dr,1,0,0,true,whole[0],whole[2],x,z);
        near(p[0],expectedA); near(x,expectedB);
        a.c->mCyl.mCenter.x = p[0];
        b.c->mCyl.mCenter.x = x;
    };
    // Tangency at t=0, independent motion +2 per step, depth 2 at
    // t=.5. At t=1 the closing Move sees depth 3, including 1 unspent.
    step(4,102,180);
    a.publish(); b.publish();
    collide(a,b); finish();
    step(4,103.25f,180.25f);
    a.clear(); b.clear();
    collide(a,b);
    check(a.raw(),-1.5f); check(b.raw(),.5f);
    phase(false);
    // Zero own travel. Both writers spend the last midpoint half plus
    // the first closing half. Only the native closing half remains at t=2.
    step(0,101.75f,180.75f);
    a.publish(); b.publish();
    a.clear(); b.clear();
    collide(a,b); finish();
    step(0,101.f,181.f);
}
static void cancellation() {
    // AB alone creates BC (102 + 110 is tangency before AB). Cancel A
    // before C executes first. An unrelated pair still gets both shares.
    fresh();
    {
        Actor a(0,Moblin,0), b(1,Moblin,102), c(2,Bokoblin,212);
        Actor d(3,Link,400), e(4,Bokoblin,472);
        a.start(); b.start(); c.start(); d.start(); e.start();
        collide(a,b);
        finish();
        held = 11;
        check(c.move()); check(b.move()); check(a.move());
        held = 0;
        check(e.move(),1); check(d.move(),-3);
        phase(false);
        check(a.move()); check(b.move()); check(c.move());
        check(d.move(),-3); check(e.move(),1);
    }
    for (int i=0; i<6; ++i) {
        fresh();
        Actor a(0,Link,0), b(1,Moblin,72);
        a.start(); b.start(); collide(a,b); finish();
        if (i == 0) b.st->m_apid = 33;
        if (i == 1) gabi::store<unsigned>(0x6104,33);
        if (i == 2) b.c->mStts = a.st;
        if (i == 3) ++wwhd_t60_step_counter;
        if (i == 4) held = 22;
        if (i == 5) b.c->mObjCo.mSPrm = 0x175;
        check(a.move()); check(b.move());
        held = 0;
    }
    fresh();
    Actor a(0,Link,0), b(1,Bokoblin,72);
    a.start(); b.start(); finish();
    owner = 0;
    check(a.move()); check(b.move());
    owner = 1;
    wwhd_t60_steps = 4;
    check(a.move()); check(b.move());
    wwhd_t60_steps = 2;
    phase(false);
    check(a.move()); check(b.move());
    // Reuse after the first installment cancels the second on both sides.
    fresh();
    a.start(); b.start(); finish();
    check(a.move(),-3); check(b.move(),1);
    phase(false);
    b.st->m_apid = 33;
    check(b.move()); check(a.move());
}
static void interruptedWriters() {
    for (unsigned scenario : {0u,1u,2u}) {
        fresh();
        Actor a(0,Link,0), b(1,Moblin,72);
        auto* chu = gabi::at<cc_class>(0x9800);
        chu->mStts.m_apid = 33;
        auto* result = gabi::at<cXyz>(0x7600);
        float part[3]{}, whole[3]{};
        auto run = [&](float expected) {
            lk_ccMoveStep(&a.st->m_cc_move,.5f);
            t60dr_push_step(&b.st->m_cc_move,part,whole);
            cc_t60_push_step(chu,result);
            near(a.raw().x,expected); near(part[0],expected);
            near(whole[0],2*expected); near(.5f*result->x,expected);
        };
        a.st->m_cc_move.set(8,0,0); b.st->m_cc_move.set(8,0,0);
        chu->mStts.m_cc_move.set(8,0,0);
        run(4);
        a.clear(); b.clear(); chu->mStts.m_cc_move.set(0,0,0);
        if (scenario == 1) {
            a.st->m_apid = 44; b.st->m_apid = 55; chu->mStts.m_apid = 66;
        }
        phase(true,scenario == 2 ? 3 : 1);
        run(scenario == 0 ? 4 : 0);
    }
}
static void companions() {
    // Medli (Earth Temple) and Makar use rank 9. Against rank 7,
    // the original weight split assigns the entire shift to the enemy.
    rank_tbl[7][9]=100;
    rank_tbl[9][7]=0;
    for (float radius : {20.f,30.f}) for (Kind k : {Moblin,Bokoblin,Darknut})
    for (bool first : {true,false}) for (float depth : {4.f,-.25f}) {
        fresh();
        Actor player(0,Companion,0), enemy(1,k,radius+55-depth);
        player.st->m_weight=0xfe;
        player.c->mCyl.mRadius=radius;
        player.c->mCyl.mHeight=60;
        player.c->mObjTg.mSPrm=5;
        CHECK(player.c->mObjCo.mSPrm==0x75 && s->GetRank(player.st->m_weight)==9);
        if (first) {player.start();enemy.start();}
        else {enemy.start();player.start();}
        finish();
        const float half=depth>0 ? depth/2 : 0;
        check(player.move()); check(enemy.move(),half);
        // Closing overlap only owes the tail. No duplicate native push.
        enemy.c->mCyl.mCenter.x+=half;
        collide(player,enemy);
        check(player.raw()); check(enemy.raw());
        close(); phase(false);
        check(enemy.move(),half); check(player.move());
    }
}

static void plants() {
    fresh();
    Actor a(0,Link,0);
    auto push = [&](unsigned root, float x, float z = 0) {
        XZ v{x,z};
        wwhd_fork_plant(gabi::ea(a.st),gabi::ea(a.c),root,&v);
        return v;
    };
    a.start();
    solve(s, rank_tbl);
    push(1,8); // Eight units inside a trunk. Second probe is a duplicate.
    push(1,8);
    phase(true);
    check(a.move(),4);
    check(a.move());
    close();
    check(push(1,4)); // Four units left. Tail pays exactly that.
    check(push(2,6),6); // Different plant, same normal.
    phase(false);
    check(a.move({3,0}),4);
    a.publish();
    solve(s,rank_tbl);
    push(2,3); // The other three units are already queued by native Co.
    push(3,0,10);
    phase(true);
    check(a.move({3,0}),0,5);
    close();
    check(push(3,0,-2),0,-2); // Crossed to the opposite side.
    phase(false);
    check(a.move({0,-1}),0,5);
    for (int control = 0; control < 5; ++control) {
        fresh();
        a.start();
        if (!control) a.c->mObjTg.mRPrm = 1;
        solve(s,rank_tbl);
        push(1,8);
        if (control==1) held = a.st->m_apid;
        if (control==2) a.st->m_apid = 78;
        phase(true,control==3 ? 3 : 1);
        check(a.move(),control==4 ? 4 : 0);
        if (control==4) held = a.st->m_apid;
        close();
        held=0;
        a.c->mObjTg.mRPrm = 0;
        a.st->m_apid = 11;
        phase(false);
        check(a.move());
    }
}
// Real masks and weights. No attack/target callbacks participate.
static dCcD_Sph* ball(Actor& actor, unsigned index, float x, float y, float radius) {
    auto* c = gabi::at<dCcD_Sph>(0x9000+index*0x200);
    c->mStts = actor.st;
    c->mObjCo.mSPrm = actor.kind==Keese ? 0x25 : 0x75;
    c->mObjAt.mRPrm = c->mObjTg.mRPrm = 0;
    c->mSph.mCenter.set(x,y,0);
    c->mSph.mRadius=radius;
    actor.st->m_weight=50;
    sphere(actor.kind,c,actor.st,&c->mSph.mCenter,radius);
    return c;
}
static void spheres() {
    rank_tbl[3][3]=50;
    rank_tbl[3][5]=90;
    rank_tbl[3][7]=100;
    // Two airborne bodies separated by 12 horizontally and 16 vertically.
    // Spatial distance 20, overlap 8, equal rank. Neither moves in Y.
    for (bool reverse : {false,true}) {
        fresh();
        Actor a(0,Keese,0), b(1,Keese,12);
        check((reverse ? b : a).move());
        check((reverse ? a : b).move());
        auto* p=ball(a,0,0,0,14);
        auto* q=ball(b,1,12,16,14);
        finish();
        check(a.move(),-2); check(b.move(),2);
        CHECK(p->mSph.mCenter.x==0 && q->mSph.mCenter.x==12);
        // One participant's next native sample is reversed in order.
        // The two unpaid shares total four. With depth six, pay only two.
        s->SetPosCorrect(q,&q->mSph.mCenter,p,&p->mSph.mCenter,6.f);
        check(a.raw(),-1); check(b.raw(),1);
        close(); phase(false);
        check(a.move({-.5f,0}),-2); check(b.move({.5f,0}),2);
        check(a.move()); check(b.move());
    }
    // A shared status does not merge seven separate joint centers. Use the
    // native sequential correction as an independent reference, including
    // each previous displacement of Link, before charging either half.
    for (bool reverse : {false,true}) {
        fresh();
        Actor link(0,Link,0), st(1,Skeleton,0);
        if (!reverse) link.start();
        float ref=0;
        for (unsigned i=0;i<7;++i) {
            float x=39.f+i, y=i==0?150.f:60.f;
            auto* joint=ball(st,i,x,y,25);
            sphere(Skeleton,joint,st.st,&joint->mSph.mCenter,25);
            if (y<=125 && x-ref<50) ref-=.1f*(50-(x-ref));
        }
        if (reverse) link.start();
        finish();
        CHECK(ref<0 && calls==0);
        check(link.move(),ref/2); check(st.raw());
        close(); phase(false);
        check(link.move(),ref/2);
        check(st.raw());
    }
    // The skeleton's 90% is never applied by its movement. With a ten-unit
    // overlap Link owes one unit and spends half before the native close.
    // A closing six-unit overlap calls for .6 total, only .1 more.
    for (bool reverse : {false,true}) {
        fresh();
        Actor link(0,Link,0), st(1,Skeleton,0);
        link.start();
        auto* p=ball(st,0,40,60,25);
        finish();
        check(link.move(),-.5f);
        if (reverse) s->SetPosCorrect(p,&p->mSph.mCenter,link.c,&link.c->mCyl.mCenter,6.f);
        else s->SetPosCorrect(link.c,&link.c->mCyl.mCenter,p,&p->mSph.mCenter,6.f);
        check(link.raw(),-.1f);
        close(); phase(false);
        check(link.move({-.05f,0}),-.5f);
    }
    for (int control=0;control<8;++control) {
        fresh();
        Actor a(0,control==0 ? Link : Bokoblin,0), b(1,Keese,0);
        a.start(); check(b.move());
        auto* sphere=ball(b,0,65,control==1 ? 121 : 120,20);
        if (control==2) sphere->mObjCo.mSPrm=0x125;
        if (control==3) sphere->mObjTg.mRPrm=1;
        if (control==4) held=b.st->m_apid;
        finish();
        if (control==5) ++b.st->m_apid;
        if (control==6) sphere->mStts=nullptr;
        check(a.move()); check(b.move(),control==7 ? 5 : 0);
        held=0;
    }
    // Link is outside the Keese collision group even at point blank.
    fresh(); Actor link(0,Link,0), bat(1,Keese,0);
    link.start(); check(bat.move()); ball(bat,0,5,60,80);
    finish(); check(link.move()); check(bat.move());
    for (unsigned mode : {0u,2u}) {
        fresh(); owner=mode;
        ball(bat,0,1,0,80);
        CHECK(server->step!=t60_step_counter());
    }
    owner=1;
}
int main() {
    SetErrorMode(3);
    CHECK(VirtualAlloc(PPC_MEM_BASE,0x80000,0x3000,4) == PPC_MEM_BASE);
    s = gabi::at<dCcS>(0x1000);
    s->__vtbl = gabi::at<cCcS_vtableHD>(0x7400);
    rank_tbl[5][7] = 75;
    rank_tbl[7][5] = 25;
    rank_tbl[7][7] = 50;
    rank_tbl[5][3] = 10;
    isolated();
    chain();
    crossing();
    debts();
    clipping();
    registration();
    external();
    transitions();
    mixed();
    chuClosing();
    capacity();
    writers();
    cancellation();
    interruptedWriters();
    plants();
    companions();
    spheres();
    std::puts("Hybrid body contact passed");
}
