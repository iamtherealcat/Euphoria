#include "headers/catalog.hpp"

namespace euphoria {
using namespace catalog;
namespace {
constexpr float width=867,height=545.5f,rail=195,radius=12;
constexpr ImU32 railTint=rgb(19,19,17,209);
Color hex(int r,int g,int b){return {r/255.f,g/255.f,b/255.f,1};}
}

Config::Config(){
    rarityColors.fill(hex(236,242,250));
    rarityColors[4]=hex(118,75,238);
    groupColors={hex(255,70,29),hex(28,134,255),hex(18,220,56)};
    fogColor=hex(185,139,71);
    skyColor=hex(122,122,122);
    grenadeColor=hex(255,149,44);
    const char* roles[]{"CRIMINAL","POLICE","CIVILIAN","FRIEND"};
    for(int i=0;i<4;i++){
        auto& team=teams[i];
        auto& m=team.markers;
        team.role=roles[i];
        team.chams=i<2;
        m[Nickname].color=hex(245,241,248);m[Nickname].side=Top;
        m[Weapon].color=hex(247,208,118);m[Weapon].side=Bottom;
        m[Armor].color=hex(115,180,252);
        m[Distance].color=hex(179,188,204);
        m[Status].color=hex(249,181,91);m[Status].side=Right;
        m[Skeleton].color=hex(220,232,247);
        m[Belt].color=hex(205,205,205);
        m[Wear].color=hex(205,205,205);
        m[Health].color=hex(110,226,128);
        m[TeamName].color=hex(178,160,232);m[TeamName].side=Right;
        for(auto which:{Nickname,Weapon,Status,Skeleton})m[which].on=true;
        m[Armor].on=i==0;
    }
}

Menu::Menu(const Assets& a):assets(a),run(std::make_unique<Runtime>()){}
Menu::~Menu()=default;
bool Menu::Busy()const{
    for(const auto& layer:run->layers)if(layer.open!=(layer.time>=1))return true;
    return run->pageTime<1||run->tabTime[state.page]<1||run->tabShown[state.page]!=state.tab[state.page];
}
int Menu::Popups()const{return static_cast<int>(std::count_if(run->layers.begin(),run->layers.end(),[](const Layer& l){return l.open;}));}

bool Menu::Marks(ImVec2 (&corners)[4])const{
    const auto& t=run->target;
    const float s=std::sin(t.angle),c=std::cos(t.angle);
    for(int i=0;i<4;i++){
        const float x=(i==0||i==3?-1:1)*t.half.x,y=(i<2?-1:1)*t.half.y;
        corners[i]={t.center.x+x*c-y*s,t.center.y+x*s+y*c};
    }
    return t.found;
}

void Menu::Select(int page,int tab){
    page=std::clamp(page,0,PageCount-1);
    tab=std::clamp(tab,0,tabs[page].count-1);
    auto& r=*run;
    if(page!=state.page){
        r.pageFrom=state.page;
        r.pageTime=0;
        state.page=page;
        state.tab[page]=r.tabShown[page]=tab;
        r.tabTime[page]=r.barTime[page]=1;
        r.barNow[page]=static_cast<float>(tab);
        r.Close(1);
    }else if(tab!=state.tab[page]){
        r.barFrom[page]=r.barNow[page];         // the bar starts at once from where it is, the content waits for its turn
        r.barTime[page]=0;
        state.tab[page]=tab;
        r.Close(1);
    }
    r.active=r.listening=0;
    r.carried=-1;
}

void Menu::Draw(){
    auto& io=ImGui::GetIO();
    auto& r=*run;
    if(r.frame++==0){
        r.tabTime.fill(1);r.barTime.fill(1);
        r.tabShown=state.tab;
        for(int i=0;i<PageCount;i++)r.barNow[i]=static_cast<float>(state.tab[i]);
    }
    scale=std::max(.1f,std::min(io.DisplaySize.x/1920,io.DisplaySize.y/1080));
    if(!io.WantTextInput&&!r.listening&&ImGui::IsKeyPressed(ImGuiKey_Insert,false))state.visible=!state.visible;
    r.unit=scale;
    r.origin={state.pos.x*scale,state.pos.y*scale};
    r.Begin();
    if(!ImGui::IsMouseDown(0))r.active=0;       // the movement of the releasing frame no longer counts
    r.target.found=r.taken=false;
    figures.clear();

    ImGui::SetNextWindowPos({0,0});
    ImGui::SetNextWindowSize(io.DisplaySize);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,ImVec2{0,0});
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize,0);
    ImGui::Begin("Euphoria",nullptr,ImGuiWindowFlags_NoDecoration|ImGuiWindowFlags_NoBackground|ImGuiWindowFlags_NoMove|
        ImGuiWindowFlags_NoSavedSettings|ImGuiWindowFlags_NoNav|ImGuiWindowFlags_NoBringToFrontOnFocus|ImGuiWindowFlags_NoScrollWithMouse);
    ImGui::PopStyleVar(2);
    auto* dl=ImGui::GetWindowDrawList();
    if(backdrop&&assets.scene)dl->AddImage(assets.scene,{0,0},io.DisplaySize);

    Canvas c{this,&r,dl,{0,0}};
    c.z=scale;
    c.seed=ImHashStr("euphoria");
    Information(c.In("information"));
    if(state.visible){
        Window(c.At(state.pos.x,state.pos.y).In("window"));
        // popups may open further popups while they draw
        for(size_t i=0;i<r.jobs.size();i++){
            auto job=std::move(r.jobs[i]);
            job();
        }
        // Over the menu and on every element the marks replace the arrow. Elsewhere they stay behind and fade out.
        const Box area{state.pos.x,state.pos.y,width,height};
        const bool inside=r.target.found||(r.panel<0&&area.Has({io.MousePos.x/scale,io.MousePos.y/scale}));
        auto& target=r.target;
        target.shown=approach(target.shown,inside?1.f:0.f,motion::appear);
        if(inside){
            ImGui::SetMouseCursor(ImGuiMouseCursor_None);
            target.Update(io.MousePos,scale);
        }else target.placed=false;
        if(target.shown>0)target.Draw(dl,scale,target.shown);
        if(inside)dl->AddCircleFilled(io.MousePos,1.15f*scale,rgb(255,255,255,235),12);
    }else r.layers.clear();
    r.jobs.clear();
    ImGui::End();
}

