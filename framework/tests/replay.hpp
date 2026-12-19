#pragma once
#include "../headers/menu.hpp"
// The inputs of the reference video. The recorded program ran at about 180 frames per second, so every video frame
// is played in three steps and the pointer moves evenly between two frames. Step 3*n shows video frame n.
namespace euphoria::tests {
struct Sample { float x,y; };
constexpr Sample path[]{
#include "trajectory.inc"
};
struct Event { int start,end,button; float wheel; };   // down from start to end-1, button -1 turns the wheel
constexpr Event events[]{
#include "inputs.inc"
};
constexpr int frames=7314,steps=3*(frames-1)+1,shown=56;   // the video shows no pointer before frame 56
static_assert(std::size(path)==frames);
inline void Input(Menu& menu,int step){
    auto& io=ImGui::GetIO();
    io.DisplaySize={1920,1080};
    io.DeltaTime=1.f/180;
    io.ClearEventsQueue();
    io.ConfigInputTrickleEventQueue=false;
    const int frame=(step+2)/3,before=frame?frame-1:0;
    const float part=float(step-3*before)/3;
    menu.state.fps=175;
    menu.state.frame=5.7f;
    menu.state.clock=1796579656+(frame+19)/60;         // 06.12.2026 17:54:16
    if(frame<shown)io.AddMousePosEvent(-FLT_MAX,-FLT_MAX);
    // ImGui cuts off the fraction, half a pixel more makes that a rounding
    else io.AddMousePosEvent(path[before].x+(path[frame].x-path[before].x)*part+.5f,path[before].y+(path[frame].y-path[before].y)*part+.5f);
    bool down[5]{};
    for(const auto& e:events)if(step>=e.start&&step<e.end){
        if(e.button<0)io.AddMouseWheelEvent(0,e.wheel/Menu::notch);
        else down[e.button]=true;
    }
    for(int i=0;i<5;i++)io.AddMouseButtonEvent(i,down[i]);
}
}
