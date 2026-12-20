// FORK: scripted input, sound sink and message boundaries. The extracted
// procedures own the counters, note scheduling and transition decisions.
#pragma once
struct Note {
    u32 sample;
    int index, direction;
    bool operator==(const Note&) const = default;
};
struct {
    int direction, meter, status = 1, ambient, matches, matched, cuts, saves, resets, exits;
    bool closed;
    u8 button;
    u32 playSample, melodySample, ambientFrame, closureRead;
    std::vector<Note> beats, judges;
} tact;
// Synthetic song 0 and note tables. No ROM/audio data. The real instrument
// selects the beat duration, buffers the notes and matches the pattern.
struct InstMelody { u8 note[7]; };
struct { InstMelody rows[8]; } mMelodyPattern;
struct InstNoteTable { u8 note[5]{0,1,2,3,4}; };
InstNoteTable mCPosToNote3, mCPosToNote4, mCPosToNote61, mCPosToNote62;
constexpr float l_fourBeatRate = 6.f/7, l_fourBeatTime = 24.f/7;
enum { JA_SE_WTAKT_DRONE, JA_SE_WTAKT_DRONE_4, JA_SE_WTAKT_DRONE_6, JA_SE_WTAKT_AUFTAKT,
       JA_SE_WTAKT_AUFTAKT_4, JA_SE_WTAKT_AUFTAKT_6, JA_SE_WTAKT_PULSE_3, JA_SE_WTAKT_PULSE_4,
       JA_SE_WTAKT_PULSE_6, JA_SE_WTAKT_METRONOME };
