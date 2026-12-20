// Actual draw gate, stage selection, manager and fade rollback. Only the
// scene data, allocator, overlap service and output devices are synthetic.
#include "d/fork_hybrid.h"
#include <cassert>
#include <cstdio>
#include <string_view>
using u32 = unsigned;
using s32 = int;
using s16 = short;
using s8 = signed char;
using BOOL = int;
constexpr BOOL TRUE=1, FALSE=0;
static unsigned mode=1;
extern "C" unsigned wwhd_fork_hybrid() { return mode; }
unsigned wwhd_t60_tick30, wwhd_t60_steps=2;
namespace dScnPly {
constexpr int fpcNm_PLAY_SCENE_e=7;
struct dScnPly_ply_c { int mProcName=7; };
}
using scene_class=dScnPly::dScnPly_ply_c;
static scene_class scene;
static struct Game {
    struct { struct { int enable=1, wipe=0, mRoomNo=3, mLayer=-1; } mNextStage; } play;
} game;
static Game* dScnPly_gameInfo() { return &game; }
static struct { u32 mValue; } l_endingSystem{1}, l_keepGameSystem{};
static struct { s16 mTypes[12]; } l_wipeType;
static int l_wipeWhite, l_wipeBlack, l_firstPauseState;
struct dScnPly_StateVtable { u32 queryState=1; };
struct dScnPly_SystemState {
    struct Table {
        u32 v=1;
        dScnPly_StateVtable* operator->() { static dScnPly_StateVtable t; return &t; }
    } mVtable;
};
static dScnPly_SystemState l_secondPauseState;
struct dScnPly_StateContainer { int mState; };
struct dScnPly_SafeString {};
namespace gabi {
template<class T> struct Local {};
template<class T> T* at(u32) { static T t; return &t; }
template<class T> T call_ptr(u32,u32) { return 1; }
static const char* guest_addr(const char* s) { return s; }
static u32 ea(const void* p) {
    if (p==&scene) return 1;
    if (p==&game.play.mNextStage) return 2;
    return p==&l_wipeWhite ? 3 : p==&l_wipeBlack ? 4 : 5;
}
}
static std::string_view stage;
static bool next_is(auto&,auto&,const char* name) { return stage==name; }
static bool sys_is(u32,u32) { return false; }
static u32 dScnPlyAPI_getSystemState(u32) { return 1; }
static void dScnPlyAPI_showAssert(const char*,int,const char*) { assert(false); }

constexpr u32 SceneReq_NO_FADE=0x7fff, SceneRequest_CHANGE=2;
static struct { int entries; } l_fadeFase, l_noFadeFase;
static int l_submethod, l_fopScnRq_IsUsingOfOverlap;
static u32 l_scnRqID;
static struct scene_request_class {
    struct Node { u32 mRequestId=0; } mCrtReq;
    void* mFadeRequest;
    int mReqPhsProcCls;
} node;
static int requests, rollbacks, accepted, colors, stops, names;
static u32 fade, flags, color;
static bool failFade;
static scene_request_class* fpcNdRq_Request(size_t,u32 kind,scene_class* s,u32 proc,u32 user,int*) {
    assert(kind==2 && s==&scene && proc==7 && !user);
    ++requests;
    return &node;
}
static void* fopOvlpM_Request(u32 f,u32 peek,u32 options) {
    assert(peek==5);
    fade=f;
    flags=options;
    return failFade ? nullptr : &scene;
}
static void fpcNdRq_Delete(scene_request_class::Node* p) { assert(p==&node.mCrtReq); ++rollbacks; }
static void cPhs_Set(int*,int) { ++accepted; }
static bool dScnPlyAPI_checkOverlap() { return l_fopScnRq_IsUsingOfOverlap; }
static bool dScnPlyAPI_resetToOpening(u32) { return false; }
static int dScnPlyAPI_getDaytimeHour() { return 12; }
static bool dScnPlyAPI_checkEventNightStop() { return false; }
static void dScnPlyAPI_setWipeColor(u32 c) { color=c; ++colors; }
static void dScnPlyAPI_stopBgm(u32 duration) { assert(duration==30); ++stops; }
static void dScnPlyAPI_setAudioSceneName(u32 name,int room,int layer) {
    assert(name==2 && room==3 && layer==-1);
    ++names;
}
static BOOL fopScnM_ChangeReq(scene_class*,u32,u32,u32,u32);
static BOOL dScnPlyAPI_requestSceneChange(u32 addr,u32 proc,u32 f,u32 peek,u32 options) {
    assert(addr==1);
    return fopScnM_ChangeReq(&scene,proc,f,peek,options);
}
#include "stage.inc"

static void retry(const char* destination,int wipeType,u32 expectedFade,u32 expectedColor) {
    stage=destination;
    const bool ending=stage=="sea_E";
    game.play.mNextStage.wipe=wipeType;
    l_keepGameSystem.mValue=l_fopScnRq_IsUsingOfOverlap=0;
    l_scnRqID=42;
    requests=rollbacks=accepted=colors=stops=names=0;
    mode=1;
    for (int attempt=1; attempt<=3; ++attempt) {
        failFade=attempt<3;
        wwhd_t60_tick30=0;
        drawStage(&scene);
        assert(requests==attempt-1 && !colors && !names && !stops && !l_keepGameSystem.mValue);
        wwhd_t60_tick30=1;
        drawStage(&scene);
        assert(requests==attempt && fade==expectedFade && flags==unsigned(ending));
        if (failFade) {
            assert(rollbacks==attempt && !accepted && l_scnRqID==42);
            assert(!colors && !names && !stops && !l_keepGameSystem.mValue);
        }
    }
    drawStage(&scene); // accepted overlap blocks another request
    assert(requests==3 && accepted==1 && rollbacks==2 && l_scnRqID==0);
    assert(colors==1 && color==expectedColor && names==1 && stops==ending);
    assert(l_keepGameSystem.mValue==unsigned(!ending && stage!="ENDumi"));
    l_fopScnRq_IsUsingOfOverlap=0;
    failFade=true;
    mode=2;
    drawStage(&scene);
    assert(requests==3 && names==1);
    mode=0;
    drawStage(&scene);
    assert(requests==4 && rollbacks==3 && colors==2 && names==2 && stops==2*ending);
}
int main() {
    for (int i=0; i<12; ++i) l_wipeType.mTypes[i]=100+i;
    retry("sea_E",0,0,3);
    retry("sea",4,109,3);
    retry("Obombh",4,108,4);
    retry("room",4,103,4);
    retry("ENDumi",1,101,3);
    std::puts("Stage fade rollback, retry and legacy effects passed");
}
