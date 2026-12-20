// Keep Zelda's actor layout separate from the arrow unit's local enums.
#include "d/actor/d_a_pz.h"
#include "d/actor/d_a_pz_t60.h"
#include <cstdlib>

static fopAc_ac_c* child;
static unsigned requests;
s32 pzCLib_calcTimer(be<s32>* t) {
    if (*t) *t = *t-1;
    return *t;
}
BOOL pzFopAcM_SearchByID(fpc_ProcID id, be<u32>* out) {
    if (id!=child->mBsPcId) return FALSE;
    *out = gabi::ea(child);
    return TRUE;
}
void daPz_c::setBowAnm(s8 anim,s32) {
    if (anim!=4) std::abort();
    ++requests;
}
#define fopAcM_monsSeStart(...) ((void)0)
#define JUT_ASSERT_fail(...) std::abort()
#include "d/actor/d_a_gnd_step.h"
#define selectLookTarget(...) ((void)0)
#include "king_pz.inc"

bool kingHold(fopAc_ac_c* shot, int half) {
    auto* pz = gabi::at<daPz_c>(0x30000);
    if (half==0) {
        child = shot;
        child->mBsPcId = 101;
        pz->mLightArrowID = 101;
        pz->mAnm = daPz_c::ANM_BOW_HOLD;
        pz->mModeTimer = 30;
        requests = 0;
    }
    pz->_execute();
    const int elapsed = (half+1)/2;
    return pz->mModeTimer==30-elapsed && requests==unsigned(elapsed==30) &&
           shot->mParameters==unsigned(elapsed==30);
}
