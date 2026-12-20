// The real actor, cLib motion, five terrain probes, trigger, matrix,
// cylinder and marker run with synthetic guest data and engine services.
static void trapStep(daObjTrap_c& a,int k) {
    if (!(k&1) || !scene.cylinders) playerStart=later || held ? player.current.pos : player.old.pos;
    const int matrices=scene.matrices, cylinders=scene.cylinders, bg=scene.backgrounds;
    sample(k);
    CHECK(a._execute() && t60::dt()==.5f);
    CHECK(scene.matrices==matrices+1 && scene.cylinders==cylinders+1);
    CHECK(scene.backgrounds==bg+scene.valid);
    CHECK(fork60::surface_rate::physical(0x1000)==scene.valid);
    CHECK(scene.matrix.x==a.current.pos.x && scene.matrix.z==a.current.pos.z);
    CHECK(a.model.mBaseTransformMtx.m[0][0]==a.shape_angle.x);
    CHECK(scene.cylinder.x==a.current.pos.x && scene.cylinder.z==a.current.pos.z);
    CHECK(scene.cylinder.y==a.current.pos.y-40);
    if (scene.valid) CHECK(scene.mesh.x==a.current.pos.x && scene.mesh.z==a.current.pos.z);
}
static void trapMotion(int phase) {
    for (int sign : {-1,1}) {
        daObjTrap_c a;
        a.mDirection.x=sign;
        a.mTarget.x=sign*10000;
        a.mSearchVelocity.x=sign*100;
        for (int i=0;i<8;++i) {
            trapStep(a,i+phase);
            CHECK(a.current.pos.x==sign*25*(i+1) && a.mDisplacement.x==sign*50);
            CHECK(scene.moves==(i+1+phase)/2 && scene.rays==5*(i+1));
        }
        a.mMode=a.MODE_CHASE;
        float v=50, x=200;
        for (int i=0;i<42;++i) {
            // Sum an unclamped geometric series. After the unit floor
            // binds use the original signed velocity-first difference.
            double delta=100.-v;
            const double step=std::min(delta,std::max(1.,delta*.06));
            const double midV=delta*.06>1 ? 100-delta*std::sqrt(.94) : v+.5*step;
            const double midX=delta*.06>1 ? x+50-delta*.94*(1-std::sqrt(.94))/.06 : x+.5*v+.375*step;
            trapStep(a,phase+8+2*i);
            // One float rounding of delta/velocity and position each.
            CHECK(std::abs(sign*a.current.pos.x-midX)<=std::ldexp(midX,-22));
            CHECK(std::abs(sign*a.mDisplacement.x-midV)<=std::ldexp(midV,-22));
            v+=float(step); x+=v;
            trapStep(a,phase+9+2*i);
            CHECK(a.current.pos.x==sign*x && a.mDisplacement.x==sign*v);
            CHECK(!scene.impacts);
        }
        CHECK(v==100);
    }
    // A new chase command cannot inherit the preceding endpoint.
    daObjTrap_c changed;
    changed.mMode=changed.MODE_CHASE;
    changed.mDisplacement.x=50;
    trapStep(changed,phase);
    changed.mSearchVelocity.x=changed.mDisplacement.x;
    const float expected=changed.current.pos.x+.5f*changed.mDisplacement.x;
    trapStep(changed,phase+1);
    CHECK(changed.current.pos.x==expected && changed.current.pos.x!=53);
    // A non-axial track and an external relocation invalidate any
    // remaining displacement planned before the intervention.
    daObjTrap_c a;
    a.mTarget={600,0,800};
    a.mDirection={.6f,0,.8f};
    trapStep(a,phase);
    CHECK(a.current.pos.x==15 && a.current.pos.z==20);
    a.current.pos={60,0,80};
    trapStep(a,phase+1);
    CHECK(a.current.pos.x==75 && a.current.pos.z==100);
    trapStep(a,phase+2);
    CHECK(a.current.pos.x==90 && a.current.pos.z==120);
    // Chase can encounter the endpoint on either half. A wall just
    // beyond the tip at arrival must not extend the path.
    for (int half : {0,1}) {
        daObjTrap_c b;
        b.mMode=b.MODE_CHASE;
        b.mDisplacement.x=50;
        b.mTarget.x=half?49:24;
        scene.wall[0]=b.mTarget.x+151;
        for (int j=0;j<=half;++j) trapStep(b,phase+j);
        CHECK(b.current.pos.x==b.mTarget.x && scene.impacts==1 && b.mMode==b.MODE_VIBRATE);
    }
}
static void trapSensors(int phase) {
    for (bool after : {false,true}) for (int sign : {-1,1})
    for (float z : {399.75f,400.f,400.125f}) {
        daObjTrap_c a;
        later=after;
        a.mDirection.x=sign;
        a.mTarget.x=sign*500;
        a.mSearchVelocity.x=sign*100;
        const float x=phase?42:17;
        player.old.pos=player.current.pos={sign*x,2000,z};
        // The front plane passes the stationary player inside one
        // half only. At z=400 precisely one instant is inside.
        bool crossed=false;
        for (int i=0;i<=1000;++i) {
            const double dx=x-.05*i;
            crossed |= dx>=0 && dx*dx+z*z<=160000.;
        }
        for (int k=0;k<=phase;++k) trapStep(a,k);
        CHECK(a.current.pos.x==sign*25*(phase+1));
        CHECK(a.mMode==((crossed && !after)?a.MODE_CHASE:a.MODE_MOVE));
        sample(phase,2); a._execute();
        CHECK(scene.cylinders==phase+1 && scene.backgrounds==phase+1);
        trapStep(a,phase+1);
        CHECK(a.mMode==(crossed?a.MODE_CHASE:a.MODE_MOVE));
        if (crossed) {
            CHECK(sign*a.current.pos.x>25*(phase+2));
            CHECK(scene.moves==(phase==0));
            trapStep(a,phase+2);
            CHECK(sign*a.current.pos.x==25*(phase+1)+53);
        } else CHECK(sign*a.current.pos.x==25*(phase+2));
    }
    for (bool after : {false,true}) for (int variant=0;variant<4;++variant) {
        daObjTrap_c a;
        later=after;
        const float x=phase?39.f:14.f;
        // Both endpoints are clear. Link crosses the path between
        // samples. In the miss he only arrives behind the blade.
        const cXyz p0{x,0,450}, p1{x,0,variant==1?399.875f:-450.f};
        player.old.pos=player.current.pos=p0;
        if (phase) trapStep(a,0);
        if (!after) player.current.pos=p1;
        if (variant==2) scene.noPlayer=true;
        if (variant==3) a.mDirectionValid=0;
        trapStep(a,phase);
        if (after) player.current.pos=p1;
        else player.old.pos=p1;
        trapStep(a,phase+1);
        CHECK(a.mMode==(variant==0?a.MODE_CHASE:a.MODE_MOVE));
    }
    // A held player supplies a single move, possibly after the trap
    // has already run at close. Never test against the stale pose.
    for (bool after : {false,true}) for (bool hit : {false,true}) {
        daObjTrap_c a;
        later=after; held=true;
        player.old.pos=player.current.pos={phase?40.f:15.f,0,hit?(phase?1500.f:450.f):399.95f};
        const cXyz end=hit ? cXyz{phase?40.f:15.f,0,phase?-120.f:-1050.f} :
                              cXyz{player.current.pos.x+50,0,399.95f};
        // Independently locate first entry in the first/second half.
        int first=-1;
        for (int j=0;j<=1000 && first<0;++j) {
            const double t=j*.001, x=(1-t)*player.current.pos.x+t*end.x-50*t;
            const double z=(1-t)*player.current.pos.z+t*end.z;
            if (x>=0 && x*x+z*z<=160000.) first=j;
        }
        CHECK(hit ? first>=0 && (first>500)==phase : first<0);
        trapStep(a,0);
        if (!after) player.current.pos=end;
        trapStep(a,1);
        if (after) player.current.pos=end;
        trapStep(a,2);
        CHECK(a.mMode==(hit?a.MODE_CHASE:a.MODE_MOVE));
        CHECK(scene.moves==!hit);
    }
    for (int cancel=0;cancel<8;++cancel) {
        daObjTrap_c a;
        later=true;
        player.old.pos=player.current.pos={15,0,450};
        trapStep(a,phase);
        player.current.pos.z=-450;
        if (cancel==0) ++player.mBsPcId;
        if (cancel==1) ++player.current.roomNo;
        if (cancel==2) trapId=++a.mBsPcId;
        if (cancel==3) a.mDirectionValid=0;
        if (cancel==4) player.old.pos.x=-500;
        if (cancel==5) sample(phase+1);
        if (cancel==6) a.current.pos.x=10;
        if (cancel==7) a.mMoveSpeed=40;
        trapStep(a,phase+1);
        CHECK(a.mMode==a.MODE_MOVE);
        player.current.roomNo=player.old.roomNo=4;
        a.mDirectionValid=1;
        player.old.pos=player.current.pos={a.current.pos.x+10,0,390};
        trapStep(a,phase+2);
        trapStep(a,phase+3);
        CHECK(a.mMode==a.MODE_CHASE);
    }
}
static void trapObstacles(int phase) {
    // Competing wall rays, a nearer sliding block, the origin and
    // translated geometry. Box eligibility uses its projected grid cell.
    for (float origin : {-20.f,0.f,5000.f}) for (int test=0;test<7;++test) {
        daObjTrap_c a;
        a.current.pos.x=a.mOrigin.x=origin;
        a.mTarget.x=origin+500;
        scene.wall[0]=origin+172;
        scene.wall[2]=origin+173;
        scene.box[1]=origin+170;
        box.home.pos.x=origin;
        if (test==1) box.mState=0;
        if (test==2) box.mProcName=0x2a;
        if (test==3) box.mGridZ=3;
        if (test==4) box.mGridX=-2;
        if (test==5) box.mGridX=8;
        if (test==6) box.mGridZ=2;
        trapStep(a,phase);
        const float stop=origin+(test==0||test==6?20:22);
        CHECK(a.current.pos.x==stop && scene.rays==5 && scene.impacts==1);
        CHECK(scene.effect.x==stop+150 && scene.effect.y==50 && scene.effects==1);
    }
    // A trigger on the first segment accelerates the next one. The
    // extra reach makes a real wall (and a moving box) reachable.
    for (bool after : {false,true}) for (int contact=0;contact<4;++contact) {
        daObjTrap_c a;
        later=after;
        player.old.pos=player.current.pos={15,0,contact==2?401.f:400.f};
        if (contact==3) scene.wall[0]=160;
        trapStep(a,phase);
        if (contact==1) scene.box[0]=201;
        else scene.wall[1]=201;
        trapStep(a,phase+1);
        if (contact==2) CHECK(a.current.pos.x==50 && !scene.impacts);
        else if (contact==3) CHECK(a.mMode==a.MODE_VIBRATE && scene.rays==5 && scene.impacts==1);
        else CHECK(a.current.pos.x==51 && scene.impacts==1 && a.mMode==a.MODE_VIBRATE);
    }
    // Probe each segment against current box state, including a
    // disappearing obstacle and a mover that only enters at close.
    for (bool enter : {false,true}) {
        daObjTrap_c a;
        scene.box[0]=190;
        box.mState=!enter;
        trapStep(a,phase);
        CHECK(a.current.pos.x==25 && !scene.impacts);
        box.mState=enter;
        trapStep(a,phase+1);
        CHECK(a.current.pos.x==(enter?40:50) && scene.impacts==enter);
    }
}
static void trapTimers(int phase) {
    // A real stock impact followed by a switch into Hybrid must
    // resume at the next vibration phase, without repeating the hit.
    daObjTrap_c resume;
    resume.mTarget.x=20;
    sample(0,0,1);
    resume._execute();
    CHECK(resume.mBounceTimer==15 && scene.effects==1);
    trapStep(resume,phase);
    CHECK(resume.current.pos.x==-2 && resume.mBounceTimer==15);
    resume.current.pos.x+=100;
    trapStep(resume,phase+1);
    CHECK(resume.current.pos.x==91 && resume.mBounceTimer==14 && scene.effects==1);
    for (int wait : {-1,0,3}) {
        daObjTrap_c a;
        a.mWaitDuration=wait;
        a.shape_angle.x=123;
        a.path.mpPoints[1].mPosition.x=a.mTarget.x=20;
        trapStep(a,phase);
        CHECK(a.current.pos.x==20 && scene.effects==1 && scene.impacts==1 && scene.moves==0);
        CHECK(a.mBtk.mFrameCtrl.mFrame==36);
        CHECK(a.mVibrationTimer==5 && a.mBounceTimer==15 && a.mMode==a.MODE_VIBRATE);
        float amp=35;
        for (int half=1;half<=30;++half) {
            if (half==3) sample(phase+half); // one skipped execute freezes local time
            trapStep(a,phase+half);
            const int elapsed=half/2;
            const float next=std::max(0.f,amp-std::max(1.f,amp*.17f));
            const double magnitude=(half&1) ? (amp*.17>1?amp*std::sqrt(.83):.5*(amp+next)) : next;
            const double wave=std::abs(std::sin(half*3.141592653589793/4));
            CHECK(a.current.pos.x==20-int(magnitude*wave+1.e-9));
            if (!(half&1)) amp=next;
            CHECK(a.mVibrationTimer==std::max(0,5-elapsed) && a.mBounceTimer==15-elapsed);
            CHECK(scene.shine==std::min(11,1+elapsed));
            CHECK(scene.effects==1 && scene.impacts==1 && scene.rays==5);
            if (half>=10) CHECK(a.shape_angle.x==123);
            else {
                // The sine table floors a phase to one of 8192
                // entries. A single table quantum at scale 288
                // changes the truncated angle by at most one unit.
                const double ideal=288*std::sin((6-.5*half)*6.283185307179586/3);
                CHECK(std::abs(a.shape_angle.x-int(ideal))<=1);
            }
            CHECK(a.mMode==(half==30?a.MODE_WAIT:a.MODE_VIBRATE));
        }
        CHECK(a.mWaitTimer==wait);
        const int due=wait<0?16:2*std::max(1,wait);
        for (int k=1;k<=due;++k) {
            trapStep(a,phase+30+k);
            CHECK(a.mMode==(wait>=0 && k==due?a.MODE_MOVE:a.MODE_WAIT));
            CHECK(scene.impacts==1 && scene.effects==1);
        }
        if (wait>=0) {
            CHECK(a.mPathPoint==1 && a.mDirection.x==-1 && a.mDisplacement.x==0);
            trapStep(a,phase+31+due);
            CHECK(a.current.pos.x==0 && scene.impacts==2 && scene.effects==2);
        }
    }
}
static void trapCases(int phase) {
    for (int i=0;i<8192;++i) sTrig.mEntries[i].mSin=std::sin(i*6.283185307179586/8192);
    trapMotion(phase);
    trapSensors(phase);
    trapObstacles(phase);
    trapTimers(phase);
    daObjTrap_c a;
    trapStep(a,phase);
    a.bg.m_id=256;
    scene.valid=false;
    trapStep(a,phase+1);
    a.bg.m_id=3;
    scene.valid=true;
    trapStep(a,phase+2);
    a._delete();
    CHECK(!fork60::surface_rate::physical(0x1000) && objtrap_t60::motions().empty());
    daObjTrap_c b;
    trapStep(b,phase);
    scene.noPlayer=true;
    sample(0,1,1);
    b._execute();
    CHECK(b.current.pos.x==75 && objtrap_t60::motions().empty());
}
