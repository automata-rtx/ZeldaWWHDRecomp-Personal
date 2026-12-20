// SPDX-License-Identifier: MPL-2.0
// Run via hybrid-check.ps1. Only synthetic world state is used.
#include <algorithm>
#include <cassert>
#include <cstdio>
using s8 = signed char;
using s32 = int;
using u32 = unsigned;
using f32 = float;
static int pass, steps, randomCalls;
static bool closing;
static unsigned physicalStep;
unsigned t60_step_counter() { return physicalStep; }
namespace t60 {
    bool tick30() { return closing; }
    int steps() { return ::steps; }
}
namespace fork60 {
    bool enabled() { return pass != 0; }
    bool step() { return pass != 2; }
}
#include "d/fork_mass.h"
constexpr float l_one = 1, l_replaceChance = .5f, l_darkRatioScale = 1.f/128;
float massRandom(float) { ++randomCalls; return .25f; }
struct MassCollisionObj {};
struct dCcMassS_Obj { u32 mPriority; MassCollisionObj* mpObj; unsigned mpCallback; };
struct dCcMassS_MngNative {
    dCcMassS_Obj mMassObjs[5]{};
    int mMassObjCount = 0;
    void Set(MassCollisionObj*, u32);
};
struct dStage_FileList_dt_c { u32 mParam; } file;
struct { struct { u32 mEnvAlpha; } mEntries[8]; } l_darkStatus;
namespace dStage_roomControlStatics {
    int mStayNo;
    u32 mDarkRatio;
    struct Room { struct { struct { auto get() { return &file; } } mpFileList; } mRoomDt; } mStatus[1];
}
struct Scene { struct { int mpGrassPacket = 1, mpTreePacket, mpWoodPacket, mpFlowerPacket; } play; } scene;
using dComIfG_inf_c = Scene;
constexpr int PLAY_CCMASS = 0x4ef8;
namespace gabi {
    template<class T> T* at(u32) { return &file; }
    template<> Scene* at<Scene>(u32) { return &scene; }
    template<class T> unsigned ea(T* p) { return !!p; }
}
auto dComIfGp_getPlayer(int) { return &file; }
namespace StageLifecycleAPI {
    void reportAssert(const char*, int, const char*) { assert(false); }
    void cLib_chaseUC(unsigned, int target, int amount) {
        auto& x = dStage_roomControlStatics::mDarkRatio;
        x += std::clamp(target-int(x), -amount, amount);
    }
    void dKy_change_colset(int, int, float) {}
}
// Unpaused gameplay with active vegetation and converted mass users.
// The actual Prepare condition from dScnPly_Draw is compiled into world.inc.
Scene* dScnPly_gameInfo() { return &scene; }
constexpr int kT60W_MassUsers = 1;
bool t60_world_runs(int) { return true; }
bool dScnPlyAPI_checkPoisonCollision() { return false; }
#include "world.inc"
int main() {
    using dStage_roomControlStatics::mDarkRatio;
    for (int mode : {0,1}) for (int n : {1,2}) {
        steps = n;
        pass = mode;
        for (int dark : {0,1}) {
            file.mParam = dark;
            l_darkStatus.mEntries[0].mEnvAlpha = 10;
            mDarkRatio = dark ? 255 : 10;
            int count = mode ? n : 1;
            for (int i=0; i<32; ++i) {
                for (int j=1; j<=count; ++j) {
                    closing = j==count;
                    dStage_roomControl_c_checkDrawArea(0);
                    const int travel = i*8 + j*8/count;
                    assert(int(mDarkRatio) == (dark ? std::max(10,255-travel) : std::min(255,10+travel)));
                }
            }
        }
    }
    MassCollisionObj obj[7]{};
    dCcMassS_MngNative mass;
    for (pass=0; pass<=2; ++pass) for (bool end : {false,true}) {
        // Legacy can register even outside this consumer's phase. The
        // Hybrid list must reach Prepare before the scene clears it.
        steps = pass ? 2 : 1;
        closing = end;
        randomCalls = 0;
        ++physicalStep;
        mass = {};
        for (int i=0; i<6; ++i) mass.Set(&obj[i], 3);
        const bool sweep = !pass || (fork60::step() && preparesMass());
        if (pass == 2) assert(!preparesMass());
        assert(mass.mMassObjCount == (sweep ? 5 : 0));
        assert(randomCalls == int(sweep && (!pass || !end)));
        if (sweep) assert(mass.mMassObjs[0].mpObj == &obj[5]);
        if (pass == 1) {
            assert(preparesMass());
            mass.Set(&obj[6], 2);
            assert(mass.mMassObjCount == 5 && mass.mMassObjs[0].mpObj == &obj[6]);
        }
    }
    pass=1;
    closing=false;
    scene.play.mpGrassPacket=0;
    randomCalls=0;
    mass={};
    for (auto& o:obj) mass.Set(&o, 3);
    assert(!preparesMass() && !mass.mMassObjCount && !randomCalls);
    for (auto* packet : {&scene.play.mpFlowerPacket,&scene.play.mpTreePacket,&scene.play.mpWoodPacket}) {
        *packet=1;
        for (pass=0; pass<=2; ++pass) for (bool end : {false,true}) {
            closing=end;
            ++physicalStep;
            mass={};
            for (int i=0; i<5; ++i) mass.Set(&obj[i], 3);
            assert(preparesMass()==(pass==1 || (!pass && end)));
            assert(mass.mMassObjCount==(pass==2 ? 0 : 5) && !randomCalls);
        }
        *packet=0;
    }
    std::puts("PASS room transitions and mass RNG");
}
