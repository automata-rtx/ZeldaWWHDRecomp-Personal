// Additional actor bodies are isolated by hybrid_environment.ps1.
namespace daObjSwpush {
Attr_c table{};
Attr_c& Act_c::attr(const char*,const char*) { return table; }
int orders,pauses,ends;
bool eventDone;
enum {dEvtCnd_UNK2_e=2,fopAcStts_UNK8000000_e=0x8000000};
struct SwpushProcEntry { void (Act_c::*run)(); };
bool dComIfGp_evmng_existence(int id){return id==5;}
bool dComIfGp_evmng_endCheck(int id){CHECK(id==5);return eventDone;}
void dComIfGp_event_reset(){++ends;}
void swpushOrderPotentialEvent(Act_c*,int,int,int){++pauses;}
void fopAcM_orderOtherEventId(Act_c*,int id,int ev,int,int,int){CHECK(id==5 && ev==7);++orders;}
void eventInfo_onCondition(Act_c*,int){}
bool eventInfo_checkCommandDemoAccrpt(Act_c* a){return a->eventInfo.mCommand!=0;}
void Act_c::set_mtx(){}
void Act_c::set_btp_frame(){}
void swpushCopyBackVertices(swpushHD::Background*){}
void swpushMoveBackground(swpushHD::Background*){}
void JUT_ASSERT_fail(const char*,int,const char*){CHECK(false);}
struct cM3dGTri { cXyz p[3]; };
static swpushHD::RideVectors swpushNoPushVectors;
static u32 swpushNoPushGuard;
namespace mDoMtx_stack_c {
float scale;
float* get(){return &scale;}
void scaleM(float x,float,float){scale=x;}
}
void swpushConstructTriangle(cM3dGTri*){}
void swpushPushMatrix(){}
void swpushPopMatrix(){}
void swpushRotateY(float*,s16 y){CHECK(y==0);}
void swpushTransformVector(float* scale,cXyz* p,cXyz* out){out->set(*scale*p->x,0,*scale*p->z);}
void PSVECAdd(cXyz* a,cXyz* b,cXyz* c){c->set(a->x+b->x,a->y+b->y,a->z+b->z);}
void swpushSetTriangle(cM3dGTri* t,cXyz* a,cXyz* b,cXyz* c){*t={{*a,*b,*c}};}
bool swpushTriangleCrossY(cM3dGTri* t,cXyz* p){
    for(int j=0;j<3;++j){
        auto a=t->p[j],b=t->p[(j+1)%3];
        if((b.x-a.x)*(p->z-a.z)>(p->x-a.x)*(b.z-a.z))return false;
    }
    return true;
}
bool fopAcM_isSwitch(Act_c*,int n) { return dComIfGs_isSwitch(n,4); }
enum {swpushOffSwitch,swpushOnSwitch,swpushReverseSwitch};
void change_switch(Act_c*,int op) {
    if (op==swpushOnSwitch) dComIfGs_onSwitch(17,4);
    else if (op==swpushOffSwitch) dComIfGs_offSwitch(17,4);
    else dComIfGs_revSwitch(17,4);
}
void dComIfGp_getVibration_StartShock(int,int,gabi::Local<cXyz>&){}
void fopAcM_seStart(Act_c*,int,int) { ++room.sounds; }
}
namespace daObjSwflat {
enum {PLAYER_PROFILE=0xa8,CONTACT_SWITCH_WEIGHT=0x400,fpcNm_TSUBO_e=0x10,
      JA_SE_SWITCH_PRESS=1,JA_SE_SWITCH_ACTIVE=2,ID_ACTIVE=3,ID_INACTIVE=4,dEvtCmd_INDEMO_e=5};
enum {EVENT_WAIT,EVENT_ORDER,EVENT_RUN};
struct { int mbDebug=0,mRadius=10,mHeight=20,mEventTime=30,mLockTime=5; } l_HIO;
Mtx34 mtx;
SwflatEmitter fx;
int ordered,resets;
void Act_c::set_mtx(){}
bool isSwitch(Act_c*,int n){return dComIfGs_isSwitch(n,4);}
void onSwitch(Act_c* a){dComIfGs_onSwitch(a->mSwitch,4);}
void offSwitch(Act_c*,int n){dComIfGs_offSwitch(n,4);}
void setFrame(Act_c* a,int n){a->mFrame=n;}
void swflatSeStart(int id,cXyz*){if(id==1) ++room.sounds;else ++room.loops;}
SwflatEmitter* spawnEmitter(Act_c*,int){return &fx;}
void setEmitterAlpha(SwflatEmitter*,int){}
void invalidateEmitter(SwflatEmitter*){}
void swflatOrderPotentialEvent(Act_c*,int,int,int){++ordered;}
void dComIfGp_event_reset(){++resets;}
}
namespace daObjMmrr {
struct Act_c : fopAc_ac_c {
    dCcD_Tri mTri[5]{},mBeamCps{};
    Animation mMirrorBtkAnm{},mBeamBtkAnm{};
    float mLightRate{};
    bool mReflecting{},mPosChanged{};
    int started{},stopped{},clips{};
    bool chk_light(); bool _execute();
    void eff_start(){++started;}
    void eff_stop(){++stopped;}
    void set_cc_rec_pos(){}
    void set_cc_trans_pos(){++clips;}
    void set_mtx(){}
    void set_cull(){}
};
enum {JA_SE_OBJ_MIRROR_REFLECT=1,JA_SE_OBJ_MIRROR_LIGHT=3};
int fopAcM_GetRoomNo(Act_c*){return 4;}
auto& positionWords(cXyz& v){return v;}
auto& triangleShape(dCcD_Tri* t){return *t;}
void Mmrr_clearTargetHit(dCcD_Tri* t){t->ClrTgHit();}
float PSVECDotProduct(cXyz* a,cXyz* b){return a->x*b->x+a->y*b->y+a->z*b->z;}
void* Mmrr_getDetect(){return nullptr;}
bool Mmrr_detectLight(void*,cXyz* p){return game.play.mDetect.chk_light(p);}
void cLib_chaseF(float* x,float y,float step){swlightChaseF(x,y,step);}
}
#include "more.inc"
namespace daObjSwpush {
static void pressureEvents(int phase) {
    for(bool after:{false,true}) for(int type:{1,3}) {
        room={};
        table=swpushAttributes[type];
        orders=pauses=ends=0;
        eventDone=false;
        Act_c a{};
        a.mProfName=0x1b;
        a.mType=type;
        a.mParameters=(type<<24)|(17<<8)|7;
        a.mEventID=5;
        a.mCurHFrac=a.mTopAimHFrac=1;
        a.mode_upper_init();
        a.demo_non_init();
        swpushHD::BackgroundData data{};
        cXyz vertices[12]{};
        vertices[6]={-40,0,-40}; vertices[10]={-40,0,40};
        vertices[11]={40,0,40}; vertices[7]={40,0,-40};
        swpushHD::Background bg{&data,vertices};
        a.mpBgW.value=&bg;
        swpushHD::PlayerStatus link{};
        link.actor_status=0x400;
        link.mProfName=0xa8;
        link.mPlayerStatus=0x02000000;
        liveRider=&link;
        int tick=phase;
        auto run=[&](float x,bool slow=false){
            sample(tick++);
            link.current.pos.x=x;
            auto contact=[&]{
                if(slow)t60_set_dt(1);
                rideCB(&bg,&a,&link);
                rideCB(&bg,&a,&link);
                t60_set_dt(.5f);
            };
            if(!after)contact();
            a.Mthd_Execute();
            if(after)contact();
            for(auto v:swpushOpVertices) CHECK(vertices[v].y==a.mTopPos);
        };
        run(41.01f);
        CHECK(!a.mPrevRiding && !a.mRidingMode && !pauses);
        run(40.99f,true);
        if(after)run(40.99f);
        link.mPlayerStatus=0;
        run(40.99f);
        CHECK(!a.mPrevHeavyRiding || after);
        for(int i=0;i<64;++i)run(44); // clear the 30-tick landing debounce
        CHECK(!a.mPrevRiding && !orders && !room.on);
        link.mPlayerStatus=0x02000000;
        const int delay=2*(type==3?table.mPushDelay:table.mMiniPushDelay1);
        for(int i=1;i<=delay+int(after);++i){
            run(-17);
            CHECK(orders==(i==delay+int(after)));
        }
        CHECK(a.mDemoMode==Act_c::DEMO_MODE_REQ_SW && !room.on);
        for(int k=0;k<4;++k)run(17);
        CHECK(orders==3 && !ends);
        a.eventInfo.mCommand=1;
        run(17);run(17);
        CHECK(a.mDemoMode==Act_c::DEMO_MODE_RUN_SW);
        eventDone=true;
        for(int k=0;k<40;++k)run(17);
        CHECK(ends==1 && orders==3 && room.on && room.sets==1 && room.sounds==1);
        CHECK(pauses==(type==1?2:0));
    }
}
}
static void environmentModes(int phase) {
    daObjSwpush::pressureEvents(phase);
    // Two actual mirror charge/edge handlers and a scheduled detector.
    // Only the first eye is inside the direct box. Simulate the two
    // unobstructed links at Move, after all three executes.
    for(bool reverse:{false,true}) {
        room={}; tag={};
        daObjMmrr::Act_c first{},second{};
        daTagLight::Act_c detector{};
        first.mProfName=second.mProfName=0x110;
        first.current.pos.y=-210;
        detector.mProfName=0x1d5;
        detector.mParameters=(17<<16)|(255<<2)|2;
        detector.current.pos.y=150;
        gabi::chainMirror=&second;
        gabi::chainDetector=&detector;
        for(int k=1;k<=50;++k) {
            tag.mEnabled=k<=42;
            sample(phase+k-1);
            if(reverse){gate::dispatch(detector);t60_set_dt(.5f);second._execute();first._execute();}
            else {first._execute();second._execute();gate::dispatch(detector);}
            CHECK(first.mReflecting==(k>=10 && k<=42));
            CHECK(second.mReflecting==(k>=20 && k<=43));
            if(first.mReflecting)fork60::beam::illuminate(gabi::ea(&second),second.mBsPcId);
            if(second.mReflecting)fork60::beam::illuminate(gabi::ea(&detector),detector.mBsPcId);
            CHECK(room.on==(k>=42));
        }
        CHECK(room.sets==1 && first.started==1 && second.started==1);
        CHECK(first.stopped==1 && second.stopped==1);
        gabi::chainMirror=gabi::chainDetector=nullptr;
    }
    room={}; tag={}; int i=phase;
    daTagLight::Act_c d{};
    d.mParameters=(17<<16)|(255<<2)|2;
    d.mProfName=0x1d5;
    for (int k=0;k<21;++k) {
        sample(i++); gate::dispatch(d);
        CHECK(!room.on && d.mLitCount==(k+1)/2);
    }
    tag.mEnabled=0;
    sample(i++); gate::dispatch(d);
    CHECK(!room.on && d.mLitCount==10);
    tag.mEnabled=1;
    for (int k=1;k<=24;++k) {
        sample(i++); gate::dispatch(d);
        CHECK(room.on==(k>=2));
    }
    CHECK(d.mLitCount==20 && room.sets==1);
    room={};
    daObjMmrr::Act_c m{};
    m.current.pos.y=-210;
    m.mProfName=0x110;
    for(int k=1;k<=12;++k){
        sample(i++); m._execute();
        CHECK(m.mReflecting==(k>=10));
        CHECK(std::abs(m.mLightRate-std::min(1.,.1*k))<1e-7);
    }
    CHECK(m.started==1 && m.clips==3 && m.mMirrorBtkAnm.count==6);
    tag.mEnabled=0;
    m.mTri[2].hit=&d;
    m.mTri[2].mTri.mNormal.x=1;
    m.mTri[2].mGObjTg.mRVec.x=1;
    sample(i++); m._execute();
    CHECK(!m.mReflecting && m.stopped==1);
    m.mTri[2].hit=&d;
    m.mTri[2].mGObjTg.mRVec.x=-1;
    fork60::beam::illuminate(gabi::ea(&m),m.mBsPcId);
    sample(i++); m._execute();
    CHECK(m.mReflecting && m.started==2);

    for (int type:{0,1,2,3}) {
        using namespace daObjSwpush;
        room={}; orders=0; table={}; eventDone=false;
        table.mFlags=type==0?3:type==1?32:type==2?19:11;
        table.mSpring=type==3?.93f:.9f;
        table.mSpeedDecay=type==3?.42f:.6f;
        table.mLandSpeed=type==3?0:-.3f;
        table.mLowerDelay=type==3?4:1;
        table.mMiniPushDelay1=type==3?4:6;
        table.mMiniPushDelay2=type==3?4:13;
        table.mPushDelay=type==3?15:6;
        daObjSwpush::Act_c a{};
        swpushHD::PlayerStatus rider{};
        rider.mProfName=0xa8;
        rider.actor_status=0x400;
        liveRider=&rider;
        a.mType=type; a.mParameters=(type<<24)|(17<<8)|7; a.mEventID=5;
        a.mCurHFrac=a.mTopAimHFrac=1;
        a.mode_upper_init();
        room.on=type==2;
        auto run=[&](unsigned riding,bool boots) {
            sample(i++);
            auto* p=hybridPuzzle::pushClock(&a);
            rider.mPlayerStatus=boots?0x02000000:0;
            if (riding) p->report(&a,&rider,riding,boots);
            p->advance(&a,table);
            a.mPrevRiding=!!a.mRidingMode;
            a.mHeavyRiding=a.mRidingMode=0;
        };
        int delay=type==3?30:12;
        for(int k=1;k<delay;++k) {
            run(1,true);
            CHECK(!a.mMode && !orders && !room.sounds);
        }
        run(0,false);
        CHECK(!a.mMode && !orders);
        for(int k=0;k<delay+24;++k) run(2,true);
        CHECK(a.mMode==2 && orders==1 && room.sounds==1 && room.on==(type!=2));
        CHECK(room.sets+room.clears==1);
        if(type==1) {
            for(int k=0;k<25;++k) run(0,false);
            CHECK(a.mMode==2);
            run(0,false); CHECK(a.mMode==3);
            for(int k=0;k<24;++k) run(0,false);
            CHECK(!a.mMode && !room.on && room.clears==1);
        }
    }
    for(bool player:{false,true}) {
        using namespace daObjSwflat;
        room={}; ordered=resets=0;
        daObjSwflat::Act_c a{};
        a.mParameters=1|(17<<8)|(18<<16);
        a.mType=1; a.mSwitch=17; a.mSwitch2=18;
        a.mPressEndFrame=12; a.mpInactiveEmitter=&fx; a.mInactiveAlpha=250;
        SwflatContactView w{};
        w.mProfName=player?0xa8:0xbd;
        Mtx34* out=nullptr;
        auto run=[&](bool touch){
            sample(i++); a.mCyl.hit=touch?&w:nullptr;
            a.Execute(&out);
        };
        run(true); CHECK(!a.mPressed && !room.on);
        w.actor_status=0x400;
        run(true); CHECK(a.mPressed && room.sounds==1);
        if (player) {
            CHECK(a.mEventTimer==30 && !room.on);
            run(false);run(false); CHECK(ordered==1);
            a.eventInfo.mCommand=dEvtCmd_INDEMO_e;
            run(false);run(false); CHECK(a.mEventState==EVENT_RUN);
            for(int k=1;k<=58;++k){run(false); CHECK(room.on==(k==58));}
            CHECK(resets==1 && room.sets==1);
            run(true); // EVENT_WAIT retires the completed event timer.
            run(false); run(false);
            CHECK(!room.on && room.clears==1 && a.mpActiveEmitter && a.mActiveAlpha==225);
            a.eventInfo.mCommand=0;
            if(fault=="lost-reentry") a.mWasPressed=1;
            run(true);
            CHECK(a.mEventState==EVENT_ORDER && !room.on && room.sounds==2);
            for(int n=0;n<6;++n) run(true);
            CHECK(ordered==4 && room.sets==1);
            a.eventInfo.mCommand=dEvtCmd_INDEMO_e;
            for(int n=0;n<60;++n) run(true);
            CHECK(room.on && room.sets==2 && resets==2);
            for(int n=0;n<24;++n) run(true);
            CHECK(ordered==4 && room.sets==2 && resets==2 && room.sounds==2);
        } else {
            CHECK(room.on && room.sets==1);
            run(false); CHECK(!room.on && room.clears==1);
            run(true); CHECK(room.sets==2 && room.sounds==2);
        }
    }
}
