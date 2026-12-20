// Shares the model history, step driver and synthetic guest pages of hybrid_valoo.cpp.
#pragma once
#include "d/d_wind_arrow_t60.h"

namespace wind_test {
struct Boat { struct { cXyz pos; } current; struct { s16 y; } shape_angle; };
struct Matrix { float m[3][4]{}; };
struct J3DModel { cXyz mBaseScale; Matrix mBaseTransformMtx; };
struct mDoMtx_stack_c {
    static inline Matrix stack{};
    static Matrix* get() { return &stack; }
    static void transS(float x,float y,float z) {
        stack = {{{1,0,0,x},{0,1,0,y},{0,0,1,z}}};
    }
    static void YrotM(s16 yaw) {
        if (yaw == 0) return;
        if (yaw != 16384) std::abort();
        stack.m[0][0] = stack.m[2][2] = 0;
        stack.m[0][2] = 1; stack.m[2][0] = -1;
    }
    static void YrotS(s16 yaw) { transS(0,0,0); YrotM(yaw); }
};
static void PSMTXCopy(Matrix* from, Matrix* to) { *to = *from; }
static void PSMTXMultVec(Matrix* m, const cXyz* p, cXyz* v) {
    auto axis = [&](int k) { auto r = m->m[k]; return r[0]*p->x + r[1]*p->y + r[2]*p->z + r[3]; };
    *v = {axis(0),axis(1),axis(2)};
}
static cXyz wind;
static cXyz* dKyw_get_wind_vec() { return &wind; }
static s16 cM_atan2s(float x, float z) { return s16(std::atan2(x,z)*32768/M_PI + .5); }
template<class T> struct Slot {
    T value;
    T* get() { return &value; }
    T* operator->() { return &value; }
};
static Matrix place(Boat* ac) {
    Slot<Matrix> mtx, rotMtx;
    Slot<cXyz> offs;
    J3DModel body;
    struct { J3DModel* mpModel; } mModelInfo{&body};
    cXyz l_offsetPos{0,8,-32}, l_scale{1,1,1};
#include "wind.inc"
    return body.mBaseTransformMtx;
}

static void run(int cap) {
    auto* boat = gabi::at<Boat>(actor+0x7000);
    st32(actor+4,++id);
    st16(actor+0xe,0x16);
    fork::hybrid::current = cap;
    int remainder = 0, sample = 0, steps = 0;
    constexpr u32 block = actor+0x8000;
    double worst = 0;
    for (int frame=1; frame<=12; ++frame) {
        auto& win = fork::hybrid::window;
        win.plan(cap,remainder);
        for (int slot=0; slot<win.count; ++slot) {
            bool close = slot==0, mid = slot==win.middle;
            worldTime = frame-1 + double(win.fraction(slot));
            beginPass(frame,close,mid);
            ++sample;
            if (close || mid) {
                ++steps;
                t60::draw::note_execute(actor);
                boat->current.pos = {float(16*stepTime), mid ? 12.f : 0.f, float(-8*stepTime)};
                boat->shape_angle.y = stepTime >= 4.5 ? 16384 : 0;
                wind = stepTime >= 8.5 ? cXyz{0,0,1} : cXyz{1,0,0};
            }
            if (frame==10) continue; // hidden while still riding
            auto previous = t60::draw::draw_begin(actor);
            Matrix pose = place(boat);
            for (int r=0;r<3;++r)
                for (int c=0;c<4;++c) stf32(block+16*r+4*c,pose.m[r][c]);
            u32 out[12]{};
            bool ok = t60::draw::model(model,joints,block,1,worldTime,out);
            t60::draw::draw_end(previous);
            auto f = [&](int i) { return gabi::f32_from_bits(__builtin_bswap32(out[i])); };
            // Independent display deadline. A quarter turn moves the stern
            // from -Z to -X over a single tick. Wind turns separately.
            double t = frame==1 || frame==11 ? frame : sample*30./cap;
            double turn = std::clamp((t-4)*2.,0.,1.);
            double bob = 24*std::abs(t-std::round(t));
            double err = std::max({std::abs(f(3)-(16*t-32*turn)),std::abs(f(7)-(8+bob)),
                                   std::abs(f(11)-(-8*t-32*(1-turn)))});
            worst = std::max(worst,err);
            // One float ULP at the largest position (192). Rebuilding a
            // quarter-turn quaternion also costs one float ULP at unity.
            hybridCheck("wind-anchor",ok && err <= std::ldexp(1.,-16),
                        "%d Hz frame %d slot %d err %g",cap,frame,slot,err);
            const double eps = std::ldexp(1.,-23);
            bool facing = t>8 && t<8.5 ? f(2)>0 && f(0)>0 :
                std::abs(f(2)-(t<=8))<=eps && std::abs(f(0)-(t>=8.5))<=eps;
            hybridCheck("wind-direction", facing,
                        "%d Hz t=%g x=%g z=%g",cap,t,f(2),f(0));
        }
    }
    fork::hybrid::current = 0;
    hybridCheck("wind-legacy",steps==24 && !t60::draw::converted(actor),"%d Hz steps %d",cap,steps);
    std::printf("Wind arrow %d Hz max anchor error %.9g\n",cap,worst);
}
} // namespace wind_test
