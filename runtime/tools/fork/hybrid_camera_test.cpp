// SPDX-License-Identifier: MPL-2.0
// FORK: standalone, no runtime or guest dependencies.
#include "../../src/fork/hybrid.h"
#include "../../src/fork/hybrid_camera.h"
#include "../../src/fork/camera_delta.h"
#include "../../src/fork/cam_release.h"
#include <cassert>
#include <cstdio>

using namespace fork::hybrid_camera;
static bool near(float a, float b) { return std::abs(a-b) < .001f; }

static void sweep(bool whole, bool host) {
    // Advance the camera on the physical grid. Sampling is dispatched
    // on uneven slots, including a 2:1 split at 90 Hz.
    for (int hz = 60; hz <= 240; ++hz) {
        fork::hybrid::Window w;
        int remainder = 0;
        State s;
        fork::camera_delta::Timebase dt;
        using Clock = fork::camera_delta::Clock;
        Sample stick{View::orbit, {1,0}, {}};
        const float speed = 3.66f; // .915 degrees per 120 Hz display
        const double span = whole ? 1 : .5;
        float previous = float(-span * speed), angle = previous;
        s.record(1, View::orbit, -span, {angle,0}, -span-1);
        for (int frame=0; frame<30; ++frame) {
            w.plan(hz, remainder);
            for (int j=0; j<w.count; ++j) {
                const double world = frame - 1. + w.fraction(j);
                const bool step = !j || (!whole && j == w.middle);
                if (step) {
                    const auto dispatch = Clock::time_point(std::chrono::duration_cast<Clock::duration>(
                        std::chrono::duration<double>((world+1)/30)));
                    dt.sample(dispatch, whole ? 1 : 2, host, true);
                    angle += speed * (dt.elapsed > 0 ? dt.elapsed : float(span));
                    s.record(1, View::orbit, frame + (j ? .5 : 0.), {angle,0}, world);
                }
                float eye[]{-100*std::sin(previous*rad),0,100*std::cos(previous*rad)}, center[3]{};
                const auto live = host && !step ? std::optional{stick} : std::nullopt;
                assert(s.apply(eye,center,stick,live,world,30./hz,1));
                const float current = direction(eye,center).x;
                assert(near(current-previous,speed*30.f/hz));
                assert(near(current,float((world+1-span)*speed)));
                if (!step) {
                    // Release at any display between updates. It may ease
                    // this draw, never retreat or overshoot a stopped turn.
                    assert(s.apply(eye,center,stick,Sample{},world,30./hz,1));
                    const float released = direction(eye,center).x;
                    assert(released > previous && released <= current + .001f && released <= angle + .001f);
                }
                previous = current;
            }
        }
    }
}

