// FORK: compile through hybrid_gameplay.ps1.
#include "hybrid_gameplay_actors.h"
#include "hybrid_gameplay_tact.h"
#include "gameplay.inc"

// One call per original frame. The same expectations apply at N=1 and N=2.
template<class F> void frame(F update) {
    ++l_frameCounter;
    for (substep = 1; substep <= steps; ++substep) {
        wwhd_t60_steps = steps;
        wwhd_t60_stepk = substep;
        wwhd_t60_first = substep == 1;
        wwhd_t60_tick30 = substep == steps;
        t60_set_dt(t60_step_dt());
        update();
        CHECK(t60::dt() == t60_step_dt());
        t60_step_counter_advance();
    }
}

static void conducting(bool six, bool miss) {
    l_frameCounter = 0;
    tact = {};
    daPy_lk_c link;
    instrument = {};
    instrument.setBeat(0);
    tact.meter = six ? 2 : 0;
    mMelodyPattern.rows[0] = six ? InstMelody{{6,1,2,3,4,1,2}} : InstMelody{{3,1,2,3,255}};
    // 30 frames per beat in three, 22.5 in six (carry the half frame).
    std::vector<Note> beats = six ? std::vector<Note>{{1,0,1}, {24,1,2}, {46,2,3},
                                                     {69,3,4}, {91,4,1}, {114,5,2}}
                                  : std::vector<Note>{{1,0,1}, {31,1,2}, {61,2,3}};
    if (miss) beats.back().direction = 4;
    auto judges = beats;
    for (auto& note : judges) note.frame += 2;
    const u32 last = judges.back().frame;
    const u32 play = last + 30;
    // Tap for just one frame. Releases must stay held through the judge,
    // including the half-step after the release counter reaches zero.
    for (u32 f = 1; f <= play; ++f) {
        tact.direction = 0;
        bool judging = false;
        for (const auto& note : beats) {
            if (f == note.frame) tact.direction = note.direction;
            if (f == note.frame + 2) judging = true;
        }
        frame([&] {
            tact.button = 0x35; // cleared before each procedure dispatch
            link.flags = 0;
            if (!tact.playFrame) CHECK(link.procTactWait());
            if (f <= 3) CHECK(link.mProcVar3 == 1);
            if (f == 4) CHECK(link.mProcVar3 == 0);
            if (f == last) CHECK(tact.button == 7);
            CHECK(bool(link.flags) == (judging && substep == 1));
        });
        CHECK(tact.ambient == int(f));
        CHECK(link.mProcVar1 == (miss || f < last ? -1 : int(play - f)));
        CHECK(tact.matches == (!miss && f >= last));
    }
    CHECK(tact.beats == beats && tact.judges == judges);
    CHECK(tact.playFrame == (miss ? 0 : play) && link.m3624 == 0 && link.mProcVar5 == 0);
    CHECK(!tact.cuts && !tact.resets);
}

static void playback() {
    // Animation completes on frame 4. Even with no message, cutEnd
    // belongs to the NEXT original update, never the second half of 4.
    for (bool noMessage : {false, true}) {
        l_frameCounter = 0;
        tact = {};
        l_messageManager = {};
        Link07::game.play.mMetronome = 1;
        daPy_lk_c link;
        link.mProcVar0 = link.mProcVar6 = link.mProcVar7 = 0;
        link.mProcVar4 = noMessage;
        link.mProcVar5 = 3;
        for (int f = 1; f <= 6; ++f) {
            link.mFrameCtrlUnder[0].rate = f < 4 ? 1 : 0;
            frame([&] {
                if (!tact.cuts) CHECK(link.procTactPlay());
                if (f == 5 && substep == 1) tact.status = 0x12; // world closes box after Link
                CHECK(tact.cuts == (f >= (noMessage ? 5 : 6)));
                CHECK(Link07::game.play.mMetronome == !tact.cuts);
            });
            CHECK(tact.matched == (f >= 4));
            CHECK(l_messageManager.mpManager->mMessageSend == (f >= 4));
            CHECK(link.mProcVar5 == (f < 3 ? 3 - f : 0));
        }
        CHECK(tact.melodyFrame == 3 && !tact.saves);
        CHECK(tact.status == (noMessage ? 0x12 : 0x13));
    }
    // Alternate message handle path: reset, demo exit and save together.
    tact = {};
    daPy_lk_c link;
    link.m3624 = 99;
    link.mProcVar6 = link.mProcVar7 = 0;
    for (int f = 1; f <= 3; ++f) {
        frame([&] {
            if (!tact.exits) CHECK(link.procTactPlay());
            if (f == 2) tact.closed = true;
            CHECK(tact.resets == (f == 3) && tact.exits == tact.resets && tact.saves == tact.resets);
        });
    }
    CHECK(!tact.cuts && tact.ambient == 3);
}

