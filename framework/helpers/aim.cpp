#include "../headers/catalog.hpp"
#include "../headers/skeleton.hpp"

namespace euphoria {
using namespace catalog;
void Menu::AimPage(Canvas c){
    auto& g=state.cfg;
    constexpr float left=204.5f;
    const float width=Scroll(c,Aim,0,left+314,[&](Canvas& p,float full){
        const float w=(full-8.5f)/2;
        float y=10.5f;
        {
            Group r(p,"aim",left,y,w,icon::crosshair,"Aim","Configure aiming and the preview.",true);
            r.Toggle("Enable",g.aim,{.bind=&g.aimKey});
            r.Toggle("Draw FOV",g.drawFov,{.color=&g.fovColor});
            r.Slider("FOV",g.fov,0,720,"%.2f");
            r.Slider("Smooth",g.smooth,1,20,"%.2f");
            r.Toggle("Multipoint",g.multipoint,{.options=[&g](Rows& o){o.Slider("Point scale",g.pointScale,0,100,"%.0f%%");}});
            r.Toggle("Bone setting",g.bones);
        }
        y+=.5f;
        {
            static constexpr const char* names[]{"Ignore Knocked Out","Ignore Same Clan","Ignore Friends","Ignore Party","Ignore Police","Ignore Invisible"};
            Group r(p,"ignores",left,y,w,icon::signal,"Ignores","Choose which groups to exclude.",true);
            for(int i=0;i<6;i++)r.Toggle(names[i],g.ignores[i]);
        }
        {
            struct Option { const char *name,*value,*format; float low,high; };
            static constexpr Option options[]{{"Reaction delay","Delay","%.0f ms",0,500},{"Smooth variation","Variation","%.0f%%",0,100},
                {"Soft start / stop","Strength","%.0f%%",0,100},{"Dead zone","Radius","%.0f px",0,40},{"Target switch delay","Delay","%.0f ms",0,600},
                {"Multipoint stability","Strength","%.0f%%",0,100},{"Curved aim","Curve","%.0f%%",0,100}};
            Group r(p,"human",left,y,w,icon::user_circle,"Humanaizer","Configure aiming variation.",true);
            r.Toggle("Enable",g.human);
            for(int i=0;i<7;i++)r.Toggle(options[i].name,g.humanOn[i],{.options=[&g,i](Rows& o){
                o.Slider(options[i].value,g.humanValue[i],options[i].low,options[i].high,options[i].format);}});
        }
        return y-Group::gap+.5f;
    });
    const float w=(width-8.5f)/2;
    AimPreview(c.In("preview"),left+w+8.5f,10.5f,w,523.5f);
}

// Sixteen points of the skeleton can be switched on as aim points.
void Menu::AimPreview(Canvas c,float x,float y,float w,float h){
    auto& points=state.cfg.points;
    c.Plate({x,y,w,h},icon::portrait,"ESP Preview","Select aim points on the model.");
    Figure figure;
    figure.focal=455.9f*c.z;
    figure.center=c.P(x+156.5f,296.5f);
    figure.shift={.08f*c.z,.64f*c.z};
    figure.zoom=.996f;
    figure.min=c.P(x+1,y+Group::head+1);
    figure.max=c.P(x+w-1,y+h-1);
    Image(c,figure);
    static constexpr int joints[]{Head,Neck,ShoulderL,ShoulderR,Chest,ElbowL,ElbowR,HandL,HandR,Pelvis,HipL,HipR,KneeL,KneeR,AnkleL,AnkleR};
    for(int i=0;i<16;i++){
        const auto p=c.Local(figure.Project(bones[joints[i]]));
        const Box b{p.x-8.2f,p.y-8.2f,16.4f,16.4f};
        const bool hot=c.Hot(b);
        const unsigned bit=1u<<i;
        if(hot)c.Focus(b);
        if(c.Click(b))points^=bit;
        const float v=c.Ease(c.Id("point")+i,points&bit?1.f:0.f,motion::label),size=lerp(5.9f,8.1f,v);
        c.Corners({p.x-size,p.y-size,2*size,2*size},lerp(3.6f,5,v),1.3f,mix(rgb(255,255,255,235),rgb(255,132,122),v),1.5f);
        if(v>0){
            c.Disc(p.x,p.y,4.8f*v,alpha(rgb(255,121,110),v));
            c.Icon(p.x,p.y,icon::check,alpha(rgb(96,30,26),v),9.6f);
        }
    }
}
}
