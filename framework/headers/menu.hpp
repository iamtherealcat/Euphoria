#pragma once
#include "../../thirdparty/imgui/imgui.h"
#include <array>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace euphoria {
// One baked face per text role. Sizes are pixels of the 1920x1080 reference.
enum Face { Body, Nav, Key, Small, Brand, Title, Esp, HudText, Icons, IconsLarge, FaceCount };
// Inter needs a slightly smaller chip face to preserve the tray wrapping.
constexpr float faceSize[FaceCount]{14.56f,13.6f,13.49f,10.90f,18.5f,14.64f,12.07f,16.71f,12.f,24.f};
struct Assets {
    std::array<ImFont*,FaceCount> fonts{};
    ImTextureID glass{};       // blurred copy of what lies behind the menu, covers the whole display
    ImTextureID scene{};       // sharp copy, only drawn while Background(true)
    ImTextureID items[4]{};    // Body 42, Bag 15, KL-545, AP Scalar
    ImVec2 itemSize[4]{{380,512},{256,256},{484,144},{434,230}};
    // The host renders Menu::figures into these surfaces before it draws the interface.
    ImTextureID figures[4]{};
    ImVec2 figureSize{1,1};
    ImDrawCallback blend{};    // switches to premultiplied colours for a figure
};

using Color=ImVec4;
enum Page { Aim, Players, Object, Offscreen, Skins, Functions, Friends, Settings, PageCount };

// Orthonormal turn around a vertical axis followed by a perspective divide. The host renders the model with
// the same numbers that place the skeleton, so lines stay on the figure at every angle.
struct Figure {
    // The procedural mannequin turns around its own center line.
    static constexpr float axis=0.f,distance=1.2637f;
    float focal=1,yaw=0;
    ImVec2 center,min,max;     // screen pixels, the figure is drawn inside min..max
    Color tint{1,1,1,0};       // chams: colour and share
    float samples=1;           // surface pixels per screen pixel
    // In the reference the picture of the model sits slightly beside the skeleton that is drawn over it.
    ImVec2 shift;
    float zoom=1;
    ImVec2 Project(const float (&point)[3])const;
};

struct Bind { ImGuiKey key=ImGuiKey_None; bool hold=false; };
enum Element { Nickname, Weapon, Distance, Belt, Wear, Health, Armor, TeamName, Status, Box2D, Box3D, Skeleton, ElementCount };
enum Side { Left, Right, Top, Bottom };
enum Shape { Text, Bar, Circle };
struct Marker {
    bool on=false,joined=false;                 // joined: shares the row of the element before it
    int side=Left,order=0,shape=Text,style=0;   // style: filled or stroked circle
    float width=6,diameter=16;
    Color color{1,1,1,1},hidden{.53f,.53f,.53f,1};
};
struct Team {
    std::array<Marker,ElementCount> markers;
    bool chams=true,glow=false,occluded=false,tray=false;   // occluded: colours of hidden players, tray: list of free elements
    Color chamsColor{.765f,.698f,.918f,1},glowColor{.702f,.592f,.992f,1};
    float chamsStrength=62,range=250;
    const char* role="CRIMINAL";
};
struct Loot {
    bool enable=true,name=true,rarity=false,price=true,distance=true;
    float range=200;
    int menu=0;
};
struct Config {
    // Aim
    bool aim=true,drawFov=false,multipoint=true,bones=true,human=true;
    Bind aimKey{ImGuiKey_MouseX2,false};
    Color fovColor{.5f,.5f,.5f,1};
    float fov=376.65f,smooth=1,pointScale=50;
    std::array<bool,6> ignores{true,false,true,true,true,false};
    std::array<bool,7> humanOn{};
    std::array<float,7> humanValue{120,10,35,4,180,60,25};
    unsigned points=1;        // selected aim points, one bit each
    // Players
    std::array<Team,4> teams;
    float turn=0,turnGoal=0;  // the figure keeps its angle on every tab
    // Object
    std::array<Loot,2> loot;
    std::array<bool,6> types{true,true,true,true,true,true};
    std::array<bool,7> rarities{false,false,false,true,true,true,true};
    std::array<Color,7> rarityColors;
    std::array<bool,5> live{false,false,false,true,false};
    std::array<float,3> liveValue{8,18,1};
    bool cameraOutline=true,cameraRadar=false;
    // Offscreen
    bool arrows=false,outline=true,weaponIcons=true,tintWeapon=false,arrowDistance=false;
    int arrowStyle=0;
    float radius=460,arrowSize=7,iconSize=36;
    std::array<Color,3> groupColors;
    std::array<bool,5> hide{false,false,false,false,true};
    // Skinchanger
    int category=0;
    std::array<int,4> skins{};
    // Functions
    bool fastLoot=true,night=true,customSky=true,customSun=true,freecam=true,third=false,fovChanger=true,aspect=true,trajectory=true;
    int fogMode=0;
    float darkness=38,fogDensity=.192f,fogDistance=0,brightness=18,flight=10,thirdDistance=6.6f,cameraFov=90,ratio=1.78f;
    float lifetime=.4f,thickness=1,glow=20,warning=15,maxDistance=150;
    Bind freecamKey{ImGuiKey_MouseMiddle,false},thirdKey{ImGuiKey_MouseMiddle,false};
    Color nightTint{1,1,1,1},fogColor{.74f,.55f,.28f,1},skyColor{.5f,.5f,.5f,1},trajectoryColor{1,1,1,1},grenadeColor{1,.58f,.18f,1};
    std::array<bool,6> grenade{true,true,true,true,true,true};
    // Friends and settings
    bool includeClan=false,hitSounds=true;
    float overlayHz=240,volume=70;
    std::vector<std::string> friends{"123123"};
    Config();
};