void Menu::Window(Canvas c){
    const Box frame{-.5f,0,width,height};
    const auto& io=ImGui::GetIO();
    auto& r=*run;
    c.Glass(frame,radius,glass);
    c.Fill({frame.x,0,rail,height},railTint,radius,ImDrawFlags_RoundCornersLeft);
    c.dl->AddRect(c.P(frame.x,0),c.P(frame.Right(),height),c.C(rgb(0,0,0,170)),radius*c.z,0,1.4f*c.z);
    Sidebar(c);

    r.pageTime=std::min(1.f,r.pageTime+io.DeltaTime/motion::page);
    Canvas area=c;
    area.Clip({rail,1,width-rail-1.5f,height-2});
    if(r.pageTime>=1)Content(area,state.page);
    else{
        // a later entry pushes the old page down and arrives from above
        const float t=sine(r.pageTime),way=state.page>r.pageFrom?height:-height;
        auto leaving=area.At(0,way*t);
        leaving.live=false;
        Content(leaving,r.pageFrom);
        Content(area.At(0,way*(t-1)),state.page);
    }
    area.Pop();
    // a press on an empty spot moves the window
    const auto id=c.Id("move");
    if(c.Pressed()&&!r.taken&&!r.active&&c.Hot(frame)){
        r.active=id;
        r.grab={io.MousePos.x/c.z-state.pos.x,io.MousePos.y/c.z-state.pos.y};
    }
    if(r.active==id)state.pos={io.MousePos.x/c.z-r.grab.x,io.MousePos.y/c.z-r.grab.y};
}

void Menu::Sidebar(Canvas c){
    c.Glow({0,0,190,55},radius,rgb(255,107,93,78));
    c.Line(0,60,rail,60,rgb(255,255,255,15),1);
    c.Line(rail-.5f,0,rail-.5f,height,rgb(255,255,255,9),1);
    c.Fill({17.4f,15.6f,31,31},rgb(255,107,93),6.5f);
    c.Frame({17.4f,15.6f,31,31},rgb(255,255,255,36),6.5f,.9f);
    c.Icon(33,31.1f,icon::logo,white,24);
    c.Text(58.4f,24.9f,"Euphoria",rgb(247,246,245),Brand);
    c.Text(58.4f,40.2f,"Cheats",quiet,Small);
    for(const auto& label:sections)c.Text(22,label.y,label.name,rgb(163,162,161),Nav);
    for(int i=0;i<PageCount;i++){
        const auto& entry=pages[i];
        const Box b{15,entry.y,164,32};
        const bool hot=c.Hot(b),on=state.page==i;
        if(hot)c.Focus(b,-.8f);
        if(c.Click(b))Select(i,state.tab[i]);
        const auto id=c.Id(entry.name);
        const float v=c.Ease(id,on?1.f:0.f,motion::nav),h=c.Ease(id+1,hot?1.f:0.f,motion::nav),y=entry.y+16;
        c.ActiveBar(b,v);
        const ImU32 color=mix(mix(rgb(168,167,166),rgb(226,225,224),h),white,v);
        c.Icon(26.4f+7.6f*v,y,entry.symbol,color,12);
        c.Text(44.4f+7.6f*v,y,entry.name,color,Nav);
    }
}

