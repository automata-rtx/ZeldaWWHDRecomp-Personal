// Exercise the actual held player producer with a fixed shield transform
// and a movable obstruction. No native player execute occurs in this step.
struct TestLightCyl {
    struct { unsigned mSPrm; } mObjAt{},mObjTg{9},mObjCo{};
    struct { float mRadius=30; } mCyl;
    struct { cXyz mRVec; } mGObjTg{};
    bool hit=false;
    bool ChkTgHit(){return hit;}
};
struct TestRay { cXyz start,end; struct { cXyz mVec; } mGObjAt; };
struct TestLine {
    struct { cXyz mEnd; } mLin;
    void Set(cXyz*,cXyz* end,void*){mLin.mEnd=*end;}
};
struct daPy_lk_c : fopAc_ac_c {
    TestLightCyl mLightCyl;
    TestRay mFanLightCps;
    TestLine mMirLightLinChk;
    J3DModel* mpEquippedShieldModel;
};
template<> daPy_lk_c* gabi::at<daPy_lk_c>(u32) {
    return static_cast<daPy_lk_c*>(game.play.mpPlayerPtr[0].get());
}
static struct Wall {
    int queries=0;
    float x=20;
    bool LineCross(TestLine* line) {
        ++queries;
        if(line->mLin.mEnd.x<=x)return false;
        line->mLin.mEnd.x=x;
        return true;
    }
} wall;
auto* dComIfG_Bgsp(){return &wall;}
int dComIfGp_ea(){return 0;}
int equip=0x3c;
int dComIfGs_getSelectEquip(int){return equip;}
auto& LinkItem(daPy_lk_c* a){return *a;}
auto& LinkCollision(daPy_lk_c* a){return *a;}
void LinkCollision_setCollider(TestLightCyl* c){CHECK(!(c->mObjTg.mSPrm&1));}
void LinkCollision_setStartEnd(TestRay* ray,cXyz* s,cXyz* e){ray->start=*s;ray->end=*e;}
namespace LinkItemApi {bool checkLight(int,cXyz* p){return game.play.mDetect.chk_light(p);}}
cXyz l_ms_light_local_vec{100,0,0},l_ms_light_local_start{2,0,0};
void PSMTXMultVecSR(cXyz*,cXyz* p,cXyz* v){*v=*p;}
using daObjMmrr::PSVECDotProduct;
void cXyz_pl(cXyz* p,cXyz* v,cXyz* q){v->set(p->x+q->x,p->y+q->y,p->z+q->z);}
void cXyz_mi(cXyz* p,cXyz* v,cXyz* q){v->set(p->x-q->x,p->y-q->y,p->z-q->z);}
#include "held.inc"
void heldChecks() {
    daPy_lk_c link{};
    link.mProfName=0xa8;
    heldId=link.mBsPcId;
    J3DModel shield{{1,0,0}};
    link.mpEquippedShieldModel=&shield;
    game.play.mpPlayerPtr[0].p=&link;
    tag={};wall={};
    for(int n=0;n<6;++n) {
        if(n==2) fork60::beam::mark(gabi::ea(&link.mLightCyl)+9,heldId);
        sample(0);
        tag.mEnabled=n==0 || n==4;
        link.mLightCyl.hit=n==2 || n==3;
        link.mLightCyl.mGObjTg.mRVec.x=-1; // n=3 has a stale front hit
        equip=n==4?0:0x3c;
        wall.x=20-n;
        fork60::beam::receiver();
        fork60::beam::receiver();
        float normal[3]{};
        wwhd_fork_link_light(gabi::ea(&link),normal);
        CHECK(link.mLightCyl.mObjTg.mSPrm==9);
        CHECK(fork60::beam::published(gabi::ea(&link),heldId,false)==(n==0||n==2));
        if (n==0||n==2) {
            CHECK(link.mFanLightCps.end.x==wall.x);
            CHECK(link.mFanLightCps.mGObjAt.mVec.x==wall.x-3);
        }
        sample(1);
        fork60::beam::receiver();
    }
    CHECK(wall.queries==2);
    game.play.mpPlayerPtr[0].p=nullptr;
    heldId=0;
}
