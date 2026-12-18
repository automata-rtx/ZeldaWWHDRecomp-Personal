#include "hybrid_st_parts_link.h"

static void headDamage() {
    // A short overlap on either leg of the landing window. The skull is
    // stationary in its post-bounce wait. The normal sword does 2 damage,
    // with the extra 2 reserved for an independent strong spin strike.
    for(int leg:{0,1}) for(bool strong:{false,true}) for(bool miss:{false,true})
    for(bool retry:{false,true}) for(Gap gap:{Gap::None,Gap::Menu,Gap::HitStop,Gap::MissedLive})
    for(int reader:{0,1,2,3,4}) for(bool resumeMid:{false,true}) {
        // A brief hit on the first vulnerable Move. Omit the closing
        // reader alone or both live turns. Then try a new attacker (2), a
        // retired strike (3) and an intervening skull decision (4).
        if(resumeMid && !reader) continue;
        if(reader && (gap!=Gap::MissedLive || !retry || leg || miss)) continue;
        if(retry && !strong) continue;
        if(!retry && gap!=Gap::None) continue;
        // For a live gap, keep the skull's damage reader and both actors'
        // timers running. Omit only the two intervening spin submissions.
        const bool live=gap==Gap::MissedLive && !reader;
        const int close=live?7:5;
        setup();
        auto& h=detached(15,6,0,0);
        h.mWaitTimer=7;
        auto& tg=a->mBodySph[0];
        tg.mTgType=0xff1dfeff;
        a->mStts.mp_actor=a;
        a->mStts.m_apid=a->mBsPcId;
        auto& p=stPlayer(hero);
        p.mProcName=p.mProfName=0xa8;
        p.mBsPcId=73;
        p.current.pos.set(0,0,-154);
        p.mStrongJumpCut=0;
        for(unsigned addr:{sword,cylinder}) {
            auto& o=*gabi::at<dCcD_GObjInf>(addr);
            o.mStts=gabi::at<dCcD_Stts>(hero+0x400);
            o.mStts->mp_actor=&p;
            o.mStts->m_apid=p.mBsPcId;
            o.mObjAt.mSPrm=3;
            o.mAtType=2;
            o.mObjAt.mRPrm=0;
        }
        jump::daPy_lk_c link;
        link.mStickSpinAngle=strong?0xf801:0xf800;
        cutBit=attackType=baseDamage=hitSound=notices=sounds=0;
        headCombat=true;
        unsigned reads=0;
        for(int i=0;i<=9;i++) {
            resetScene();
            if (retry && i==leg+1) skipPair(Gap::HitStop);
            if (i==5 && !live && !resumeMid) skipPair(gap);
            if (i==5 && reader==2) ++p.mBsPcId;
            if (i==5 && reader==3) fork60::stalfos::clearHits(gabi::ea(a),a->mBsPcId);
            if (i==5 && reader==4) ++a->mFrameCounter;
            phase(i&1);
            link.flags=0;
            if(i<=close) {
                lkT60_procOpen(gabi::ea(&link.mCurProc));
                if(!link.dispatch()) link.flags=lkT60AtHold::held(lkT60_frameTag(),link.mCurProc);
                else if(!i) link.procJumpCut();
                else if(link.mCurProc==0x5c) link.procJumpCutLand();
                else link.spinWindow();
                lkT60AtHold::note(link.flags,lkT60_frameTag(),link.mCurProc);
            }
            const int before=a->health;
            if (!(resumeMid && i==5)) execute(a);
            const bool turned=strong && i>=2;
            hybridCheck("head-damage",p.mCutType==(turned?8:10) && !p.mCutCount &&
                        p.mStrongJumpCut==strong && (i>=2 || (link.flags&2)) &&
                        (!turned || i>close || bool(link.flags&2)==(i>=4)) &&
                        link.mAtCps->mAtp==2 && link.mAtCps->mGObjAt.mSpl==!strong,
                        "leg=%d step=%d strong=%d live cut=%d latch=%d flags=%x",
                        leg,i,strong,int(p.mCutType),int(p.mStrongJumpCut),link.flags);
            // Each Move is after actor execution. The first available reader
            // is the strictly following odd step. Measure the two debits
            // separately so excess jump damage cannot mask a missed spin.
            const int firstRead=1+2*leg;
            const bool jumpHit=!miss && i==firstRead;
            const bool spinHit=reader<2 && retry && i==(leg?close+2:resumeMid?7:5);
            const int debit=jumpHit?2:spinHit?4:0;
            reads+=jumpHit || spinHit;
            hybridCheck("head-damage",headHits==reads && notices==reads && sounds==reads &&
                        a->health==before-debit && h.mPartState==(reads?7:6) && a->stealItemLeft==3 &&
                        (!debit || (attackType==1 && baseDamage==2 &&
                         cutBit==(spinHit?0x80:0x100) && hitSound==(spinHit?0:2) &&
                         a->mNoHitTimer==(strong?2:5))),
                        "jump=%s strong=%d miss=%d retry=%d reader=%d mid=%d step=%d hp=%d expected=%d reads=%d/%u bit=%x sound=%u protection=%d",
                        leg?"closing":"midpoint",strong,miss,retry,reader,resumeMid,i,int(a->health),before-debit,
                        headHits,reads,cutBit,hitSound,int(a->mNoHitTimer));
            // Distance from the skull to this axial segment is |x|.
            // Combined radius 45+20. Other half is one unit clear.
            if(i<2 && (link.flags&2)) {
                float x=i==leg && !miss?64.f:66.f;
                gabi::at<cXyz>(sword+0x118)->set(x,0,-80);
                gabi::at<cXyz>(sword+0x124)->set(x,0,0);
                fork60::blade::mark(sword,false,false);
                submit(sword);
            }
            // Separate spin window. Hold the first active radius fixed for
            // this pair. Move two units across 108+45 on the selected leg.
            const bool spinSample=turned && (i==4 || (!reader && i==close));
            if(spinSample && (link.flags&2)) {
                auto& attack=*gabi::at<dCcD_Cyl>(cylinder);
                auto& cyl=attack.mCyl;
                const float start=p.current.pos.z;
                if(retry && i==(leg?close:4)) p.current.pos.z=-152;
                attack.mGObjAt.mVec.set(0,0,i==4?0.f:p.current.pos.z-start);
                tg.mGObjTg.mRVec.set(0,0,-999);
                cyl.mCenter.copy(p.current.pos);
                cyl.mRadius=link.m35A4*.5f+18;
                cyl.mHeight=100;
                fork60::blade::mark(cylinder,i==4,false);
                submit(cylinder);
            }
            scene().ChkAtTg();
            if (spinSample && retry && leg && i==4)
                hybridCheck("head-damage",mask==unsigned(miss),
                            "midpoint spin prior jump=%d submitted=%x",!miss,mask);
            if (resumeMid && reader==1 && i==6)
                hybridCheck("head-damage",!mask && (tg.mObjTg.mRPrm&1) && tg.mObjTg.mHitObj==cylinder &&
                            a->mNoHitTimer==1,"pending skull hit lost at resumed midpoint, mask=%x",mask);
            if (spinSample && retry && leg && i==close) {
                // Two units over a half-tick give four per original tick.
                // A prior closing jump protects the skull at step 4, so it
                // only sees the initial full-frame spin (StartCAt is zero).
                // A fresh submission after a live gap keeps its own vector.
                auto& v=tg.mGObjTg.mRVec;
                const float expected=live?2.f:miss?4.f:0.f;
                hybridCheck("head-damage",v.x==0 && v.y==0 && v.z==expected &&
                            gabi::at<dCcD_Cyl>(cylinder)->mGObjAt.mVec.z==2,
                            "closing spin gap=%d prior jump=%d received z=%g expected=%g",int(gap),!miss,double(v.z),expected);
            }
            if(i<2 || spinSample) {
                const unsigned addr=i<2?sword:cylinder;
                auto& at=gabi::at<dCcD_GObjInf>(addr)->mObjAt;
                // A sustained spin may register again after a live gap.
                // Protection above still forbids a second damage debit.
                const bool hit=(!miss && i==leg) || (retry && i==(leg?close:4)) || (live && i==close);
                const auto center=tg.mSph.mCenter.get();
                hybridCheck("head-damage",center.x==0 && center.y==0 && center.z==0 && tg.mSph.mRadius==45 &&
                            bool(tg.mObjTg.mRPrm&1)==hit && bool(at.mRPrm&1)==hit &&
                            (!hit || (tg.mObjTg.mHitObj==addr && at.mHitObj==gabi::ea(&tg))),
                            "leg=%d step=%d gap=%d expected contact=%d source=%x target=%x",leg,i,int(gap),hit,
                            unsigned(at.mHitObj),unsigned(tg.mObjTg.mHitObj));
            }
        }
        headCombat=false;
        p.mCutType=p.mStrongJumpCut=0;
    }
}

