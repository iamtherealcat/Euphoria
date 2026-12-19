#pragma once
#include "menu.hpp"
#include "../../thirdparty/imgui/imgui_internal.h"
#include <algorithm>
#include <climits>
#include <cmath>
#include <cstdio>
#include <functional>
#include <unordered_map>

namespace euphoria {
namespace icon {
enum : int { target=0xE000,user_circle,cube,eye,cards,blocks,user,gear,crosshair,portrait,signal,eye_outline,checklist,
    cube_outline,camera,camera_outline,sun,pointer,headphones,user_plus,shirt,bag_outline,knife,bag,trash,hexgear,
    keyboard,trend,clock,calendar,check,logo,chevron,arrow_down,palette,palette_outline,arrow_up,arrow_left,arrow_right,last=arrow_right };
}
constexpr ImU32 rgb(int r,int g,int b,int a=255){return IM_COL32(r,g,b,a);}
constexpr ImU32 glass=rgb(15,15,15,212),plate=rgb(17,17,17,178);        // window and everything that lies on it
constexpr ImU32 coral=rgb(255,107,93),barFill=rgb(229,95,79),white=rgb(255,255,255),
    light=rgb(252,251,250),dim=rgb(163,162,161),quiet=rgb(170,168,167),danger=rgb(96,30,30),dangerText=rgb(255,140,130);

// Motion, measured from the reference. Rates are per second: value = goal+(value-goal)*exp(-rate*dt).
namespace motion {
constexpr float toggle=15.7f,slider=18.1f,scroll=24.5f,tray=14.1f,zone=20,label=13.4f,nav=14,segment=16.5f,
    mark=14,place=20;                                             // size and place of a preview marker
constexpr float follow=42,bracket=22.5f,settle=29.2f,appear=37,picker=29.2f,spin=90*IM_PI/180;  // target brackets
constexpr float turn=12.6f;                                       // preview figure
constexpr float page=.36f,tabA=.155f,tabB=.25f;                  // seconds
constexpr float partA=.15f,partB=.225f,partWait=.012f;           // the same two strokes of a segment: leading, then trailing edge
constexpr float popupIn=.15f,popupOut=.12f,keyIn=.22f,keyOut=.18f,listIn=.12f,listOut=.05f;
}
inline float unit(float x){return std::clamp(x,0.f,1.f);}
inline float sine(float t){return .5f-.5f*std::cos(IM_PI*unit(t));}
inline float lerp(float a,float b,float t){return a+(b-a)*t;}
float approach(float value,float goal,float rate);
ImU32 alpha(ImU32 color,float amount);
ImU32 mix(ImU32 a,ImU32 b,float t);
inline ImU32 pack(const Color& c){return ImGui::ColorConvertFloat4ToU32(c);}

struct Box {
    float x=0,y=0,w=0,h=0;
    float Right()const{return x+w;}
    float Bottom()const{return y+h;}
    bool Has(ImVec2 p)const{return p.x>=x&&p.x<x+w&&p.y>=y&&p.y<y+h;}
    Box Grow(float a)const{return {x-a,y-a,w+2*a,h+2*a};}
};

// Four corner marks that hang on the pointer and settle on the element below it.
struct Target {
    ImVec2 center,half{9,9};
    float angle=0,shown=0;
    bool found=false,placed=false;
    ImVec2 goalCenter,goalHalf;
    void Update(ImVec2 mouse,float z);
    void Draw(ImDrawList* dl,float z,float opacity)const;
};

// One open popup. Layers stay in the list until they have faded out.
struct Layer {
    ImGuiID id=0;
    int depth=1;
    bool open=true,exclusive=false,drawn=true;
    float time=0,in=motion::popupIn,out=motion::popupOut,slide=0;
    ImVec2 corner;                    // top right corner at the moment of opening, menu units
    ImRect rect;                      // screen pixels of the previous frame
    float Shown()const{return sine(time);}
};

// A selection that is still moving from one entry to the next.
struct Change {
    int from=-1,to=-1;
    float time=1;
    ImVec2 start,now;
    void Set(int index,float seconds){
        if(to<0)from=to=index;
        if(to!=index){from=to;to=index;time=0;start=now;}
        else time=std::min(1.f,time+ImGui::GetIO().DeltaTime/seconds);
    }
};
// Where a marker of the preview stands right now: upper left corner and size, seen from the upper middle of the box
// and measured in units of a box that is 285 high. ghost is what is left of the form before the last change.
struct Mark {
    ImVec2 pos,size;
    float shown=0,ghost=0;
    int lastShape=0;
    bool placed=false;
};
// Hue, saturation and value of an open colour popup: a grey or black colour has no hue of its own.
// The colour itself changes at once, everything drawn inside the popup follows the shown values.
struct Pick { float h=0,s=0,v=0; Color old; float shown[4]{}; };

struct Runtime {
    ImGuiStorage store;
    std::unordered_map<ImGuiID,Change> changes;
    std::unordered_map<ImGuiID,Pick> picks;
    ImGuiID active=0,listening=0;
    bool swallow=false;               // the click of this frame closed a popup
    bool taken=false;                 // a control used the click, otherwise it moves the window
    ImVec2 origin;                    // screen position of the menu corner
    float unit=1;                     // pixels per menu unit
    std::vector<Layer> layers;
    std::vector<std::function<void()>> jobs;   // popups are drawn after everything below them
    ImDrawListSplitter splitter;
    Target target;
    int pageFrom=-1;
    float pageTime=1;
    std::array<int,PageCount> tabFrom{},tabShown{};   // the content that leaves and the one that stands or arrives
    std::array<float,PageCount> barFrom{},barNow{};   // where the bar of the tabs started and where it is, in tabs
    std::array<float,PageCount> tabTime{},barTime{};
    struct Reel { float length=-1,goal=0,now=0; } reels[PageCount][4];
    // player marker preview
    std::array<std::array<Mark,ElementCount>,4> marks;
    int carried=-1,team=0;            // element at the pointer
    bool moved=false;                 // false until the press has become a drag
    ImVec2 grab,press;
    float turnStart=0;
    // information windows
    int panel=-1;
    bool sizing=false;
    ImVec2 panelGrab;
    Panel panelStart;
    int frame=0;
    Layer* Find(ImGuiID id);
    void Open(Layer layer);
    void Close(int depth);
    void Begin();
};

struct Rows;
using Options=std::function<void(Rows&)>;
struct Canvas {
    Menu* menu;
    Runtime* run;
    ImDrawList* dl;
    ImVec2 pos;                       // screen position of the local origin
    float z=1,opacity=1;
    int depth=0;
    bool live=true;                   // false while the page is leaving
    ImGuiID seed=0;
    ImRect clip{-FLT_MAX,-FLT_MAX,FLT_MAX,FLT_MAX};

