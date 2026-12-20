// M_NewD2 Kbota_B. Use actual placement parameters on a controlled level
// top. Render-only calls represent the extra pictures at 120 fps.
static float tune;
#define REG0_F(i) ((i)==3 ? tune : 0.f)
struct Animation {};
static struct { bool on; int sets, clears, sounds; } room;
#include "host.inc"
#include "d/actor/d_a_mt_t60.h"

struct Placement { int room, bit; u32 plate, enemy; };
constexpr Placement rooms[] = {
    {12,0x41,0x410041ff,0xff01ffff},
    {16,0xe0,0x0100e0ff,0xe3ffffff},
    {16,0xe1,0x0100e1ff,0xe3ffffff}
};
static Placement expected;
enum { fopAcStts_FREEZE_e=0x400 };
namespace swpushHD { struct SaveBlock { int mSaveInfo; }; }
namespace daObjSwpush {
static swpushHD::SaveBlock save, *swpushSave=&save;
using SwpushSwitchCall = void (*)(void*,s32,s32);
void swpushOnSwitch(void*,int bit,int r) {
    CHECK(r==expected.room && bit==expected.bit && !room.on);
    room.on=true;
    ++room.sets;
}
void swpushOffSwitch(void*,int bit,int r) {
    CHECK(r==expected.room && bit==expected.bit && room.on);
    room.on=false;
    ++room.clears;
}
void swpushReverseSwitch(void*,int,int) { CHECK(false); }
bool fopAcM_isSwitch(Act_c*,int bit) { CHECK(bit==expected.bit); return room.on; }
#include "push.inc"
}

// Acch::GroundCheck snaps to h and invokes RideCallBack before returning.
// The supplied support is the plate's actual moving vertex height.
struct dBgS_Acch { enum { GROUND_HIT=32 }; float m_ground_h; unsigned m_flags; };
struct mt_class : fopAc_ac_c {
    dBgS_Acch mAcch{};
    decltype(current) old;
    cXyz speed{0,-5,0};
    float gravity=-3, speedF=0;
    int mDamageMode{},mDeleteRequested{};
    u8 mType,mSnapTurn,mUseAngleParam,mPathIndex,mSwitch;
};
static mt_class* ball;
static daObjSwpush::Act_c* plate;
static int contacts;
auto* dComIfG_Bgsp(){return plate;}
void dBgS_Acch_CrrPos(dBgS_Acch* a,daObjSwpush::Act_c* p) {
    CHECK(t60::dt()==1 && (ball->actor_status & 0x400));
    auto& pos=ball->current.pos;
    a->m_ground_h=p->mpBgW->pm_vtx_tbl[6].y;
    a->m_flags=0;
    if (a->m_ground_h<=pos.y) return;
    pos.y=a->m_ground_h;
    ball->speed.y=0;
    a->m_flags=dBgS_Acch::GROUND_HIT;
    ++contacts;
    daObjSwpush::rideCB(p->mpBgW.get(),p,ball);
    daObjSwpush::rideCB(p->mpBgW.get(),p,ball); // duplicate
}
void fopAcM_delete(mt_class*) { CHECK(false); }
#include "ground.inc"
struct mtBodyGroundCheck { cXyz m_pos; };
void mt_GndChk_ct(mtBodyGroundCheck*) {}
void mt_GndChk_dt(mtBodyGroundCheck*) {}
float cBgS_GroundCross(daObjSwpush::Act_c*,mtBodyGroundCheck*) { return ball->mAcch.m_ground_h; }
void* calc_mtx() { return nullptr; }
void mDoMtx_YrotS(void*,s16) {}
void MtxPosition(cXyz* p,cXyz* out) { *out=*p; }
void cXyz_pl(cXyz* p,cXyz* out,cXyz* d) { daObjSwpush::PSVECAdd(p,d,out); }
void cLib_addCalc2(float* speed,float target,float,float) { CHECK(*speed==0 && target==0); }
struct { float mRollingFriction=1; } hio;
auto& bodyHIO(){return hio;}
u32 f2u(float f) { return u32(f); }
u32 fopAcM_GetParam(mt_class* a) { return a->mParameters; }
void decode(mt_class* a_this) {
    auto* i_this=a_this;
    #include "params.inc"
}
void roll(mt_class* actor) {
    t60w::Guard<mt_class> guard(actor,mt_t60::ops());
    if (guard.skip) return;
    guard.model=true;
    auto* i_this=actor;
    i_this->old=i_this->current;
    cXyz step{},v{};
    auto* move=&step;
    auto* vec=&v;
    u32 se=0;
    #include "roll.inc"
    CHECK(!actor->mDamageMode && actor->speedF==0);
    if (actor->mAcch.m_flags) {
        CHECK(actor->current.pos.y==actor->mAcch.m_ground_h+(40.f+tune));
        CHECK(actor->speed.y==(fall < -15 ? fall*-.4f : -5.f));
        CHECK(bool(se)==(fall < -15));
    }
}

