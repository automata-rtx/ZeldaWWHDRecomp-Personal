// Isolated production procedures with the engine services in hybrid_link_terrain.h.
static void heldPositions(LinkFixture* p) {
    // Last tick moved +12. A tag at z=16 is beyond the stopped player.
    for (int proc : {0x0f, 0x10, 0x11, 0x68}) for (unsigned m : {0u, 1u}) {
        std::memset(ppc_ptr(gabi::ea(p)), 0, sizeof(*p));
        p->mpCLModel.v = gabi::ea(p) + 0xc000;
        p->mCurProc = proc;
        p->mProcVar3 = 3; // scripted knockback
        p->mProcVar6 = 1;
        p->mAcch.m_flags = Bg::GROUND_HIT;
        const u32 tag = t60_step_counter();
        for (int frame : {0, 1}) {
            step(1, m);
            gabi::store<u32>(0x101ff558, tag + frame);
            p->old.pos.z = p->current.pos.z = 12.f * frame;
            p->shape_angle.y = 400 * frame;
            lkT60Crawl_begin(p);
            assert(lkT60Crawl_moveSkip());
            lkT60Crawl_show(p);
            const bool crosses = hybridPuzzle::crosses(0, 0, p->old.pos.z - 16, 0, 0,
                                                        p->current.pos.z - 16, .25, 1);
            assert(crosses == (!m && frame));
            assert(p->shape_angle.y == (m ? 400 : 600) * frame);
            step(2, m);
            lkT60Crawl_begin(p);
            assert(!lkT60Crawl_moveSkip() && p->current.pos.z == 12 * frame);
            float dt = lkT60Crawl_moveOpen();
            assert(dt == .5f && t60::dt() == 1);
            lkT60Crawl_moveClose(dt);
        }
    }
}

static void straightTunnel(LinkFixture* p) {
    for (int barrier : {2, 5, 7}) {
        std::memset(ppc_ptr(gabi::ea(p)), 0, sizeof(*p));
        step(1);
        const u32 tag = t60_step_counter();
        gabi::store<u32>(0x101ff558, tag);
        p->mCurProc = 0x11;
        p->mModeFlg = 0x04000000;
        p->mProcVar0 = -1;
        p->mProcVar3 = 20;
        p->m370C.z = 75;
        p->mAcch.m_flags = Bg::GROUND_HIT;
        p->mFrameCtrlUnder[0].setRate(2);
        p->mFrameCtrlUnder[0].setFrame(7.5f);
        for (int k : {1, 2}) {
            if (k == 2) step(2);
            lkT60Crawl_begin(p);
            const bool live = lkT60Bg::decisionBegin(p, tag);
            p->setResetFlg0(0);
            assert(!lkT60Crawl_moveSkip() && p->procCrawlAutoMove());
            assert(t60::dt() == .5f && p->mProcVar3 == 19 && (p->resetFlg0() & 0x1000));
            // 3 * rate * sin(pi / 2) = 6 along the tunnel.
            assert(p->mNormalSpeed == 6 && !lkT60Crawl_moveOpen());
            closeWindow(p, live);
            if (k == 1) lkT60Land::frameStart(p, tag, false);
            p->speed.z = p->mNormalSpeed;
            p->advance();
            auto& z = p->current.pos.z;
            assert(!lkT60Land::begin(p->mAcch.m_flags, p->old.pos, p->current.pos, tag, false));
            assert(z == p->old.pos.z + 3 && p->old.pos.z == std::min((k-1)*3, barrier));
            const bool hit = z >= barrier;
            if (hit) z = barrier;
            // A short entry centred between checks survives unless clipped.
            const float center = k == 1 ? 2.5f : 5.5f;
            assert(hybridPuzzle::crosses(0, 0, p->old.pos.z - center, 0, 0, z - center,
                                         .0625, 1) == (barrier > center));
            check(p, Bg::GROUND_HIT | (hit ? Bg::WALL_HIT : 0), Bg::GROUND_HIT);
            lkT60Crawl_show(p);
            assert(z == std::min(k*3, barrier));
        }
    }
    p->m35A0 = -1;
    assert(lkT60Crawl_isWhole(p)); // direct centre chase
    p->m35A0 = 0;
    p->mProcVar3 = 1;
    assert(lkT60Crawl_isWhole(p)); // timeout
}

