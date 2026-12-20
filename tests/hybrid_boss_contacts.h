// Use the actual Set/ChkAtTg/clear/accept code. The native geometry
// service is replaced by an independent two-dimensional distance test.
static bool bossGeometry;
static unsigned bossCrosses;
static bool bossCross(unsigned a,unsigned b,cXyz& pos) {
    auto f=[](unsigned p){return gabi::load<float>(p);};
    const bool capsule=gabi::load<unsigned>(a-4)==0x1004AF70;
    const float x=f(a),y=f(a+4),dx=capsule?f(a+12)-x:0,dy=capsule?f(a+16)-y:0;
    const float u=f(b),v=f(b+4),d=dx*dx+dy*dy;
    const float s=d?((u-x)*dx+(v-y)*dy)/d:0;
    const float t=s<0?0:s>1?1:s;
    if (capsule) assert(gabi::load<unsigned>(a+24)==0x1004af60);
    const float r=f(a+(capsule?28:12))+f(b+12);
    ++bossCrosses;
    pos.x=u;pos.y=v;pos.z=0;
    return std::hypot(x+dx*t-u,y+dy*t-v)<r;
}

#ifdef HYBRID_TEST_BOSS_CONTACTS
template<class Make,class Tick,class Check,class Hit>
void bossChecks(Make make,Tick tick,Check check,Hit hit) {
    using namespace fork60;
    // Match the real shape vtables, with virtual calls serviced locally.
    assert(VirtualAlloc(PPC_MEM_BASE+0x10040000,0x10000,0x3000,4)==PPC_MEM_BASE+0x10040000);
    bossGeometry=true;
    constexpr unsigned base=0x8b1c;
    auto pose=[](auto* c, unsigned shape, float x,float y,float r) {
        auto p=gabi::ea(c)+0x118;
        gabi::store<unsigned>(p-4,shape);
        for(unsigned i=0; i<7; ++i) gabi::store<float>(p+4*i,0);
        gabi::store<float>(p,x);
        gabi::store<float>(p+4,y);
        if (shape==0x1004AF70) gabi::store<unsigned>(p+24,0x1004af60);
        gabi::store<float>(p+(shape==0x1004AF70?28:12),r);
        if(shape==0x1004B160)gabi::store<float>(p+16,70);
    };
    auto sword=[&](auto* c,float x,float y,float tx,float ty) {
        pose(c,0x1004AF70,x,y,20);
        gabi::store<float>(gabi::ea(c)+0x124,tx);
        gabi::store<float>(gabi::ea(c)+0x128,ty);
    };
    auto* root=make(base,0x2000,0x1000,0xa8,true);
    auto* tip=make(base+0x138,0x2000,0x1000,0xa8,true);
    auto* tail=make(base+0x270,0x2000,0x1000,0xa8,true);
    constexpr unsigned addr=0x29000;
    for(int id:{0xea,0xeb,0xec,0xed,0xee,0xf0,0xf1,0xd3,0xd9,0xda,0xf3,0xf4,0xf5,0xf6,0x1c0,0xf2,0xd4})
    for(bool reversed:{false,true}) for(int variant=0;variant<(id==0xd4?19:17);++variant) {
        auto* body=make(addr,0x29800,0x28000,id,false);
        gabi::store<unsigned>(0x28488,variant==17?~0u:70u);
        for(auto delta:{0x94,0x9c,0xb0})gabi::store<unsigned>(addr+delta,0);
        const float x=variant==1?131:variant==2?80:125;
        tick(true);
        pose(body,0x1004B258,x,variant==6?10000:0,10);
        if(variant==3) check({}); else check({body});
        tick(false);
        const bool opening=variant==7;
        sword(root,0,0,100,0);
        sword(tip,80,-60,100,0);
        sword(tail,0,0,80,-60);
        for(auto* c:{root,tip,tail})gabi::store<float>(gabi::ea(c)+0x7c,opening?0:13);
        blade::mark(base,opening,false);
        if(opening) check({root}); else check({root,tip,tail});
        assert(!deliveries);
        tick(true);
        divide=false; // both boxes at close can miss the observed contact
        if(variant==4)reject=true;
        if(variant==5) {body->mStts->m_apid=80; gabi::store<unsigned>(0x28004,80);}
        if(variant==8)held=0x28007;
        if(variant==9)++wwhd_t60_step_counter;
        if(variant==10)body->mObjTg.mType=6;
        if(variant==11)::mode=0;
        if(variant==12)body->mObjTg.mSPrm=2;
        if(variant==14)gabi::store<unsigned>(addr+0x94,1);
        if(variant==15)gabi::store<unsigned>(addr+0x9c,2);
        if(variant==16)gabi::store<unsigned>(addr+0xb0,3);
        if(variant==18)gabi::store<unsigned>(0x28488,71);
        pose(body,0x1004B258,x,0,10);
        sword(root,0,0,80,60);
        sword(tip,80,-60,80,60);
        sword(tail,0,0,80,-60);
        blade::mark(base,variant==13,opening);
        const bool expected=variant==0||variant==2||variant==7;
        if(reversed)check({body,root,tip,tail});else check({root,tip,tail,body});
        assert(hit(body)==expected && deliveries==unsigned(expected));
        if(expected)assert(reaction==(opening?0:26));
        assert(gabi::load<float>(base+0x124)==80 && gabi::load<float>(addr+0x118)==x);
        held=0;::mode=1;
    }
    // Boss attacks move across Link's actual sampled position. At the
    // closing point Link is already clear. A different-time overlap alone
    // must fail. Verify a native veto and identical target positions too.
    auto* source=make(addr,0x29800,0x28000,0xee,true);
    auto* body=make(0x865c,0x2000,0x1000,0xa8,false);
    for(int n=0;n<6;++n) {
        tick(true);
        gabi::store<float>(0x28314,0);
        pose(source,0x1004B258,0,0,10);
        check({source});
        tick(false);
        pose(body,0x1004B160,n==1?29:10,0,5);
        check({body});
        tick(true);
        pose(source,0x1004B258,20,0,10);
        gabi::store<float>(0x28314,20);
        pose(body,0x1004B160,n==2?20:70,0,5);
        if(n==3)reject=true;
        if(n==4)source->mObjAt.mAtp=3;
        if(n==5)held=0x1007;
        check({body,source});
        assert(hit(body)==(n==0||n==2) && deliveries==unsigned(n==0||n==2));
        assert(gabi::load<float>(addr+0x118)==20);
        held=0;
    }
    // The active window ends after the first sample. Reuse a live Link
    // collider for acceptance, but never attack with its wind-down pose.
    auto* target=make(addr,0x29800,0x28000,0xd9,false);
    auto freeze=[](bool menu){
        for(int i=0;i<2;++i) {
            ++wwhd_t60_step_counter;
            if(menu) hit_clock::noteActorPause();
            hit_clock::finishStep(!menu);
        }
    };
    // Freeze before the entire swing, or on either side of its last
    // active sample. A live omission (n==8) must still cancel recovery.
    for(int stop:{0,1,2,3}) for(int n=0;n<9;++n) {
        if(stop==1) freeze(true);
        tick(true);
        pose(target,0x1004B258,125,0,10);
        check({target});
        if(stop==2) freeze(false);
        tick(false);
        gabi::store<unsigned char>(0x13ac,2);
        gabi::store<unsigned>(0x75f0,9);
        gabi::store<unsigned short>(0x79b0,31);
        root->mObjAt.mSPrm=3;
        sword(root,0,0,n==6?50:100,0);
        blade::mark(base,false,false);
        check({root});
        if(stop==3) freeze(true);
        tick(true);
        root->mObjAt.mSPrm=2;
        sword(root,0,0,n==6?100:50,0);
        if(n==1)gabi::store<unsigned char>(0x13ac,0);
        if(n==2)gabi::store<unsigned>(0x75f0,10);
        if(n==3)gabi::store<unsigned short>(0x79b0,33);
        if(n==4)reject=true;
        if(n==7)held=0x1007;
        if(n==8)++wwhd_t60_step_counter;
        if(n==5)check({target});else check({body,target});
        assert(deliveries==unsigned(n==0) && hit(target)==(n==0));
        assert(root->mObjAt.mSPrm==2 && gabi::load<float>(base+0x124)==(n==6?100:50));
        held=0;
    }
    // Arrows and boomerangs. Never use a rounded arrow cap past a
    // wall-clipped tip, or repeat an outbound sample after a reflection.
    for (bool arrow:{false,true}) for(int n=0;n<5;++n) {
        unsigned owner=arrow?0x30000:0x14000,slot=owner+(arrow?0x4b8:0x262c8);
        auto* weapon=make(slot,owner+0x100,owner,arrow?0x1d8:0x1b0,true);
        tick(true);
        pose(target,0x1004B258,30,0,10);
        check({target});
        tick(false);
        sword(weapon,0,0,n==1?29:40,0);
        gabi::store<float>(owner+0x314,40);
        projectile::mark(slot,projectile::First);
        check({weapon});
        tick(true);
        divide=false;
        if(n==2)reject=true;
        if(n==3)held=owner+7;
        sword(weapon,0,0,80,0);
        projectile::mark(slot,n==4?projectile::First:projectile::Continue);
        check({target,weapon});
        const bool expected=n==0 || (n==1&&!arrow);
        assert(deliveries==unsigned(expected) && hit(target)==expected);
        held=0;
    }
    // Midpoint tip wins over a later root on the same part, even if
    // the root has earlier registration priority.
    tick(true);
    pose(target,0x1004B258,80,0,10);
    check({target});
    tick(false);
    root->mObjAt.mSPrm=3;
    sword(root,0,0,0,100);
    sword(tip,80,0,0,100);
    gabi::store<float>(base+0x7c,17);
    blade::mark(base,false,false);
    check({root,tip});
    tick(true);
    sword(root,0,0,100,0);
    sword(tip,80,0,100,0);
    blade::mark(base,false,false);
    check({root,tip,target});
    assert(deliveries==1 && target->mObjTg.mHitObj.get()==tip && reaction==34);

    // A stopped arrow has no new flight. The target crosses the already
    // clipped shaft, with the closing target and wall both out of reach.
    auto* arrow=make(0x304b8,0x30100,0x30000,0x1d8,true);
    for(int variant=0;variant<4;++variant) {
        tick(true);
        const float x=variant==1?45:30;
        pose(target,0x1004B258,x,22,50);
        gabi::store<float>(0x28318,22);
        check({target});
        tick(false);
        sword(arrow,0,0,40,0);
        gabi::store<float>(0x304b8+0x134,1);
        projectile::mark(0x304b8,projectile::First);
        check({arrow});
        tick(true);
        pose(target,0x1004B258,x,62,50);
        if(variant!=2)gabi::store<float>(0x28318,62);
        projectile::mark(0x304b8,projectile::Stopped);
        if(variant==3)reject=true;
        check({arrow,target});
        assert(hit(target)==(variant==0) && deliveries==unsigned(variant==0));
    }
    // The rotating vine sampler must use the same joint, even when two
    // adjacent registrations point at different positions.
    auto* vine=make(0x28960,0x29800,0x28000,0xec,false);
    for(int n=0;n<4;++n) {
        tick(true);
        gabi::store<unsigned short>(0x283d4,0);
        gabi::store<short>(0x283e4,0);
        pose(vine,0x1004B258,500,0,10);
        // Next registration is chain point 7.
        gabi::store<float>(0x28440+7*0x1c,n==1?500:125);
        check({vine});
        tick(false);
        sword(root,0,0,100,0);
        blade::mark(base,false,false);
        check({root});
        tick(true);
        gabi::store<unsigned short>(0x283d4,n==2?2:1);
        if(n==3)gabi::store<short>(0x283e4,1);
        pose(vine,0x1004B258,125,0,10);
        sword(root,0,0,80,60);
        blade::mark(base,false,false);
        check({root,vine});
        assert(hit(vine)==(n==0) && deliveries==unsigned(n==0));
    }
    // Both poses are submitted by the actor. The real first pose decides
    // immediately, even on a curved path. A reconstructed chord between
    // the two closing positions must never turn a real miss into a hit.
    unsigned physical=0;
    for(int profile:{0xea,0xeb,0xec,0xed,0xee,0xef,0xf0,0xf1,0xf2,0xf3,0xf4,
                     0xf5,0xf6,0xd0,0xd2,0xd3,0xd4,0xd9,0xda,0xe1,0xe2,0x1c0,0x64,0xcc,0xcd,0xcf})
    for(int variant=0;variant<6;++variant) {
        auto* part=make(addr,0x29800,0x28000,profile,false);
        gabi::store<unsigned>(0x28488,70);
        if (profile==0xcf) {
            gabi::store<unsigned char>(0x283ee,0);
            assert(!boss::Member{}.read(part));
            gabi::store<unsigned char>(0x283ee,10);
        }
        if (profile==0xcd) {
            gabi::store<unsigned char>(0x28544,2);
            assert(!boss::Member{}.read(part));
            gabi::store<unsigned char>(0x28544,4+(variant&1));
        }
        tick(true);
        pose(part,0x1004B258,80,0,10);
        check({part});
        tick(false);
        pose(part,0x1004B258,80,variant==1?31:0,10);
        sword(root,0,0,100,0);
        blade::mark(base,false,false);
        if (variant==2) reject=true;
        check({root,part});
        const bool first=variant!=1 && variant!=2;
        assert(hit(part)==first && deliveries==unsigned(first));
        tick(true);
        if(variant==3) {part->mStts->m_apid=80;gabi::store<unsigned>(0x28004,80);}
        pose(part,0x1004B258,80,0,10);
        sword(root,0,0,variant==1?0:100,variant==1?100:0);
        blade::mark(base,variant==4,false);
        if(variant==5)++wwhd_t60_step_counter;
        check({part,root});
        const bool last=variant>=2;
        assert(hit(part)==last && deliveries==unsigned(last));
        ++physical;
    }
    // Two independently enabled parts on one actor. A returning eye
    // cannot retroactively take a hit while only the hand was active.
    // It still owns its ordinary hit if the weapon reaches it at close.
    for (bool reaches:{false,true}) {
        auto* eye=make(addr,0x29800,0x28000,0xf0,false);
        auto* hand=make(0x2a000,0x29800,0x28000,0xf0,false);
        tick(true);
        pose(eye,0x1004B258,80,0,10);
        check({eye});
        tick(false);
        pose(hand,0x1004B258,50,0,10);
        sword(root,0,0,100,0);
        blade::mark(base,false,false);
        check({root,hand});
        assert(hit(hand) && deliveries==1);
        tick(true);
        pose(eye,0x1004B258,80,0,10);
        sword(root,0,0,reaches?100:0,reaches?0:100);
        blade::mark(base,false,false);
        check({root,hand,eye});
        assert(!hit(hand) && hit(eye)==reaches && deliveries==unsigned(reaches));
        ++physical;
    }
    // Skull Hammer on the mask. Preserve a real miss, spend only a
    // confirmed hit, and never move an unrelated slow target to mid-step.
    for (int variant=0;variant<4;++variant) {
        auto* mask=make(addr,0x29800,0x28000,0xee,false);
        auto* slow=make(0x2a000,0x2b000,0x2c000,0xd6,false);
        gabi::store<unsigned short>(0x1000+0x69b0,0x33);
        tick(false);
        pose(mask,0x1004B258,80,variant==1?31:0,10);
        pose(slow,0x1004B258,80,0,10);
        sword(root,0,0,100,0);
        blade::mark(base,false,false);
        if (variant==2) reject=true;
        check({root,slow,mask});
        assert(hit(mask)==(variant==0 || variant==3) && !hit(slow));
        tick(true);
        pose(mask,0x1004B258,80,0,10);
        if (variant==3) {
            check({mask});
            assert(!hit(mask) && !deliveries);
        } else {
            sword(root,0,0,100,0);
            blade::mark(base,false,false);
            check({mask,root,slow});
            assert(hit(mask)==(variant!=0) && hit(slow));
        }
        ++physical;
    }
    gabi::store<unsigned short>(0x1000+0x69b0,0);
    for(bool isArrow:{false,true}) {
        unsigned owner=isArrow?0x30000:0x14000,slot=owner+(isArrow?0x4b8:0x262c8);
        auto* weapon=make(slot,owner+0x100,owner,isArrow?0x1d8:0x1b0,true);
        auto* part=make(addr,0x29800,0x28000,0xf0,false);
        for(int stop:{0,1,2}) for(int phase=0;phase<3;++phase) {
            tick(false);
            pose(part,0x1004B258,30,phase?40:0,10);
            sword(weapon,0,0,40,0);
            gabi::store<float>(owner+0x314,40);
            projectile::mark(slot,projectile::First);
            check({part,weapon});
            assert(hit(part)==(phase==0));
            if(stop) freeze(stop==2);
            tick(true);
            pose(part,0x1004B258,phase==2?5:70,0,10);
            sword(weapon,0,0,80,0);
            projectile::mark(slot,projectile::Continue);
            check({weapon,part});
            assert(hit(part)==(phase==1) && deliveries==unsigned(phase==1));
            ++physical;
        }
    }
    for(int stop:{0,1,2}) for(int n=0;n<5;++n) {
        auto* arm=make(addr,0x29800,0x28000,0xf0,true);
        tick(false);
        pose(arm,0x1004B258,0,0,10);
        pose(body,0x1004B160,0,0,5);
        if(n==1)reject=true;
        check({arm,body});
        assert(hit(body)==(n!=1));
        if(stop) freeze(stop==2);
        tick(true);
        if(n==2) ++wwhd_t60_step_counter;
        if(n==3) {arm->mStts->m_apid=80;gabi::store<unsigned>(0x28004,80);}
        if(n==4) arm->mObjAt.mType=6;
        check({body,arm});
        assert(hit(body)==(n!=0) && deliveries==unsigned(n!=0));
        ++physical;
    }
    std::printf("PASS physical boss registrations (%u cases)\n",physical);
    bossGeometry=false;
    std::printf("PASS boss dispatch (%u independent geometry queries)\n",bossCrosses);
}
#endif