struct Rig {
    daObjSwpush::Act_c a{};
    mt_class mt{};
    swpushHD::BackgroundData data{};
    cXyz vertices[12]{};
    swpushHD::Background bg{&data,vertices};
    bool after;
    int tick=0;
    Rig(Placement p,bool late):after(late) {
        using namespace daObjSwpush;
        expected=p;
        contacts=orders=pauses=0;
        room={};
        plate=&a;
        liveRider=ball=&mt;
        mt.mProfName=0xd8;
        mt.mParameters=p.enemy;
        decode(&mt);
        CHECK(!mt.mType && mt.mPathIndex==(p.room==12?1:255) && mt.mSwitch==(p.room==12?255:0xe3));
        a.home.roomNo=a.current.roomNo=mt.current.roomNo=p.room;
        a.mProfName=0x1b;
        a.mParameters=p.plate;
        a.mType=PrmAbstract(&a,Act_c::PRM_TYPE_W,Act_c::PRM_TYPE_S);
        table=swpushAttributes[a.mType];
        CHECK(a.mType==1 && table.mFlags==FLAG_UNK20 && table.mMiniPushDelay1==6);
        a.mPrmZ=255; // secondary lock inactive
        a.mEventID=-1;
        a.mCurHFrac=a.mTopAimHFrac=1;
        a.mode_upper_init();
        a.demo_non_init();
        a.mpBgW.value=&bg;
        a.mOpVtxBaseY=35.5f;
        vertices[6]={-40,35.5f,-40}; vertices[10]={-40,35.5f,40};
        vertices[11]={40,35.5f,40}; vertices[7]={40,35.5f,-40};
        mt.current.pos={-10,75.5f+tune,0};
    }
    void step(bool riding=true,int n=2) {
        sample(tick++,n==2?1:0,n);
        if (!after && riding) roll(&mt);
        a.Mthd_Execute();
        if (after && riding) roll(&mt);
        CHECK(!a.mPrevHeavyRiding && !a.mPushFlg && !daObjSwpush::orders);
        if (n==2) {
            auto timer=a.mMiniPushTimer;
            auto y=a.mTopPos;
            auto writes=room.sets+room.clears;
            sample(tick,2);
            a.Mthd_Execute();
            CHECK(timer==a.mMiniPushTimer && y==a.mTopPos && writes==room.sets+room.clears);
        }
    }
};

