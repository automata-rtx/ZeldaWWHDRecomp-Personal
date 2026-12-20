// Native Stalfos execute through cc_set, using controlled animation resources.
static void rig() {
    initializeCombat();
    fullPose=true;
    plays=calcs=lineChecks=rolls=0;
    a->scale.set(1,1,1);
    a->mActionState=ST_ACTION_FIGHT;
    a->mFightBehavior=2;
    a->mEnemyIce.mScaleXZ=a->mEnemyIce.mScaleY=1;
    a->eyePos.set(0,100,-4);
    auto& actor=StalfosHD::stMorf(morf);
    actor.mpAnm=0x39000;
    actor.mEnd=60;
    actor.mAttribute=2;
    gabi::store<u32>(morf+4,0x39100);
    gabi::store<u32>(morf+0x30,0x37000);
    gabi::store<u32>(morf+0x78,0x36000);
    gabi::store<u32>(morf+0xa8,0x34000);
    gabi::store<u32>(morf+0xac,0x35000);
    gabi::store<float>(morf+0xb0,.25f);
    gabi::store<float>(morf+0xb4,0.f);
    gabi::store<float>(morf+0xb8,.5f);
    gabi::store<u32>(0x310ac,0x39300);
    gabi::store<u32>(0x39308,0x39200);
    gabi::store<u32>(0x32000,0x39400);
    gabi::store<u16>(0x39408,26);
    for (auto addr:{0x34000u,0x35000u,0x36000u,0x37000u,0x39000u,0x39100u,0x39214u,0x104b4628u})
        gabi::store<float>(addr,12.f);
}

static void poseChecks(const char* control) {
    staleJoint=!std::strcmp(control,"frozen-joint");
    for (int side : {-1,1}) for (int dz : {-1,0,1}) for (bool raised : {true,false}) {
        rig();
        guard=raised;
        auto& player=StalfosHD::stActor(linkAddr);
        player.eyePos.set(float(side*40),100,4.f+dz);
        const unsigned samples=bodySamples;
        actorStep(false);
        CHECK(bodySamples==samples+7);
        CHECK(a->mWeaponSph.mSph.mCenter.x==240.f);
        CHECK(a->eyePos.z==4 && a->mBodySph[0].mSph.mCenter.z==4);
        CHECK(!plays && calcs==1 && StalfosHD::stMorf(morf).mFrame==30);
        CHECK(gabi::load<float>(morf+0xb0)==.25f && !gabi::load<float>(morf+0xb4));
        CHECK(!gabi::load<float>(0x33000+48*ST_JNT_BUKI_e+12));
        for (auto addr:{0x34000u,0x35000u,0x36000u,0x37000u,0x39000u,0x39100u,0x39214u,0x104b4628u})
            CHECK(gabi::load<float>(addr)==12.f);
        if(!std::strcmp(control,"old-eye")) a->eyePos.z=-4;
        addGuard(240);
        scene().ChkAtTg();
        const bool blocked=raised && dz<=0;
        CHECK(strikes==1 && blocks==unsigned(blocked));
        auto& link=*gabi::at<dCcD_Cyl>(linkAddr+0x765c);
        CHECK(bool(link.mGObjTg.mRPrm&2)==blocked && bool(a->mWeaponSph.mGObjAt.mRPrm&1)==blocked);
        CHECK(link.mStts->mAtSpl==6 && wounds==(blocked?0u:2u));
        actorStep(true);
        CHECK(plays==1 && calcs==2 && StalfosHD::stMorf(morf).mFrame==31);
        CHECK(a->mWeaponSph.mSph.mCenter.x==80 && a->mBodySph[0].mSph.mCenter.z==12);
        addGuard(80);
        scene().ChkAtTg();
        CHECK(strikes==1);
    }
    for(int x : {310,311}) {
        rig();
        actorStep(false);
        addGuard(float(x));
        scene().ChkAtTg();
        CHECK(strikes==unsigned(x==310));
    }
    rig();
    a->mNoHitTimer=5;
    const unsigned before=bodySamples;
    actorStep(false);
    CHECK(!scene().mObjTgCount && bodySamples==before+7 && a->eyePos.z==4);
    // The rotating strike tests its full reach on each side of the arc.
    for (bool wall : {false,true}) {
        rig();
        blockWall=wall;
        a->mFightBehavior=12;
        a->mSpinSeCounter=1000;
        a->mSpinSpeed=1;
        a->speedF=3;
        actorStep(false);
        CHECK(lineChecks==1 && wallFrom==80 && wallTo>150);
        CHECK(scene().mObjAtCount==int(!wall));
        scene().ChkAtTg();
        actorStep(true);
        CHECK(rolls==unsigned(wall) && lineChecks==(wall?1u:2u));
        CHECK((a->mActionState==ST_ACTION_PATROL)==wall);
        CHECK(bool(a->mAtStarted)==!wall);
    }
    blockWall=false;
    // Enter through fight2 mode 3. A halfway free endpoint 30 units
    // above the hand stays there after length projection.
    initializeCombat();
    a->mActionState=ST_ACTION_FIGHT_UNARMED;
    a->mMode=3;
    a->mWeaponState=0;
    a->mNunMode=2;
    a->mEnemyIce.mScaleXZ=a->mEnemyIce.mScaleY=1;
    a->mNun.mPos[2].set(70,30,0);
    a->mNun.mSpeed[2].set(0,15,0);
    actorStep(false);
    CHECK(!scene().mObjAtCount && scene().mObjTgCount==7);
    scene().ChkAtTg();
    actorStep(true);
    CHECK(a->mMode==4 && a->mNunMode==3);
    scene().ChkAtTg();
    actorStep(false);
    CHECK(scene().mObjAtCount==1 && a->mWeaponSph.mSph.mRadius==30);
    CHECK(a->mWeaponSph.mSph.mCenter.x==70 && a->mWeaponSph.mSph.mCenter.y==30);
    addGuard(70);
    scene().ChkAtTg();
    CHECK(strikes==1);
    actorStep(true);
    addGuard(70);
    scene().ChkAtTg();
    CHECK(strikes==1 && a->mAtStarted==1);
    std::puts("Stalfos morph sampling, shield sector, wall sweep and unarmed reach passed");
}