// Position and size of an information window; the user drags the frame or a corner.
struct Panel { ImVec2 pos; float scale=1; };
struct State {
    int page=0;
    std::array<int,PageCount> tab{};
    bool visible=true;
    ImVec2 pos{526,266};
    Config cfg;
    Panel watermark{{17.7f,19.8f},1},keybinds{{15.8f,63.8f},1},functions{{15.3f,244.4f},.967f};
    char nickname[40]{};
    // Values shown in the watermark. A negative time reads the system clock.
    float fps=0,frame=0;
    long long clock=-1;
};

struct Runtime;
struct Canvas;
struct Rows;
class Menu {
public:
    explicit Menu(const Assets& assets={});
    ~Menu();
    State state;
    std::vector<Figure> figures;   // rebuilt by every Draw()
    void Draw();
    void Select(int page,int tab=0);
    void Use(const Assets& next){assets=next;}
    void Background(bool draw){backdrop=draw;}
    ImVec2 Size()const{return {867*scale,545.5f*scale};}
    float Scale()const{return scale;}
    static constexpr float notch=48.6f;   // way of one wheel step
    bool Busy()const;              // a page, tab or popup is still moving
    int Popups()const;
    bool Marks(ImVec2 (&corners)[4])const;   // where the corner marks are, false while they hang on the pointer
private:
    friend struct Canvas;
    friend struct Rows;
    Assets assets;
    std::unique_ptr<Runtime> run;
    bool backdrop=true;
    float scale=1;
    void Window(Canvas c);
    void Sidebar(Canvas c);
    void Content(Canvas c,int page);
    int Tabs(Canvas c,int page);
    void Layout(Canvas c,int page,int tab);
    float Scroll(Canvas c,int page,int tab,float right,const std::function<float(Canvas&,float)>& draw);
    void Image(const Canvas& c,Figure figure,float opacity=1);
    void MarkerRows(Rows& rows,Team& team,int element);
    void Attach(Team& team,int element,int side=0,int near=-1,int way=Bottom);
    void AimPage(Canvas c);
    void PlayersPage(Canvas c,int tab);
    void Preview(Canvas c,int tab,float x,float y,float w,float h);
    void AimPreview(Canvas c,float x,float y,float w,float h);
    void ObjectPage(Canvas c,int tab);
    void OffscreenPage(Canvas c);
    void SkinsPage(Canvas c,int tab);
    void FunctionsPage(Canvas c);
    void FriendsPage(Canvas c);
    void SettingsPage(Canvas c);
    void Information(Canvas c);
    Canvas Sheet(const Canvas& c,int index,Panel& panel,ImVec2 size);
};
}
