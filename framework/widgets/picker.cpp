#include "../headers/widgets.hpp"

namespace euphoria {
namespace {
void Checker(const Canvas& c,Box b,float cell,float r){
    c.Fill(b,rgb(205,205,205),r);
    const int columns=static_cast<int>(std::ceil(b.w/cell)),rows=static_cast<int>(std::ceil(b.h/cell));
    for(int j=0;j<rows;j++)for(int i=j%2?0:1;i<columns;i+=2){
        const float x=b.x+i*cell,y=b.y+j*cell;
        const float u=std::min(b.Right(),x+cell),v=std::min(b.Bottom(),y+cell);
        // the rounded ends stay clean
        if((x<b.x+r*.6f||u>b.Right()-r*.6f)&&(j==0||j==rows-1))continue;
        c.Fill({x,y,u-x,v-y},rgb(128,128,128));
    }
}
void Grip(const Canvas& c,float t,Box b){
    const Box g{b.x+t*(b.w-4),b.y+b.h/2-6.2f,4,12.4f};
    c.Frame(g.Grow(.6f),rgb(0,0,0,120),1.6f,.8f);
    c.Frame(g,white,1.2f,1.1f);
}
ImU32 Hue(float h){
    Color c{0,0,0,1};
    ImGui::ColorConvertHSVtoRGB(h,1,1,c.x,c.y,c.z);
    return pack(c);
}
}
void Canvas::Picker(ImGuiID id,const char* title,Color& color)const{
    if(!run->Find(id))return;
    Popup(id,175,icon::palette,title,[id,&color](Rows& rows){
        auto& c=rows.c;
        auto* run=c.run;
        auto& pick=run->picks[id];
        const Box field{6.6f,28.6f,158.9f,103},hue{6.6f,140.3f,158.9f,8.7f},alphas{6.6f,156.6f,158.9f,9.1f},pair{6.6f,174.4f,158.9f,19.4f};
        const Box shown[]{field,hue,alphas},areas[]{field,{hue.x,hue.y-2,hue.w,hue.h+4},{alphas.x,alphas.y-2,alphas.w,alphas.h+4}};
        const char* names[]{"field","hue","alpha"};
        for(int i=0;i<3;i++){
            const auto part=c.Id(names[i]);
            if(c.Click(areas[i]))run->active=part;
            const bool held=run->active==part;
            if(held||(!run->active&&c.Hot(areas[i])))c.Focus(shown[i],-.4f);
            if(!held)continue;
            const auto m=c.Mouse();
            const float bar=unit((m.x-field.x-2)/(field.w-4));      // the grip stays inside the bar
            if(i==0){pick.s=unit((m.x-field.x)/field.w);pick.v=1-unit((m.y-field.y)/field.h);}
            else if(i==1)pick.h=std::min(bar,.9999f);
            else color.w=bar;
            ImGui::ColorConvertHSVtoRGB(pick.h,pick.s,pick.v,color.x,color.y,color.z);
        }
        const float goals[]{pick.h,pick.s,pick.v,color.w};
        for(int i=0;i<4;i++)pick.shown[i]=approach(pick.shown[i],goals[i],motion::picker);
        const auto [h,s,v,a]=pick.shown;
        Color now{0,0,0,a};
        ImGui::ColorConvertHSVtoRGB(h,s,v,now.x,now.y,now.z);
        c.Gradient(field,white,Hue(h),false,3.5f);
        c.Gradient(field,rgb(0,0,0,0),rgb(0,0,0),true,3.5f);
        const float x=field.x+s*field.w,y=field.y+(1-v)*field.h;
        c.Ring(x,y,4,rgb(0,0,0,110),.8f);
        c.Ring(x,y,3.1f,white,1.1f);
        for(int i=0;i<6;i++)
            c.Gradient({hue.x+hue.w*i/6,hue.y,hue.w/6,hue.h},Hue(i/6.f),Hue((i+1)/6.f),false,i==0||i==5?3.5f:0.f,
                i==0?ImDrawFlags_RoundCornersLeft:i==5?ImDrawFlags_RoundCornersRight:ImDrawFlags_RoundCornersNone);
        Grip(c,h,hue);
        Checker(c,alphas,4.55f,3.5f);
        const ImU32 solid=pack(now)|0xff000000u;
        c.Gradient(alphas,solid&0xffffff,solid,false,3.5f);
        Grip(c,a,alphas);
        for(int i=0;i<2;i++){
            const Color value=i?pick.old:now;
            const Box half{pair.x+pair.w/2*i,pair.y,pair.w/2,pair.h};
            if(value.w<.995f)Checker(c,half,4.85f,0);
            c.Fill(half,pack(value),3.5f,i?ImDrawFlags_RoundCornersRight:ImDrawFlags_RoundCornersLeft);
            // a click on the second half brings the first colour back
            if(i&&c.Hot(half))c.Focus(half);
            if(i&&c.Click(half)){
                color=pick.old;
                ImGui::ColorConvertRGBtoHSV(color.x,color.y,color.z,pick.h,pick.s,pick.v);
            }
        }
        rows.y=195.5f;
    },16);
}
}