static void impactsOnTerrain(LinkFixture* p) {
    for (int phase : {1, 2}) for (int kind : {0, 1, 2}) {
        // Falling from 5 or 13 with v=-10, g=-4. Ground y=0 or
        // a wall with circle clearance 4 at z=6 or 14.
        const auto tag = start(p, 0x68, phase == 1 ? 5 : 13, -10, Bg::LINE_CHECK);
        impacts = 0;
        for (int k = 1; k <= phase; ++k) {
            const bool touch = k == phase;
            auto& pos = p->current.pos;
            assert(pos.z == k * 8 && (pos.y <= 0) == touch);
            u32 flags = Bg::LINE_CHECK;
            if (touch && !kind) {
                flags |= Bg::GROUND_HIT;
                pos.y = p->speed.y = 0;
            } else if (touch) {
                pos.z = k * 8 - 2;
                flags |= Bg::WALL_HIT;
                auto& c = p->mAcchCir[0];
                c.m_flags = dBgS_AcchCir::WALL_HIT;
                c.m_wall_r = 4;
                wallZ = pos.z + (kind == 1 ? 4 : 30); // outside confirmation ray
            }
            check(p, flags, Bg::LINE_CHECK);
            step(k == 1 ? 2 : 1);
            lkT60Crawl_begin(p);
            const bool live = lkT60Bg::decisionBegin(p, tag + k - 1);
            assert(p->procLargeDamage());
            assert(impacts == (touch && kind != 2));
            closeWindow(p, live);
            if (!touch) p->advance();
        }
        assert(p->mCurProc == (kind == 0 ? 0x69 : kind == 1 ? 0x6a : 0x68));
    }
}

static void wallTransitions(LinkFixture* p) {
    for (int phase : {1, 2}) for (int proc : {6, 0x27, 0x37}) for (int type : {3, 4}) {
        const auto tag = start(p, proc, 120, 0);
        if (proc == 0x37) p->mModeFlg = 0x40000;
        p->mStickDistance = 1;
        p->mLadderTopY = 400;
        catches = 0;
        for (int k = 1; k <= phase; ++k) {
            const float stop = phase * 8 - 1;
            const bool hit = p->current.pos.z >= stop;
            if (hit) p->current.pos.z = stop;
            check(p, hit ? Bg::WALL_HIT : 0);
            step(k == 1 ? 2 : 1);
            const bool live = lkT60Bg::decisionBegin(p, tag + k - 1);
            p->mFrontWallType = hit ? type : 1;
            p->mWaterY = 130;
            const float before = p->current.pos.y;
            assert(bool(p->changeFrontWallTypeProc()) == hit);
            assert(catches == hit);
            closeWindow(p, live);
            if (!hit) { p->advance(); continue; }
            assert(!p->mFrontWallTimer);
            if (proc == 6) assert(p->mCurProc == (type == 3 ? 0x3d : 0x38));
            else if (type == 3) {
                assert(p->mCurProc == 0x3f && p->current.pos.y == before - (proc == 0x37 ? 60 : 0));
            } else {
                // First rung within 90 of the water, or one below Link.
                assert(p->mCurProc == 0x3c && p->current.pos.y == 75);
                assert(p->current.pos.x == -1 && p->current.pos.z == 20.5f);
            }
            if (phase == 1) assert(hybridLink::remainder.active(p));
        }
    }
    for (int cancel : {0, 1, 2, 3, 4}) {
        unsigned m = cancel == 0 ? 0 : 1;
        auto tag = start(p, 6, 10, 0, Bg::WALL_HIT, m);
        check(p, Bg::WALL_HIT);
        step(2, m);
        if (cancel == 4) gabi::store<u32>(gabi::ea(p) + 4, 555); // stale hit, new actor
        bool live = lkT60Bg::decisionBegin(p, tag);
        p->mFrontWallType = 3;
        p->mStickDistance = cancel == 1 ? .05f : 1;
        if (cancel == 2) p->setNoResetFlg1(0x02000000);
        if (cancel == 3) p->mDemo.mDemoType = 1;
        assert(!p->changeFrontWallTypeProc());
        closeWindow(p, live);
    }
    start(p, 6, 0, 0);
    p->mFrontWallType = 6;
    p->mStickDistance = 1;
    p->mAcch.m_flags = Bg::WALL_HIT;
    for (int k = 1; k <= 9; ++k) {
        step(k % 2 ? 1 : 2);
        assert(bool(p->changeFrontWallTypeProc()) == (k == 9));
        assert(p->mFrontWallTimer == (k + 1) / 2 && jumps == (k == 9));
    }
}

