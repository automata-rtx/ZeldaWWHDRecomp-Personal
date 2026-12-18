// Keep the guest layout, seven source masks, shared status and the
// original cc_set. The animation service holds a controlled joint pose.
static void initializeCombat() {
    connected=true;
    fullPose=false;
    hybrid::retire(a);
    StalfosHD::stMorf(morf).mpAnm=0;
    setup();
    tags.clear();
    strikes=blocks=wounds=held=0;
    guard=reject=false;
    a->mProcName=0xbe;
    a->health=a->max_health=16;
    a->mEnemyIce.mpActor=a;
    auto& mace=StalfosHD::stActor(0x8000);
    mace.mBsPcId=a->mHeldWeaponEntityId=81;
    mace.mProfName=0x1cf;
    mace.mParameters=2;
    gabi::store<u8>(0x8430,2);
    a->mStts.mp_actor=a;
    a->mStts.m_apid=a->mBsPcId;
    a->mStts.m_weight=50;
    a->mStts.field_0x15=2;
    a->mPartCommand=2; // persisted after recall
    a->mTimers[1]=100;
    a->speedF=0;
    a->stealItemLeft=3;
    StalfosHD::stMorf(morf).mRate=1;
    StalfosHD::stMorf(morf).mFrame=30;
    auto init=[](dCcD_Sph& s,const sources::NativeStSphereSource& src) {
        s.mStts=&a->mStts;
        s.mAtType=src.mAtType;
        s.mAtp=src.mAtp;
        s.mTgType=src.mTgType;
        s.mObjTg.mSPrm=src.mTgSPrm;
        s.mObjAt.mSPrm=src.mAtSPrm;
        s.mObjCo.mSPrm=src.mCoSPrm;
        s.mGObjTg.mSPrm=src.mTgFlags;
        s.mGObjAt.mSPrm=src.mAtFlags;
        s.mSph.mRadius=src.mRadius;
    };
    for (unsigned i=0;i<7;i++) {
        cc_j_no.values[i]=sources::cc_j_no.values[i];
        init(a->mBodySph[i], i?sources::body_sph_src:sources::head_sph_src);
    }
    init(a->mWeaponSph,sources::wepon_sph_src);
    for (int j=0;j<26;j++) {
        auto& mat=*gabi::at<Mtx34>(0x33000+j*48);
        std::memset((void*)&mat,0,sizeof mat);
        for(int i=0;i<3;i++) mat.m[i][i]=1;
        mat.m[1][3]=j==ST_JNT_HEAD_e ? 100.f : 0.f;
    }
    auto& player=StalfosHD::stActor(linkAddr);
    player.eyePos.set(0,100,-80);
    player.mProfName=player.mProcName=0xa8;
    player.mBsPcId=73;
    StalfosHD::stPlayer(linkAddr).mStrongJumpCut=0;
    StalfosHD::stPlayer(linkAddr).mCutType=0;
    resetScene();
    cc_set(a);
    CHECK(scene().mObjCoCount==7 && scene().mObjTgCount==7);
    CHECK(a->mBodySph[0].mSph.mRadius==45 && a->mBodySph[6].mSph.mRadius==25);
}

static void actorStep(bool close) {
    resetScene();
    phase(close);
    if (!close) ++*gabi::at<be<u32>>(0x101ff558);
    wwhd_t60_dt=.5f;
    a->old.pos.copy(a->current.pos);
    CHECK(daSt_Execute(a));
    if (close && !fullPose) cc_set(a);
    CHECK(scene().mObjCoCount==(close?7:0));
}

static unsigned contactSource(bool arrow, unsigned type, float y, float z, float end) {
    const unsigned owner=arrow?0x9000:linkAddr;
    const unsigned obj=owner+(arrow?0x4b8:0x7b1c);
    auto& p=StalfosHD::stActor(owner);
    if (arrow) { p.mProfName=p.mProcName=0x1d8; p.mBsPcId=83; p.current.pos.set(0,y,end); }
    auto& s=*gabi::at<dCcD_GObjInf>(obj);
    s.mStts=gabi::at<dCcD_Stts>(owner+0x400);
    s.mStts->mp_actor=&p;
    s.mStts->m_apid=p.mBsPcId;
    s.mObjAt.mSPrm=3;
    s.mAtType=type;
    s.mAtp=3;
    gabi::at<cXyz>(obj+0x118)->set(0,y,z);
    gabi::at<cXyz>(obj+0x124)->set(0,y,end);
    if (arrow) fork60::projectile::mark(obj,fork60::projectile::First);
    else fork60::blade::mark(obj,false,false);
    submit(obj);
    return obj;
}

