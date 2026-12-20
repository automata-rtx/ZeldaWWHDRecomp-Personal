// Game-side translation unit. Use the real guest layouts, scene scope,
// item registration, callback and award. Only synthetic memory is mapped.
#include "../decomp/wwhd_src/d/d_s_play_8.cpp"
#include "d/actor/d_a_item.h"
#include "gc_api/d/d_item.h"
#include <cassert>
#include <cstdlib>
#include <cstdio>
#include <cstring>

extern "C" __declspec(dllimport) void* __stdcall VirtualAlloc(void*, size_t, unsigned long, unsigned long);
int wwhd_t60_ptcl = 1;
static Cpu cpu;
static int grants, saves, moves;
static daItem_c* item;
static dCcD_Cyl* submitted;
static bool cancel;
void checkDrawAudio();
void ppc_trap(Cpu*, uint32_t) { std::abort(); }
extern "C" void decomp_lcall(Cpu*, u32, u32, uint64_t*) { std::abort(); }
void gmem_call(Cpu* c, uint32_t addr, int, int, int) {
    switch (addr) {
    case 0x025200D4:
        if (!moves) checkDrawAudio(); // scene lookup before Move, not the callback's Link lookup
        c->r[3] = 0x20000;
        break;
    case 0x020182E0: // SetC
        gabi::at<cM3dGCyl>(c->r[3])->mCenter.copy(*gabi::at<cXyz>(c->r[4]));
        break;
    case 0x0251621C: break; // ClrTgHit
    case 0x0254DA38: assert(c->r[3] == 1); ++grants; break;
    default: std::fprintf(stderr, "Unexpected guest call %08X\n", addr); std::abort();
    }
}
const daItemBase_c_m_data* daItem_getData() { return gabi::at<daItemBase_c_m_data>(0x1000); }
fopAc_ac_c* itemSearchByName(int) { return nullptr; }
void dComIfG_Ccsp_Set(dCcD_Cyl* c) { submitted = c; }
void itemOnSwitch(be<u8>*, s32) { std::abort(); }
void itemOnItem(be<u8>*, s32, s32) { ++saves; }
void itemClearCoHit(dCcD_Cyl*) {}
void mDoAud_seStartName(const char*) { std::abort(); }
#include "pickup.inc"

void checkCollisionAudio();
static int probes;
BOOL dScnPlyAPI_checkPoisonCollision() { return !cancel; }
extern "C" void wwhd_fork_held_light() { assert(moves == 0); ++probes; }
void dScnPlyAPI_clearBackgroundMoveFlags(u32) { checkDrawAudio(); }
void dScnPlyAPI_moveCollision(u32) {
    ++moves;
    checkCollisionAudio();
    if (!submitted) return;
    auto* player = daPy_getPlayerLinkActorClass();
    float dx = player->current.pos.x - submitted->mCyl.mCenter.x;
    float dz = player->current.pos.z - submitted->mCyl.mCenter.z;
    if (dx*dx + dz*dz >= 4) return;
    item->mNoCollect = cancel; // withdrawal after registration
    for (int i = 0; i < 2; ++i)
        itemGetCallBack(item, nullptr, player, nullptr);
}
void initScene() {
    assert(VirtualAlloc(PPC_MEM_BASE, 0x40000, 0x3000, 4) == PPC_MEM_BASE);
    auto* table = PPC_MEM_BASE + 0x101e0000;
    assert(VirtualAlloc(table, 0x20000, 0x3000, 4) == table);
    gabi::cpu = &cpu;
    gabi::store<u32>(0x101F84DC, 0x4000);
    gabi::store<u32>(0x20000 + PLAY_PLAYERPTR, 0x2000);
    item = gabi::at<daItem_c>(0x8000);
}
void resetItem() {
    std::memset(static_cast<void*>(item), 0, sizeof *item);
    item->mBsPcId = 17;
    item->m_itemNo = 1;
    item->mSpawnSwitchNo = item->mCollideSwitchNo = 0xff;
    saves = grants = 0;
}
void scenePass(int sample, int crossing, float offset, bool withdraw, int expected) {
    submitted = nullptr;
    cancel = withdraw;
    probes = moves = 0;
    if (sample) {
        ++wwhd_t60_step_counter;
        // Both travel four units per half in opposite directions.
        item->current.pos.z = 4 * sample;
        auto* player = daPy_getPlayerLinkActorClass();
        player->current.pos.z = 8 * crossing - 4 * sample;
        player->current.pos.x = offset;
        item->mNoCollect = 0;
        hybridItem::publish(item);
    }
    checkDrawAudio();
#include "collision.inc"
    checkDrawAudio();
    assert(moves == int(fork60::mode() != 2));
    assert(probes == int(!withdraw && fork60::mode()==1 && t60::steps()==2 && !t60::tick30()));
    assert(grants == expected && saves == expected);
}
