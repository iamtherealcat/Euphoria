#pragma once
#include "menu.hpp"
#include "widgets.hpp"

// Names, symbols and fixed positions of the pages.
namespace euphoria::catalog {
struct Entry { const char* name; int symbol; float y; };
constexpr Entry pages[PageCount]{
    {"Aim",icon::target,97.8f},{"Players",icon::user_circle,161.6f},{"Object",icon::cube,202.8f},{"Offscreen",icon::eye,244},
    {"Skinchanger",icon::cards,284.5f},{"Functions",icon::blocks,349.1f},{"Friends",icon::user,390.5f},{"Settings",icon::gear,453.9f}};
struct Label { const char* name; float y; };
constexpr Label sections[]{{"Aimbot",86.5f},{"Visuals",150.8f},{"World",338.5f},{"Misc",443.5f}};

struct Tab { const char* name; int symbol; };
constexpr Tab players[]{{"Robber",icon::user_circle},{"Police",icon::user_circle},{"Citizen",icon::user_circle},{"Friends",icon::user_circle}};
constexpr Tab objects[]{{"Loot",icon::cube},{"Cameras",icon::camera}};
constexpr Tab skins[]{{"Character",icon::user_circle},{"Bag",icon::bag},{"Weapon",icon::target},{"Custom",icon::cards}};
struct Tabs { const Tab* tabs; int count; };
constexpr Tabs tabs[PageCount]{{nullptr,1},{players,4},{objects,2},{nullptr,1},{skins,4},{nullptr,1},{nullptr,1},{nullptr,1}};

struct Skin { const char* name; int picture=-1; };
constexpr Skin characters[]{{"Original"},{"Body 42 / Paint 2",0},{"INSTINCT Street"},{"Snow Cartel"},{"Smoke Sporty"},{"Prisonbody 2"},
    {"Sea Cook"},{"Blue Sports Jacket"},{"Wasp Street"},{"Sea Cartel"},{"Power"},{"Sinner"},{"New Chapter"},{"Classic Sporty"},
    {"Khaki Street"},{"Night Street"}};
constexpr Skin bags[]{{"Original"},{"Bag 15 / Paint 2",1},{"Orange Sporty"},{"MATRIX Chemical"},{"Duffel"},{"Edges Sporty"},
    {"Classic Sporty"},{"Extreme"},{"Tactics Sporty"},{"DANGER Chemical"}};
constexpr Skin weapons[]{{"Original"},{"KL-545 / Skin 8",2},{"AP Scalar / Skin 3",3},{"DP-9 Factory Paint"},{"Skin 2"},{"Prototype Paint"},
    {"Reckless Paint"},{"Strike Paint"},{"Makarov Paint"},{"DIY Paint"}};
constexpr Skin agents[]{{"Default"},{"PHOENIX | CS2 Agent Model"},{"SAS | CS2 Agent Model"},{"Volodymyr"}};
struct Shelf { const Skin* skins; int count; int symbol; };
constexpr Shelf shelves[]{{characters,16,icon::shirt},{bags,10,icon::bag_outline},{weapons,10,icon::knife},{agents,4,icon::cards}};
inline constexpr const char* categories[]{"Clothes","Masks","Gloves"};

inline constexpr const char* menus[]{"Menu","Always","Hold"};
inline constexpr const char* arrows[]{"Triangle","Arrow","Circle"};
inline constexpr const char* fogs[]{"Custom","Default","Off"};
inline constexpr const char* sides[]{"Left","Right","Top","Bottom"};
inline constexpr const char* shapes[]{"Text","Bar","Circular"};
inline constexpr const char* fills[]{"Filled","Stroke"};
}