static void addGuard(float x) {
    constexpr unsigned obj=linkAddr+0x765c;
    auto& s=*gabi::at<dCcD_Cyl>(obj);
    s.mStts=gabi::at<dCcD_Stts>(linkAddr+0x400);
    s.mStts->mp_actor=&StalfosHD::stActor(linkAddr);
    s.mStts->m_apid=73;
    s.mStts->m_dmg=0;
    s.mStts->mAtSpl=0;
    s.mGObjTg.mSPrm=8u | unsigned(guard);
    s.mGObjTg.mpShieldFrontRangeYAngle=linkAddr+0x6996;
    gabi::store<s16>(linkAddr+0x6996,0);
    s.mObjTg.mSPrm=0xd;
    s.mTgType=0x01000000;
    gabi::at<cXyz>(obj+0x118)->set(x,0,0);
    submit(obj);
}

static void combatChecks(const char* control) {
    // Start with creation protection. A protected hit on the first
    // closing Move may not poison any later read.
    initializeCombat();
    a->mNoHitTimer=15;
    for(int i=0;i<30;i++) {
        actorStep(i&1);
        if(i==1) contactSource(false,2,0,-5,5);
        scene().ChkAtTg();
        CHECK(!damage && a->mNoHitTimer==15-(i+1)/2);
    }
    actorStep(false);
    CHECK(scene().mObjTgCount==7);
    scene().ChkAtTg();
    // One hit passes through six coincident torso/limb spheres. A
    // second attack one half early must fail. Test both expiry phases.
    for(bool close : {false,true}) for(bool strong : {false,true})
    for(bool retry : {false,true}) for(int stopped : {0,1,4}) {
        initializeCombat();
        StalfosHD::stPlayer(linkAddr).mStrongJumpCut=strong;
        StalfosHD::stPlayer(linkAddr).mCutType=strong?8:0;
        const int duration=strong?4:10;
        if(close) { actorStep(false); scene().ChkAtTg(); }
        for(int i=0;i<=duration+2;i++) {
            // Stop after contact, during protection and after the first
            // eligible retry. Only the closing actor turns debit the timer.
            if (stopped && (i==1 || i==3 || i==duration+1)) {
                for (int j=0; j<stopped; ++j) skipPair(Gap::HitStop);
                if (i==3 && !std::strcmp(control,"count-stop")) --a->mNoHitTimer;
            }
            bool closing=close!=bool(i&1);
            actorStep(closing);
            if(i==0 || i==duration-1 || (retry && i==duration))
                contactSource(false,2,0,-5,5);
            scene().ChkAtTg();
            if(i==0 || (retry && i==duration)) {
                CHECK(!(a->mBodySph[0].mObjTg.mRPrm&1));
                CHECK(a->mBodySph[6].mObjTg.mRPrm&1);
            }
            if(i==1 && !std::strcmp(control,"short-protection")) a->mNoHitTimer=0;
            const unsigned expected=unsigned(i>=(close?2:1))+
                unsigned(retry && i>=duration+(close?2:1));
            CHECK(damage==expected && sounds==expected);
            CHECK(a->mBreakHealth==16-int(expected)*(strong?6:3));
        }
    }
    for(bool close : {false,true}) for(unsigned type : {0x4000u,0x100000u}) {
        initializeCombat();
        if(close) { actorStep(false); scene().ChkAtTg(); }
        actorStep(close);
        const auto arrow=contactSource(true,type,100,-60,10);
        if(!std::strcmp(control,"lost-projectile")) tags.erase(arrow+fork60::projectile::First);
        scene().ChkAtTg();
        CHECK(a->mBodySph[0].mObjTg.mHitObj==arrow);
        CHECK(gabi::at<dCcD_GObjInf>(arrow)->mObjAt.mHitObj==gabi::ea(&a->mBodySph[0]));
        if(close) { actorStep(false); scene().ChkAtTg(); }
        actorStep(true);
        CHECK(a->mBreakHealth==16);
        if(type==0x4000) CHECK(damage==1 && a->mActionState==ST_ACTION_HEAD_DAMAGE);
        else CHECK(!damage && a->mEnemyIce.mLightShrinkTimer==1 && !a->mWeaponState);
    }
    for(int i=0;i<3;i++) {
        initializeCombat();
        actorStep(false);
        auto arrow=contactSource(true,0x4000,i?100:0,-100,i==1?-46:0);
        if(i==2) ++a->mBsPcId;
        scene().ChkAtTg();
        CHECK(!(gabi::at<dCcD_GObjInf>(arrow)->mObjAt.mRPrm&1));
    }
    // A head reaching the shaft after it passed cannot claim the
    // earlier segment. Stopping at the wall also retires the path.
    for(int i=0;i<3;++i) {
        initializeCombat();
        actorStep(false);
        auto arrow=contactSource(true,0x4000,100,-120,-60);
        scene().ChkAtTg();
        CHECK(!(a->mBodySph[0].mObjTg.mRPrm&1));
        actorStep(true);
        if(i==0) a->mBodySph[0].mSph.mCenter.z=-110;
        gabi::store<float>(arrow+0x12c,10.f);
        fork60::projectile::mark(arrow,i==1?fork60::projectile::Stopped:fork60::projectile::Continue);
        submit(arrow);
        scene().ChkAtTg();
        CHECK(bool(a->mBodySph[0].mObjTg.mRPrm&1)==(i==2));
    }
    // Windup, active swings, recovery. The active sphere accepts an
    // unguarded hit or guard once. A rejection leaves the second try.
    for(int b : {1,2,6,7,100,101}) for(int variant=0;variant<5;variant++)
    for(Gap gap : {Gap::None,Gap::Menu,Gap::HitStop,Gap::MissedLive}) {
        if (gap!=Gap::None && variant!=1 && variant!=2) continue;
        initializeCombat();
        a->mActionState=ST_ACTION_FIGHT;
        a->mFightBehavior=b;
        const bool active=b==2 || b==7 || b==100;
        guard=variant==1;
        reject=variant==2;
        if(variant==3) held=73;
        actorStep(false);
        CHECK(scene().mObjAtCount==int(active));
        if(active) CHECK(a->mWeaponSph.mSph.mRadius==70 && a->mWeaponSph.mGObjAt.mSpl==6);
        addGuard(variant==4?151:80);
        scene().ChkAtTg();
        CHECK(strikes==unsigned(active && variant<2));
        held=0;
        reject=false;
        // Same shield and mace on both Moves. A menu or hit stop preserves
        // a spent swing. Missing a live interval retires it.
        skipPair(gap);
        actorStep(true);
        const bool fresh=gap==Gap::MissedLive;
        if (active) CHECK(bool(wwhd_t60_latch_pending(gabi::ea(&a->mWeaponSph)+5,t60_step_counter()))==!fresh);
        if(!std::strcmp(control,"repeat-guard") && guard) tags.erase(gabi::ea(&a->mWeaponSph)+5);
        addGuard(80);
        scene().ChkAtTg();
        const unsigned expected=active ? 1+unsigned(guard && fresh) : 0;
        CHECK(strikes==expected && blocks==unsigned(guard)*expected);
        CHECK(wounds==(active && !guard?2u:0u));
        if(active) {
            CHECK(a->mAtStarted==1);
            actorStep(false);
            CHECK(a->mWeaponSph.mSph.mRadius==50 && a->mWeaponSph.mSph.mCenter.x==30);
            // The next tagged attack must reach the same guard again.
            if (guard) addGuard(30);
            scene().ChkAtTg();
            if (guard) CHECK(strikes==expected+1 && blocks==expected+1 && !wounds);
            actorStep(true);
            CHECK(a->mWeaponSph.mGObjAt.mVec.x==-50);
        }
    }
    // Source reuse or a throw between samples must cancel the close.
    for(int i=0;i<3;++i) for(bool before : {false,true}) {
        initializeCombat();
        a->mActionState=ST_ACTION_FIGHT;
        a->mFightBehavior=2;
        auto disarm=[&] {
            if(i==0) ++StalfosHD::stActor(0x8000).mBsPcId;
            if(i==1) gabi::store<u8>(0x8430,3);
            if(i==2) a->mWeaponState=0;
        };
        if(before) disarm();
        actorStep(false);
        CHECK(scene().mObjAtCount==int(!before));
        scene().ChkAtTg();
        if(!before) disarm();
        actorStep(true);
        addGuard(80);
        scene().ChkAtTg();
        CHECK(!strikes && !a->mAtStarted);
    }
    for(int i=0;i<8192;i++) {
        const double r=i*6.283185307179586/8192.;
        StalfosHD::stSinCosTable()[i].mSin=float(std::sin(r));
        StalfosHD::stSinCosTable()[i].mCos=float(std::cos(r));
    }
    for(int b : {12,17,21,26}) {
        initializeCombat();
        a->mActionState=ST_ACTION_FIGHT;
        a->mFightBehavior=b;
        a->mSpinSpeed=(b==12 || b==21)?.6f:-.6f;
        a->mSpinSeCounter=500;
        guard=true;
        actorStep(false);
        CHECK(scene().mObjAtCount==1 && a->mWeaponSph.mGObjAt.mSpl==7);
        // 3000 -> 3500 angular units, velocity first. Quantize to
        // the high 13 bits used by the native joint table.
        const int direction = b==12 || b==21 ? 1 : -1;
        const double radians=((direction*1687 & 65535)>>3)*6.283185307179586/8192.;
        CHECK(a->mWeaponSph.mSph.mCenter.z==-80.f*float(std::sin(radians)));
        CHECK(a->mWeaponSph.mSph.mRadius==70.f*(1.5f*((.6f+(.6f+.1f))*.5f)));
        addGuard(80);
        scene().ChkAtTg();
        actorStep(true);
        addGuard(80);
        scene().ChkAtTg();
        CHECK(blocks==1 && !wounds && a->mAtStarted==1);
    }
    std::puts("Stalfos joint masks, phase expiry, projectile handoff, mace and shield checks passed");
}