    Canvas At(float x,float y)const{auto c=*this;c.pos=P(x,y);return c;}
    Canvas In(const char* name)const{auto c=*this;c.seed=Id(name);return c;}
    ImGuiID Id(const char* name)const{return ImHashStr(name,0,seed);}
    ImVec2 P(float x,float y)const{return {pos.x+x*z,pos.y+y*z};}
    ImVec2 Local(ImVec2 p)const{return {(p.x-pos.x)/z,(p.y-pos.y)/z};}
    ImVec2 Mouse()const{return Local(ImGui::GetIO().MousePos);}
    ImU32 C(ImU32 color)const{return alpha(color,opacity);}
    State& S()const{return menu->state;}
    Config& Cfg()const{return menu->state.cfg;}

    bool Hot(Box b)const;
    bool Click(Box b)const;
    bool Pressed()const;
    void Focus(Box b,float inset=0)const;       // the marks go around b
    float Ease(ImGuiID id,float goal,float rate)const;
    void Clip(Box b);
    void Pop();

    void Fill(Box b,ImU32 color,float r=0,ImDrawFlags corners=0)const;
    void Frame(Box b,ImU32 color,float r=0,float width=1,ImDrawFlags corners=0)const;
    void Line(float x,float y,float u,float v,ImU32 color,float width=1)const;
    void Disc(float x,float y,float r,ImU32 color)const;
    void Ring(float x,float y,float r,ImU32 color,float width=1)const;
    void Corners(Box b,float arm,float width,ImU32 color,float r)const;
    void Glass(Box b,float r,ImU32 tint,ImDrawFlags corners=0)const;
    void Glow(Box b,float r,ImU32 color,bool centered=false)const;
    void Veil(Box b,bool top,ImU32 tint)const;
    void Shade(float x,float y,float r,float spread,float strength)const;
    void Dashes(Box b,float r,ImU32 color)const;
    void Gradient(Box b,ImU32 from,ImU32 to,bool down,float r=0,ImDrawFlags corners=0)const;
    float Width(const char* text,Face face,float size=0)const;
    // y is the middle of the capital letters
    void Text(float x,float y,const char* text,ImU32 color,Face face=Body,float align=0,float size=0)const;
    void Icon(float x,float y,int code,ImU32 color,float size=12)const;
    void Chevron(float x,float y,float size,float flip,ImU32 color,bool vertical)const;
    void ActiveBar(Box b,float shown,float r=5)const;

