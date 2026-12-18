// Engine boundaries for the extracted trap and cLib implementation.
static struct Scene {
    float wall[3]{}, box[2]{};
    int rays{}, effects{}, impacts{}, moves{}, shine{}, matrices{}, cylinders{}, backgrounds{};
    cXyz effect{}, cylinder{}, matrix{}, mesh{};
    bool noPlayer{}, valid=true;
} scene;

struct dBgW { int m_id=1; };
struct TrapGameInfo {
    struct { operator fopAc_ac_c*() { return scene.noPlayer ? nullptr : &player; } } mpPlayer;
    void* mCollision{};
    int mBgS{};
} trapGame;
TrapGameInfo* trapGameInfo() { return &trapGame; }
struct Mtx34 { float m[3][4]{}; } sMatrix;
struct J3DModel { Mtx34 mBaseTransformMtx{}; cXyz mBaseScale{}; };
struct TrapPathPoint { cXyz mPosition; };
struct TrapPath { TrapPathPoint mpPoints[2]{{{0,0,0}},{{500,0,0}}}; };
struct TrapBlock : fopAc_ac_c { int mProcName=0x2b, mState=1, mGridX{}, mGridZ{}, mDirection{}; } box;
struct TrapLineCheck {
    cXyz mStart{}, mEnd{};
    u32 mActorPid{};
    struct { int mBgIndex{}; } mPoly;
} sWallLine, sBlockLine;
struct { s16 mAngles[4]{0,0x4000,-0x4000,0}; } sWallAngles,sBlockDirections;
struct { s16 mAngles[2]{0x4000,-0x4000}; } sBlockAngles;
struct { float mDistances[3]{0,75,75}; } sWallDistances;
int sWallGuard,sWallRegistration,sBlockGuard,sBlockRegistration;
struct { struct { float mSin; } mEntries[8192]; } sTrig;
struct Btk { struct { float mFrame{}, mRate{}; } mFrameCtrl; };
struct Cylinder { cXyz mCyl{}; };
template<class T> struct Ptr {
    T* p;
    operator T*() const { return p; }
    T* operator->() const { return p; }
    T* get() const { return p; }
    void operator=(T* next) { p=next; }
};
static u32 trapId;
struct daObjTrap_c : fopAc_ac_c {
    enum { MODE_MOVE, MODE_CHASE, MODE_VIBRATE, MODE_WAIT, SE_TRAP_HIT, SE_TRAP_MOVE, fpcNm_Obj_Movebox_e=0x2b };
    cXyz mSavedPosition{}, mOrigin{}, mTarget{500,0,0}, mDirection{1,0,0}, mDisplacement{}, mSearchVelocity{100,0,0};
    int mMode{}, mDirectionValid=1, mVibrationTimer{}, mBounceTimer{}, mSavedAngle{}, mWaitTimer{}, mPathPoint{}, mWaitDuration{};
    cXyz shape_angle{}, mBounceOffset{}, scale{1,1,1};
    float mMoveSpeed=50, mPathLength=500, mBounceAmplitude{};
    int heap=1, mPhase{}, mShining{};
    Btk mBtk;
    Cylinder mCyl;
    TrapPath path;
    TrapPath* mpPath=&path;
    J3DModel model;
    Ptr<J3DModel> mpModel{&model};
    dBgW bg;
    Ptr<dBgW> mpBgW{&bg};
    void check_wall(cXyz*), check_block(cXyz*,cXyz*);
    void set_vib_mode(), set_shine(), vibrate(), bound(), set_move_info(), shine_move(), init_mtx(), set_co_pos();
    BOOL _execute(), _delete(), circle_search(), check_arrival(), check_block_target_pos(cXyz*);
    daObjTrap_c() {
        trapId=mBsPcId;
        scene={}; box={}; later=held=false;
        player.current.roomNo=player.old.roomNo=4;
        player.current.pos=player.old.pos={0,0,600};
    }
};
namespace gabi {
template<> u32 load<u32>(u32 a) { CHECK(a==0x1004); return trapId; }
}
cXyz sZero{}, sUp{0,1,0}, sBlockNormal{1,0,0}, sForward{1,0,0};
void minus(cXyz* a,cXyz* out,cXyz* b) { *out=*a-*b; }
void add(cXyz* a,cXyz* b,cXyz* out) { *out={a->x+b->x,a->y+b->y,a->z+b->z}; }
void plus(cXyz* a,cXyz* out,cXyz* b) { add(a,b,out); }
void copy(cXyz* a,cXyz* b) { *a=*b; }
void scaleVector(cXyz* a,cXyz* out,float n) { *out={a->x*n,a->y*n,a->z*n}; }
void trapScaleVector(cXyz* a,cXyz* out,float n) { scaleVector(a,out,n); }
double trapSquareLength(cXyz* v) { return PSVECSquareMag(v); }
double trapSquareRoot(double v) { return std::sqrt(v); }
float trapDot(cXyz* a,cXyz* b) { return a->x*b->x+a->y*b->y+a->z*b->z; }
int trapNormalize(cXyz* a) {
    float d=std::sqrt(PSVECSquareMag(a));
    if (d) scaleVector(a,a,1/d);
    return d!=0;
}
int trapNotEqual(cXyz* a,cXyz* b) { return a->x!=b->x || a->y!=b->y || a->z!=b->z; }
int trapEqual(cXyz* a,cXyz* b) { return !trapNotEqual(a,b); }
cXyz* trapAllocateVector(int) { CHECK(false); }
void trapSubtractVector(cXyz* a,cXyz* b,cXyz* out) { minus(a,out,b); }
void trapTranslate(Mtx34* m,float x,float y,float z) { m->m[0][3]=x; m->m[1][3]=y; m->m[2][3]=z; }
void trapRotateZXY(Mtx34* m,s16 x,s16,s16) { m->m[0][0]=x; }
void trapCalcModel(J3DModel* m) {
    auto& v=m->mBaseTransformMtx.m;
    scene.matrix={v[0][3],v[1][3],v[2][3]};
    ++scene.matrices;
}
void trapCylinderCenter(cXyz* cyl,cXyz* p) { *cyl=*p; }
void trapSetCollision(void*,Cylinder* c) { scene.cylinder=c->mCyl; ++scene.cylinders; }
void trapMoveBackground(dBgW*) { scene.mesh=scene.matrix; ++scene.backgrounds; }
void trapReleaseBackground(int*,dBgW*) {}
void trapDeleteResources(int*,const char*) {}
void trapRotateY(Mtx34* m,s16 angle) {
    const float r=angle*3.14159265f/32768.f;
    m->m[0][0]=std::round(std::cos(r)); m->m[0][2]=std::round(std::sin(r));
}
void trapTransformVector(Mtx34* m,cXyz* a,cXyz* out) {
    float c=m->m[0][0],s=m->m[0][2];
    *out={c*a->x+s*a->z,a->y,c*a->z-s*a->x};
}
void trapRotateVector(Mtx34* m,cXyz* a,cXyz* out) { trapTransformVector(m,a,out); }
void trapPushMatrix() {}
void trapPopMatrix() {}
void trapTranslateMatrix(float x,float y,float z) {
    cXyz p{x,y,z}; trapTransformVector(&sMatrix,&p,&p);
    trapTranslate(&sMatrix,p.x,p.y,p.z);
}
void initializeLine(TrapLineCheck*,int*,int*) {}
void trapSetLine(TrapLineCheck* l,cXyz* a,cXyz* b,daObjTrap_c*) { l->mStart=*a; l->mEnd=*b; }
int trapLineCross(int*,TrapLineCheck* l) {
    const int i=scene.rays++%5;
    CHECK((i<3)==(l==&sWallLine) && l->mActorPid==trapId);
    if (hybridPuzzle::pair() && t60::dt()==.5f)
        CHECK(fork60::surface_rate::physical(0x1000)==scene.valid);
    const auto& a=l->mStart;
    auto& b=l->mEnd;
    CHECK(a.y==75 && b.y==75);
    const float plane=i<3 ? scene.wall[i] : scene.box[i-3];
    if (!plane || (plane-a.x)*(plane-b.x)>0) return 0;
    CHECK(std::abs(a.z)==(i==0?0:i<3?75:153));
    b.x=plane;
    return 1;
}
TrapBlock* trapBackgroundActor(int*,u32) { return &box; }
int trapIsActor(TrapBlock*) { return 1; }
void trapImpactEffect(cXyz* p,cXyz*) { ++scene.effects; scene.effect=*p; }
int trapReverb(s8) { return 0; }
void trapStartSound(u32 id,cXyz*,u32,int) { if (id==daObjTrap_c::SE_TRAP_HIT) ++scene.impacts; else ++scene.moves; }
int trapPlayAnimation(Btk* b) {
    CHECK(t60::dt()==1);
    b->mFrameCtrl.mFrame+=b->mFrameCtrl.mRate;
    return ++scene.shine==11;
}

// Bind the production cLib functions to host vectors and PPC scalar operations.
using gabi::fadds_ppc;
using gabi::fmuls_ppc;
float fsubs_ppc(float a,float b) { return a-b; }
float cLib_sqrtfHD(float x) { return std::sqrt(x); }
struct cLib_vectorWordsHD { u32 x,y,z; };
float zeroValueHD=0,zeroThresholdHD=1.e-6f;
void cXyz_subtractHD(cXyz* a,cXyz* out,cXyz* b) { minus(a,out,b); }
void cXyz_scaleResultHD(cXyz* a,cXyz* out,float s) { scaleVector(a,out,s); }
void copyPositionWordsHD(cXyz* a,cXyz* b) { copy(a,b); }
void PSVECScale(cXyz* a,cXyz* out,float s) { scaleVector(a,out,s); }
void PSVECSubtract(cXyz* a,cXyz* b,cXyz* out) { minus(a,out,b); }
#define trapChasePosition cLib_chasePosXZ
#define trapAddCalcPosition cLib_addCalcPosXZ
#define trapAddCalc cLib_addCalc
