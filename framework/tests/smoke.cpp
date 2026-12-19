#include "replay.hpp"
#include "../headers/catalog.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <vector>
using namespace euphoria;
namespace {
// The project fonts, because the places of chips and labels depend on the width of their text.
Assets Fonts(){
    Assets assets;
    auto* atlas=ImGui::GetIO().Fonts;
    static constexpr ImWchar symbols[]{0xe000,0xe0ff,0};
    const std::string folder=EUPHORIA_FONTS;
    for(int i=0;i<FaceCount;i++){
        const char* file=i>=Icons?"/EuphoriaIcons.ttf":i==Title||i==Brand?"/InterDisplay-Bold.ttf":"/Inter-Medium.ttf";
        assets.fonts[i]=atlas->AddFontFromFileTTF((folder+file).c_str(),faceSize[i],nullptr,i>=Icons?symbols:nullptr);
    }
    atlas->Build();
    return assets;
}
// Everything an input of the video can change, as text.
std::map<std::string,std::string> Look(const Menu& menu){
    const auto& s=menu.state;
    const auto& g=s.cfg;
    std::map<std::string,std::string> out;
    auto number=[&](const std::string& name,double v){char t[32];std::snprintf(t,32,"%.2f",v);out[name]=t;};
    auto color=[&](const std::string& name,const Color& c){char t[48];std::snprintf(t,48,"%.0f %.0f %.0f %.2f",c.x*255,c.y*255,c.z*255,c.w);out[name]=t;};
    number("page",s.page);number("tab",s.tab[s.page]);number("popups",menu.Popups());
    number("window x",s.pos.x);number("window y",s.pos.y);
    const Panel* panels[]{&s.watermark,&s.keybinds,&s.functions};
    const char* title[]{"watermark","keybinds","functions"};
    for(int i=0;i<3;i++){
        number(std::string(title[i])+" x",panels[i]->pos.x);number(std::string(title[i])+" y",panels[i]->pos.y);number(std::string(title[i])+" scale",panels[i]->scale);
    }
    number("draw fov",g.drawFov);number("fov",g.fov);color("fov color",g.fovColor);
    out["aim key"]=ImGui::GetKeyName(g.aimKey.key);number("aim hold",g.aimKey.hold);
    for(int i=0;i<6;i++)number("ignore "+std::to_string(i),g.ignores[i]);
    for(int i=0;i<7;i++)number("human "+std::to_string(i),g.humanOn[i]);
    number("variation",g.humanValue[1]);number("points",g.points);number("turn",g.turnGoal*180/IM_PI);
    const auto& team=g.teams[0];
    number("tray",team.tray);number("occluded",team.occluded);
    static constexpr const char* names[]{"name","weapon","distance","belt","wear","health","armor","team","status","2d box","3d box","skeleton"};
    for(int e=0;e<ElementCount;e++){
        const auto& m=team.markers[e];
        const std::string n=names[e];
        number(n,m.on);number(n+" side",m.side);number(n+" order",m.order);number(n+" shape",m.shape);number(n+" style",m.style);
        number(n+" width",m.width);number(n+" size",m.diameter);
    }
    color("box color",team.markers[Box2D].color);
    for(int i=0;i<7;i++)number("rarity "+std::to_string(i),g.rarities[i]);
    number("fast loot",g.fastLoot);
    for(int i=0;i<4;i++)number("skin "+std::to_string(i),g.skins[i]);
    return out;
}
// What the video shows after its inputs: frame, value and the text of Look().
struct Effect { double frame; const char *name,*value; };
constexpr Effect effects[]{
    {882.33,"draw fov","1.00"},{935.33,"popups","1.00"},{1289.33,"popups","0.00"},
    {1388.33,"popups","1.00"},{1439.33,"aim key","MouseX1"},{1580.33,"aim hold","1.00"},{1702.33,"aim key","MouseMiddle"},
    {1757.33,"aim hold","0.00"},{1774.33,"aim hold","1.00"},{1843.33,"aim hold","0.00"},{1899.33,"aim hold","1.00"},{1918.33,"popups","0.00"},
    {2003.33,"ignore 3","0.00"},{2028.33,"ignore 2","0.00"},{2053.33,"ignore 3","1.00"},{2071.33,"ignore 3","0.00"},
    {2125.33,"points","513.00"},{2171.33,"points","2561.00"},{2236.33,"points","3585.00"},{2256.33,"points","2561.00"},{2269.33,"points","2049.00"},
    {2281.33,"points","1.00"},{2297.33,"points","2049.00"},{2323.33,"points","2561.00"},{2337.33,"points","3585.00"},
    {2458.33,"human 0","1.00"},{2490.33,"human 2","1.00"},{2516.33,"human 4","1.00"},{2597.33,"popups","1.00"},{2700.33,"popups","0.00"},
    {2738.33,"page","1.00"},{2886.33,"tray","1.00"},{2962.33,"distance","1.00"},{3055.33,"belt","1.00"},{3146.33,"team","1.00"},
    {3248.33,"3d box","1.00"},{3399.33,"3d box","0.00"},{3445.33,"2d box","1.00"},{3636.33,"occluded","1.00"},{3664.33,"occluded","0.00"},
    {3840.33,"skeleton","0.00"},{3917.33,"popups","1.00"},{3961.33,"popups","2.00"},{4174.33,"popups","0.00"},
    {4330.33,"belt order","1.00"},{4330.33,"distance order","2.00"},{4398.33,"belt order","0.00"},{4398.33,"armor order","1.00"},{4483.33,"armor side","1.00"},
    {4534.33,"popups","1.00"},{4587.33,"armor shape","1.00"},{4675.33,"popups","0.00"},{4744.33,"popups","1.00"},{4937.33,"armor shape","2.00"},
    {4970.33,"popups","0.00"},{4996.33,"popups","1.00"},{5047.33,"popups","0.00"},{5069.33,"popups","1.00"},
    {5210.33,"popups","2.00"},{5256.33,"armor style","1.00"},{5256.33,"popups","1.00"},{5312.33,"popups","0.00"},
    {5381.33,"armor side","0.00"},{5455.33,"armor side","2.00"},{5632.33,"name","0.00"},{5659.33,"armor","0.00"},{5681.33,"distance","0.00"},{5702.33,"status","0.00"},
    {5789.33,"tab","1.00"},{5835.00,"tab","2.00"},{5919.67,"page","2.00"},{6112.33,"rarity 3","0.00"},{6130.33,"rarity 3","1.00"},
    {6171.33,"page","3.00"},{6216.67,"page","4.00"},{6303.33,"tab","1.00"},{6366.33,"skin 1","1.00"},{6433.33,"skin 1","0.00"},{6507.33,"tab","2.00"},
    {6593.67,"skin 2","1.00"},{6612.67,"skin 2","0.00"},{6660.67,"tab","3.00"},{6715.00,"tab","1.00"},{6731.00,"tab","0.00"},
    {6800.33,"page","6.00"},{6838.00,"page","5.00"},{6908.00,"page","7.00"},{6972.67,"page","6.00"},{7034.00,"page","5.00"},
    {7218.33,"fast loot","0.00"},{7239.33,"fast loot","1.00"}};
struct Turn { double frame; std::string name,value; };
// Values that run while the button is down are compared with the number the video shows afterwards.
struct Reading { int frame; const char* name; double value,margin; };
constexpr Reading readings[]{
    {640,"fov",376.65,.005},{870,"fov",240,14},{1380,"fov",513.6,6},{2662,"variation",41.2,2},{2690,"variation",80.4,2},
    {2880,"turn",102.8,2},{3340,"turn",30,2},{3550,"turn",-93,2},{3680,"turn",-178,2},{3745,"turn",32,2},{5580,"turn",180,3},
    {4835,"armor width",12.5,.8},{4860,"armor width",8.2,.5},{4925,"armor width",9,.5},{5140,"armor size",26,.5},
    {6630,"window x",526,.01},{6630,"window y",266,.01},{6700,"window x",527,.01},{6700,"window y",265,.01},
    {630,"functions x",15.3,2},{630,"keybinds x",15.8,2}};
}
int main(int argc,char** argv){
    const bool trace=argc>1&&!std::strcmp(argv[1],"--trace"),marks=argc>1&&!std::strcmp(argv[1],"--marks");
    ImGui::CreateContext();
    auto& io=ImGui::GetIO();
    io.IniFilename=io.LogFilename=nullptr;
    const Assets assets=Fonts();
    int total=0,failed=0;
    auto expect=[&](bool ok,const char* name){
        ++total;
        if(!ok){++failed;std::printf("FAIL %s\n",name);}
    };
    Menu m(assets);
    auto& s=m.state;
    auto& g=s.cfg;
    auto draw=[&]{ImGui::NewFrame();m.Draw();ImGui::Render();};
    auto before=Look(m);
    std::vector<Turn> changes;
    size_t reading=0;
    for(int step=0;step<tests::steps;step++){
        tests::Input(m,step);
        draw();
        if(marks&&step%3==0){
            ImVec2 p[4];
            const bool found=m.Marks(p);
            std::printf("%d,%d",step/3,found);
            for(const auto& q:p)std::printf(",%.2f,%.2f",q.x,q.y);
            std::printf(",%.0f,%.0f\n",io.MousePos.x,io.MousePos.y);
        }
        const auto now=Look(m);
        for(const auto& [name,value]:now)if(before[name]!=value){
            changes.push_back({step/3.0,name,value});
            if(trace)std::printf("%.2f %s: %s -> %s\n",step/3.0,name.c_str(),before[name].c_str(),value.c_str());
        }
        before=now;
        for(const auto& r:readings)if(step==r.frame*3){
            double shown=std::atof(now.at(r.name).c_str());
            if(!std::strcmp(r.name,"turn"))shown=r.value+std::remainder(shown-r.value,360);
            const bool ok=std::abs(shown-r.value)<=r.margin;
            char text[96];
            std::snprintf(text,96,"frame %d: %s %.2f instead of %.2f",r.frame,r.name,shown,r.value);
            expect(ok,text);
            ++reading;
        }
    }
    if(trace||marks)return 0;
    expect(reading==std::size(readings),"every reading was taken");
    for(const auto& e:effects){
        const bool ok=std::any_of(changes.begin(),changes.end(),[&](const Turn& c){return std::abs(c.frame-e.frame)<.4&&c.name==e.name&&c.value==e.value;});
        char text[96];
        std::snprintf(text,96,"frame %.2f: %s becomes %s",e.frame,e.name,e.value);
        expect(ok,text);
    }
    // nothing else may have changed: every other change belongs to a drag of the lists below
    for(const auto& c:changes){
        const bool known=std::any_of(std::begin(effects),std::end(effects),[&](const Effect& e){return std::abs(c.frame-e.frame)<.4;});
        static constexpr const char* running[]{"turn","fov","fov color","variation","box color","armor width","armor size","armor order","distance order","belt order",
            "watermark","keybinds","functions","window","points","marker"};
        const bool drag=std::any_of(std::begin(running),std::end(running),[&](const char* r){return c.name.rfind(r,0)==0;});
        if(known||drag)continue;
        expect(false,("unexpected: "+std::to_string(c.frame)+" "+c.name+" "+c.value).c_str());
    }
    expect(s.page==Functions,"the replay ends on the page Functions");

    // The same menu in the hand of a user: fresh state, places taken from the video or from the layout.
    Menu n(assets);
    auto& t=n.state;
    auto& k=t.cfg;
    io.DeltaTime=1.f/60;
    auto frame=[&](int count=1){for(int i=0;i<count;i++){ImGui::NewFrame();n.Draw();ImGui::Render();}};
    auto wait=[&]{frame(90);};
    auto point=[&](ImVec2 local){io.AddMousePosEvent((t.pos.x+local.x)*n.Scale()+.5f,(t.pos.y+local.y)*n.Scale()+.5f);};
    auto click=[&](ImVec2 local){point(local);frame();io.AddMouseButtonEvent(0,true);frame(2);io.AddMouseButtonEvent(0,false);frame(2);};
    auto drag=[&](ImVec2 from,ImVec2 to){
        point(from);frame();io.AddMouseButtonEvent(0,true);frame(2);
        for(int i=1;i<=12;i++){point({from.x+(to.x-from.x)*i/12,from.y+(to.y-from.y)*i/12});frame();}
        frame(6);io.AddMouseButtonEvent(0,false);frame(2);
    };
    auto at=[&](int number){const auto& p=tests::path[number];return ImVec2{p.x-526,p.y-266};};
    auto press=[&](ImGuiKey key){io.AddKeyEvent(key,true);frame(2);io.AddKeyEvent(key,false);frame(2);};
    auto entry=[&](int page){return ImVec2{97,catalog::pages[page].y+16};};
    io.ClearEventsQueue();
    for(int i=0;i<5;i++)io.AddMouseButtonEvent(i,false);
    wait();
    for(int i:{Players,Object,Offscreen,Skins,Functions,Friends,Settings,Aim}){
        click(entry(i));wait();
        expect(t.page==i&&!n.Busy(),("page "+std::string(catalog::pages[i].name)).c_str());
    }
    click(entry(Players));frame(5);expect(n.Busy(),"pages slide");
    click(entry(Settings));wait();expect(t.page==Settings,"second page click during the slide");
    click(entry(Skins));wait();
    for(int i:{3,1,0,2}){click({207.5f+161.8f*(i+.5f),29});wait();expect(t.tab[Skins]==i,"tab of the skin changer");}
    click({207.5f+161.8f*.5f,29});frame(3);click({207.5f+161.8f*3.5f,29});frame(3);
    expect(n.Busy(),"a second tab waits for the first slide");wait();expect(t.tab[Skins]==3&&!n.Busy(),"and follows it");
    click({207.5f+161.8f*1.5f,29});wait();click(at(6366));expect(k.skins[1]==1,"select a skin");

    click(entry(Aim));wait();
    click(at(1388));wait();expect(n.Popups()==1,"key popup");
    click(at(1426));press(ImGuiKey_K);expect(k.aimKey.key==ImGuiKey_K,"assign a key");
    click(at(1426));press(ImGuiKey_Escape);expect(k.aimKey.key==ImGuiKey_K&&n.Popups()==1,"Escape only stops listening");
    press(ImGuiKey_Escape);wait();expect(n.Popups()==0,"Escape closes the popup");
    const bool fovWas=k.drawFov;
    click(at(935));wait();expect(n.Popups()==1&&k.drawFov==fovWas,"the colour dot does not switch the row");
    const auto colorWas=k.fovColor;
    click(at(981));expect(k.fovColor.x!=colorWas.x||k.fovColor.y!=colorWas.y,"pick a colour");
    const int page=t.page;
    click(entry(Players));wait();expect(n.Popups()==0&&t.page==page,"a click beside the popup only closes it");
    drag(at(645),{900,152});expect(k.fov==720.f,"slider stops at its upper end");
    drag(at(645),{-200,152});expect(k.fov<=.01f,"slider stops at its lower end");
    point({300,300});io.AddMouseWheelEvent(0,-40);wait();
    const auto humans=k.humanOn;
    click(at(2458));expect(k.humanOn!=humans,"a row of the scrolled page");
    point({300,300});io.AddMouseWheelEvent(0,40);wait();
    click(at(882));expect(k.drawFov!=fovWas,"scrolled back to the top");

    click(entry(Players));wait();
    auto& markers=k.teams[0].markers;
    click(at(2886));wait();expect(k.teams[0].tray,"open the tray");
    drag(at(2924),at(2962));wait();expect(markers[Distance].on&&markers[Distance].side==0,"carry an element to the figure");
    const float turned=k.turnGoal;
    drag({800,330},{740,330});expect(std::abs(k.turnGoal-turned+60*.01524f)<.03f,"turn the figure");
    click({510,195});wait();expect(!markers[Nickname].on,"a switch of the list takes the label away");
    click({510,195});wait();expect(markers[Nickname].on,"and brings it back");
    click({510,129.5f});wait();expect(markers[Box2D].on,"box on");
    click({510,129.5f});wait();expect(!markers[Box2D].on&&!markers[Box3D].on,"box off");
    expect(!k.teams[1].tray,"the tabs keep their own tray");

    click(entry(Friends));wait();
    click({280,83});
    for(char letter:std::string("Anna"))io.AddInputCharacter(letter);
    frame(3);click({480,83});frame(3);
    expect(k.friends.size()==2&&k.friends.back()=="Anna","add a friend");
    point({97,300});wait();

    const auto place=t.pos;
    point({861,300});frame();io.AddMouseButtonEvent(0,true);frame(2);
    for(int i=1;i<=10;i++){io.AddMousePosEvent(place.x+861.5f-6*i,place.y+300.5f-4*i);frame();}
    io.AddMouseButtonEvent(0,false);frame(2);
    expect(std::abs(t.pos.x-place.x+60)<1.1f&&std::abs(t.pos.y-place.y+40)<1.1f,"an empty spot moves the window");
    press(ImGuiKey_Insert);expect(!t.visible,"hide");
    press(ImGuiKey_Insert);expect(t.visible,"show");
    for(auto size:{ImVec2{1280,720},ImVec2{2560,1440},ImVec2{1920,1200}}){
        io.DisplaySize=size;frame(3);
        expect(std::abs(n.Scale()-std::min(size.x/1920,size.y/1080))<1e-4f,"scale of the window size");
        for(int i:{Object,Functions}){click(entry(i));wait();expect(t.page==i,"hit areas follow the scale");}
    }
    io.DisplaySize={1920,1080};
    ImGui::DestroyContext();
    std::printf("%d checks, %d failed\n",total,failed);
    return failed!=0;
}
