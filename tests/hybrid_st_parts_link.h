#include "d/actor/d_a_player_t60.h"
#include "d/actor/d_a_player_athold_t60.h"

// The sword is already drawn, no soup, shield rebound or wall. The short
// landing clip is still playing when its body first runs. The extracted
// dispatch checks whether that body can run on the entry frame.
namespace jump {
namespace player02 {
enum { AT_TYPE_SWORD=2, dCcG_AtHitMark_Big_e=15, CUT_TYPE_CUT_TURN=8, daPyProc_CUT_TURN_e=0x55 };
inline auto* cutState(void*) { return &stPlayer(hero); }
inline void setCapsuleRadius(dCcD_Cps* p,float r) { gabi::store<float>(gabi::ea(p)+0x134,r); }
}
namespace player02tail {
enum { AT_TYPE_SWORD=2, daPyItem_SWORD_e=0x103, daPyItem_BOKO_e=0x101,
       dCcG_At_Spl_UNK1=1, dCcG_SE_UNK1=1, CUT_TYPE_JUMPCUT_SWORD=10 };
inline auto& strongJumpCut(void*) { return stPlayer(hero).mStrongJumpCut; }
}
namespace player02_cpp { constexpr int m_damageType=0; }
namespace Link08 {
using namespace player02tail;
enum { daPyProc_JUMP_CUT_LAND_e=0x5c, daPyItem_NONE_e=0x100, UNDER_MOVE0_e=0,
       ANM_JATTACKLAND, ANM_CUTRER, JA_SE_LK_KAITENGIRI };
}
struct daPy_lk_c {
    be<s32>& mCurProc=*gabi::at<be<s32>>(hero+0x65f0);
    dCcD_Cps* mAtCps=gabi::at<dCcD_Cps>(sword);
    struct { unsigned tag; int proc; bool valid; } s_lkT60ProcHold{};
    struct { bool ChkGroundHit() { return true; } } mAcch;
    struct { float frame; float getFrame() { return frame; } } mFrameCtrlUnder[1]{};
    struct { int y; } shape_angle{};
    struct { decltype(shape_angle) angle; } current{};
    int mEquipItem=0x103, mProcVar6=0, mProcVar0=2, mStickSpinAngle=0;
    unsigned flags=0,mNoResetFlg0=0x40;
    float m35A4=0, mSwordAtScale=0;
    unsigned noResetFlg1() { return 0; }
    unsigned resetFlg0() { return flags; }
    void setResetFlg0(unsigned f) { flags=f; }
    int dComIfGs_getSelectEquip(int) { return 0x38; }
    int dComIfGp_getMiniGameType() { return 0; }
    bool LK_checkNormalSwordEquip() { return true; }
    void LK_mAtCyl_SetAtAtp(int v) { gabi::at<dCcD_Cyl>(cylinder)->SetAtAtp(v); }
    void commonProcInit(int proc) { mCurProc=proc; lkT60_procEntered(gabi::ea(&mCurProc)); }
    void Link08_commonProcInit(void*,int proc) { commonProcInit(proc); }
    void Link08_setSingleMoveAnime(void*,int,float,float frame,int,float) { mFrameCtrlUnder[0].frame=frame; }
    void Link08_setJumpCutAtParam(void*) { setJumpCutAtParam(); }
    bool lk_checkCurse() { return false; }
    void Link08_setAtCpsSpl(void*,int v) { setAtCpsSpl(v); }
    void Link08_procCutTurn_init(void*,int) { turn(); mFrameCtrlUnder[0].frame=5; }
    void seStartSwordCut(int) {}
    auto& link08JumpCutFollowUp(void*) { return stPlayer(hero).mStrongJumpCut; }
    void Link08_resetFootEffect(void*) {}
    bool Link08_changeCutReverseProc(void*,int) { return false; }
    float lkT60_endRate(void*) { return 1; }
    bool lk08_countBranch(void*,int,int) { return false; }
    void lk08_countDown(void*,int,int) {}
    void Link08_checkNextMode(void*,int) { CHECK(false); }
    bool lk_t60FirstExec() { return t60::first_step(); }
    bool lkT60_midHeld(int,unsigned) { return false; } // no intervening third step
    void setAtParam(u32,int,int,u8,u8,u8,float);
    void setAtCpsSpl(u8);
    void setJumpCutAtParam();
    void land();
    BOOL procJumpCutLand_init() { land(); return TRUE; }
    BOOL procJumpCut();
    BOOL procJumpCutLand();
    void turn();
    void spinWindow();
    bool dispatch();
};
#include "jump.inc"
}