static void ledgeClearance(LinkFixture* p) {
    // Both shoulder probes clamp the approach to y=0. The pull-up
    // candidate is 22 ahead at y=130, with its own roof.
    for (int phase : {1, 2}) for (float roof : {124.f, 125.f, 126.f}) {
        step(phase);
        std::memset(ppc_ptr(gabi::ea(p)), 0, sizeof(*p));
        p->mCurProc = 0x3f;
        p->current.pos.y = 4;
        p->mAcch.m_flags = Bg::ROOF_HIT;
        gabi::at<cM3dGPla>(plane)->mNormal.y = 1;
        clearance = roof;
        pulls = rollbacks = 0;
        p->checkBgClimbMove();
        assert(pulls == (roof > 125) && rollbacks == (roof <= 125));
        assert(p->current.pos.z == (pulls ? 22 : 0) && p->current.pos.y == (pulls ? 130 : 0));
        if (!pulls) {
            assert(p->mCurProc == 0x3f);
            step(3 - phase);
            clearance = 126;
            p->checkBgClimbMove();
            assert(pulls == 1 && rollbacks == 1 && p->current.pos.z == 22);
        }
    }
}

static void swimTransitions(LinkFixture* p) {
    // A full +6 forecast would surface a still-descending swimmer.
    // At exactly 55.1 the strict depth comparison must also reject.
    for (int phase : {1, 2}) for (bool falling : {false, true}) {
        step(phase);
        lkT60_posAddReset();
        lkT60_swimRiseDrop();
        std::memset(ppc_ptr(gabi::ea(p)), 0, sizeof(*p));
        p->mCurProc = 0x37;
        p->mModeFlg = 0x40000;
        p->mEquipItem = 0x100;
        p->mWaterY = falling ? 40.f : 55.1f;
        p->maxFallSpeed = -100;
        p->speed.y = falling ? -5.f : 0.f;
        surfaces = 0;
        assert(!p->changeSwimUpProc() && !surfaces);
        assert(p->speed.y == (falling ? -2.f : 3.f));
        p->advance();
        assert(p->current.pos.y == (falling ? -.25f : 2.25f));
        if (falling) {
            step(3 - phase);
            assert(p->changeSwimUpProc() && surfaces == 1 && !lkT60_swimRiseTake());
        }
    }
    for (unsigned m : {0u, 1u}) for (int phase : {1, 2}) {
        const float y = phase == 1 ? 41 : 36;
        auto tag = start(p, 0x36, y, 9.5f, 0, m, 0);
        p->mModeFlg = 0x40000;
        surfaces = 0;
        for (int k = 1; k <= phase; ++k) {
            reinterpret_cast<LinkMotionWater*>(&p->mAcch.m_wtr)->m_height = 100;
            check(p, Bg::WATER_HIT | Bg::WATER_IN);
            step(k == 1 ? 2 : 1, m);
            bool live = lkT60Bg::decisionBegin(p, tag + k - 1);
            const bool rise = k == phase && (m || k == 2);
            assert(bool(p->changeSwimUpProc()) == rise && surfaces == rise);
            closeWindow(p, live);
            if (rise) assert(p->current.pos.y == 100 && !p->speed.y && !lkT60_swimRiseTake());
            else if (k < phase) p->advance();
        }
    }
    for (int phase : {1, 2}) for (int kind : {0, 1, 2, 3, 4}) {
        auto tag = start(p, 0x37, 100, 0, 0, 1, 0);
        p->mModeFlg = 0x40000;
        Link07::fixtureInfo()->play.mAirMeter = 820;
        exits = 0;
        for (int k = 1; k <= phase; ++k) {
            reinterpret_cast<LinkMotionWater*>(&p->mAcch.m_wtr)->m_height = 100;
            safeFloor = k == phase && kind != 3;
            waterfall = k == phase && kind == 4;
            check(p, Bg::WATER_HIT);
            p->mAcch.m_ground_h = kind == 1 ? 15 : 16;
            gabi::at<cM3dGPla>(plane)->mNormal.y = kind == 2 ? .49f : .5f;
            step(k == 1 ? 2 : 1);
            bool live = lkT60Bg::decisionBegin(p, tag + k - 1);
            bool leave = k == phase && (kind == 0 || waterfall);
            assert(bool(p->changeSwimOutProc()) == leave && exits == leave);
            closeWindow(p, live);
            if (leave) assert(p->mCurProc == (waterfall ? 0x27 : 6));
            assert(Link07::fixtureInfo()->play.mAirMeter == 820);
            if (k < phase) p->advance();
        }
    }
}