void sustained(Placement p,bool late,int n) {
    Rig r(p,late);
    const int first=n-1+int(late);
    for (int i=0;i<40*n;++i) {
        r.step(true,n);
        const int count=i-first+1;
        if (count>=1 && count<=6*n) {
            CHECK(contacts>0 && r.a.mPrevRiding);
            CHECK(r.a.mMiniPushTimer==count/n);
            CHECK(bool(r.a.mMiniPushFlg)==(count==6*n));
            CHECK(r.a.mMode==(count==6*n?1:0) && !room.on);
        }
        // The travel starts on tick six. The spring first crosses zero
        // after three more updates, read at the start of the next one.
        CHECK(room.on==(count>=10*n));
        CHECK(room.sets==int(room.on) && !room.clears && room.sounds==room.sets);
        if (count>=6*n) CHECK(r.a.mMiniPushFlg);
        if (count>16*n) CHECK(r.a.mPrevRiding && r.a.mMiniPushTimer==6);
    }
    // After the stroke begins, the ground drops away below the ball.
    // Free travel before impact is 5+8+11 then 14. The rebound at
    // 17*0.4 misses five ground checks, within the six-tick grace.
    CHECK(contacts==40-3-5);
    r.mt.current.pos.x=50;
    for (int i=0;i<30*n;++i) {
        r.step(true,n);
        // Movement before the next step invalidates even a queued ride.
        // Stock reads the previous callback once if the ball ran last.
        int absent=i+1-int(n==1 && late);
        if (absent>0 && absent<=6*n) {
            CHECK(!r.a.mPrevRiding && r.a.mMiniPushTimer==6-absent/n);
            CHECK(bool(r.a.mMiniPushFlg)==(absent<6*n));
        }
    }
    CHECK(!room.on && room.clears==1 && !r.a.mPrevRiding);
    r.mt.current.pos.x=0;
    for (int i=0;i<30*n;++i) r.step(true,n);
    CHECK(room.on && room.sets==2 && room.sounds==2 && room.clears==1);
}

void interrupted(bool late) {
    // Each actor order starts the pressure interval on a different half.
    for (int cause=0;cause<5;++cause) {
        Rig r(rooms[0],late);
        for(int i=0;i<12+int(late);++i) r.step();
        CHECK(r.a.mMiniPushTimer==5 && r.a.mPrevRiding && !room.on);
        switch(cause) {
        case 0: r.mt.current.pos.y+=.125f; break; // actual lift
        case 1: r.mt.current.pos.x+=100; break;
        case 2: r.mt.current.roomNo++; break;
        case 3: r.mt.mBsPcId++; break;
        case 4: liveRider=nullptr; break;
        }
        r.step(false);
        CHECK(!r.a.mPrevRiding && !r.a.mMiniPushTimer && !r.a.mMiniPushFlg && !room.sets);
        for(int i=0;i<24;++i) r.step(false);
        CHECK(!room.sets && !room.sounds);
    }
    Rig r(rooms[0],late);
    r.mt.current.pos.x=41.125f; // outside 40 + 1 entry margin
    for(int i=0;i<24;++i) r.step();
    CHECK(contacts==12 && !r.a.mPrevRiding && !r.a.mMiniPushTimer && !room.sets);
    r.mt.current.pos.x=40.875f;
    r.step(); r.step();
    r.step(false); r.step(false);
    CHECK(r.a.mMiniPushTimer==int(late) && !room.sets && contacts==13);
    r.step(false);
    CHECK(!r.a.mMiniPushTimer && !r.a.mPrevRiding);
    r.mt.current.pos.x=0;
    for(int i=0;i<60;++i) r.step();
    CHECK(room.on && room.sets==1 && room.sounds==1);
}

void lightOnly(bool late) {
    Rig r(rooms[0],late);
    r.a.mParameters=0x030041ff; // same save bit, Iron Boots required
    r.a.mType=3;
    daObjSwpush::table=daObjSwpush::swpushAttributes[3];
    for(int i=0;i<80;++i) r.step();
    CHECK(r.a.mPrevRiding && r.a.mMiniPushFlg && !r.a.mPushTimer);
    CHECK(!room.on && !room.sets && !room.sounds);
}

int main() {
    for(auto p:rooms) for(bool late:{false,true}) sustained(p,late,1);
    std::puts("Stock Magtail and Kbota_B passed");
    for(auto p:rooms) for(bool late:{false,true}) for(float offset:{0.f,1.25f}) {
        tune=offset;
        sustained(p,late,2);
    }
    tune=0;
    for(bool late:{false,true}) {
        interrupted(late);
        lightOnly(late);
    }
    std::puts("Hybrid Magtail and Kbota_B passed");
}
