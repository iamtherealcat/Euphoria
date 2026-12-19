#include "../headers/widgets.hpp"

namespace euphoria {
float approach(float value,float goal,float rate){
    const float next=goal+(value-goal)*std::exp(-rate*ImGui::GetIO().DeltaTime);
    return std::abs(next-goal)<1e-4f?goal:next;
}
ImU32 alpha(ImU32 color,float amount){return (color&0xffffff)|(static_cast<ImU32>(float(color>>24)*unit(amount)+.5f)<<24);}
ImU32 mix(ImU32 a,ImU32 b,float t){
    ImU32 result=0;
    t=unit(t);
    for(int shift=0;shift<32;shift+=8){
        const float l=float((a>>shift)&255),r=float((b>>shift)&255);
        result|=static_cast<ImU32>(l+(r-l)*t+.5f)<<shift;
    }
    return result;
}

bool Canvas::Hot(Box b)const{
    const auto p=ImGui::GetIO().MousePos;
    if(!live||run->panel>=0||!clip.Contains(p)||!b.Has(Local(p)))return false;
    for(const auto& layer:run->layers)
        if(layer.open&&layer.depth>depth)return false;      // an open popup blocks everything below it
    return true;
}
bool Canvas::Pressed()const{return !run->swallow&&ImGui::IsMouseClicked(0);}
bool Canvas::Click(Box b)const{
    if(!Pressed()||run->active||run->carried>=0||!Hot(b))return false;
    return run->taken=true;
}
void Canvas::Focus(Box b,float inset)const{
    auto& t=run->target;
    t.found=true;
    t.goalCenter=P(b.x+b.w/2,b.y+b.h/2);
    t.goalHalf={(b.w/2-inset)*z,(b.h/2-inset)*z};
}
float Canvas::Ease(ImGuiID id,float goal,float rate)const{
    auto* value=run->store.GetFloatRef(id,goal);
    return *value=approach(*value,goal,rate);
}
void Canvas::Clip(Box b){
    const ImVec2 a=P(b.x,b.y),e=P(b.Right(),b.Bottom());
    clip.ClipWith({a,e});
    dl->PushClipRect(a,e,true);
}
void Canvas::Pop(){dl->PopClipRect();}

void Canvas::Fill(Box b,ImU32 color,float r,ImDrawFlags corners)const{
    if(b.w>0&&b.h>0)dl->AddRectFilled(P(b.x,b.y),P(b.Right(),b.Bottom()),C(color),r*z,corners);
}
void Canvas::Frame(Box b,ImU32 color,float r,float width,ImDrawFlags corners)const{
    // the line runs inside the box
    const float h=width/2;
    if(b.w>width&&b.h>width)dl->AddRect(P(b.x+h,b.y+h),P(b.Right()-h,b.Bottom()-h),C(color),std::max(0.f,r-h)*z,corners,width*z);
}
void Canvas::Gradient(Box b,ImU32 from,ImU32 to,bool down,float r,ImDrawFlags corners)const{
    // A straight gradient is exact on the outline alone, so the rounded shape only needs new vertex colours.
    const int first=dl->VtxBuffer.Size;
    dl->AddRectFilled(P(b.x,b.y),P(b.Right(),b.Bottom()),C(white),r*z,corners);
    for(int i=first;i<dl->VtxBuffer.Size;i++){
        auto& v=dl->VtxBuffer[i];
        const auto p=Local(v.pos);
        v.col=alpha(mix(from,to,down?(p.y-b.y)/b.h:(p.x-b.x)/b.w),float(v.col>>24)/255);
    }
}
void Canvas::Line(float x,float y,float u,float v,ImU32 color,float width)const{dl->AddLine(P(x,y),P(u,v),C(color),width*z);}
void Canvas::Disc(float x,float y,float r,ImU32 color)const{dl->AddCircleFilled(P(x,y),r*z,C(color),32);}
void Canvas::Ring(float x,float y,float r,ImU32 color,float width)const{dl->AddCircle(P(x,y),r*z,C(color),32,width*z);}
void Canvas::Corners(Box b,float arm,float width,ImU32 color,float r)const{
    const ImU32 c=C(color);
    const ImVec2 p[4]{{b.x,b.y},{b.Right(),b.y},{b.Right(),b.Bottom()},{b.x,b.Bottom()}};
    const ImVec2 d[4]{{1,1},{-1,1},{-1,-1},{1,-1}};
    for(int i=0;i<4;i++){
        const bool odd=i&1;
        const ImVec2 along=odd?ImVec2{d[i].x,0}:ImVec2{0,d[i].y},then=odd?ImVec2{0,d[i].y}:ImVec2{d[i].x,0};
        dl->PathLineTo(P(p[i].x+along.x*arm,p[i].y+along.y*arm));
        const ImVec2 a{p[i].x+along.x*r,p[i].y+along.y*r},e{p[i].x+then.x*r,p[i].y+then.y*r};
        dl->PathLineTo(P(a.x,a.y));
        dl->PathBezierQuadraticCurveTo(P(p[i].x,p[i].y),P(e.x,e.y),4);
        dl->PathLineTo(P(p[i].x+then.x*arm,p[i].y+then.y*arm));
        dl->PathStroke(c,0,width*z);
    }
}
void Canvas::Glass(Box b,float r,ImU32 tint,ImDrawFlags corners)const{
    const ImVec2 a=P(b.x,b.y),e=P(b.Right(),b.Bottom()),size=ImGui::GetIO().DisplaySize;
    if(menu->assets.glass&&size.x>0&&size.y>0)
        dl->AddImageRounded(menu->assets.glass,a,e,{a.x/size.x,a.y/size.y},{e.x/size.x,e.y/size.y},C(white),r*z,corners);
    else dl->AddRectFilled(a,e,C(rgb(58,58,60)),r*z,corners);
    dl->AddRectFilled(a,e,C(tint),r*z,corners);
}
void Canvas::Glow(Box b,float r,ImU32 color,bool centered)const{
    // A mesh because both falloffs are smooth curves; the first rows follow the rounded corner.
    constexpr int nx=20,ny=12;
    const auto uv=ImGui::GetFontTexUvWhitePixel();
    float rows[ny+1];
    for(int j=0;j<=ny;j++)rows[j]=j<4?r*(1-std::cos(IM_PI/2*float(j)/4)):r+(b.h-r)*float(j-4)/(ny-4);
    dl->PrimReserve(nx*ny*6,(nx+1)*(ny+1));
    const auto first=static_cast<ImDrawIdx>(dl->_VtxCurrentIdx);
    const float strength=float(color>>24);
    for(int j=0;j<=ny;j++){
        const float fall=1-unit(rows[j]/b.h),v=fall*fall*(3-2*fall);
        const float inset=rows[j]<r?r-std::sqrt(std::max(0.f,r*r-(r-rows[j])*(r-rows[j]))):0;
        for(int i=0;i<=nx;i++){
            const float t=float(i)/nx,x=centered?lerp(b.x+inset,b.Right()-inset,t):lerp(b.x+inset,b.Right(),t);
            const float side=centered?1-std::abs((x-b.x)/b.w*2-1):1-unit((x-b.x)/b.w);
            const float u=side*side*(3-2*side);
            dl->PrimWriteVtx(P(x,b.y+rows[j]),uv,C((color&0xffffff)|(static_cast<ImU32>(strength*u*v+.5f)<<24)));
        }
    }
    for(int j=0;j<ny;j++)for(int i=0;i<nx;i++){
        const auto a=static_cast<ImDrawIdx>(first+j*(nx+1)+i),e=static_cast<ImDrawIdx>(a+nx+1);
        for(auto n:{a,ImDrawIdx(a+1),ImDrawIdx(e+1),a,ImDrawIdx(e+1),e})dl->PrimWriteIdx(n);
    }
}
void Canvas::Veil(Box b,bool top,ImU32 tint)const{
    // Fades content by painting the panel material back over it. Glass and tint need their own share so that
    // the result equals (1-a)*content + a*panel at every height.
    constexpr int steps=8;
    const float t=float(tint>>24)/255;
    const ImVec2 size=ImGui::GetIO().DisplaySize;
    for(int pass=0;pass<2;pass++){
        const bool image=pass==0;
        const auto texture=image&&menu->assets.glass?menu->assets.glass:ImGui::GetIO().Fonts->TexID;
        dl->PushTextureID(texture);
        dl->PrimReserve(steps*6,(steps+1)*2);
        const auto first=static_cast<ImDrawIdx>(dl->_VtxCurrentIdx);
        for(int i=0;i<=steps;i++){
            const float k=float(i)/steps,a=top?1-k:k;
            const float share=image?a*(1-t)/std::max(1e-3f,1-a*t):a*t;
            const ImU32 color=image?(menu->assets.glass?white:rgb(58,58,60)):tint|0xff000000u;
            for(float x:{b.x,b.Right()}){
                const ImVec2 p=P(x,b.y+b.h*k);
                const ImVec2 uv=image&&menu->assets.glass?ImVec2{p.x/size.x,p.y/size.y}:ImGui::GetFontTexUvWhitePixel();
                dl->PrimWriteVtx(p,uv,alpha(C(color),share));
            }
        }
        for(int i=0;i<steps;i++){
            const auto a=static_cast<ImDrawIdx>(first+i*2);
            for(auto n:{a,ImDrawIdx(a+1),ImDrawIdx(a+3),a,ImDrawIdx(a+3),ImDrawIdx(a+2)})dl->PrimWriteIdx(n);
        }
        dl->PopTextureID();
    }
}
void Canvas::Shade(float x,float y,float r,float spread,float strength)const{
    for(int i=0;i<4;i++)dl->AddCircleFilled(P(x,y),(r+spread*(1-i/4.f))*z,C(alpha(rgb(0,0,0),strength/4)),32);
}
void Canvas::Dashes(Box b,float r,ImU32 color)const{
    // walk along the rounded outline and stroke 7.5 px out of every 12
    ImVector<ImVec2> path;
    const ImVec2 c[4]{{b.x+r,b.y+r},{b.Right()-r,b.y+r},{b.Right()-r,b.Bottom()-r},{b.x+r,b.Bottom()-r}};
    for(int i=0;i<4;i++)for(int k=0;k<=6;k++){
        const float a=IM_PI+IM_PI/2*(i+k/6.f);
        path.push_back({c[i].x+r*std::cos(a),c[i].y+r*std::sin(a)});
    }
    path.push_back(path[0]);
    const ImU32 col=C(color);
    float phase=0;
    bool on=true;
    for(int i=0;i+1<path.Size;i++){
        ImVec2 a=path[i];
        const ImVec2 e=path[i+1];
        float left=std::hypot(e.x-a.x,e.y-a.y);
        while(left>1e-3f){
            const float part=std::min(left,(on?7.5f:4.5f)-phase),k=part/left;
            const ImVec2 n{a.x+(e.x-a.x)*k,a.y+(e.y-a.y)*k};
            if(on)dl->AddLine(P(a.x,a.y),P(n.x,n.y),col,z);
            a=n;left-=part;phase+=part;
            if(phase>=(on?7.5f:4.5f)-1e-3f){phase=0;on=!on;}
        }
    }
}

float Canvas::Width(const char* text,Face face,float size)const{
    auto* font=menu->assets.fonts[face];
    return (font?font:ImGui::GetFont())->CalcTextSizeA(size>0?size:faceSize[face],FLT_MAX,0,text).x;
}
void Canvas::Text(float x,float y,const char* text,ImU32 color,Face face,float align,float size)const{
    auto* font=menu->assets.fonts[face]?menu->assets.fonts[face]:ImGui::GetFont();
    const float px=(size>0?size:faceSize[face])*z,k=px/font->FontSize;
    const auto* capital=font->FindGlyph('H');
    const float middle=capital?(capital->Y0+capital->Y1)/2*k:px/2;
    const float left=align!=0?font->CalcTextSizeA(px,FLT_MAX,0,text).x*align:0;
    const ImVec2 p=P(x,y);
    dl->AddText(font,px,{std::round(p.x-left),std::round(p.y-middle)},C(color),text);
}
void Canvas::Icon(float x,float y,int code,ImU32 color,float size)const{
    auto* font=menu->assets.fonts[size>13.5f?IconsLarge:Icons];
    if(!font)return;
    const auto* glyph=font->FindGlyphNoFallback(static_cast<ImWchar>(code));
    if(!glyph)return;
    const float px=size*z,k=px/font->FontSize;
    const ImVec2 p=P(x-size/2,y-size/2);
    dl->PushTextureID(font->ContainerAtlas->TexID);
    dl->PrimReserve(6,4);
    dl->PrimRectUV({p.x+glyph->X0*k,p.y+glyph->Y0*k},{p.x+glyph->X1*k,p.y+glyph->Y1*k},
        {glyph->U0,glyph->V0},{glyph->U1,glyph->V1},C(color));
    dl->PopTextureID();
}
void Canvas::Chevron(float x,float y,float size,float flip,ImU32 color,bool vertical)const{
    const float a=size*.5f,b=size*.28f*flip;
    const ImVec2 down[3]{P(x-a,y-b),P(x,y+b),P(x+a,y-b)},right[3]{P(x-b,y-a),P(x+b,y),P(x-b,y+a)};
    dl->AddPolyline(vertical?down:right,3,C(color),0,1.6f*z);
}
void Canvas::ActiveBar(Box b,float shown,float r)const{
    if(shown<=.004f)return;
    Fill(b,alpha(barFill,shown),r);
    Frame(b,alpha(rgb(244,134,119),shown*.85f),r,1);
    Corners({b.x+3,b.y+3,b.w-6,b.h-6},5.6f,1.5f,alpha(rgb(74,30,27),shown*shown),1.6f);
}
}
