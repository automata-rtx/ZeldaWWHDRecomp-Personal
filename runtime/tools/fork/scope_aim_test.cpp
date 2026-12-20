// SPDX-License-Identifier: MPL-2.0
#include "fork/scope_aim.h"
#include "fork/hybrid_camera.h"
#include "fork/gyro_aim.h"
#include <cassert>
#include <cstdio>

using namespace fork::scope;
namespace hc = fork::hybrid_camera;

// Same 1/64 degree turn over one second, then reverse without a dead frame.
// Each step is much smaller than an integer camera angle. Exercise the actual
// camera pitch time correction and feed back the rounded heading as Link does.
static void pan(int hz, float sign) {
    Input sensor;
    Turn turn;
    int16_t base = sign > 0 ? 32767 : -32768;
    const double start = base;
    const float dt = 30.f/hz;
    float share = 0;
    for (int i=1; i<=2*hz; ++i) {
        const float rate = (i <= hz ? sign : -sign) / (64*hz);
        float x, y;
        sensor.take(i, -rate/30, rate/30, x, y);
        motion::gyro_step_input(x, y, dt, true);
        share += y*dt;
        const Pose p = turn.advance(1, base, -x, share);
        const double expected = sign * std::min(i, 2*hz-i) / (64.*hz) * 65536./360;
        // Half a micro-unit in yaw, plus float accumulation in pitch (at
        // most 240 additions of ~0.00013 degrees, each rounded to float).
        assert(std::abs(std::remainder(p.u-start-expected,65536.)) < .000001);
        assert(std::abs(p.v+expected) < .00005);
        base = Pose::quantize(p.u);
        sensor.take(i, -rate/30, rate/30, x, y);
        assert(x == 0 && y == 0);
    }
    assert(base == start);
    // Control: vanilla truncation would discard every one of these turns.
    assert(int(65536./(360*64*hz)) == 0);
}

int main() {
    for (int hz : {30,60,90,120}) for (float sign : {-1.f,1.f}) pan(hz,sign);
    Turn t;
    constexpr float q = 360.f/65536/4;
    assert(t.advance(1,0,q,0).u == .25);
    assert(t.advance(2,0,q,0).u == .25); // new style
    assert(t.advance(2,10,q,0).u == 10.25); // changed facing
    assert(t.advance(2,10,0,0).u == 10.25); // no snap at rest
    for (double magnification : {1.,2.,4.,8.,13.}) {
        double fovy = 360/std::acos(-1.) * std::atan(std::tan(std::acos(-1.)/12) / magnification);
        assert(std::abs(gain(1,.7f,float(fovy),30)*magnification - 1) < 2e-7);
    }
    assert(gain(1,.4f,0,30) == .4f && gain(1,.4f,30,NAN) == .4f);
    assert(gain(1,.4f,40,30) == 1);

    // Far out at sea, a quarter-unit pan is lost when forming the eye at
    // radius 100. The draw-only view must retain both 120 Hz half steps.
    float center[]{319365,0,319365}, eye[3];
    Pose{.25,0}.eye(100,center,eye);
    assert(eye[0]==center[0]);
    hc::Observation o;
    o.sample.view = hc::View::aim;
    o.precision = true;
    o.epoch = 4; o.tick = 100; o.body = 123;
    hc::scopes[0] = o;
    hc::observed.body = 456;
    assert(hc::forCamera(4,100,123).precision);
    assert(!hc::forCamera(4,100,456).precision);
    assert(!hc::forCamera(4,101,123).precision);
    assert(!hc::forCamera(5,100,123).precision);
    for (int i=0;i<3;++i) o.scopeEye[i]=eye[i], o.scopeCenter[i]=center[i];
    assert(o.scopeView(eye,center,11,11) && o.scopeView(eye,center,0,11));
    assert(!o.scopeView(eye,center,0,7) && !o.scopeView(eye,center,14,11));
    ++eye[1];
    assert(!o.scopeView(eye,center,11,11)); // water or wall correction
    --eye[1];
    hc::State visual;
    visual.record(1,hc::View::aim,1,{},.25);
    visual.record(1,hc::View::aim,1.5,{-q,0},.75);
    for (int i=1; i<=2; ++i) {
        float at[]{center[0],0,center[2]};
        assert(visual.apply(eye,at,o.sample,std::nullopt,.5+.25*i,.25,1,true));
        // One position ULP (1/32) over a 32768 unit ray is 0.000055 degrees.
        assert(std::abs(hc::direction(eye,at).x + q*i/2) < .000056f);
        assert(eye[0]==center[0] && eye[2]==center[2]+100);
    }
    puts("Scope gyro rates, reversal, zoom, HUD, collision and distant draw PASS");
}
