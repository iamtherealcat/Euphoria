#include "../headers/widgets.hpp"
#include <ctime>

namespace euphoria {
namespace {
// the baked face that comes closest without being enlarged
Face Nearest(float size){
    for(auto face:{Small,Key,Body})if(size<=faceSize[face]+.3f)return face;
    return HudText;
}
void Label(const Canvas& c,float x,float y,const char* text,ImU32 color,float size,float align=0){
    c.Text(x,y,text,color,Nearest(size*c.z/c.run->unit),align,size);
}
}

// Glass, frame and handling of one information window. The returned canvas is scaled with the window.
Canvas Menu::Sheet(const Canvas& c,int index,Panel& panel,ImVec2 size){
    constexpr float corner=16;
    auto& r=*run;
    const auto& io=ImGui::GetIO();
    const ImVec2 mouse=c.Mouse();
    const Panel drawn=panel;              // like in the reference the window follows the pointer one frame later
    const Box b{panel.pos.x,panel.pos.y,size.x*panel.scale,size.y*panel.scale};
    const Box edge{b.Right()-corner,b.Bottom()-corner,corner,corner};
    const bool menu=state.visible&&Box{state.pos.x,state.pos.y,Size().x/scale,Size().y/scale}.Has(mouse);
    const bool free=r.panel<0&&!r.active&&r.carried<0&&!menu&&!Popups();
    const bool onEdge=free&&edge.Has(mouse);
    if(free&&b.Has(mouse)&&c.Pressed()){
        r.panel=index;
        r.sizing=onEdge;
        r.panelGrab=mouse;
        r.panelStart=panel;
    }
    if(r.panel==index){
        const ImVec2 way{mouse.x-r.panelGrab.x,mouse.y-r.panelGrab.y};
        if(!io.MouseDown[0])r.panel=-1;
        else if(!r.sizing)panel.pos={r.panelStart.pos.x+way.x,r.panelStart.pos.y+way.y};
        // the movement along the diagonal counts, so the corner stays below the pointer as well as it can
        else panel.scale=std::clamp(r.panelStart.scale+(way.x*size.x+way.y*size.y)/(size.x*size.x+size.y*size.y),.5f,1.6f);
    }
    const bool held=r.panel==index;
    if(onEdge||(held&&r.sizing))ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeNWSE);
    else if(held)ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeAll);

    Canvas q=c.At(drawn.pos.x,drawn.pos.y);
    q.z=c.z*drawn.scale;
    q.Glass({0,0,size.x,size.y},8,rgb(14,14,14,207));
    return q;
}

