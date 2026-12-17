// Offline services for the extracted wall initializers and runtime hold.
void daPy_lk_c::setFrontWallType() {} // classification supplied by the scene
void daPy_lk_c::deleteEquipItem(BOOL) {}
BOOL daPy_lk_c::checkEquipAnime() { return false; }
BOOL daPy_lk_c::resetActAnimeUpper(int, float) { std::abort(); }
void daPy_lk_c::setBlendMoveAnime(float) {}
void daPy_lk_c::setAnimeUnequip() {}
void daPy_lk_c::setOldRootQuaternion(s16, s16, s16) {}
BOOL daPy_lk_c::checkHeavyStateOn() { return false; }
BOOL daPy_lk_c::procHangStart_init() { std::abort(); }
BOOL daPy_lk_c::procClimbMoveSide_init(int) { std::abort(); }
int daPy_lk_c::getClimbDirectionFromAngle() { return player_move::DIR_FORWARD; }
void daPy_lk_c::setTextureAnime(u32, int) {}
BOOL daPy_lk_c::procLadderUpEnd_init(int) { std::abort(); }
BOOL daPy_lk_c::procLadderMove_init(int, int, cXyz*) { std::abort(); }
BOOL daPy_lk_c::procLadderDownStart_init() { std::abort(); }
BOOL daPy_lk_c::procLadderUpStart_init() { std::abort(); }
void daPy_lk_c::procLadderUpStart_init_sub() { std::abort(); }
float player04bSquareDistance(cXyz* a, cXyz* b) {
    const float x = a->x - b->x, z = a->z - b->z;
    return x*x + z*z;
}
double player04bGroundCrossWide(dBgS*, dBgS_GndChk*) { return w.floor ? w.lip : -1e9; }
#define lk_initOldFrameMorf(...) ((void)0)
#define LK_voiceStart(...) (++w.voices)
#define dComIfGp_setPlayerStatus1(...) ((void)0)
#include "wall.inc"

// Only the free-flight integration and position adder. No toe animation.
void daPy_lk_c::posMoveFromFootPos() {
    const float dt = t60::dt();
    const daPy_lk_c* s_forkHopPlayer = nullptr;
    const u32 s_forkHopStep = 0;
#define PORT_LINK_MOVE(v) (v)
#include "flight.inc"
    }
}

static bool heldNext() {
    constexpr u32 kPlayInfo = linkEA, kPlayerPtr = 0x9004, kProcId = 4, proc = linkEA;
    gabi::store<u32>(kPlayInfo + kPlayerPtr, proc);
    const auto wwhd_t60_frame = lkT60_frameTag();
    bool held = false;
    auto wwhd_t60_hold30_request = [&](u32 id) { assert(id == hybridClimb::id(p)); held = true; };
#define ld32(ea) gabi::load<u32>(ea)
#include "gate.inc"
#undef ld32
    return held;
}