static void windCrest() {
    constexpr int songs[] = {0, 1, 5, 2, 3, 4};
    for (int answer : {0, 1, 2, 3, 4, 5, 255}) {
        daSwTact_c sw;
        sw.mAnswer = answer;
        crest = {};
        const int song = answer == 255 ? 3 : songs[answer];
        auto run = [&](int pending, int writes) {
            const auto before = crest;
            const auto trigger = sw.mTrigger;
            frame([&] {
                CHECK(sw._execute());
                if (substep < steps) {
                    CHECK(sw.mTrigger == trigger && crest.writes == before.writes);
                    CHECK(crest.reads == before.reads && crest.requests == before.requests);
                }
            });
            CHECK(sw.mTrigger == pending && crest.writes == writes);
            CHECK(crest.pictures == before.pictures + int(steps - 1));
        };
        player.current.pos = {51,0,0};
        crest.song = song;
        run(0,0); // out of range
        player.current.pos = {30,100,40}; // exactly on XZ boundary
        crest.ship = true;
        run(0,0);
        CHECK(!crest.reads);
        crest.ship = false;
        crest.conducting = true;
        crest.song = answer == 255 ? 6 : (song + 1) % 6;
        run(0,0);
        CHECK(crest.requests == 1 && crest.answer == (answer == 255 ? -1 : song));
        crest.song = song;
        crest.event = true;
        run(1,0);
        crest.song = -1;
        run(1,0);
        crest.event = false;
        run(0,1);
        run(0,1);
        CHECK(crest.requests == 1 && crest.reads == 5 && crest.matrices == 6);
    }
}

static void combatDecisions() {
    tn_class enemy;
    combat = {};
    auto decide = [&](bool expected, int rolls) {
        const auto before = combat;
        const auto cooldown = enemy.mCountDownTimers[3];
        frame([&] {
            CHECK(tn_combatRangeTransition(&enemy, &player) == (expected && substep == steps));
            if (substep < steps) {
                CHECK(combat.checks == before.checks && combat.rolls == before.rolls);
                CHECK(enemy.mCountDownTimers[3] == cooldown);
            }
        });
        CHECK(combat.rolls == before.rolls + rolls);
    };
    for (float edge : {137.5f, 262.5f}) {
        enemy.mPlayerDistance = edge;
        decide(false, 0);
    }
    enemy.mPlayerDistance = 200;
    combat.sample = 30;
    decide(false, 1); // equality misses but reloads cooldown
    CHECK(enemy.mCountDownTimers[3] == 8);
    combat.sample = 29;
    decide(false, 0);
    enemy.mCountDownTimers[3] = 0;
    enemy.mPlayerHeightDistance = 250;
    decide(false, 1);
    enemy.mCountDownTimers[3] = 0;
    enemy.mPlayerHeightDistance = 249;
    decide(true, 1);
    CHECK(enemy.mDamageReaction.mAction == ACTION_FIGHT && enemy.mDamageReaction.mMode == 0);
    combat.charge = true;
    decide(true, 0);
    CHECK(enemy.mDamageReaction.mMode == 10);
    enemy.mPlayerDistance = 476;
    decide(true, 0);
    CHECK(enemy.mDamageReaction.mAction == ACTION_JYUNKAI && enemy.mDamageReaction.mMode == 0);
    CHECK(combat.paths == 1 && combat.waits == 1 && combat.checks == 7);
}

int main() {
    CHECK(t60_converted(0xA8) && t60_converted(0x138) && t60_converted(0xBF));
    for (steps = 1; steps <= 2; ++steps) {
        for (bool six : {false, true})
            for (bool miss : {false, true}) conducting(six, miss);
        playback();
        windCrest();
        combatDecisions();
        std::printf("PASS N=%u conducting, playback/message, Wind Crest, combat\n", steps);
    }
}
