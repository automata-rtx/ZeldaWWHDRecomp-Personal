// Player cannon in the bomb actor fixture. The flight controller, timer,
// water branch, attack registration and execute order come from d_a_bomb.
struct { unsigned mValue=30; } l_counter;
struct { unsigned mGuard=1; cXyz mOffset; } l_fuseOffset;
struct BombVectorWords { unsigned words[3]; };
void bomb_PSVECScale(cXyz* a,cXyz* b,float k){b->set(a->x*k,a->y*k,a->z*k);}
float bomb_PSVECSquareMag(const cXyz* v){return v->x*v->x+v->y*v->y+v->z*v->z;}
void bomb_dCcD_GObjInf_ClrCoHit(Sphere* s){s->co=false;}
int bomb_dComIfGp_getReverb(int){return 0;}
void mDoAud_seStart(...);
void bomb_fopKyM_createWpillar(...){}
void bomb_fopAcM_delete(daBomb_c*){++removed;}
void bomb_dCcD_GStts_Move(unsigned){}
#define PSMTXMultVec(...) ((void)0)
#include "cannon.inc"
#undef PSMTXMultVec

static void checkCannonImpacts(){
    for(bool late:{false,true}) for(int age:{1,2,3,4}) for(bool water:{false,true}){
        daBomb_c b;
        b.procWait_init(); b.mType=2; b.current.pos.y=80; b.speedF=110;
        b.mSph.mObjCo.mSPrm=b.mSph.mObjTg.mSPrm=1;
        step(late);
        b.mMassCounter=l_counter.mValue-1;
        bomb_t60::launch(&b);
        blastHits=blastMass=flightMasses=removed=0;
        int expectedMass=0;
        assert(b.execute() && !b.mFireEffectSet && !blastHits);
        for(int i=1;i<=age;++i){
            step(late != bool(i&1));
            if(!closing) ++l_counter.mValue;
            if(i==age){
                b.submerged=water;
                b.walls=!water;
            } else if(closing) ++expectedMass;
            assert(b.execute() && dt==.5f);
            assert(flightMasses==expectedMass);
            if(i!=age) assert(!blastHits && !blastMass && !removed);
        }
        hybridCheck("cannon-impact",blastHits==1 && blastMass==1 &&
                    b.mExplodeCcSet && b.mExplodeFrame==1,
                    "launch=%d age=%d water=%d hits=%d mass=%d",late,age,water,blastHits,blastMass);
        assert(b.mSph.center.z==b.current.pos.z && removed==int(water));
        if(!water){
            for(int i=1;i<=5;++i){
                step(!closing);
                if(!closing) ++l_counter.mValue;
                assert(b.execute() && dt==.5f);
                hybridCheck("cannon-impact",blastHits==1+i/2 && blastMass==blastHits &&
                    b.mExplodeCcTimer==2-i/2,
                    "launch=%d age=%d after=%d hits=%d mass=%d",late,age,i,blastHits,blastMass);
            }
        } else {
            b.makeWaterEffect();
            hybridCheck("cannon-impact",blastHits==1 && blastMass==1,
                        "water retry launch=%d age=%d hits=%d",late,age,blastHits);
        }
        bomb_t60::forgetShot(&b);
    }
}
