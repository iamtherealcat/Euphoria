#include "../headers/catalog.hpp"

namespace euphoria {
using namespace catalog;
namespace {
constexpr float left=204.5f,full=651.5f,narrow=633,middle=8.5f,bottom=534,window=545.5f;
}

// Lays a page out below its viewport. draw() gets the usable width and returns the lower edge of the content.
// A page whose length is still unknown is laid out once without being shown.
float Menu::Scroll(Canvas c,int page,int tab,float right,const std::function<float(Canvas&,float)>& draw){
    auto& reel=run->reels[page][tab];
    const bool tabbed=tabs[page].count>1;
    const float top=tabbed?60.f:10.5f,edge=tabbed?48.5f:0.f;
    if(reel.length<0){
        ImDrawList unseen(ImGui::GetDrawListSharedData());
        unseen._ResetForNewFrame();
        unseen.PushTextureID(ImGui::GetIO().Fonts->TexID);
        unseen.PushClipRectFullScreen();
        auto dry=c;
        dry.dl=&unseen;
        dry.live=false;
        reel.length=draw(dry,full)-top;
    }
    const float view=bottom-top,most=std::max(0.f,reel.length-view);
    const bool bar=most>.5f;
    const float width=bar?narrow:full;
    if(!bar)right=left+full+8;
    const Box area{left-8,edge,right-left+8,window-edge};
    reel.goal=std::clamp(reel.goal,0.f,most);
    const auto& io=ImGui::GetIO();
    if(bar&&io.MouseWheel!=0&&!run->active&&c.Hot({left-8,edge,full+8,window-edge})&&!Popups())
        reel.goal=std::clamp(reel.goal-io.MouseWheel*notch,0.f,most);
    if(bar){
        // thin bar between two coral corner marks
        const float x=left+646,length=bottom-top-4,size=length*view/reel.length;
        const auto id=c.Id("bar");
        const Box track{x-4,top,12,bottom-top};
        if(c.Click(track))run->active=id;
        if(run->active==id)reel.goal=std::clamp((c.Mouse().y-top-2-size/2)/(length-size),0.f,1.f)*most;
        const float y=top+2+(length-size)*(reel.now/most);
        c.Fill({x,y,4,size},rgb(252,111,95),2);
        c.Corners({x-2,top,8,window-11.5f-top},2.6f,1,alpha(coral,.75f),1.2f);
    }
    reel.now=approach(reel.now,reel.goal,motion::scroll);
    if(std::abs(reel.now-reel.goal)<.02f)reel.now=reel.goal;
    auto content=c;
    content.Clip({left-8,edge+(tabbed?0.f:1.f),right-left+8,window-edge-2});
    auto moved=content.At(0,-reel.now);
    reel.length=draw(moved,width)-top;
    if(reel.now>.5f)c.Veil({left-2,edge,right-left+2,24},true,glass);
    if(reel.now<most-.5f)c.Veil({left-2,window-24,right-left+2,24},false,glass);
    content.Pop();
    return width;
}

void Menu::ObjectPage(Canvas c,int tab){
    auto& g=state.cfg;
    auto& loot=g.loot[tab];
    Scroll(c,Object,tab,left+full-12,[&](Canvas& p,float width){
        const float w=(width-middle)/2,x=left+w+middle;
        float a=60.75f,b=60.75f;
        {
            Group r(p,"esp",left,a,w,icon::eye_outline,tab?"Camera ESP":"Loot ESP",tab?"Choose which camera details are shown.":"Choose which loot details are shown.");
            r.Toggle("Enable",loot.enable,{.choice=&loot.menu,.names=menus,.count=3});
            r.Toggle("Name",loot.name);
            if(!tab)r.Toggle("Rarity",loot.rarity);
            if(!tab)r.Toggle("Price",loot.price);
            r.Toggle("Distance",loot.distance,{.options=[&loot](Rows& o){o.Slider("Range",loot.range,10,500,"%.0f m");}});
        }
        if(tab){
            Group r(p,"display",x,b,w,icon::signal,"Live Display","Style camera labels and markers.");
            r.Toggle("Text Outline",g.cameraOutline);
            r.Toggle("Show on Radar",g.cameraRadar);
            return std::max(a,b)-Group::gap;
        }
        {
            static constexpr const char* names[]{"Loose Loot","Loot Nodes","Containers","Dropped Loot","Vehicle Loot","Doors"};
            Group r(p,"types",left,a,w,icon::cube_outline,"Object Types","Choose which object types appear.");
            for(int i=0;i<6;i++)r.Toggle(names[i],g.types[i]);
        }
        {
            static constexpr const char* names[]{"No Rarity","Common","Uncommon","Rare","Epic","Legendary","Exotic"};
            Group r(p,"rarity",x,b,w,icon::checklist,"Rarity Filters","Set visible rarities and their colors.");
            for(int i=0;i<7;i++)r.Toggle(names[i],g.rarities[i],{.color=&g.rarityColors[i]});
        }
        {
            Group r(p,"live",x,b,w,icon::signal,"Live Display","Style object labels and markers.");
            r.Toggle("Markers",g.live[0],{.options=[&g](Rows& o){o.Slider("Size",g.liveValue[0],2,24,"%.0f px");}});
            r.Toggle("Icons",g.live[1],{.options=[&g](Rows& o){o.Slider("Size",g.liveValue[1],8,40,"%.0f px");}});
            r.Toggle("Text Frame",g.live[2]);
            r.Toggle("Text Outline",g.live[3],{.options=[&g](Rows& o){o.Slider("Thickness",g.liveValue[2],1,4,"%.1f px");}});
            r.Toggle("Show on Radar",g.live[4]);
        }
        return std::max(a,b)-Group::gap;
    });
}

void Menu::OffscreenPage(Canvas c){
    auto& g=state.cfg;
    Scroll(c,Offscreen,0,left+full,[&](Canvas& p,float width){
        const float w=(width-middle)/2,x=left+w+middle;
        float a=10.5f,b=10.5f;
        {
            Group r(p,"arrows",left,a,w,icon::pointer,"Arrows","Configure offscreen indicators.");
            r.Toggle("Enable",g.arrows);
            r.Select("Style",g.arrowStyle,arrows,3);
            r.Slider("Radius",g.radius,0,600,"%.0f px");
            r.Slider("Arrow Size",g.arrowSize,4,16,"%.0f px");
            r.Toggle("Outline",g.outline);
            r.Toggle("Weapon Icons",g.weaponIcons);
            r.Slider("Icon Size",g.iconSize,12,64,"%.0f px");
            r.Toggle("Tint Weapon",g.tintWeapon);
            r.Toggle("Distance",g.arrowDistance);
        }
        {
            Group r(p,"colors",x,b,w,icon::user_circle,"Player Colors","Set indicator colors by player group.");
            r.Swatch("Robber",g.groupColors[0]);
            r.Swatch("Police",g.groupColors[1]);
            r.Swatch("Civilian",g.groupColors[2]);
        }
        {
            static constexpr const char* names[]{"Ignore Visible","Ignore Police","Ignore Robber","Ignore Civilian","Ignore Knocked"};
            Group r(p,"ignores",x,b,w,icon::signal,"Ignores","Choose which indicators to hide.");
            for(int i=0;i<5;i++)r.Toggle(names[i],g.hide[i]);
        }
        return std::max(a,b)-Group::gap;
    });
}

void Menu::FunctionsPage(Canvas c){
    auto& g=state.cfg;
    Scroll(c,Functions,0,left+full-12,[&](Canvas& p,float width){
        const float w=(width-middle)/2,x=left+w+middle;
        float a=10.8f,b=10.85f;
        {
            Group r(p,"loot",left,a,w,icon::cube_outline,"Fast Loot","Configure looting.");
            r.Toggle("Enable",g.fastLoot);
        }
        a+=1;
        {
            Group r(p,"night",left,a,w,icon::sun,"Night Mode","Adjust the nighttime scene.");
            r.Toggle("Enable",g.night);
            r.Slider("Darkness",g.darkness,0,100,"%.0f%%");
            r.Swatch("Night Tint",g.nightTint);
            r.Select("Fog Mode",g.fogMode,fogs,3);
            r.Swatch("Fog Color",g.fogColor);
            r.Slider("Fog Density",g.fogDensity,0,.2f,"%.3f");
            r.Slider("Fog Distance",g.fogDistance,0,500,"%.0f m");
            r.Toggle("Custom Sky",g.customSky);
            r.Swatch("Sky Color",g.skyColor);
            r.Toggle("Custom Sunlight",g.customSun);
            r.Slider("Brightness",g.brightness,0,100,"%.0f%%");
        }
        {
            Group r(p,"freecam",x,b,w,icon::camera_outline,"Freecam","Configure free camera movement.");
            r.Toggle("Enable",g.freecam,{.bind=&g.freecamKey});
            r.Slider("Flight speed",g.flight,1,50,"%.1f m/s");
        }
        {
            Group r(p,"third",x,b,w,icon::user_circle,"Third person","Set the third-person camera distance.");
            r.Toggle("Enable",g.third,{.bind=&g.thirdKey});
            r.Slider("Distance",g.thirdDistance,1,15,"%.1f m");
        }
        {
            Group r(p,"camera",x,b,w,icon::camera_outline,"Camera","Adjust field of view and aspect ratio.");
            r.Toggle("Fov changer",g.fovChanger,{.options=[&g](Rows& o){o.Slider("Field of view",g.cameraFov,60,140,"%.0f");}});
            r.Toggle("Aspect Ratio",g.aspect,{.options=[&g](Rows& o){o.Slider("Ratio",g.ratio,1,2.5f,"%.2f");}});
        }
        {
            Group r(p,"trajectory",x,b,w,icon::pointer,"Bullet Trajectory","Style trajectory lines.");
            r.Toggle("Enable",g.trajectory);
            r.Swatch("Color",g.trajectoryColor);
            r.Slider("Lifetime",g.lifetime,.1f,5,"%.1f s");
            r.Slider("Thickness",g.thickness,1,10,"%.1f px");
            r.Slider("Glow",g.glow,0,20,"%.0f");
        }
        {
            static constexpr const char* names[]{"Enable","Trajectory","Landing Point","Proximity Warning","Icon","HE Damage Estimate"};
            Group r(p,"grenade",x,b,w,icon::signal,"Grenade","Configure grenade indicators.");
            for(int i=0;i<6;i++)r.Toggle(names[i],g.grenade[i]);
            r.Swatch("Color",g.grenadeColor);
            r.Slider("Warning Radius",g.warning,1,50,"%.0f m");
            r.Slider("Max Distance",g.maxDistance,5,300,"%.0f m");
        }
        return std::max(a,b)-Group::gap;
    });
}

void Menu::SettingsPage(Canvas c){
    auto& g=state.cfg;
    Scroll(c,Settings,0,left+full,[&](Canvas& p,float width){
        const float w=(width-middle)/2;
        float a=10.5f,b=10.5f;
        {
            Group r(p,"overlay",left,a,w,icon::eye_outline,"Overlay","Set the display update rate.");
            r.Slider("Overlay Hz",g.overlayHz,30,240,"%.0f");
        }
        {
            Group r(p,"audio",left+w+middle,b,w,icon::headphones,"Audio","Configure hit feedback.");
            r.Toggle("Hit Sounds",g.hitSounds,{.options=[&g](Rows& o){o.Slider("Volume",g.volume,0,100,"%.0f%%");}});
        }
        return std::max(a,b)-Group::gap;
    });
}

void Menu::FriendsPage(Canvas c){
    auto& g=state.cfg;
    Scroll(c,Friends,0,left+full,[&](Canvas& p,float width){
        const float w=(width-middle)/2,x=left+w+middle;
        float a=10.5f,b=10.5f;
        {
            Group r(p,"add",left,a,w,icon::user_plus,"Add Friend",nullptr);
            auto& q=r.c;
            const float y=r.y+.2f;
            q.Edit(q.Id("name"),{left+11.2f,y,w-117.8f,28},state.nickname,sizeof(state.nickname),"Player nickname");
            const bool enter=ImGui::IsKeyPressed(ImGuiKey_Enter,false)&&ImGui::GetIO().WantTextInput&&q.live;
            if((q.Button(q.Id("add"),{left+w-97,y,88.4f,28},"Add Friend")||enter)&&state.nickname[0]){
                if(std::find(g.friends.begin(),g.friends.end(),state.nickname)==g.friends.end()&&g.friends.size()<64)g.friends.emplace_back(state.nickname);
                state.nickname[0]=0;
                ImGui::ClearActiveID();
            }
            r.y+=34.8f;
            r.Toggle("Include Clan",g.includeClan);
            r.least=176;
        }
        {
            Group r(p,"list",x,b,w,icon::user_circle,"Friends",nullptr);
            auto& q=r.c;
            int erase=-1;
            for(int i=0;i<static_cast<int>(g.friends.size());i++){
                const float y=r.y+14.6f+35.5f*i;
                const Box bin{x+w-31.1f,y-12,23.2f,24.2f};
                const auto id=ImHashStr(g.friends[i].c_str(),0,q.seed);
                const bool hot=q.Hot(bin);
                const float v=q.Ease(id,hot?1.f:0.f,18);
                q.Icon(x+23.4f,y,icon::portrait,coral,13);
                q.Text(x+35.5f,y+.2f,g.friends[i].c_str(),light);
                q.Fill(bin,mix(rgb(104,36,35),rgb(140,46,44),v),4);
                q.Icon(bin.x+11.6f,y,icon::trash,coral,14);
                if(hot)q.Focus(bin);
                if(q.Click(bin))erase=i;
            }
            r.y+=35.5f*static_cast<float>(g.friends.size())-1.5f;
            if(erase>=0)g.friends.erase(g.friends.begin()+erase);
        }
        return std::max(a,b)-Group::gap;
    });
}

void Menu::SkinsPage(Canvas c,int tab){
    auto& g=state.cfg;
    const auto& shelf=shelves[tab];
    Scroll(c,Skins,tab,left+full-12,[&](Canvas& p,float width){
        constexpr int columns=5;
        const float w=(width-(columns-1)*middle)/columns,h=w*1.105f;
        float y=65;
        if(tab==0){
            // which of the local lists the cards belong to
            p.Text(left+5,74.5f,"Category",light);
            p.Choice(p.Id("category"),left+638.2f,74.7f,g.category,categories,3);
            y=104;
        }
        for(int i=0;i<shelf.count;i++){
            const auto& skin=shelf.skins[i];
            const Box b{left+(i%columns)*(w+middle),y+static_cast<float>(i/columns)*(h+middle-.7f),w,h};
            const bool hot=p.Hot(b),on=g.skins[tab]==i;
            const auto id=p.Id(skin.name);
            const float v=p.Ease(id,on?1.f:0.f,motion::nav);
            if(p.Click(b))g.skins[tab]=i;
            p.Fill(b,plate,8);
            p.Fill(b,alpha(rgb(221,97,84,140),v),8);
            p.Frame(b,mix(rgb(255,255,255,13),rgb(248,124,112,235),v),8,1);
            if(skin.picture>=0&&assets.items[skin.picture]){
                // the pictures keep their own proportions
                const ImVec2 real=assets.itemSize[skin.picture];
                const float fit=std::min(.85f*w/real.x,.695f*h/real.y);
                const ImVec2 m=p.P(b.x+w/2,b.y+h*.41f),e{real.x*fit/2*p.z,real.y*fit/2*p.z};
                p.dl->AddImage(assets.items[skin.picture],{m.x-e.x,m.y-e.y},{m.x+e.x,m.y+e.y},{0,0},{1,1},p.C(skin.picture>1?rgb(255,255,255,133):white));   // weapons look dimmer
            }else p.Icon(b.x+w/2,b.y+h*.415f,shelf.symbol,mix(rgb(178,177,176),white,v),22);
            // long names end in dots
            char name[64];
            int letters=std::snprintf(name,sizeof(name),"%s",skin.name);
            while(letters>1&&p.Width(name,Nav)>w-14)std::snprintf(name,sizeof(name),"%.*s...",--letters,skin.name);
            p.Text(b.x+8,b.Bottom()-18.3f,name,light,Nav);
            if(hot)p.Focus(b);
        }
        return y+static_cast<float>((shelf.count+columns-1)/columns)*(h+middle-.7f)-middle;
    });
}
}
