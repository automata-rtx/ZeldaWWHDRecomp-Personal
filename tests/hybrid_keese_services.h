// Only engine services and branches outside the fixture's dispatch routes.
namespace t60objw {
int order;
cXyz start, previous;
bool fsOldEarlier(unsigned id, cXyz* p) {
    CHECK(id == gabi::ea(&linkActor));
    *p = start;
    return order == -1;
}
bool fsPos(unsigned, cXyz* p) { *p = start; return order == 1; }
bool fsOld(unsigned, cXyz* p) { *p = previous; return order == 1; }
}
namespace fork60::contact {
int payments[2], published;
XZ grant[2], native[2], clipped[2];
cXyz center;
float radius;
extern "C" void wwhd_fork_contact(unsigned status, unsigned id, XZ* part, float* whole) {
    CHECK(t60::dt() == .5f && status == gabi::contactStatus && id == ac->id && !whole);
    int leg = t60::tick30();
    ++payments[leg];
    native[leg] = *part;
    *part = grant[leg];
}
extern "C" void wwhd_fork_contact_clip(unsigned status, float x, float z) {
    CHECK(status == gabi::contactStatus);
    clipped[t60::tick30()] = {x,z};
}
extern "C" void wwhd_fork_sphere(unsigned kind, unsigned shape, unsigned status, float x, float y, float z, float r) {
    CHECK(kind == Keese && shape && status == gabi::contactStatus && !t60::tick30() && r > 0);
    center.set(x,y,z);
    radius = r;
    ++published;
}
}
namespace ki_t60w {
int ops() { return 0; }
}
namespace t60w {
template <class A> struct Guard {
    bool skip = !t60::tick30(), model = false;
    float dt = t60::dt();
    Guard(A*, int) {
        if (!skip) t60_set_dt(1);
    }
    ~Guard() { t60_set_dt(dt); }
};
}
namespace mDoMtx_stack_c {
int get() { return 0; }
}
enum {
    dRes_INDEX_KI_BCK_FLY1_e = 10,
    dRes_INDEX_KI_BAS_FLY1_e,
    dRes_INDEX_KI_BCK_ATTACK1_e,
    dRes_INDEX_KI_BAS_ATTACK1_e,
    dRes_INDEX_KI_BCK_BITA1_e,
    dRes_INDEX_KI_BAS_BITA1_e,
    dRes_INDEX_KI_BCK_DAMAGE1_e,
    dRes_INDEX_KI_BAS_DAMAGE1_e,
    JA_SE_CV_KI_ATTACK,
    JA_SE_CV_KI_WAKEUP,
    dRes_INDEX_KI_BCK_WAIT1_e,
    dRes_INDEX_KI_BAS_WAIT1_e,
    JA_SE_OBJ_TORCH_BURNING,
    dPa_ID_IT_SN_O_FIREK_KASU,
    TEV_TYPE_ACTOR,
    fopAcStts_SHOWMAP_e,
    fopAc_Attn_LOCKON_BATTLE_e,
    daDisItem_HEART_e,
    daDisItem_MAGIC_e,
    daDisItem_ARROW_e,
    daDisItem_NONE13_e,
    daDisItem_IBALL_e
};
int ki_all_count, ki_fight_count, ki_item_tbl[4], joins, drops, deletes;
void ki_check(ki_class*) { ++joins; }
void tex_anm_set(ki_class*, int) {}
float cM_rndFX(float r) { return cM_rndF(r * 2) - r; }
void cLib_addCalc0(float* x, float ratio, float cap) { cLib_addCalc2(x, 0, ratio, cap); }
void cXyz_mi(cXyz* a, cXyz* out, cXyz* b) { out->set(a->x - b->x, a->y - b->y, a->z - b->z); }
void cXyz_add_to(cXyz* a, cXyz* b) { a->set(a->x + b->x, a->y + b->y, a->z + b->z); }
float PSVECSquareMag(cXyz* a) { return a->x * a->x + a->y * a->y + a->z * a->z; }
float fopAcM_searchPlayerDistance(fopAc_ac_c* a) {
    cXyz d;
    cXyz_mi(&linkActor.current.pos, &d, &a->current.pos);
    return std::sqrt(PSVECSquareMag(&d));
}
float obstruction = 10000.f;
struct Wear { float mGrabWear{}; } wear;
Wear* kiPlayer(fopAc_ac_c*) { return &wear; }
struct KiLineCheck { cXyz start, end; };
void ki_LinChk_ct(KiLineCheck*) {}
void ki_LinChk_dt(KiLineCheck*) {}
void dBgS_LinChk_Set(KiLineCheck* l, cXyz* a, cXyz* b, void*) { l->start = *a; l->end = *b; }
bool cBgS_LineCross(int, KiLineCheck* l) { return l->start.z >= obstruction && l->end.z < obstruction; }
cXyz* kiLineCross(KiLineCheck*) { return nullptr; }
int wall_angle_get(ki_class*) { return 1; }
void t60w_picture_step(unsigned) {}
void ki_t60_jr_begin(ki_class*, int) {}
void ki_t60_jr_replay(ki_class*) { CHECK(false); }
int ki_t60_jr_id(ki_class*) { return 0; }
bool ki_t60_held(ki_class*) { return false; }
void ki_t60_ran(ki_class*) {}
void ki_t60_anm_apply(ki_class*) {}
void ki_t60_fs_stamp(ki_class*) {}
void ki_t60_cc_restore(ki_class*) {}
void ki_t60_cc_mask(ki_class*) { CHECK(t60::dt() == 1); }
void ki_t60_push(ki_class*, float*, float*, float*) { CHECK(t60::dt() == 1); }
using Op = void (*)(ki_class*, int, int, int);
void ki_t60_do(ki_class* k, Op op, int a = 0, int b = 0, int c = 0) { op(k, a, b, c); }
static void ki_pos_move(ki_class*, s8);
static bool ki_t60_knock(ki_class*, bool);
void kiT60_posMove(ki_class* k, int arg, int, int) { ki_pos_move(k, arg); }
void kiT60_turnShape(ki_class* k, int scale, int cap, int) {
    cLib_addCalcAngleS2(&k->actor.shape_angle.y, k->actor.current.angle.y, scale, cap);
}
void kiT60_facePlayer(ki_class*, int, int, int) {}
void kiT60_knock(ki_class* k, int decide, int, int) { ki_t60_knock(k, decide); }
void kiT60_fall(ki_class*, int, int, int) { CHECK(false); }
struct KiPathPoint { cXyz m_position; int mArg3{}; };
struct KiPath {
    int mCountBytes[2]{0,2}, m_num = 2, m_closed{}, m_nextID = 65535;
    KiPathPoint points[2];
};
KiPath* kiPath(KiPath* p) { return p; }
KiPathPoint* ki_path_point(ki_class* k) { return k->ppd->points + k->mPathPoint; }
KiPath* dPath_GetRoomPath(int,int) { CHECK(false); return nullptr; }
void JUT_ASSERT_fail(const char*, int, const char*) { CHECK(false); }
using dPa_levelEcallBack = int;
enum { dPa_ID_IT_SN_FIREK_FIRE_A, dPa_ID_IT_SN_FIREK_FIRE_B, dPa_ID_IT_SN_FIREK_HAHEN };
int particles[3], removed;
void* dComIfGp_particle_set(int which, cXyz*, ...) { ++particles[which]; return particles; }
void kiRemoveFollow(int*) {}
void kiForceDeleteEmitter(unsigned) { ++removed; }
void ki_t60_undo(ki_class*, Op) {}
void ki_t60_arc_y(ki_class*, float) { CHECK(t60::dt() == 1); }
void kiT60_spinX(ki_class* k, int, int, int) { k->actor.shape_angle.x += 0x1400; }
void kiT60_spinY(ki_class* k, int, int, int) { k->actor.shape_angle.y += 0x1000; }
void ki_eye_tex_anm(ki_class*) {}
void dComIfGp_get() {}
int dKy_getEnvlight() { return 0; }
void settingTevStruct(int, int, cXyz*, int*) {}
void JUTReport(int, int, const char*, int) {}
cXyz modelPosition;
void MtxTrans(float x, float y, float z, bool) { modelPosition.set(x,y,z); }
void cMtx_YrotM(int, s16) {}
void cMtx_ZrotM(int, s16) {}
void J3DModel_setBaseTRMtx(J3DModel*, int) {}
void J3DModel_setBaseScale(J3DModel*, cXyz*) {}
float materialFrame;
void mDoExt_baseAnm_play(int) { materialFrame += t60::dt(); }
void dComIfGp_particle_setSimple(int, cXyz*) {}
void fopAcM_seStart(fopAc_ac_c*, int, int) {}
bool ki_stage_is(const char*) { return false; }
int dComIfGs_getLife() { return 0; }
int dComIfGs_getMagic() { return 0; }
int dComIfGs_getMaxMagic() { return 0; }
int dComIfGs_getArrowNum() { return 0; }
int fopAcM_GetRoomNo(fopAc_ac_c*) { return 0; }
bool dComIfGs_isSwitch(int, int) { return false; }
void fopAcM_createDisappear(fopAc_ac_c*, cXyz*, int, int, int) { ++drops; }
void fopAcM_delete(fopAc_ac_c*) { ++deletes; }
void fopAcM_onActor(fopAc_ac_c*) {}
int fireSteps;
void enemy_fire(decltype(ki_class::mEnemyFire)* fire) {
    CHECK(t60::tick30() && t60::dt() == 1);
    if (fire->mMode == 1) ++fireSteps;
}
struct dCcD_SrcCyl {};
template <class T> int damageView(int) { return 0; }
template <class T> T& damageWord(T& x) { return x; }
bool t60dr_pending(int*) { return false; }
int enemy_ice(Ice* ei) {
    if (ei->mLightShrinkTimer) return 1;
    constexpr float small = .1f, one = 1.f;
    unsigned ice = gabi::ea(ei);
    // The extracted switch ends immediately after starting a freeze.
#include "ice.inc"
        return 1;
    default:
        return 1;
    }
}