    // The trigger calls one of these every frame; nothing happens until Open() was called for the same id.
    void Open(ImGuiID id,Box anchor,float gap=7.5f)const;
    bool Opened(ImGuiID id)const;
    void Popup(ImGuiID id,float width,int symbol,const char* title,const Options& content,float inset=10.3f)const;
    void List(ImGuiID id,int& index,const char* const* names,int count)const;
    void Picker(ImGuiID id,const char* title,Color& color)const;
    void KeyPopup(ImGuiID id,const char* title,Bind& bind)const;

    // Controls take the middle line y and the right edge or the centre. They return true while the pointer is on them.
    // row is the framed part of the row that opens them, without it only the control itself does.
    void Switch(ImGuiID id,float right,float y,bool on)const;
    bool Dot(ImGuiID id,float x,float y,float r,const char* title,Color& color,const Box* row=nullptr)const;
    bool Gear(ImGuiID id,float x,float y,const char* title,const Options& content,const Box* row=nullptr)const;
    bool Choice(ImGuiID id,float right,float y,int& index,const char* const* names,int count,const Box* row=nullptr)const;
    bool KeyButton(ImGuiID id,float right,float y,const char* title,Bind& bind)const;
    void Segment(ImGuiID id,Box b,int& index,const char* const* names,int count,bool marks)const;
    bool Button(ImGuiID id,Box b,const char* text)const;
    void Edit(ImGuiID id,Box b,char* buffer,size_t size,const char* hint)const;
    void Header(Box b,float r,int symbol,const char* title,const char* note)const;
    void Plate(Box b,int symbol,const char* title,const char* note)const;
};

struct Extra {
    Color* color=nullptr;
    Bind* bind=nullptr;
    int* choice=nullptr;
    const char* const* names=nullptr;
    int count=0;
    Options options;
};
// A column of setting rows. Every call draws one row and moves y down.
struct Rows {
    static constexpr float row=29.25f,track=41;
    // The frames of two rows overlap a little. What takes the pointer ends where the next frame begins.
    static Box Reach(const Box& area){return {area.x,area.y,area.w,row};}
    Canvas c;
    float x=0,y=0,w=0,pad=14.5f,edge=9,dot=7.5f;
    void Toggle(const char* name,bool& on,const Extra& extra={});
    void Slider(const char* name,float& value,float low,float high,const char* format);
    void Swatch(const char* name,Color& color);
    void Select(const char* name,int& index,const char* const* names,int count);
    void Gear(const char* name,const Options& options);
    void Segment(const char* name,int& index,const char* const* names,int count);
    bool Danger(const char* name);
private:
    Box Area(float h)const{return {x+edge,y-1,w-2*edge+.7f,h+1.7f};}      // what the marks frame
};
// A titled panel around rows. Its height follows the rows, the plate below them is drawn at the end.
struct Group : Rows {
    static constexpr float head=49.7f,gap=9.4f;
    float least=0;                        // lower edge that is reached even with few rows
    Group(const Canvas& canvas,const char* scope,float x,float& y,float w,int symbol,const char* title,const char* note,bool tight=false);
    ~Group();
    Group(const Group&)=delete;
    Group& operator=(const Group&)=delete;
private:
    float& cursor;
    float top,bottom;
    int symbol;
    const char *title,*note;
};
const char* KeyName(ImGuiKey key);
}
