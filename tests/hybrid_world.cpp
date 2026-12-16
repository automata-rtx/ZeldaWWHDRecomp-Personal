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
namespace t60 {
    bool tick30() { return closing; }
    int steps() { return ::steps; }
}
namespace fork60 {
    bool enabled() { return pass != 0; }
    bool step() { return pass != 2; }
}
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
namespace gabi {
    template<class T> T* at(u32) { return &file; }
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
    for (pass=0; pass<=2; ++pass) for (bool end : {false,true}) {
        closing = end;
        randomCalls = 0;
        MassCollisionObj obj[6]{};
        dCcMassS_MngNative mass;
        for (auto& o:obj) mass.Set(&o, 3);
        const bool sweep = !pass || (pass == 1 && closing);
        assert(mass.mMassObjCount == (sweep ? 5 : 0));
        assert(randomCalls == int(sweep));
        if (sweep) assert(mass.mMassObjs[0].mpObj == &obj[5]);
    }
    std::puts("PASS room transitions and mass RNG");
}
