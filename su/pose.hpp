#pragma once
#include "style.hpp"
#include "supack.hpp"
// Radians and seconds. Unspecified blend weights are 0..1.
struct Joints {
    struct Segment {float ax,ay,bx,by;};
    int count=0;
    Segment lines[32];
};
struct Pose {
    double time=0, yaw=0; // 0 toward viewer, +pi/2 screen right
    double headYaw=0, pitch=0, roll=0; // relative radians, +pitch nose up, +roll clockwise
    double phase=0, walk=0, run=0; // radians; gait amplitude, running mix
    double breath=0, bob=0, tail=0, ear=0; // -1..1 signed waves
    double blink=0, sit=0, stretch=0, lie=0, sleep=0; // blink=1 closed, sleep additive to lie
    double left=0, right=0, drag=0, wheel=0, dizzy=0, brake=0, pounce=0;
    // Idle gestures are separate from button contacts. side keeps the
    // raised paw and the tail on the near side until the pose releases.
    double side=-1, curious=0, greet=0, wave=0, rock=0, nest=0;
    double cape=0, hat=0; // cape lift 0..1, hat lag -1..1
    double turn=0,hop=0;
    double hiss=0,jaw=0;
    // Tongue extension, ear fold, cursor approach and the bite-to-lick change of reach.
    double lick=0,remorse=0,contact=0,lickReach=0;
    double cheek=0,rub=0,noseTouch=0,holding=0,clasp=0,squeeze=0,plantL=0,plantR=0;
    // Bank about the spine. A negative input requests the self-playing demo.
    // Signed shoulder pressure while rolling over. Independent of the tail and gaze.
    double rollFold=0;
    double bank=0,tuck=0,kick=0,petInput=-1;
    bool snowcap=false;
    FoxStyle style{};
    PackPtr pack;
    Joints* debug=nullptr;
    float visualScale=1;
    float projectionSpan(int side)const{return (side<=48?3.31f:3.18f)/visualScale;}
};
