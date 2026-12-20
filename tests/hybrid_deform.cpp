// The guest addresses and actor order are controlled. Registration, the
// passenger server, latch lookup and saved-vertex corrections are production.
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <unordered_map>
#include "d/fork_passengers.h"
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "deform:%d step %u: %s\n", __LINE__, wwhd_t60_step_counter, #x); std::exit(1); } } while (0)
#define WWHD_SIZE(T,n) static_assert(sizeof(T)==n)
#define WWHD_OFFSET(T,m,n) static_assert(offsetof(T,m)==n)
#define T60_EXPORT extern "C"
using u32=unsigned; using u16=unsigned short; using u8=unsigned char;
using s32=int; using s16=short; using s8=signed char; using f32=float; using BOOL=int;
constexpr u32 carrier=0x4000, mesh=0x6000, vertices=0x7000, back=0x7100, data=0x7200, faces=0x7300;
constexpr u32 link=0x8000, enemy=0x9000, arrow=0xa000, hook=0xb000, process=47, slot=7;
static u32 mode=1, held, corrections, callbacks;
extern "C" {
unsigned wwhd_t60_tick30=0, wwhd_t60_steps=2, wwhd_t60_step_counter=0, wwhd_t60_exec_proc=0;
unsigned wwhd_fork_hybrid() { return mode; }
int wwhd_t60_held(unsigned id) { return held==id; }
}
namespace gabi {
alignas(16) unsigned char ram[65536];
template<class T> T* at(u32 p) {
    if (!p) return nullptr;
    if (p==0x100445D0 || p==0x1003CF54 || p==0x10044018 || p==0x10044560) p=0x500;
    CHECK(p+sizeof(T)<=sizeof ram);
    return reinterpret_cast<T*>(ram+p);
}
template<class T> u32 ea(T* p) { return p ? u32(reinterpret_cast<unsigned char*>(p)-ram) : 0; }
template<class T> T load(u32 p) {
    if (p==0x101FF558) return T(wwhd_t60_step_counter/2);
    if (p==0x1046F0B0+0x5B34) return T(link);
    return *at<T>(p);
}
float fmadds(float a,float b,float c) {return std::fma(a,b,c);}
float fnmsubs(float a,float b,float c) {return std::fma(-a,b,c);}
}
template<class T> struct be {
    T value;
    operator T() const {return value;}
    T get() const {return value;}
    be& operator=(T next) {value=next; return *this;}
};
template<class T> struct gptr {
    u32 v;
    T* get() const {return gabi::at<T>(v);}
    T* operator->() const {return get();}
    T& operator[](u32 i) const {return get()[i];}
};
namespace sead {
template<class T> T* elementPtr(T* p,u32 i) {return p+i;}
template<class T> T& elementAt(u32 p,u32 i) {return gabi::at<T>(p)[i];}
}
struct cXyz {float x,y,z; void copy(const cXyz& v) {*this=v;}};
struct csXyz {be<s16> x,y,z;};
struct Mtx34 {float m[3][4];};
struct fopAc_ac_c {};
namespace t60wc {bool isWhole(u32) {return true;}} // persistent marker from an earlier whole frame
#include "views.inc"
namespace BgSystemHD {
struct dBgS {
    cBgS_ChkElm m_chk_element[256];
    u32 Regist(dBgW*,fopAc_ac_c*);
    void ClrMoveFlag();
    void MoveBgCrrPos(cBgS_PolyInfo*,u32,cXyz*,csXyz*,csXyz*);
    void MoveBgTransPos(cBgS_PolyInfo*,u32,cXyz*,csXyz*,csXyz*);
    void MoveBgMatrixCrrPos(cBgS_PolyInfo*,u32,cXyz*,csXyz*,csXyz*);
    void RideCallBack(cBgS_PolyInfo*,fopAc_ac_c*);
};
dBgW* elm_bgw(dBgS* s,u32 i) {return s->m_chk_element[i].m_bgw_base_ptr.get();}
}
using namespace BgSystemHD;
using gabi::at;
u32 dComIfGp_ea() {return 0;}
void JUT_ASSERT_fail(const char*,int,const char*) {std::abort();}
u32 BgAPI_cBgS_Regist(dBgS* s,dBgW* bg,u32 id,fopAc_ac_c* actor) {
    bg->m_id=slot;
    auto& e=s->m_chk_element[slot];
    e.m_bgw_base_ptr.v=gabi::ea(bg); e.m_used=1; e.m_actor_ptr=gabi::ea(actor); e.m_actor_id=id;
    return 0;
}
bool BgAPI_cBgS_ChkPolySafe(dBgS* s,cBgS_PolyInfo* p) {
    const u32 i=p->m_bg_index;
    if (i>=256 || p->m_poly_index==0xffff) return false;
    auto& e=s->m_chk_element[i];
    return e.ChkUsed() && e.m_bgw_base_ptr.v==p->m_bgw && e.m_actor_id==p->m_actor_id;
}
// Translation-only rigid controls. Simulate just the matrix intrinsics
// and scratch allocation under the native null/Typical dispatch.
namespace gabi {
static u32 scratch=0xc000;
template<class T> struct Local {
    u32 p=scratch;
    Local() {scratch+=sizeof(T);}
    ~Local() {scratch=p;}
    T* get() {return at<T>(p);}
    T& operator*() {return *get();}
};
}
BOOL BgAPI_PSMTXInverse(u32 src,u32 dest) {
    at<Mtx34>(dest)->m[0][3]=-at<Mtx34>(src)->m[0][3];
    return 1;
}
void BgAPI_PSMTXMultVec(u32 matrix,u32 src,u32 dst) {
    *at<cXyz>(dst)=*at<cXyz>(src);
    at<cXyz>(dst)->x+=at<Mtx34>(matrix)->m[0][3];
}
namespace background_world {
struct dBgW : BgSystemHD::dBgW {
    void CrrPos(cBgS_PolyInfo*,void*,u32,cXyz*,csXyz*,csXyz*);
    void TransPos(cBgS_PolyInfo*,void*,u32,cXyz*,csXyz*,csXyz*);
};
}
void dispatchCorrection(background_world::dBgW*,void*,cBgS_PolyInfo*,u32,cXyz*,csXyz*,csXyz*);
#include "rigid.inc"
void dispatchCorrection(background_world::dBgW* w,void* owner,cBgS_PolyInfo* p,u32 accept,cXyz* pos,csXyz* a,csXyz* s) {
    CHECK(w->m_crr_func==0x024EE658);
    dBgS_MoveBGProc_Typical(w,owner,p,accept,pos,a,s);
    ++corrections;
}
namespace gabi {
void call_ptr(u32,dBgW*,u32,fopAc_ac_c*) {++callbacks;}
void call_ptr(u32 fn,dBgW* bg,cBgS_PolyInfo* p,u32 actor,u32 accept,cXyz* pos,csXyz* a,csXyz* s) {
    CHECK(actor==carrier && accept);
    if (bg->pm_base) {
        auto* w=at<background_world::dBgW>(ea(bg));
        if (fn==0x024F4484) w->CrrPos(p,nullptr,accept,pos,a,s);
        else {
            CHECK(fn==0x024F44A4);
            w->TransPos(p,nullptr,accept,pos,a,s);
        }
        return;
    } else {
        auto* sv=at<dBgWSv>(ea(bg));
        auto* face=at<BgSvPolyInfo>(ea(p));
        if (fn==0x024F5CBC) sv->CrrPos(face,nullptr,accept,pos,a,s);
        else {
            CHECK(fn==0x024F5F38);
            sv->TransPos(face,nullptr,accept,pos,a,s);
        }
    }
    ++corrections;
}
}
#include "server.inc"