int se(u32 id, u32, float) { return id; }
struct JAIZelInst {
    u8 mJudgedNotes[6], mJudgedNoteCount, mBeat, mUseNote62;
    float mVolume, field_0x24, field_0x28, mBeatRate, mBeatFrames;
    int mpDroneSound, mpPulseSound, mpMetronomeSound;
    void setBeat(u32);
    u32 cposNote(u32,u32);
    s32 metronomePlay(u32,u32);
    s32 judge(u32,u32);
} instrument;
struct Frame {
    float frame{}, rate = 1;
    void setRate(float r) { rate = r; }
    void setFrame(float f) { frame = f; }
    float getFrame() { return frame; }
    float getEnd() { return 20; }
};
namespace Link07 {
enum { daPyStts0_SHIP_RIDE_e, dActStts_RETURN_e = 7, UPPER_MOVE1_e, UPPER_MOVE2_e, ANM_WAITTAKT,
       JA_SE_TAKT_MATCHED, JA_SE_TAKT_USE_CANCEL, JA_SE_WTAKT_MATCH_SIGNAL };
struct FrameAnimation { float mFrame; };
struct AnmRatioPack { FrameAnimation* mAnmTransform; };
struct { struct { int mMetronome; } play; } game;
auto gameInfo() { return &game; }
struct { struct { int mEndFrame = 10; } mEquipItemBrk; } model;
auto& models(void*) { return model; }
}
template<> Link07::AnmRatioPack* gabi::at(u32) {
    static Link07::FrameAnimation anm;
    static Link07::AnmRatioPack packs[2]{{&anm}, {nullptr}};
    return packs;
}
struct Input { u8 mTactOn = 1; };
struct System { gabi::Local<Input> mpTactInput; int mLearnedSongs; };
struct { gabi::Local<System> mpSystem; } l_hdSystem;
struct { gabi::Local<int> mpPad; } l_pad;
struct Message { int mMessageSend; };
struct { gabi::Local<Message> mpManager; } l_messageManager;
constexpr u32 daPyRFlg0_TACT_INPUT = 1;
namespace Link08 { enum { daPyProc_TACT_WAIT_e = 1, daPyProc_TACT_PLAY_e }; }
struct daPy_lk_c {
    s16 mProcVar0 = -1, mProcVar1 = -1, mProcVar2{}, mProcVar3{}, mProcVar4{}, mProcVar5{};
    s32 mProcVar6 = -1, mProcVar7 = -1;
    float m35A0{}, m35A4{}, m35A8{}, m35AC = 100, mStickDistance{};
    u32 m3624{}, mTactZevPartnerId = UINT32_MAX, mModeFlg{}, mGameOverId{}, flags{};
    int mTactZevMelodyNum{}, mTactZevEventName{}, actor_condition{}, mCurProc{}, mStaffIdx = 42;
    int mStickAngle{}, m_old_fdata{};
    void *mAnmRatioUnder{}, *mAnmRatioUpper{};
    Frame mFrameCtrlUpper[3], mFrameCtrlUnder[1];
    struct { int y; } shape_angle{};
    struct { bool ChkGroundHit() { return true; } } mAcch;
    BOOL procTactWait();
    BOOL procTactPlay();
    s32 getTactMusic();
    void procTactPlay_init(int song, int warp, int noMsg) {
        CHECK(song == 0 && warp && !noMsg && !tact.playSample);
        tact.playSample = physicalSample();
    }
    BOOL procTactPlayEnd_init(int) { CHECK(false); }
    void endDemoMode() { ++tact.exits; }
    bool checkEndMessage(u32 id) {
        CHECK(id == 99);
        if (tact.closed) tact.closureRead = physicalSample();
        return tact.closed;
    }
    u32 resetFlg0() { return flags; }
    void setResetFlg0(u32 v) { flags = v; }
    bool checkTactSongUsable() { return true; }
    bool checkTactCancelTrigger() { return false; }
    void setShipRidePos(int) {}
    void setShipRidePosUseItem() {}
    void offBodyEffect() {}
    int getTactPlayRightArmAnm(int i) { return i; }
    int getTactPlayLeftArmAnm(int i) { return i; }
    void setActAnimeUpper(int,int,float,float,int,float) {}
    void setSingleMoveAnime(int,float,float,int,float) {}
    void resetActAnimeUpper(int,float) {}
    void setTextureAnime(int,int) {}
};
static u32 s_lk07FrameFirstStep;
struct Lk07TactWaitStatus { u32 stamp; u8 value; bool valid; };
static Lk07TactWaitStatus s_lk07TactWaitStatus;
void dComIfGp_setBStatus_l(u8 b) { tact.button = b; }
u8 dComIfGp_getBStatus_l() { return tact.button; }
bool dComIfGp_checkPlayerStatus0_l(int) { return false; }
bool dComIfGs_isTact(u8 song) { return song == 0; }
void dComIfGp_event_reset() { ++tact.resets; }
void dComIfGp_evmng_cutEnd(int staff) { CHECK(staff == 42); ++tact.cuts; }
void lk_endEventCamera(void*) {}
bool PORT_CLASSIC_TACT() { return false; }
float cM_scos(int) { return 1; }
float lkT60_endRate(Frame* f) { return f->rate; } // scripted animation completion
void lk_anmRatio_set(u32,float) {}
void anm_setFrame_hd(u32,float,int,int) {}
void Link07_initOldFrameMorf(u32,float,int,int) {}
int Link07_tactDirection(int right, int) { return right ? tact.meter : tact.direction; }
int Link07_cursorStateWord(u32) { return 0; }
void Link07_tactSetVolume(float) {}
void Link07_tactSetBeat(int meter) { instrument.setBeat(meter); }
void Link07_tactReset() {}
void Link07_tactArmSoundPlay(int) {}
void Link07_tactAmbientPlay() {
    CHECK(tact.ambientFrame != l_frameCounter);
    tact.ambientFrame = l_frameCounter;
    ++tact.ambient;
}
int Link07_tactGetBeatWord() { return instrument.mBeat; }
int Link07_tactGetBeatSignedWord() { return instrument.mBeat; }
double Link07_tactGetBeatFramesUnrounded() { return instrument.mBeatFrames; }
void Link07_tactMetronomePlay(int index, int dir) {
    tact.beats.push_back({physicalSample(), index, dir});
    CHECK(instrument.metronomePlay(index, dir) == -1);
}
int Link07_tactJudge(int index, int dir) {
    tact.judges.push_back({physicalSample(), index, dir});
    return instrument.judge(index, dir);
}
void Link07_seStartSystem(int id) {
    CHECK(tact.ambientFrame == l_frameCounter);
    if (id == Link07::JA_SE_WTAKT_MATCH_SIGNAL) ++tact.matches;
    else { CHECK(id == Link07::JA_SE_TAKT_MATCHED); ++tact.matched; }
}
void Link07_tactMelodyPlay(int song) {
    CHECK(song == 0 && !tact.melodySample);
    tact.melodySample = physicalSample();
}
void Link07_saveTactSongResult(u32, u32 song) { CHECK(song == 0); ++tact.saves; }
u32 Link07_messageStatus(u32) {
    if (tact.status == 0x12) tact.closureRead = physicalSample();
    return tact.status;
}
void Link07_setMessageStatus(u32, int status) { tact.status = status; }
fopAc_ac_c* fopAcIt_Judge(u32, u32*) { CHECK(false); }
