#include "../headers/catalog.hpp"

namespace euphoria {
using namespace catalog;
// Every switch in the list is the same state as the marker in the preview.
void Menu::PlayersPage(Canvas c,int tab){
    auto& g=state.cfg;
    auto& team=g.teams[tab];
    auto& m=team.markers;
    constexpr float left=204.5f,w=321.9f;
    static constexpr int symbols[]{icon::eye_outline,icon::trend,icon::crosshair,icon::user_circle};
    float y=60.5f;
    {
        Group r(c,"list",left,y,w,symbols[tab],players[tab].name,"Choose which player markers appear.");
        auto marker=[&](const char* name,int element,const Options& options={}){
            bool on=m[element].on;
            r.Toggle(name,on,{.color=&m[element].color,.options=options});
            if(on!=m[element].on)Attach(team,on?element:-1-element,m[element].side);
        };
        // one switch for both kinds of box
        bool boxed=m[Box2D].on||m[Box3D].on;
        const bool before=boxed;
        auto& drawn=m[m[Box3D].on&&!m[Box2D].on?Box3D:Box2D];
        r.Toggle("Box",boxed,{.color=&drawn.color,.options=[&drawn](Rows& o){o.Swatch("Visible color",drawn.color);o.Swatch("Occluded color",drawn.hidden);}});
        if(boxed&&!before)Attach(team,Box2D);
        if(!boxed&&before)for(int e:{Box2D,Box3D})if(m[e].on)Attach(team,-1-e);
        marker("Skeleton",Skeleton,[&m](Rows& o){o.Swatch("Visible color",m[Skeleton].color);o.Swatch("Occluded color",m[Skeleton].hidden);});
        marker("Name",Nickname);
        marker("Weapon",Weapon,[this,&team](Rows& o){MarkerRows(o,team,Weapon);});
        marker("Armour",Armor);
        marker("Distance",Distance);
        marker("Status",Status);
        r.Toggle("Chams",team.chams,{.color=&team.chamsColor,.options=[&team](Rows& o){o.Slider("Strength",team.chamsStrength,0,100,"%.0f%%");}});
        r.Toggle("Glow",team.glow,{.color=&team.glowColor});
        r.Gear("Actions",[&team](Rows& o){o.Slider("Max distance",team.range,10,500,"%.0f m");});
        r.least=534.5f;
    }
    Preview(c.In("preview"),tab,left+w+8.8f,60.5f,w,474);
}
}
