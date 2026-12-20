// FORK: compile through hybrid_gameplay.ps1. The extracted gameplay
// functions share the same code across modes. This harness drives their dt
// and script inputs directly. Hybrid scheduler and helper branches have
// separate tests in runtime/tools/fork.
#include "hybrid_gameplay_actors.h"
#include "hybrid_gameplay_tact.h"
#include "gameplay.inc"
#include <limits>
#include <string_view>

// Deliberate faults in the offline driver only. Never alter the reference.
static std::string_view fault;
static bool legacyFixture;
extern "C" unsigned wwhd_fork_hybrid() { return !legacyFixture && steps == 2 ? 1u : 0u; }

// One stock tick. Link samples input at its start. The crest observes
// each physical sample. A sample number identifies
// a dispatch, so the first and last dispatch coincide at 30 Hz.
static u32 firstSample(u32 tick) { return (tick - 1) * steps + 1; }

template<class F> void scriptTick(F update) {
    ++l_frameCounter;
    for (u32 sample = 1; sample <= steps; ++sample) {
        substep = sample;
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

// procTactWait wraps the arm at the truncated two-beat period but divides
// by the untruncated period. Evaluate the same path in double at both
// endpoints and half ticks, including the wrap. Allow four float roundings
// (rate, beat length, ratio, frame) at the full 20-frame scale.
static void armPhase(daPy_lk_c& link, u32 bpm) {
    const double period = 3600.0 / bpm;
    const double phase = std::fmod(double(physicalSample()) / steps, std::floor(period));
    const double expected = 20 * phase / period;
    constexpr double tolerance = 4 * std::numeric_limits<float>::epsilon() * 20;
    for (float frame : {link.mFrameCtrlUnder[0].frame, link.mFrameCtrlUpper[1].frame})
        CHECK(std::abs(frame - expected) <= tolerance);
}

static void conducting(int meter, int count, u32 beatsPerMinute, bool miss, u32 correction = 0) {
    l_frameCounter = 0;
    tact = {};
    daPy_lk_c link;
    link.mCurProc = Link08::daPyProc_TACT_WAIT_e;
    instrument = {};
    instrument.setBeat(0);
    tact.meter = meter;
    auto& melody = mMelodyPattern.rows[0];
    melody = {};
    melody.note[0] = count;
    for (int i = 0; i < count; ++i) melody.note[i + 1] = i % 4 + 1;
    if (count < 6) melody.note[count + 1] = 0xFF;
    // JAIZelInst::setBeat uses 60, 70 and 80 BPM. Publish each tap at the
    // first script sample at or after its ideal elapsed time.
    constexpr u32 ticksPerMinute = 30 * 60;
    // procTactWait starts the three-count judge timer on the beat update
    // itself, leaving two elapsed 30 Hz ticks (66 2/3 ms) to the judge.
    // A successful judge starts a separate 30-count wait (1000 ms).
    constexpr u32 judgeDelayTicks = 2;
    constexpr u32 playDelayTicks = 30;
    auto tapTick = [&](int index) {
        return 1 + (index * ticksPerMinute + beatsPerMinute - 1) / beatsPerMinute;
    };
    auto direction = [&](int index) {
        const int note = melody.note[index + 1];
        return miss && index == count - 1 ? note % 4 + 1 : note;
    };
    const u32 lastTap = tapTick(count - 1);
    const u32 lastJudge = lastTap + judgeDelayTicks;
    const u32 playDeadline = lastJudge + playDelayTicks;
    const bool success = !miss || correction;
    // Counterfactual to the wrong last tap: a single corrected input in
    // either half of the intervening tick must reach the same judge.
    const u32 changeAt = lastTap * steps + correction;
    const int finalNote = melody.note[count];
    daSwTact_c sw;
    crest = {};
    player.current.pos = {30, 0, 40};
    int beatIndex = 0;
    for (u32 f = 1; f <= playDeadline; ++f) {
        if (beatIndex + 1 < count && f == tapTick(beatIndex + 1)) ++beatIndex;
        tact.direction = f == tapTick(beatIndex) ? direction(beatIndex) : 0;
        scriptTick([&] {
            const bool corrected = correction && physicalSample() == changeAt;
            if (corrected) tact.direction = finalNote;
            tact.button = 0x35; // cleared before each procedure dispatch
            link.flags = 0;
            const auto judgesBefore = tact.judges.size();
            const int matchesBefore = tact.matches;
            if (!tact.playSample) CHECK(link.procTactWait());
            if (corrected) {
                CHECK(link.mProcVar3 == finalNote && tact.matches == 0);
                tact.direction = 0;
            }
            if (fault == "ARM" && substep < steps) link.mFrameCtrlUnder[0].frame += 0.01f;
            if (!success || f < lastJudge) armPhase(link, beatsPerMinute);
            const bool matched = success && f >= lastJudge;
            // The integral beat clock stops on the last tap. Its fractional
            // remainder persists until a match resets it. The 70 BPM rate
            // and period each round once to float. The unit increments and
            // subtractions here are exact on that period's float grid.
            const double period = double(ticksPerMinute) / beatsPerMinute;
            const double elapsed = (f < lastTap ? f : lastTap) - 1;
            const double remainder = matched ? 0 : elapsed - beatIndex * period;
            const double bound = 2 * std::numeric_limits<float>::epsilon() * period * beatIndex;
            CHECK(std::abs(link.m35A0 - remainder) <= bound);
            CHECK(tact.matches == int(matched));
            CHECK(link.mProcVar1 == (matched ? int(playDeadline - f) : -1));
            CHECK(bool(tact.playSample) == (success && f == playDeadline));
            // Feed the actual WAIT result through the crest's virtual read.
            // The event blocks the switch until the procedure exits.
            if (!tact.playSample) {
                crest.song = link.getTactMusic();
                CHECK(crest.song == (matched ? 0 : -1));
            } else crest.song = -1;
            crest.event = !tact.playSample;
            CHECK(sw._execute());
            const bool received = success && physicalSample() >= firstSample(lastJudge);
            const bool written = success && physicalSample() >= firstSample(playDeadline);
            CHECK(sw.mTrigger == (received && !written) && crest.writes == int(written));
            // Keep the tap through the two-tick judge delay after the beat.
            if (f <= 1 + judgeDelayTicks) CHECK(link.mProcVar3 == 1);
            if (f == 2 + judgeDelayTicks) CHECK(link.mProcVar3 == 0);
            if (tact.matches > matchesBefore) CHECK(tact.judges.size() == judgesBefore + 1);
            if (tact.matches && tact.judges.back().sample > (f - 1) * steps)
                CHECK(tact.button == 7);
            CHECK(tact.judges.size() == judgesBefore + bool(link.flags & daPyRFlg0_TACT_INPUT));
        });
        CHECK(tact.ambient == int(f));
    }
    CHECK(tact.beats.size() == size_t(count) && tact.judges.size() == size_t(count));
    if (fault == "BEAT") ++tact.beats.back().sample;
    for (int i = 0; i < count; ++i) {
        const auto& beat = tact.beats[i];
        const auto& judge = tact.judges[i];
        const u32 expected = firstSample(tapTick(i));
        CHECK(beat.sample == expected);
        CHECK(beat.index == i && judge.index == i);
        CHECK(beat.direction == direction(i));
        CHECK(judge.direction == (correction && i == count - 1 ? finalNote : direction(i)));
        CHECK(judge.sample == expected + judgeDelayTicks * steps);
    }
    CHECK(tact.playSample == (success ? firstSample(playDeadline) : 0));
    CHECK(link.m3624 == 0 && link.mProcVar5 == 0);
    CHECK(!tact.cuts && !tact.resets);
}

// A closure published after Link runs can cause a response on the very
// next dispatch or at the next stock read. Withhold it entirely in the
// paired control. There is no such external edge on the no-message path.
static void checkClosure(u32 published, u32 stockRead, int responses) {
    const u32 now = physicalSample();
    if (responses) CHECK(published && tact.closureRead > published && tact.closureRead <= now);
    if (!published || now <= published) CHECK(responses == 0);
    else if (now >= stockRead) CHECK(responses == 1);
    else CHECK(now == published + 1 && (responses == 0 || responses == 1));
}

static u32 playback(bool noMessage, u32 publishAfter) {
    l_frameCounter = 0;
    tact = {};
    l_messageManager = {};
    Link07::game.play.mMetronome = 1;
    daPy_lk_c link;
    link.mProcVar0 = link.mProcVar6 = link.mProcVar7 = 0;
    link.mProcVar4 = noMessage;
    link.mProcVar5 = 3;
    u32 ready = 0, cutSample = 0;
    for (int f = 1; f <= 6; ++f) {
        link.mFrameCtrlUnder[0].rate = f < 4 ? 1 : 0;
        scriptTick([&] {
            const u32 now = physicalSample();
            const int before = tact.cuts;
            if (fault == "MELODY" && f == 3 && substep == 1) wwhd_t60_tick30 = 1;
            if (!tact.cuts) CHECK(link.procTactPlay());
            if (fault == "NOMSG" && noMessage && f == 4 && substep == 2) {
                Link07::game.play.mMetronome = 0;
                dComIfGp_evmng_cutEnd(link.mStaffIdx);
            }
            const u32 elapsed = now / steps;
            CHECK(tact.melodySample == (elapsed < 3 ? 0 : 3 * steps));
            CHECK(link.mProcVar5 == (elapsed < 3 ? 3 - int(elapsed) : 0));
            CHECK(tact.matched == (now >= firstSample(4)));
            CHECK(l_messageManager.mpManager->mMessageSend == tact.matched);
            if (tact.cuts != before) {
                CHECK(tact.cuts == 1 && ready && now > ready);
                cutSample = now;
            }
            if (noMessage) {
                if (!ready && tact.matched) ready = now;
                CHECK(tact.cuts == (now >= firstSample(5)));
            } else {
                checkClosure(ready, firstSample(6), tact.cuts);
                CHECK(tact.status == (tact.cuts ? 0x13 : ready ? 0x12 : 1));
            }
            if (!noMessage && f == 5 && substep == publishAfter) {
                tact.status = 0x12; // publish closure after Link dispatches
                ready = now;
            }
            CHECK(Link07::game.play.mMetronome == !tact.cuts);
        });
    }
    CHECK(tact.cuts == int(noMessage || publishAfter) && !tact.saves);
    CHECK(tact.status == (noMessage || !publishAfter ? 1 : 0x13));
    return cutSample;
}

static void playbackHandle(u32 publishAfter) {
    // Alternate message handle path: reset, demo exit and save together,
    // within one script tick of the notification becoming visible.
    l_frameCounter = 0;
    tact = {};
    daPy_lk_c link;
    link.m3624 = 99;
    link.mProcVar6 = link.mProcVar7 = 0;
    u32 ready = 0;
    for (int f = 1; f <= 3; ++f) {
        scriptTick([&] {
            const u32 now = physicalSample();
            if (!tact.exits) CHECK(link.procTactPlay());
            CHECK(tact.resets <= 1 && tact.exits == tact.resets && tact.saves == tact.resets);
            checkClosure(ready, firstSample(3), tact.exits);
            if (f == 2 && substep == publishAfter) {
                tact.closed = true;
                ready = now;
            }
        });
    }
    CHECK(tact.exits == int(bool(publishAfter)) && !tact.cuts);
}

static void windCrest() {
    // Stable inputs. Each eligible sample can publish, never repeat a song.
    constexpr int songs[] = {0, 1, 5, 2, 3, 4};
    for (int answer : {0, 1, 2, 3, 4, 5, 255}) {
        l_frameCounter = 0;
        daSwTact_c sw;
        sw.mAnswer = answer;
        crest = {};
        const int song = answer == 255 ? 3 : songs[answer];
        auto run = [&](int pending, int writes, int requests = 1) {
            scriptTick([&] {
                if (!(fault == "CREST" && sw.mTrigger && !crest.event && substep == 1))
                    CHECK(sw._execute());
                CHECK(crest.writes == writes);
                CHECK(sw.mTrigger == pending);
                CHECK(crest.requests == requests);
            });
        };
        player.current.pos = {51,0,0};
        crest.song = song;
        run(0,0,0); // out of range
        CHECK(!crest.reads && !crest.requests);
        player.current.pos = {30,100,40}; // exactly on XZ boundary
        crest.ship = true;
        run(0,0,0);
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
        crest.conducting = false;
        run(0,1);
        // Remove a crest while its event is blocked. Reusing its scripted
        // ID must not let the pending write escape into a fresh instance.
        crest.event = true;
        crest.song = song;
        run(1,1);
        sw = daSwTact_c{};
        sw.mAnswer = answer;
        crest.event = false;
        crest.song = -1;
        run(0,1);
        crest.conducting = true;
        crest.song = song;
        run(0,2,2); // new performance, same switch
        crest.song = -1;
        run(0,2,2);
    }
}

static void combatDecisions() {
    // Both samples can qualify, but a sustained opportunity must commit
    // exactly one roll at the original time, including on a failed draw.
    l_frameCounter = 0;
    tn_class enemy;
    combat = {};
    auto decide = [&](bool expected, int rolls) {
        const auto before = combat;
        const auto previous = enemy.mDamageReaction;
        const int timer = enemy.mCountDownTimers[3];
        const int remaining = timer ? timer - 1 : 0;
        scriptTick([&] {
            // Model executePrefix's timer dispatch with its actual helpers.
            if (bk_t60_first()) decrementShort(&enemy.mCountDownTimers[3]);
            if (fault == "COMBAT" && rolls) wwhd_t60_tick30 = 1;
            const bool transitioned = tn_combatRangeTransition(&enemy, &player);
            const bool due = substep == steps;
            CHECK(transitioned == (due && expected));
            CHECK(combat.rolls == before.rolls + (due ? rolls : 0));
            CHECK(enemy.mCountDownTimers[3] == (due && rolls ? 8 : remaining));
            if (!transitioned) {
                CHECK(enemy.mDamageReaction.mAction == previous.mAction);
                CHECK(enemy.mDamageReaction.mMode == previous.mMode);
                CHECK(combat.paths == before.paths && combat.waits == before.waits);
            }
        });
    };
    for (float edge : {137.5f, 262.5f}) {
        enemy.mPlayerDistance = edge;
        decide(false, 0);
    }
    enemy.mPlayerDistance = 200;
    combat.sample = 30;
    decide(false, 1); // equality misses but reloads cooldown
    combat.sample = 29;
    for (int tick = 1; tick < 8; ++tick) decide(false, 0);
    enemy.mPlayerHeightDistance = 250;
    decide(false, 1);
    enemy.mPlayerHeightDistance = 249;
    for (int tick = 1; tick < 8; ++tick) decide(false, 0);
    decide(true, 1);
    CHECK(enemy.mDamageReaction.mAction == ACTION_FIGHT && enemy.mDamageReaction.mMode == 0);
    combat.charge = true;
    decide(true, 0);
    CHECK(enemy.mDamageReaction.mMode == 10);
    enemy.mPlayerDistance = 476;
    decide(true, 0);
    CHECK(enemy.mDamageReaction.mAction == ACTION_JYUNKAI && enemy.mDamageReaction.mMode == 0);
    CHECK(combat.paths == 1 && combat.waits == 1);
}

// A straight pass at 8 units/stock tick, closest at t=0.5 or 1. The
// adjacent samples are 4 units away along X. Offset the two stationary
// readers so each has exactly one eligible sample, then move the line
// just outside both radii. Check geometry independently of float sqrt.
// These are synthetic opportunities, not proof that the live song or AI
// state can occur on this route. Report unsampled opportunities separately.
static bool crossing(u32 closest, bool miss) {
    l_frameCounter = 0;
    crest = {};
    crest.song = 0;
    combat = {};
    combat.sample = 29;
    tn_class enemy;
    daSwTact_c sw;
    const float z = miss ? 50.0625f : 49.9375f;
    const float distanceZ = miss ? 262.515625f : 262.484375f;
    bool attacked = false, sampled = false;
    for (int tick = 0; tick < 2; ++tick) {
        scriptTick([&] {
            const double x = 8.0 * (double(physicalSample()) - closest) / steps;
            const bool inside = !miss && physicalSample() == closest;
            CHECK((x*x + double(z)*z <= 50*50) == inside);
            CHECK((x*x + double(distanceZ)*distanceZ < 262.5*262.5) == inside);
            player.current.pos = {float(x), 0, z};
            enemy.mPlayerDistance = float(std::hypot(x, distanceZ));
            if (fault == "PHANTOM" && miss) enemy.mPlayerDistance = 200;
            const auto before = crest;
            CHECK(sw._execute());
            if (crest.writes != before.writes)
                CHECK(inside && crest.reads == before.reads + 1 && crest.writes == 1);
            CHECK(!sw.mTrigger && !crest.requests);
            if (!attacked) {
                sampled |= inside;
                attacked = tn_combatRangeTransition(&enemy, &player);
                if (attacked) {
                    // PHANTOM checks the decision against the complete pair.
                    const bool inside = sampled && substep == steps && tick == 0;
                    CHECK(inside && combat.rolls == 1);
                    CHECK(enemy.mDamageReaction.mAction == ACTION_FIGHT && enemy.mDamageReaction.mMode == 0);
                }
                CHECK(attacked == (sampled && substep == steps));
                CHECK(combat.rolls == int(attacked) && enemy.mCountDownTimers[3] == (attacked ? 8 : 0));
            }
        });
    }
    if (miss) CHECK(!attacked && !crest.writes);
    else if (closest == steps) CHECK(attacked && crest.writes == 1);
    else {
        CHECK(attacked);
        if (!crest.writes) std::puts("INCOMPLETE daSwTact_c::_execute: no switch for midpoint-only song sample");
        return attacked && crest.writes == 1;
    }
    return true;
}

int main(int argc, char** argv) {
    if (argc == 2 && std::string_view(argv[1]) == "--legacy-message-order") {
        legacyFixture = true;
        steps = 2;
        const u32 cutSample = playback(false, 1);
        // d_a_player_main_07.cpp lk07_tactMsgDecides preserves the legacy
        // first-step reader order after a publish in step 1 of tick 5.
        CHECK(cutSample == 5 * steps + 1);
        std::puts("PASS legacy message-order compatibility fixture");
        return 0;
    }
    if (argc == 3 && std::string_view(argv[1]) == "--fault") fault = argv[2];
    else if (argc != 1) return 2;
    CHECK(t60_converted(0xA8) && t60_converted(0x138) && t60_converted(0xBF));
    bool complete = true;
    for (steps = fault.empty() ? 1 : 2; steps <= 2; ++steps) {
        for (bool miss : {false, true}) {
            conducting(0, 3, 60, miss);
            conducting(4, 4, 70, miss);
            conducting(2, 6, 80, miss);
        }
        playback(true, 1);
        for (u32 phase = 0; phase <= steps; ++phase) {
            if (phase) conducting(0, 3, 60, true, phase);
            playback(false, phase);
            playbackHandle(phase);
        }
        windCrest();
        combatDecisions();
        if (fault.empty())
            std::printf("PASS %s conducting, playback/message and sustained Wind Crest and combat timing\n",
                        steps == 1 ? "stock reference" : "Hybrid");
        if (steps == 2) {
            for (u32 phase : {1u, 2u}) {
                complete &= crossing(phase, true);
                complete &= crossing(phase, false);
            }
        }
    }
    return complete ? 0 : 2;
}