int main() {
    // Fixed dt belongs only to real Hybrid steps. Legacy true logic still
    // follows elapsed time and bypassed input still gets no rate override.
    fork::camera_delta::Timebase clock;
    const fork::camera_delta::Clock::time_point start{};
    clock.sample(start,2,true,true);
    clock.sample(start + std::chrono::milliseconds(10),2,true,true);
    assert(near(clock.elapsed,.5f));
    clock.sample(start + std::chrono::milliseconds(20),2,true);
    assert(near(clock.elapsed,.3f));
    clock.sample(start + std::chrono::milliseconds(30),4,true);
    assert(near(clock.elapsed,.3f));
    clock.sample(start + std::chrono::milliseconds(40),2,false,true);
    assert(clock.elapsed == 0);
    for (bool whole : {false,true})
        for (bool host : {false,true}) sweep(whole, host);
    for (View view : {View::orbit, View::aim}) {
        State s;
        s.record(1, view, 1, {0,0}, .125);
        assert(!s.ready);
        s.record(1, view, 1.5, {4,2}, .625);
        s.record(1, view, 1.5, {7,9}, .75);
        assert(s.ready && s.last.x == 4);
        Sample real{view, {.8f,-.5f}, {}}, held = real;
        for (int pass = 0; pass <= 3; ++pass) {
            float eye[]{1,2,103}, center[]{1,2,3};
            assert(s.apply(eye,center,real,held,.625+pass*.125,.125,1));
            Pair a = direction(eye,center);
            assert(near(a.x,1.f+pass) && near(a.y,.5f+.5f*pass));
            assert(near(std::hypot(eye[0]-center[0],eye[1]-center[1],eye[2]-center[2]),100));
            if (view == View::orbit) assert(center[0]==1 && center[1]==2 && center[2]==3);
            else assert(eye[0]==1 && eye[1]==2 && eye[2]==103);
        }
        // Release on the last 240 Hz display and land at the real endpoint.
        float e[]{0,0,100}, c[3]{};
        assert(s.apply(e,c,real,std::nullopt,1,.125,1));
        assert(near(direction(e,c).x,4));
        assert(s.apply(e,c,real,Sample{},1,.125,1));
        assert(direction(e,c).x > 3 && direction(e,c).x <= 4);
        assert(s.apply(e,c,real,Sample{},1.1,.125,1) && near(direction(e,c).x,4));
        s.record(1, view, 2, {4,2}, 1.125);
        assert(s.apply(e,c,{},{},1.125,.125,1) && near(direction(e,c).x,4));
        assert(s.move.x == 0 && s.move.y == 0);
        s.record(1, view, 2.5, {80,2}, 1.625);
        assert(!s.ready);
        s.record(2, view, 3, {81,2}, 2.125);
        assert(!s.ready);
        s.record(2, view, 5, {179,2}, 4.125);
        assert(!s.ready);
        s.record(2, view, 5.5, {-179,2}, 4.625);
        assert(s.ready && near(s.move.x,2));
        // Negative fraction on an early reversal belongs to the older
        // segment, including across yaw wrap. Never replay the new slope.
        s.record(2, view, 6, {176,6}, 4.9);
        e[2] = c[2] - 100;
        assert(s.apply(e,c,real,{},4.9,.25,1));
        assert(near(direction(e,c).x,-179.4f) && near(direction(e,c).y,2));
        // Unequal time spans, equal angular velocity.
        s.record(2, view, 6.25, {175,5}, 5.3);
        s.record(2, view, 7, {172,2}, 6.1);
        assert(s.apply(e,c,real,{},6.1,.25,1));
        assert(near(direction(e,c).x,173.6f) && near(direction(e,c).y,3.6f));
        s.record(2, View::none, 7.5, {172,2}, 6.625);
        assert(!s.ready);
    }
    assert(near(axis(4,1,0,0,.5f),-1));
    assert(near(axis(4,1,-1,0,.5f),-1));
    assert(near(axis(4,1,.5f,0,.5f),-.5f));
    for (int i=0; i<10; ++i) { // same integrated sample, always the same preview
        assert(near(axis(4,0,0,1,.5f),-.5f));
        assert(near(axis(4,0,0,100,.5f),0));
        assert(near(axis(0,0,0,100,.5f),0));
    }
    State orbit;
    orbit.record(7,View::orbit,2,{1,0},1.25);
    assert(orbit.bridge(7,2.5,true,true));
    assert(!orbit.bridge(8,2.5,true,true) && !orbit.bridge(7,3,true,true));
    assert(!orbit.bridge(7,2.5,false,true) && !orbit.bridge(7,2.5,true,false));
    orbit.record(7,View::aim,2.5,{2,0},1.75);
    assert(!orbit.bridge(7,3,true,true));
    fork::cam_release::State tail;
    assert(fork::cam_release::display(tail,true,1,.25)==1);
    for (int i=-1; i<=8; ++i) {
        const double world = 1 + .25*i;
        const double tn = 1.5 + .5*((i+1)/2);
        const float weight = fork::cam_release::display(tail,false,tn,world);
        assert(near(weight,1.f-.125f*std::max(i,0)));
        assert(weight==fork::cam_release::display(tail,false,tn,world));
    }
    assert(!tail.tail && tail.w==0);
    assert(fork::cam_release::step(tail,true,1,.25,2)==1);
    assert(fork::cam_release::step(tail,false,1.5,.75,2)==1);
    for (int i=0;i<4;i++) fork::cam_release::step(tail,false,2+.5*i,1.25+.5*i,2);
    assert(!tail.tail && tail.w==0);
    std::puts("hybrid camera: 181 caps, 30/60 Hz, host/no host, reversal, release and pivots OK");
}