static void upperLanding() {
    // The create execute launches at 40. Move before gravity (-5) from
    // y=0. Vary the static landing height beyond the launch platform.
    // All samples and floors are exact binary fractions.
    for (float floor:{0.f,10.f,20.625f,30.f}) {
        probes=rides=0;
        dismember(true);
        stActor(hero).current.pos.z=-200; // within walk range after the throw
        ground=floor;
        auto height=[](double t) { return 40*t-2.5*t*(t-1); };
        int contact=2;
        while (height(contact*.5)>=floor) ++contact;
        // ue_move is dispatched on closing steps BEFORE speed_pos_calc.
        // A hit on that leg belongs to the following closing dispatch.
        const int recover=2*(contact/2+1);
        const int walk=recover+10; // controlled clip stops after five plays
        int entries=0, firstRecovery=0, firstWalk=0;
        for(int step=2;step<=walk+2;++step) {
            auto previous=int(upper->mMode);
            if(step>2) {
                phase(!(step&1));
                execute(a);
                execute(upper);
            }
            entries+=previous==1 && upper->mMode==2;
            if(upper->mMode==2 && !firstRecovery) firstRecovery=step;
            if(upper->mMode==3 && !firstWalk) firstWalk=step;
            double t=step*.5;
            double y=step<contact?height(t):floor;
            hybridCheck("upper-landing",probes==step-1 && upper->current.pos.y==y &&
                        (step>contact || (sampleY==height(t) && upper->speed.y==(step==contact?0:40-5*t) &&
                          rides==int(step==contact) &&
                          bool(upper->mAcch.m_flags & dBgS_Acch::GROUND_HIT)==(step==contact))),
                        "floor=%g half=%d contact=%d sample=%g y=%g expected=%g vy=%g rides=%d probes=%d",
                        floor,step,contact,sampleY,double(upper->current.pos.y),y,double(upper->speed.y),rides,probes);
            int expected=step<recover?1:step<walk?2:step<walk+2?3:4;
            hybridCheck("upper-landing",upper->mMode==expected && entries==int(step>=recover) &&
                        (expected!=2 || stMorf(0x50000).mFrame==1+(step-recover)/2) &&
                        (expected!=4 || upper->mTimers[0]==20) && upperLive && !deletes,
                        "floor=%g half=%d first hit=%d recovery due=%d mode=%d expected=%d clip=%g entries=%d",
                        floor,step,contact,recover,int(upper->mMode),expected,double(stMorf(0x50000).mFrame),entries);
        }
        std::printf("Upper floor=%g half-steps: first strict crossing=%d recovery=%d/%d walk=%d/%d\n",
                    floor,contact,firstRecovery,recover,firstWalk,walk);
    }
}