void Menu::Information(Canvas c){
    auto& g=state.cfg;
    const auto& io=ImGui::GetIO();
    {
        const ImVec2 size{594.6f,37.6f};
        const auto q=Sheet(c,0,state.watermark,size);
        q.Glow({0,0,230,size.y*1.9f},8,rgb(255,107,93,82));
        q.Frame({0,0,size.x,size.y},rgb(0,0,0,130),8,1.2f);
        q.Fill({7.8f,7.7f,22.4f,22.4f},rgb(255,107,93),5);
        q.Icon(19,18.9f,icon::logo,white,17.3f);
        Label(q,40.2f,18.8f,"Euphoria",light,15.1f);
        for(float x:{119.f,210.f,325.8f,453.8f})q.Line(x,11.2f,x,26.6f,rgb(255,255,255,24),1);
        time_t now=state.clock>=0?static_cast<time_t>(state.clock):std::time(nullptr);
        tm local{};
#ifdef _MSC_VER
        if(state.clock>=0)gmtime_s(&local,&now);else localtime_s(&local,&now);
#else
        local=state.clock>=0?*std::gmtime(&now):*std::localtime(&now);
#endif
        char text[4][32];
        const float fps=state.fps>0?state.fps:io.Framerate,frame=state.frame>0?state.frame:1000/std::max(1.f,io.Framerate);
        std::snprintf(text[0],32,"%.0f",fps);
        std::snprintf(text[1],32,"%.1f ms",frame);
        std::strftime(text[2],32,"%H:%M:%S",&local);
        std::strftime(text[3],32,"%d.%m.%Y",&local);
        static constexpr const char* units[]{"Fps","Frame","Time","Date"};
        static constexpr int symbols[]{icon::trend,icon::signal,icon::clock,icon::calendar};
        static constexpr float starts[]{134.8f,225,341.2f,469.2f};
        for(int i=0;i<4;i++){
            q.Icon(starts[i],18.6f,symbols[i],coral,12.4f);
            const float x=starts[i]+12.9f,size2=14.4f;
            Label(q,x,18.8f,text[i],light,size2);
            const float w=q.Width(text[i],Nearest(size2*q.z/scale),size2);
            Label(q,x+w+6.2f,19,units[i],rgb(150,152,156),11.9f);
        }
    }
    const float width=307,head=41.7f,first=67.8f,step=36.5f;
    auto list=[&](int index,Panel& panel,int rows,int symbol,const char* title){
        const ImVec2 size{width,first+step*static_cast<float>(rows-1)+30.4f};
        const auto q=Sheet(c,index,panel,size);
        q.Fill({0,0,width,head},rgb(12,10,10,178),8,ImDrawFlags_RoundCornersTop);
        q.Glow({44,0,width-88,head},0,rgb(255,107,93,112),true);
        q.Frame({0,0,size.x,size.y},rgb(0,0,0,130),8,1.2f);
        q.Corners({5.4f,5.2f,size.x-10.8f,size.y-10.4f},9,1.7f,coral,1.8f);
        const float w=q.Width(title,Nearest(16.2f*q.z/scale),16.2f);
        q.Icon(width/2-w/2-17.6f,20.6f,symbol,coral,16);
        Label(q,width/2,20.3f,title,light,16.2f,.5f);
        return q;
    };
    {
        const auto q=list(1,state.keybinds,3,icon::keyboard,"Keybind list");
        const Bind* binds[]{&g.aimKey,&g.freecamKey,&g.thirdKey};
        static constexpr const char* names[]{"Aim key","Freecam key","Third person key"};
        for(int i=0;i<3;i++){
            const float y=first+step*static_cast<float>(i);
            Label(q,15,y-.5f,names[i],light,16.7f);
            const char* key=KeyName(binds[i]->key);
            const float w=q.Width(key,Nearest(16.7f*q.z/scale),16.7f)+41;
            const Box chip{width-15.6f-w,y-13.6f,w,27.3f};
            q.Fill(chip,rgb(14,14,15,170),5);
            Label(q,chip.x+9,y-.5f,key,light,16.7f);
            q.Icon(chip.Right()-15.2f,y-.2f,icon::keyboard,coral,14.2f);
        }
    }
    {
        const auto q=list(2,state.functions,4,icon::blocks,"Function list");
        struct Entry { const char* name; bool on; };
        const Entry entries[]{{"Aim",g.aim},{"Player skeleton",g.teams[0].markers[Skeleton].on},{"Ignore Invisible",g.ignores[5]},{"Multipoint",g.multipoint}};
        for(int i=0;i<4;i++){
            const float y=first+step*static_cast<float>(i);
            const float v=q.Ease(q.Id(entries[i].name),entries[i].on?1.f:0.f,motion::toggle);
            Label(q,15,y-1.5f,entries[i].name,mix(dim,light,v),16.7f);
            const float size=lerp(15.6f,18.8f,v);
            const Box box{width-23-size/2,y-.6f-size/2,size,size};
            q.Fill(box,mix(rgb(18,17,16,190),coral,v),4.4f);
            if(v>0){
                q.Frame(box,alpha(rgb(255,160,150,150),v),4.4f,.9f);
                q.Icon(box.x+size/2,box.y+size/2,icon::check,alpha(white,v),17);
            }
        }
    }
}
}
