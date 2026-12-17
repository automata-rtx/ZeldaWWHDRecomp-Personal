// SPDX-License-Identifier: MPL-2.0
// Included by hybrid_rope_lifts.cpp. The two actors share a simulated save.
// Keep the hint's real range, wait, arrival, hunt and dispatch decisions.
namespace rope_hint {
namespace hint {
enum Action { ACTION_WAIT, ACTION_LIGHT, ACTION_ARRIVAL, ACTION_HUNT, ACTION_EVENT };
struct PlayerVtable { u32 checkGrabBarrel; };
}
struct daPy_py_c { u32 __vtbl; f32 mGrabItemOffsetY; };
struct dComIfG_inf_c {
    struct {
        struct { fopAc_ac_c* get(){return slotZero;} } mpPlayerPtr[1];
        struct { int mMode; } mEvtCtrl;
    } play;
};
namespace gabi {
using ::gabi::Local;
using ::gabi::ea;
using ::gabi::load;
template<class T> T* at(u32){static T object{};return &object;}
template<> void* at<void>(u32){return nullptr;}
template<class T> T call(u32,u32){return 0;}
}
struct dSv_info_c {
    int isSwitch(int,int){return 0;}
    void onSwitch(int,int){}
};
dSv_info_c* dComIfGs_info(){static dSv_info_c info;return &info;}
int dComIfGs_isEventBit(int bit){return bit==0x2A10 && ropeSave.breaks;}
int dComIfGs_getEventRegHD(int key){return dSv_event_getEventReg(0,key);}
int dComIfGs_isTmpBit(int){return 0;}
int dComIfGs_getItem(int){return 255;}
int dComIfGs_isStageBossEnemy(){return 0;}
int dComIfGs_checkGetItem(int){return 0;}
void dComIfGs_onEventBit(int){}
int dComIfGp_roomControl_getStayNo(){return 0;}
u32 dComIfGp_ea(){return 0;}
float PSVECSquareMag(cXyz* p){return p->x*p->x+p->y*p->y+p->z*p->z;}
u32 l_messageControl=0;
int hintMessageStatus(u32){return 0;}
enum { dInvSlot_BOW_e, dItemNo_POWER_BRACELETS_e, dEvtCnd_CANTALK_e,
       fopAcCnd_INIT_e=4, cPhs_COMPLEATE_e=4 };
struct daTag_Hint_c : fopAc_ac_c {
    u32 mParameters=0x00ffff06, __vtbl=0, mMsgNo=0; // type 6, neither room switch
    s16 mHintDelay=0, mHintEventIdx=0;
    u8 mCurProc=0;
    f32 mRangeXZSq=0, mRangeY=0;
    int requests=0;
    struct {
        u8 mMapToolId=0;
        bool checkCommandTalk(){return false;}
        void setEventId(int){}
        void onCondition(int){}
    } eventInfo;
    u8 getEventNo(),getSwbit(),getSwbit2(),getType(),getType2();
    u16 getMessage(),getEventFlag();
    s32 rangeCheck_local(cXyz*),rangeCheck(),waitTerms(),arrivalTerms(),otherCheck();
    s32 getPriority(),actionHunt(),actionArrival();
    s32 moveBoxCheck(){return 0;}
    void makeEventId(){mHintEventIdx=1;}
    void startProc(){}
    void actionLight(){}
    void actionEvent(){}
};
void hintConstructActor(daTag_Hint_c*){}
void hintRequest(void*,daTag_Hint_c* tag,int){++tag->requests;}
void fopAcM_orderSpeakEvent(daTag_Hint_c*){}
#include "hint.inc"

enum class Phase { Stock, Midpoint, Closing };
enum class Input { None, Weak, Single, WeakSecond, Double, Finish };
constexpr int delay=40; // 20 native intervals in half-steps, from the cut read
constexpr int never=1000;

// Keep tracing through the replacement timer and report the first difference
// for each consequence without filling the group's output with one bad timer.
struct Difference {
    char detail[80]{};
    void compare(const char* field,int t,int actual,int expected){
        if(actual!=expected && !detail[0])
            std::snprintf(detail,sizeof detail," %s@%d=%d (want %d)",field,t,actual,expected);
    }
};

void trace(Phase phase, Input input, int initial, int second=never) {
    constexpr const char* inputs[]={"idle","weak","single","weak second","two cuts","final cut"};
    const bool stock=phase==Phase::Stock;
    const char* name=stock ? "stock" : phase==Phase::Closing ? "closing" : "midpoint";
    const int stride=stock ? 2 : 1;
    const int firstPower=input==Input::None ? 0 : input==Input::Weak ? 1 : 2;
    const int secondPower=input==Input::WeakSecond ? 1 : 2;
    const int third=input==Input::Finish ? second+2 : never;
    const int firstDue=firstPower==2 && (second>=delay || secondPower==1) ? delay : never;
    const int secondDue=second!=never && secondPower==2 && third==never ? second+delay : never;

    static u32 process=7100;
    mflft_class lift{};
    dBgW bg{};
    bg.base=&lift.mBgMtx;
    lift.pm_bgw=&bg;
    lift.mBsPcId=++process;
    lift.mRopeTopInitTimer=10;
    lift.current.pos.y=lift.home.pos.y=500;
    lift.mSwitchNo=6;
    const int prior=strikes;
    mode=stock ? 0 : 1;
    dt=stock ? 1.f : .5f;
    ropeSave={initial};
    daTag_Hint_c tag{};
    daTag_Hint_Create(&tag);

    Difference countdown,reg,writes,eligibility,requests,action;
    // Collision Move follows Execute. Inject each contact only on the preceding
    // registered cylinder. Origin is when Execute consumes the first result.
    for(int t=phase==Phase::Midpoint ? -3 : -2;t<=2*delay+6;t+=stride){
        tick=stock || ((t%2==0)==(phase==Phase::Closing));
        ++stamp;
        fire::daMflft_Execute(&lift);
        const bool firstHit=t>=0 && firstPower!=0;
        const bool secondHit=t>=second;
        const bool cut1=firstHit && firstPower==2;
        const bool cut2=secondHit && secondPower==2;
        const bool cut3=t>=third;
        hybridCheck("rope-hint",strikes-prior==firstHit+secondHit+cut3 &&
                    lift.mRopeHp[0]==(cut1 ? -1 : firstHit ? 2 : 3) &&
                    lift.mRopeHp[1]==(cut2 ? -1 : secondHit ? 2 : 3) &&
                    lift.mRopeHp[2]==(cut3 ? -1 : 3) &&
                    lift.mRopeCut[0]==cut1 && lift.mRopeCut[1]==cut2 && lift.mRopeCut[2]==cut3,
                    "%s second=%d t=%d unexpected hits=%d hp=%d,%d,%d",name,second,t,
                    strikes-prior,lift.mRopeHp[0],lift.mRopeHp[1],lift.mRopeHp[2]);

        // Compare integer timer values at full intervals relative to the newest
        // cut. The stock move expires the previous interval BEFORE himo_move
        // installs a new 20, so only a strictly earlier cut cancels payment.
        const int age=t-(cut2 ? second : 0);
        const int timer=cut1 ? std::max(0,delay-age)/2 : 0;
        if(!cut3 && (!cut1 || age%2==0))
            countdown.compare("timer",t,lift.mCutCountTimer,timer);
        const int value=std::min(6,initial+(t>=firstDue)+(t>=secondDue));
        reg.compare("0xA507",t,ropeSave.value,value);
        writes.compare("writes",t,ropeSave.writes,value-initial);
        // The stock cut follows movement, so the next move sees the break.
        // Hybrid reads the hit before the first available closing move.
        const bool broken=stock ? t>third : cut3 && (tick || t>third);
        hybridCheck("rope-hint",ropeSave.breaks==broken && lift.mMode==broken,
                    "%s t=%d mode=%d break count=%d",name,t,lift.mMode,ropeSave.breaks);

        // Exact XZ boundary, just outside Y, then return at the inclusive Y
        // boundary. Probe eligibility separately from the slower event poll.
        const bool outside=t>=44 && t<48;
        player.current.pos={t==44 || t==45 ? 100.f : 0.f,t==46 || t==47 ? 101.f : 100.f,0};
        const bool eligible=value>=3 && !broken && !outside;
        auto probe=tag;
        eligibility.compare("eligible",t,!probe.waitTerms() && probe.otherCheck(),eligible);
        tag.requests=0;
        daTag_Hint_Execute(&tag);
        if(tick || tag.requests)
            requests.compare("requests",t,tag.requests,eligible);
        if(tick)
            action.compare("action",t,tag.mCurProc,broken ? hint::ACTION_WAIT : hint::ACTION_HUNT);

        const int read=t+stride;
        const int index=read==0 && firstPower ? 0 : read==second ? 1 : read==third ? 2 : -1;
        for(int i=0;i<3;++i){
            auto& cyl=lift.mCyls[i];
            if(i==index)
                hybridCheck("rope-hint",cyl.submitted==stamp,"%s missing rope %d at t=%d",name,i,t);
            if(cyl.submitted==stamp)cyl.hit=i==index;
        }
        ropePower=index==0 ? firstPower : secondPower;
    }
    hybridCheck("rope-hint",!countdown.detail[0] && !reg.detail[0] && !writes.detail[0] &&
                !eligibility.detail[0] && !requests.detail[0] && !action.detail[0] && !ropeSave.wrongKey,
                "%s %s seed=%d second=%d (half-steps)%s%s%s%s%s%s%s",
                name,inputs[int(input)],initial,second==never ? -1 : second,
                countdown.detail,reg.detail,writes.detail,eligibility.detail,requests.detail,action.detail,
                ropeSave.wrongKey ? " wrong register" : "");
}

void run(){
    for(auto phase:{Phase::Stock,Phase::Closing,Phase::Midpoint}){
        const int step=phase==Phase::Stock ? 2 : 1;
        for(int delta:{0,-step,step})
            trace(phase,Input::Double,2,delay+delta);
    }
    for(auto phase:{Phase::Stock,Phase::Closing,Phase::Midpoint}){
        // Also bracket expiry with a second cut on the original cut's phase.
        if(phase!=Phase::Stock){
            trace(phase,Input::Double,2,delay-2);
            trace(phase,Input::Double,2,delay+2);
        }
        trace(phase,Input::Single,2);
        trace(phase,Input::None,2);
        trace(phase,Input::Weak,2);
        trace(phase,Input::WeakSecond,2,delay);
        trace(phase,Input::Double,1,delay);
        trace(phase,Input::Double,5,delay+2);
        trace(phase,Input::Single,6);
        trace(phase,Input::Finish,3,10);
    }
    dt=.5f;
    mode=1;
}
} // namespace rope_hint