static auto* world=at<dBgS>(0x12a0);
static auto* bg=at<dBgW>(mesh);
static auto* sv=at<dBgWSv>(mesh);
static auto* tri=at<BgSvTri>(faces);
static auto* v=at<cXyz>(vertices);
static cBgS_PolyInfo* poly(u32 who) {return at<cBgS_PolyInfo>(who+0x600);}
static cXyz& pos(u32 who) {return *at<cXyz>(who+(who==arrow?0x7c0:0x314));}
static cXyz& old(u32 who) {return *at<cXyz>(who+0x300);}
static void step() {
    world->ClrMoveFlag();
    ++wwhd_t60_step_counter;
    wwhd_t60_tick30^=1;
}
// The three corners translate, rise and shear. A point with material
// coordinates (u,v) on this plane has a closed-form position at time t.
static cXyz point(int t,float u,float w) {
    return {4*t+8*u+2*t*w,8*t+4*u+8*w,2*t+8*w};
}
static void move(int t) {
    fork60::surface_rate::publish(carrier,true);
    sv->CopyBackVtx();
    v[0]=point(t,0,0); v[1]=point(t,1,0); v[2]=point(t,0,1);
    bg->m_move_flag=1;
}
static void setup(int profile,int phase) {
    std::memset(gabi::ram,0,sizeof gabi::ram);
    g_latch.clear();
    corrections=callbacks=held=0; mode=1; wwhd_t60_steps=2;
    wwhd_t60_step_counter+=4; wwhd_t60_tick30=phase;
    *at<u32>(carrier+4)=process;
    *at<s16>(carrier+14)=profile;
    *at<u32>(carrier+(profile==0x59?0x550:profile==0xdb?0x3dc:0x438))=mesh;
    *at<s8>(carrier+0x545)=1;
    *at<s16>(carrier+0x3b4)=3;
    bg->__vtbl=profile==0x59?0x100445D0:profile==0xdb?0x10044560:0x1003CF54;
    at<BgVtable>(bg->__vtbl)->mCrrPos=0x024F5CBC;
    at<BgVtable>(bg->__vtbl)->mTransPos=0x024F5F38;
    bg->m_flags=profile==0x59?0x63:0x33;
    bg->m_ride_callback=profile==0x59?1:0;
    sv->pm_bgd.v=data; sv->pm_vtx_tbl.v=vertices; sv->mBackVtx.v=back;
    sv->pm_bgd->m_v_num=3; sv->pm_bgd->m_t_num=1; sv->pm_bgd->m_t_tbl.v=faces;
    tri->vtx0=0; tri->vtx1=1; tri->vtx2=2;
    CHECK(world->Regist(bg,at<fopAc_ac_c>(carrier))==0);
    for (u32 who : {link,enemy,hook,arrow}) {
        *at<u32>(who+4)=who+1;
        *at<s16>(who+14)=who==link?0xa8:who==enemy?0xbd:who==hook?0xa9:0x1d8;
        poly(who)->m_bg_index=slot; poly(who)->m_actor_id=process; poly(who)->m_bgw=mesh;
    }
    move(0);
    sv->CopyBackVtx();
}
static void board(u32 who) {
    wwhd_t60_exec_proc=who;
    world->MoveBgCrrPos(poly(who),0,&pos(who),nullptr,nullptr);
    world->RideCallBack(poly(who),at<fopAc_ac_c>(who));
}
static void impact(u32 who) {
    wwhd_t60_exec_proc=who;
    fork60::passengers::attach(gabi::ea(poly(who)),gabi::ea(&pos(who)));
}
static void follow(u32 who) {
    wwhd_t60_exec_proc=who;
    csXyz a{},s{};
    if (who==arrow || who==hook)
        world->MoveBgTransPos(poly(who),1,&pos(who),&a,who==hook?nullptr:&s);
    else {
        world->MoveBgCrrPos(poly(who),1,&pos(who),&a,&s);
        if (who==link) world->MoveBgCrrPos(poly(who),1,&old(who),nullptr,nullptr);
    }
}
static void check(cXyz a,cXyz b) {
    CHECK(a.x==b.x && a.y==b.y && a.z==b.z);
}

