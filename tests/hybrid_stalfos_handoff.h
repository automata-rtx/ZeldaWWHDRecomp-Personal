#pragma once
#include "d/actor/d_a_player_hybrid.h"
namespace receipt {
namespace LinkMotionConstants {
enum { ModeFlg_DAMAGE=8, daPyItem_BOKO_e=100, JA_SE_OBJ_COL_N_BDY_MPLT,
       JA_SE_OBJ_COL_SWS_NMTLP, JA_SE_OBJ_COL_NWHP_NMTL, JA_SE_OBJ_COL_SWM_NSWL,
       daPyProc_CROUCH_DEFENSE_e };
}
namespace LinkMotionApi {
static unsigned getTgHitObjSe(dCcD_Cyl* c) {
    return gabi::at<dCcD_GObjInf>(c->mObjTg.mHitObj)->mGObjAt.mSe;
}
}
static bool lkT60_countStep(){return t60::first_step();}
struct Receiver : Shield {
    dCcD_Stts& mStts=*mCyl.mStts.get();
    be<s16>& mDamageWaitTimer=*gabi::at<be<s16>>(linkAddr+0x3b0);
    unsigned mBsPcId=73,mModeFlg=0,mCurProc=0,mEquipItem=0;
    struct { int mDemoMode=0; } mDemo;
    int hp=12, sounds=0;
    bool LK_cylChkTgHit(){return mCyl.mObjTg.mRPrm&1;}
    unsigned LK_cylGetTgHitGObj(){return mCyl.mObjTg.mHitObj;}
    bool LK_checkPlayerFly(){return false;}
    bool checkNormalDamage(unsigned d){return d!=0;}
    int procLargeDamage_init(int,int,int,int);
    int procDamage_init(){return 1;}
    void setDashDamage(){CHECK(false);}
    void freeRopeItem(){}
    void freeHookshotItem(){}
    void deleteEquipItem(int){}
    void setDamageEmitter(){}
    void LK_changePlayer(){}
    void setDamagePoint(float d){hp+=int(d);}
    void seStartOnlyReverb(unsigned){++sounds;}
    int procCrouchDefenseSlip_init(){return 2;}
    int procGuardSlip_init(){return 3;}
    int receive(bool);
};
#include "receive.inc"
}

static void handoffChecks(const char* control) {
    for(bool close:{false,true}) {
        initializeCombat();
        if(close) {actorStep(false);scene().ChkAtTg();}
        actorStep(close);
        auto& p=StalfosHD::stPlayer(linkAddr);
        p.mCutType=8; p.mStrongJumpCut=1;
        auto src=contactSource(false,2,0,-5,5);
        scene().ChkAtTg();
        for(auto& s:a->mBodySph) if(s.mObjTg.mRPrm&1) {
            CHECK(s.mObjTg.mHitObj==src);
            CHECK(fork60::stalfos::slot(gabi::ea(&s),false));
        }
        p.mCutType=2; p.mStrongJumpCut=0;
        gabi::at<dCcD_GObjInf>(src)->mAtp=1;
        if(!std::strcmp(control,"mutated-cut")) hybrid::retire(a);
        if(close) {actorStep(false);scene().ChkAtTg();}
        actorStep(true);
        CHECK(a->mBreakHealth==10 && a->mNoHitTimer==2 && damage==1 && sounds==1);
        CHECK(p.mCutType==2 && !p.mStrongJumpCut && gabi::at<dCcD_GObjInf>(src)->mAtp==1);
    }
    for(bool shield:{false,true}) for(bool first:{false,true}) {
        initializeCombat();
        a->mActionState=ST_ACTION_FIGHT;
        a->mFightBehavior=26;
        a->mSpinSpeed=-.4f;
        a->mSpinSeCounter=1000;
        actorStep(false); scene().ChkAtTg();
        actorStep(true);
        guard=shield;
        addGuard(80);
        scene().ChkAtTg();
        CHECK(strikes==1 && a->mWeaponSph.mGObjAt.mSpl==6);
        const auto at=gabi::ea(&a->mWeaponSph), tg=linkAddr+0x765c;
        CHECK(wwhd_t60_latch_pending(at+8,a->mBsPcId));
        receipt::Receiver link{{*gabi::at<dCcD_Cyl>(tg)}};
        link.mDamageWaitTimer=0;
        if(!first) actorStep(false);
        if(!std::strcmp(control,"replaced-spl")) a->mWeaponSph.mGObjAt.mSpl=7;
        int reaction=link.receive(true);
        if(shield) CHECK(reaction==3 && link.hp==12 && link.sounds==1);
        else CHECK(reaction==-1 && link.hp==10 && link.mDamageWaitTimer==30);
        if(first) actorStep(false);
        scene().ChkAtTg();
        CHECK(a->mWeaponSph.mGObjAt.mSpl==7);
        if(!shield) for(int i=1;i<=64;i++) {
            phase(i&1); wwhd_t60_dt=.5f;
            link.mModeFlg=(i>=2 && i<=5)?8:0;
            link.receive(false);
            CHECK(link.mDamageWaitTimer==30-(i-std::clamp(i-1,0,4))/2);
        }
    }
    std::puts("Stalfos metadata and Link reaction passed through ChkAtTg");
}