int Menu::Tabs(Canvas c,int page){
    const auto& list=tabs[page];
    auto& r=*run;
    const Box bar{204.5f,10.5f,653.2f,38};
    c.Fill(bar,plate,8);
    c.Frame(bar,rgb(255,255,255,12),8,1);
    const float part=(bar.w-6)/list.count,first=bar.x+3;
    for(int i=0;i<list.count;i++){
        const Box b{first+part*i,bar.y+2,part,34};
        if(c.Hot(b))c.Focus({b.x+.2f,bar.y+2.4f,part-.4f,34});
        if(c.Click(b))Select(page,i);
    }
    // two decelerating strokes of different length, the bar keeps its width
    auto& time=r.barTime[page];
    if(c.live)time+=ImGui::GetIO().DeltaTime;
    const float a=unit(time/motion::tabA),b=unit((time-motion::tabA)/motion::tabB);
    const float way=1-.5f*(1-a)*(1-a)-.5f*(1-b)*(1-b);
    const int now=state.tab[page];
    const float place=r.barNow[page]=b<1?lerp(r.barFrom[page],float(now),way):float(now),x=first+part*place;
    const Box active{x+.2f,bar.y+3.3f,part-1,31.6f};
    c.ActiveBar(active,1);
    for(int pass=0;pass<2;pass++){
        if(pass)c.dl->PushClipRect(c.P(active.x,active.y),c.P(active.Right(),active.Bottom()),true);
        for(int i=0;i<list.count;i++){
            const auto& tab=list.tabs[i];
            const float w=c.Width(tab.name,Nav),center=first+part*(i+.5f),left=center-(w+18)/2;
            const bool hot=c.Hot({first+part*i,bar.y+2,part,34});
            const float h=pass?1:c.Ease(c.Id(tab.name),hot?1.f:0.f,motion::nav);
            const ImU32 color=pass?white:mix(rgb(166,165,164),rgb(226,225,224),h);
            c.Icon(left+6.2f,bar.y+19.7f,tab.symbol,color,12);
            c.Text(left+18.2f,bar.y+19.8f,tab.name,color,Nav);
        }
        if(pass)c.dl->PopClipRect();
    }
    return now;
}

void Menu::Content(Canvas c,int page){
    auto& r=*run;
    c.seed=c.Id(pages[page].name);
    if(tabs[page].count==1){Layout(c.In("page"),page,0);return;}
    auto& time=r.tabTime[page];
    if(c.live&&time>=1&&r.tabShown[page]!=state.tab[page]){
        r.tabFrom[page]=r.tabShown[page];
        r.tabShown[page]=state.tab[page];
        time=0;
    }
    const bool moving=time<1;
    const float t=sine(time);
    const int now=r.tabShown[page],from=r.tabFrom[page];
    Canvas area=c;
    area.Clip({rail,48.5f,width-rail-1.5f,height-50});
    if(moving){
        // the same movement sideways; the new tab comes from the left when it stands further right
        const float way=now>from?653.4f:-653.4f;
        auto leaving=area.At(way*t,0);
        leaving.live=false;
        Layout(leaving.In(tabs[page].tabs[from].name),page,from);
        Layout(area.At(way*(t-1),0).In(tabs[page].tabs[now].name),page,now);
    }else Layout(area.In(tabs[page].tabs[now].name),page,now);
    area.Pop();
    Tabs(c,page);
    if(c.live)time=std::min(1.f,time+ImGui::GetIO().DeltaTime/motion::page);
}

void Menu::Layout(Canvas c,int page,int tab){
    switch(page){
        case Aim:AimPage(c);break;
        case Players:PlayersPage(c,tab);break;
        case Object:ObjectPage(c,tab);break;
        case Offscreen:OffscreenPage(c);break;
        case Skins:SkinsPage(c,tab);break;
        case Functions:FunctionsPage(c);break;
        case Friends:FriendsPage(c);break;
        case Settings:SettingsPage(c);break;
    }
}
}
