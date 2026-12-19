#include "../headers/widgets.hpp"

namespace euphoria {
// Free: an 18 px square that hangs on the pointer and turns by 90 degrees per second. On an element: the corners glide
// to its outline at half that pace while the angle runs back to zero, so the marks open up in a swing.
void Target::Update(ImVec2 mouse,float z){
    const float dt=ImGui::GetIO().DeltaTime;
    const ImVec2 middle=found?goalCenter:mouse,size=found?goalHalf:ImVec2{9*z,9*z};
    if(!placed){center=middle;half=size;placed=true;}
    const float k=std::exp(-motion::bracket*dt),pull=found?k:std::exp(-motion::follow*dt);
    center={middle.x+(center.x-middle.x)*pull,middle.y+(center.y-middle.y)*pull};
    half={size.x+(half.x-size.x)*k,size.y+(half.y-size.y)*k};
    if(found){
        angle=std::remainder(angle,IM_PI/2)*std::exp(-motion::settle*dt);
        if(std::abs(angle)<1e-3f)angle=0;
    }else angle=std::fmod(angle+motion::spin*dt,2*IM_PI);
}
void Target::Draw(ImDrawList* dl,float z,float opacity)const{
    const ImU32 color=alpha(rgb(250,124,116),opacity);
    const float s=std::sin(angle),c=std::cos(angle),arm=std::min(5.f*z,std::min(half.x,half.y)),r=1.8f*z,h=.75f*z;
    auto turn=[&](float x,float y){return ImVec2{center.x+x*c-y*s,center.y+x*s+y*c};};
    for(int i=0;i<4;i++){
        const float sx=i==0||i==3?-1.f:1.f,sy=i<2?-1.f:1.f;
        const float x=sx*(half.x-h),y=sy*(half.y-h);
        dl->PathLineTo(turn(x,y-sy*arm));
        dl->PathLineTo(turn(x,y-sy*r));
        dl->PathBezierQuadraticCurveTo(turn(x,y),turn(x-sx*r,y),4);
        dl->PathLineTo(turn(x-sx*arm,y));
        dl->PathStroke(color,0,1.5f*z);
    }
}
}