static void mixedOrder(int profile,int phase,bool reverse) {
    setup(profile,phase);
    // One rider and one tip execute before the mesh, the others after.
    // Each starts on the triangle actually visible at contact.
    const u32 first=reverse?link:enemy, second=reverse?enemy:link;
    const u32 firstTip=reverse?arrow:hook, secondTip=reverse?hook:arrow;
    auto seed=[](u32 body,u32 tip,int t) {
        pos(body)=point(t,.25f,.25f); old(body)=point(t,.5f,.25f);
        pos(tip)=point(t,.25f,.5f);
        board(body); impact(tip);
    };
    auto run=[](u32 body,u32 tip,int t) {
        cXyz before[3];
        std::memcpy(before,at<cXyz>(back),sizeof before);
        const unsigned n=corrections;
        follow(body); follow(body);
        follow(tip); follow(tip);
        CHECK(corrections-n==(body==link?3u:2u));
        CHECK(!std::memcmp(before,at<cXyz>(back),sizeof before));
        cXyz expected=point(t,.25f,.25f);
        expected.y=pos(body).y; // CrrPos only owns XZ, GroundCheck snaps Y
        check(pos(body),expected);
        if (body==link) {
            cXyz prior=point(t,.5f,.25f); prior.y=old(body).y;
            check(old(body),prior);
        }
        check(pos(tip),point(t,.25f,.5f));
        board(body);
    };
    seed(first,firstTip,0);
    move(1);
    seed(second,secondTip,1);
    for (int i=1;i<=4;++i) {
        step();
        CHECK(!bg->m_move_flag);
        run(first,firstTip,i);
        move(i+1);
        run(second,secondTip,i+1);
    }
    CHECK(callbacks==(profile==0x59?10u:0u));
    CHECK(fork60::passengers::state(carrier,process)==fork60::passengers::Clear);
}
static void missedHalf(int profile,bool late) {
    setup(profile,1);
    pos(enemy)=point(0,.25f,.25f);
    pos(link)=point(0,.5f,.25f);
    old(link)=point(0,.25f,.25f);
    pos(arrow)=point(0,.25f,.5f);
    board(enemy); board(link); impact(arrow);
    if (late) move(1);
    step();
    move(late?2:1);
    step();
    if (!late) move(2);
    // Even after two CopyBackVtx writes the closing-only riders still
    // own the complete deformation from t=0, including their own walk.
    pos(enemy).x+=2;
    follow(enemy); follow(arrow); follow(link); follow(link);
    check(pos(enemy),{13,3,6});
    check(pos(link),{13,4,6});
    check(old(link),{11,3,6});
    check(pos(arrow),point(2,.25f,.5f));
    CHECK(corrections==4);
}
static void reject(int profile,int phase) {
    for (int variant=0;variant<18;++variant) {
        setup(profile,phase);
        pos(enemy)=pos(hook)=point(0,.25f,.25f);
        board(enemy); impact(hook);
        step(); move(1);
        switch (variant) {
        case 0: ++*at<u32>(enemy+4); ++*at<u32>(hook+4); break;
        case 1: ++*at<u32>(carrier+4); break;
        case 2: CHECK(!world->Regist(bg,at<fopAc_ac_c>(carrier))); break;
        case 3: world->m_chk_element[slot].m_used=0; break;
        case 4: poly(enemy)->m_actor_id=poly(hook)->m_actor_id=0; break;
        case 5: bg->m_flags=u8(bg->m_flags|0x80); break;
        case 6: v[2]=v[1]; break;
        case 7: tri->vtx2=3; break;
        case 8: tri->vtx0=1; tri->vtx1=0; break;
        case 9: sv->mSvFlag=1; break;
        case 10: mode=2; break;
        case 11: step(); step(); move(3); break;
        case 12: poly(enemy)->m_poly_index=poly(hook)->m_poly_index=7; break;
        case 13: *at<u32>(carrier+(profile==0x59?0x550:profile==0xdb?0x3dc:0x438))=0; break;
        case 14: v[1].x=NAN; break;
        case 15: sv->mBackVtx.v=0; break;
        case 16: bg->m_id=slot+1; break;
        case 17: if (profile==0x59) *at<s8>(carrier+0x545)=0; else bg->__vtbl=0x100445D0; break;
        }
        follow(enemy); follow(hook);
        CHECK(corrections==0);
        check(pos(enemy),point(0,.25f,.25f));
        check(pos(hook),point(0,.25f,.25f));
    }
    setup(profile,phase);
    pos(enemy)=pos(hook)=point(0,.25f,.25f);
    board(enemy); impact(hook);
    step(); move(1);
    if (profile==0x59) {
        *at<s16>(carrier+0x3b4)=4;
        for (int i=0;i<3;++i) v[i].y=10000;
    } else *at<u32>(carrier+(profile==0xdb?0x3dc:0x438))=0;
    fork60::surface_rate::publish(carrier,false);
    follow(enemy); follow(hook);
    CHECK(!corrections);
    *at<s16>(carrier+0x3b4)=0; *at<u32>(carrier+(profile==0xdb?0x3dc:0x438))=mesh;
    move(2);
    pos(enemy)=pos(hook)=point(2,.25f,.25f);
    board(enemy); impact(hook); follow(enemy); follow(hook);
    CHECK(!corrections);
    step(); move(3);
    follow(enemy); follow(hook);
    check(pos(hook),point(3,.25f,.25f));
    CHECK(corrections==2);
}
static void lossOfSupport(int profile) {
    setup(profile,1);
    pos(enemy)=point(0,.25f,.25f);
    board(enemy);
    step(); move(1);
    follow(enemy); // The ground check subsequently misses, no RideCallBack.
    check(pos(enemy),{6.5f,3,4});
    step(); move(2);
    follow(enemy);
    CHECK(corrections==1);
    check(pos(enemy),{6.5f,3,4});
    pos(enemy)=point(2,.25f,.25f);
    board(enemy);
    step(); move(3);
    follow(enemy);
    CHECK(corrections==2);
    check(pos(enemy),{15.5f,19,8});
}
static void fallback(int profile,int phase) {
    for (int control : {0,1,2,3,4}) {
        setup(profile,phase);
        pos(enemy)=point(0,.25f,.25f);
        board(enemy);
        step(); move(1);
        if (control==0) mode=0;
        if (control==1) wwhd_t60_steps=1;
        if (control==2) fork60::surface_rate::publish(carrier,false);
        if (control==3) held=process;
        if (control==4) *at<s16>(carrier+14)=0xd9; // Unmanaged boss, not the sand surface.
        bg->m_move_flag=0;
        follow(enemy);
        CHECK(!corrections);
        bg->m_move_flag=1;
        follow(enemy);
        CHECK(corrections==1);
        check(pos(enemy),{6.5f,3,4});
    }
}
static void flower(int phase) {
    for (unsigned part=0;part<6;++part) {
        setup(0x59,phase);
        *at<s16>(carrier+14)=0xeb;
        *at<u32>(carrier+0xb84+4*part)=mesh;
        bg->m_flags=1; bg->pm_base=carrier+0xa64+part*0x30; bg->__vtbl=0x10044018;
        at<BgVtable>(bg->__vtbl)->mCrrPos=0x024F4484;
        at<BgVtable>(bg->__vtbl)->mTransPos=0x024F44A4;
        bg->m_crr_func=0x024EE658;
        CHECK(passengerMotion.rigid(carrier,bg));
        board(enemy);
        step();
        bg->mOldMtx.m[0][3]=4;
        bg->mCurMtx.m[0][3]=8;
        at<Mtx34>(bg->pm_base)->m[0][3]=8;
        follow(enemy);
        CHECK(pos(enemy).x==8 && corrections==1);
        CHECK(bg->mOldMtx.m[0][3]==4);
        bg->pm_base=carrier+0xa64+((part+1)%6)*0x30;
        CHECK(!passengerMotion.rigid(carrier,bg));
        bg->pm_base=carrier+0xa64+part*0x30;
        fork60::surface_rate::publish(carrier,false);
        CHECK(!passengerMotion.rigid(carrier,bg));
    }
}
static void rigid(int profile,int phase) {
    setup(0x59,phase);
    *at<s16>(carrier+14)=profile;
    *at<u32>(carrier+(profile==0xef?0xaa0:profile==0x87?0x610:0x3b8))=mesh;
    bg->m_flags=1; bg->pm_base=0x5000; bg->__vtbl=0x10044018;
    at<BgVtable>(bg->__vtbl)->mCrrPos=0x024F4484;
    at<BgVtable>(bg->__vtbl)->mTransPos=0x024F44A4;
    bg->m_crr_func=profile==0xef?0x024EE658:0;
    CHECK(passengerMotion.rigid(carrier,bg));
    wwhd_t60_exec_proc=link;
    CHECK(bool(fork60::passengers::climb(gabi::ea(poly(link)),gabi::ea(&pos(link)),0))==(profile==0xef));
    board(enemy); impact(arrow);
    step();
    bg->mOldMtx.m[0][3]=4;
    bg->mCurMtx.m[0][3]=8;
    at<Mtx34>(bg->pm_base)->m[0][3]=8;
    follow(enemy); follow(arrow);
    const float x=profile==0xef?8:0;
    CHECK(pos(enemy).x==x && pos(arrow).x==x);
    CHECK(corrections==(profile==0xef?2u:0u));
    CHECK(bg->mOldMtx.m[0][3]==4);
    fork60::surface_rate::publish(carrier,false);
    CHECK(!passengerMotion.rigid(carrier,bg));
    fork60::surface_rate::publish(carrier,true);
    bg->m_crr_func=123;
    CHECK(!passengerMotion.rigid(carrier,bg));
}
int main() {
    flower(0); flower(1);
    for (int profile : {0x59,0x66,0xdb}) for (int phase : {0,1}) {
        for (bool reverse : {false,true}) mixedOrder(profile,phase,reverse);
        missedHalf(profile,phase!=0);
        lossOfSupport(profile);
        reject(profile,phase);
        fallback(profile,phase);
    }
    for (int profile : {0x87,0x1ab,0xef}) for (int phase : {0,1}) rigid(profile,phase);
    std::puts("PASS Hybrid deform: bridge/Sk2/Molgera, both orders and phases, missed half, native XZ/XYZ, release and rigid controls");
}
