#include "../headers/catalog.hpp"
#include "../headers/skeleton.hpp"

namespace euphoria {
using namespace catalog;
namespace {
constexpr const char* names[ElementCount]{"Name","Weapon","Distance","Target belt","Target wear","Health","Armor","Team","Status","2D Box","3D Box","Skeleton"};
constexpr float lineHeight=14.7f,areaLeft=545,areaRight=847.3f,areaTop=117.5f;
bool Placeable(int element){return element<Box2D;}
bool Fraction(int element){return element==Health||element==Armor;}
float Share(int element){return element==Health?.8f:.35f;}
const char* Sample(const Team& team,int element){
    static constexpr const char* texts[]{"Nickname","DP-9","125 m","Belt: Rock","Wear: Vest","Health 80%","Armor 35%","Team 03"};
    return element==Status?team.role:texts[element];
}
// elements of one side in their order, without the one that is being carried
int Column(const Team& team,int side,int skip,int (&list)[ElementCount]){
    int n=0;
    for(int e=0;e<Box2D;e++)if(e!=skip&&team.markers[e].on&&team.markers[e].side==side)list[n++]=e;
    std::sort(list,list+n,[&](int a,int b){return team.markers[a].order<team.markers[b].order;});
    return n;
}
// Takes an element out of its side. The next one of the same row then starts the row.
void Release(Team& team,int element){
    auto& m=team.markers[element];
    int list[ElementCount];
    const int n=Column(team,m.side,-1,list);
    for(int i=0;i+1<n;i++)if(list[i]==element&&!m.joined)team.markers[list[i+1]].joined=false;
    m.joined=false;
}
// All distances belong to a box that is 285 high. Labels are placed relative to its upper middle.
constexpr float unitBox=285,unitWide=.556f*unitBox,unitFont=10.35f,ghosted=.25f;
bool Beam(const Team& team,int element){return Fraction(element)&&team.markers[element].shape==Bar;}
// The room an element takes in its present form.
ImVec2 Natural(const Canvas& c,const Team& team,int element){
    const auto& m=team.markers[element];
    if(!Fraction(element)||m.shape==Text)return {c.Width(Sample(team,element),Esp,unitFont),lineHeight};
    if(m.shape==Circle)return {m.diameter,m.diameter};
    return m.side>=Top?ImVec2{unitWide,m.width}:ImVec2{m.width,unitBox};
}
// Finds the upper left corner of every element of a side. Bars stand next to the box, text and circles share the rows
// behind them, low and high limit those rows sideways. Returns the depth used above or below the box.
float Arrange(const Team& team,int side,const ImVec2 (&size)[ElementCount],ImVec2 (&goal)[ElementCount],float low,float high){
    int list[ElementCount];
    const int n=Column(team,side,-1,list);
    const float edge=unitWide/2;
    float lane=11.7f,used=0;
    bool bar=false;
    for(int i=0;i<n;i++){
        const int e=list[i];
        if(!Beam(team,e))continue;
        const auto s=size[e];
        if(side==Left)goal[e]={-edge-lane-s.x,(unitBox-s.y)/2};
        if(side==Right)goal[e]={edge+lane,(unitBox-s.y)/2};
        if(side==Top)goal[e]={-s.x/2,-lane-s.y};
        if(side==Bottom)goal[e]={-s.x/2,unitBox+lane};
        lane+=(side>=Top?s.y:s.x)+6.6f;
        used+=team.markers[e].width+6;
        bar=true;
    }
    float row=side>=Top?(bar?lane-4:1.65f):-1.65f;
    for(int i=0;i<n;){
        // one row: an element and everything that has joined it
        int line[ElementCount],k=0;
        float width=0,height=0;
        for(;i<n;i++){
            const int e=list[i];
            if(Beam(team,e))continue;
            if(k&&!team.markers[e].joined)break;
            width+=size[e].x+(k?6:0);
            height=std::max(height,size[e].y);
            line[k++]=e;
        }
        float x=-width/2;
        if(side==Left)x=std::max(low,-edge-(bar?lane:15.7f)-width);
        if(side==Right)x=std::min(high-width,edge+(bar?lane:15));
        for(int j=0;j<k;j++){
            const auto s=size[line[j]];
            const float gap=(height-s.y)/2;
            goal[line[j]]={x,side==Top?-row-gap-s.y:(side==Bottom?unitBox:0)+row+gap};
            x+=s.x+6;
        }
        row+=height;
        used+=height;
    }
    return used;
}
// The free place next to an element that a carried one would take.
struct Gap { int near=-1,way=Top; ImVec2 arrow; };
}

ImVec2 Figure::Project(const float (&point)[3])const{
    const float c=std::cos(yaw),s=std::sin(yaw),z=point[2]+axis;
    const float depth=distance+point[0]*s-z*c;
    return {center.x+focal*(point[0]*c+z*s)/depth,center.y-focal*(point[1]-.5f)/depth};
}
void Menu::Image(const Canvas& c,Figure figure,float opacity){
    const auto i=figures.size();
    if(i>=std::size(assets.figures)||!assets.figures[i]){
        // Draw the same projected joints as the draggable labels and skeleton.
        const float h=figure.focal/Figure::distance;
        auto shade=[&](ImU32 color){
            return c.C(alpha(mix(color,pack(figure.tint)|0xff000000u,figure.tint.w),opacity));
        };
        c.dl->PushClipRect(figure.min,figure.max,true);
        for(const auto& edge:limbs){
            const auto a=figure.Project(bones[edge[0]]),b=figure.Project(bones[edge[1]]);
            const bool torso=edge[0]==Chest&&edge[1]==Pelvis;
            const float size=h*(torso?.18f:edge[0]>=HipL?.077f:.06f);
            const auto color=shade(torso?rgb(84,116,169):rgb(67,85,111));
            c.dl->AddLine(a,b,color,size);
            c.dl->AddCircleFilled(b,size*.5f,color,24);
            c.dl->AddCircleFilled(a,size*.5f,color,24);
        }
        const auto head=figure.Project(bones[Head]);
        c.dl->AddCircleFilled(head,h*.065f,shade(rgb(150,171,199)),32);
        if(std::cos(figure.yaw)>0){
            auto visor=head;
            visor.x+=h*.035f*std::sin(figure.yaw);
            c.dl->AddRectFilled({visor.x-h*.035f,visor.y-h*.012f},{visor.x+h*.035f,visor.y+h*.012f},shade(rgb(32,43,65)),3);
        }
        c.dl->PopClipRect();
        return;
    }
    const ImVec2 size{figure.max.x-figure.min.x,figure.max.y-figure.min.y};
    if(size.x<1||size.y<1)return;
    figure.samples=std::min({2.f,assets.figureSize.x/size.x,assets.figureSize.y/size.y});
    figures.push_back(figure);
    const ImVec2 uv{size.x*figure.samples/assets.figureSize.x,size.y*figure.samples/assets.figureSize.y};
    const int a=static_cast<int>(c.opacity*opacity*255+.5f);
    if(assets.blend)c.dl->AddCallback(assets.blend,nullptr);
    c.dl->AddImage(assets.figures[i],figure.min,figure.max,{0,0},uv,IM_COL32(a,a,a,a));
    if(assets.blend)c.dl->AddCallback(ImDrawCallback_ResetRenderState,nullptr);
}

// Puts an element next to another one of a side. near is that neighbour and way the side of it on which the element
// goes; without a neighbour it becomes the last one. A negative element (-1-e) is taken away.
void Menu::Attach(Team& team,int element,int side,int near,int way){
    auto& marks=run->marks[&team-state.cfg.teams.data()];
    if(element<0){
        Release(team,-1-element);
        team.markers[-1-element].on=false;
        return;
    }
    auto& m=team.markers[element];
    if(!m.on){marks[element].shown=0;marks[element].placed=false;}
    else Release(team,element);
    m.on=true;
    if(!Placeable(element))return;
    m.side=side;
    int list[ElementCount];
    const int n=Column(team,side,element,list);
    auto joined=[&](int i){return i<n&&team.markers[list[i]].joined;};
    int at=static_cast<int>(std::find(list,list+n,near)-list);
    if(at<n&&Beam(team,element)){
        // bars are counted from the box outwards
        if(way!=(side==Left?Right:side==Right?Left:side==Top?Bottom:Top))at++;
    }else if(at<n&&way==Right){at++;m.joined=true;}
    else if(at<n&&way==Left){m.joined=joined(at);team.markers[list[at]].joined=true;}
    else if(at<n&&way==(side==Top?Bottom:Top))while(at>0&&joined(at))at--;
    else if(at<n)for(at++;joined(at);)at++;
    for(int i=0;i<n;i++)team.markers[list[i]].order=i<at?i:i+1;
    m.order=at;
}
void Menu::MarkerRows(Rows& r,Team& team,int element){
    auto& m=team.markers[element];
    if(!Placeable(element)){
        r.Swatch("Visible color",m.color);
        r.Swatch("Occluded color",m.hidden);
        return;
    }
    if(Fraction(element)){
        const int before=m.shape;
        r.Segment("Display as",m.shape,shapes,3);
        if(m.shape!=before){
            // both forms share the frame of the element while it runs from the old size to the new one
            auto& mark=run->marks[&team-state.cfg.teams.data()][element];
            mark.lastShape=before;
            mark.ghost=1;
        }
        if(m.shape==Bar)r.Slider("Bar width",m.width,2,16,"%.0f");
        if(m.shape==Circle){
            r.Select("Circle style",m.style,fills,2);
            r.Slider("Diameter",m.diameter,10,35,"%.0f");
        }
    }
    r.Swatch("Color",m.color);
    const int before=m.side;
    r.Select("Position",m.side,sides,4);
    if(m.side!=before){
        const int side=m.side;
        m.side=before;
        Attach(team,element,side);
    }
    if(r.Danger("Delete")){
        Attach(team,-1-element);
        run->Close(r.c.depth);
    }
}

void Menu::Preview(Canvas c,int tab,float x,float y,float w,float h){
    auto& r=*run;
    auto& g=state.cfg;
    auto& team=g.teams[tab];
    auto& marks=r.marks[tab];
    const auto& io=ImGui::GetIO();
    static constexpr int symbols[]{icon::portrait,icon::palette_outline,icon::signal,icon::portrait};
    c.Plate({x,y,w,h},symbols[tab],"ESP Preview","Preview player markers on the model.");

    // the eye switches between the colours for visible and hidden players
    const Box eye{x+w-34.6f,y+10,27.2f,27};
    if(c.Hot(eye))c.Focus(eye);
    if(c.Click(eye))team.occluded=!team.occluded;
    c.Icon(x+w-21,y+23.5f,team.occluded?icon::eye_outline:icon::eye,team.occluded?rgb(166,165,164):coral,12);

    // chips of all elements that are not on the figure, in rows below the title of the tray
    struct Chip { int element; Box box; int row; };
    Chip chips[ElementCount];
    int count=0,lines=0;
    float at=areaLeft+.7f;
    for(int e=0;e<ElementCount;e++)if(!team.markers[e].on){
        const float width=c.Width(names[e],Small)+14.6f;
        if(count&&at+width>areaRight+1.5f){at=areaLeft+.7f;lines++;}
        chips[count++]={e,{at,0,width,21},lines};
        at+=width+6;
    }
    if(count)lines++;
    const float lift=c.Ease(c.Id("tray"),team.tray?3.25f+24.5f*std::max(1,lines):0,motion::tray);
    const float title=514.75f-lift,tray=title-12.75f;

    const int held=r.carried>=0&&r.team==tab&&r.moved&&c.live?r.carried:-1;
    const auto mouse=c.Mouse();

    // The box takes what the rows above and below leave over.
    ImVec2 size[ElementCount]{},goal[ElementCount]{};
    for(int e=0;e<Box2D;e++)size[e]=Natural(c,team,e);
    float extra[2]{};
    for(int s=0;s<2;s++)extra[s]=c.Ease(c.Id("extra")+s,std::max(0.f,Arrange(team,s?Bottom:Top,size,goal,0,0)-lineHeight),motion::tray);
    const float H=(tray-189.3f)*unitBox/(unitBox+extra[0]+extra[1]),s=H/unitBox;
    const Box box{696.4f-.278f*H,155+(tray-189.3f-unitBox)*.07f+extra[0]*s,.556f*H,H};
    Figure figure;
    figure.focal=1.165f*H*c.z;
    // it runs after the pointer; full circles are dropped once it stands still
    g.turn=approach(g.turn,g.turnGoal,motion::turn);
    if(g.turn==g.turnGoal)g.turn=g.turnGoal=std::remainder(g.turnGoal,2*IM_PI);
    figure.yaw=g.turn;
    figure.center=c.P(696.63f,box.y+.458f*H+9.03f);
    figure.min=c.P(x+1,y+Group::head+1);
    figure.max=c.P(x+w-1,tray-1);
    figure.shift={-.47f*c.z,-1.45f*c.z};
    figure.zoom=(1.098f*H+18.2f)/(1.165f*H);
    if(team.chams){figure.tint=team.chamsColor;figure.tint.w=team.chamsStrength/100;}

    // A size runs after its form, the layout is made of these moving sizes and every label runs after the layout.
    // All of it is relative to the box, so labels follow the box without delay.
    const ImVec2 origin{box.x+box.w/2,box.y};
    for(int e=0;e<Box2D;e++){
        auto& mark=marks[e];
        if(!mark.placed){mark.size=size[e];mark.ghost=0;}
        mark.size={approach(mark.size.x,size[e].x,motion::mark),approach(mark.size.y,size[e].y,motion::mark)};
        mark.ghost=approach(mark.ghost,0,motion::mark);
        size[e]=mark.size;
    }
    for(int side=0;side<4;side++)Arrange(team,side,size,goal,(areaLeft+2-origin.x)/s,(areaRight-2-origin.x)/s);
    auto frame=[&](int e){
        const auto& mark=marks[e];
        return Box{origin.x+mark.pos.x*s,origin.y+mark.pos.y*s,mark.size.x*s,mark.size.y*s};
    };
    for(int e=0;e<Box2D;e++)if(team.markers[e].on){
        auto& mark=marks[e];
        if(!mark.placed)mark.pos=goal[e];
        mark.placed=true;
        mark.pos={approach(mark.pos.x,goal[e].x,motion::place),approach(mark.pos.y,goal[e].y,motion::place)};
    }

    // While something is carried: the tray becomes the bin for elements of the figure, everywhere else a label goes to
    // the side of the box that is closest to the pointer.
    const Box bay{areaLeft,title-12.5f,areaRight-areaLeft+1.2f,y+h-8.2f-title+12.5f};
    const bool trash=held>=0&&team.markers[held].on&&bay.Has(mouse);
    int zone=-1;
    if(held>=0&&Placeable(held)&&mouse.y<tray){
        // outside the box the side the pointer is furthest beyond, inside it the closest one
        const float beyond[]{box.x-mouse.x,mouse.x-box.Right(),box.y-mouse.y,mouse.y-box.Bottom()};
        zone=static_cast<int>(std::max_element(beyond,beyond+4)-beyond);
    }
    const Box areas[4]{{areaLeft,box.y,box.x-8-areaLeft,box.h},{box.Right()+8,box.y,areaRight-box.Right()-8,box.h},
        {areaLeft,areaTop,areaRight-areaLeft,box.y-1-areaTop},{areaLeft,box.Bottom(),areaRight-areaLeft,tray-4.5f-box.Bottom()}};
    float lit[4];
    for(int i=0;i<4;i++){
        lit[i]=c.Ease(c.Id("zone")+i,zone==i?1.f:0.f,motion::zone);
        if(lit[i]<.01f)continue;
        c.Fill(areas[i],alpha(rgb(255,96,84,52),lit[i]),6);
        c.Dashes(areas[i],6,alpha(rgb(214,86,78),lit[i]));
    }
    Gap gap;
    if(zone>=0){
        // the closest element of that side, compared with the pointer in units of its own size
        float best=FLT_MAX;
        gap.arrow={areas[zone].x+areas[zone].w/2,zone==Top?box.y-9*s:zone==Bottom?box.Bottom()+9*s:box.y+5.7f*s};
        for(int e=0;e<Box2D;e++){
            if(e==held||!team.markers[e].on||team.markers[e].side!=zone||Beam(team,e)!=Beam(team,held))continue;
            const Box b=frame(e);
            const float cx=b.x+b.w/2,cy=b.y+b.h/2,dx=mouse.x-cx,dy=mouse.y-cy;
            const float far=std::hypot(std::max(0.f,std::abs(dx)-b.w/2),std::max(0.f,std::abs(dy)-b.h/2))+.001f*std::hypot(dx,dy);
            if(far>=best)continue;
            best=far;
            gap.near=e;
            if(std::abs(dx)/b.w>std::abs(dy)/b.h){
                gap.way=dx<0?Left:Right;
                gap.arrow={dx<0?b.x-9.8f*s:b.Right()+9.8f*s,cy};
            }else{
                gap.way=dy<0?Top:Bottom;
                gap.arrow={cx+1,dy<0?b.y-7.2f*s:b.Bottom()+7.2f*s};
            }
        }
    }

    // figure, skeleton and boxes
    const bool hidden=team.occluded;
    auto tone=[&](int e){return pack(hidden&&!Placeable(e)?team.markers[e].hidden:team.markers[e].color);};
    auto shown=[&](int e){
        auto& mark=marks[e];
        mark.shown=approach(mark.shown,team.markers[e].on?1.f:0.f,motion::mark);
        return mark.shown*(held==e&&e!=Skeleton?ghosted:1.f);
    };
    auto shape=[&](int e,ImU32 color){
        if(e==Box2D)c.Frame(box,color,1.5f,1.8f);
        if(e==Skeleton)for(const auto& limb:limbs)
            c.dl->AddLine(figure.Project(bones[limb[0]]),figure.Project(bones[limb[1]]),c.C(color),1.7f*c.z);
        if(e==Box3D){
            ImVec2 p[8];
            for(int i=0;i<8;i++)p[i]=figure.Project({i&1?.28f:-.28f,i&2?1.f:0.f,(i&4?.14f:-.14f)-Figure::axis});
            for(int i=0;i<8;i++)for(int bit:{1,2,4})if(!(i&bit))c.dl->AddLine(p[i],p[i|bit],c.C(color),1.5f*c.z);
        }
    };
    Image(c,figure);
    for(int e:{Skeleton,Box3D,Box2D})if(const float v=shown(e);v>.01f)shape(e,alpha(tone(e),v));
    // a chip from the tray shows where it will appear as soon as it has left the tray
    if(held>=0&&!Placeable(held)&&!team.markers[held].on&&mouse.y<tray)shape(held,rgb(255,149,133,115));

    auto form=[&](int e,int kind,Box b,float v){
        const auto& m=team.markers[e];
        const ImU32 color=alpha(tone(e),v);
        if(!Fraction(e)||kind==Text){
            c.Text(b.x,b.y+lineHeight*s/2,Sample(team,e),color,Esp,0,unitFont*s);
            return;
        }
        const float share=Share(e),cx=b.x+b.w/2,cy=b.y+b.h/2;
        if(kind==Bar){
            // the bar keeps its width while the frame around it still changes
            const bool flat=m.side>=Top;
            const float thick=m.width*.88f*s;
            b=flat?Box{b.x,cy-thick/2,b.w,thick}:Box{cx-thick/2,b.y,thick,b.h};
            const float round=std::min({b.w/2,b.h/2,3.f});
            c.Fill(flat?Box{b.x,b.y,b.w*share,b.h}:Box{b.x,b.Bottom()-b.h*share,b.w,b.h*share},color,round);
            return;
        }
        const float radius=m.diameter*.896f*s/2,width=std::max(1.5f,radius*.27f);
        const float from=-IM_PI/2,to=from+2*IM_PI*share;
        if(m.style==1){
            c.dl->PathArcTo(c.P(cx,cy),(radius-width/2)*c.z,from,to,24);
            c.dl->PathStroke(c.C(color),0,width*c.z);
        }else{
            c.dl->PathLineTo(c.P(cx,cy));
            c.dl->PathArcTo(c.P(cx,cy),radius*c.z,from,to,24);
            c.dl->PathFillConcave(c.C(color));
        }
    };
    const bool idle=r.carried<0;
    for(int e=0;e<Box2D;e++){
        const auto& m=team.markers[e];
        auto& mark=marks[e];
        const float v=shown(e);
        if(!m.on&&v<.01f){mark.placed=false;continue;}
        const Box b=frame(e);
        if(mark.ghost>.01f)form(e,mark.lastShape,b,v*mark.ghost);
        form(e,m.shape,b,v*(1-mark.ghost));
        if(!m.on)continue;
        const auto id=c.Id(names[e]);
        // a circle is hit and marked on its own square, everything else on its line
        const bool round=Fraction(e)&&m.shape==Circle;
        const float radius=m.diameter*.896f*s/2;
        const Box disc{b.x+b.w/2-radius,b.y+b.h/2-radius,2*radius,2*radius},hit=(round?disc:b).Grow(1);
        if((idle||(r.carried==e&&!r.moved))&&c.Hot(hit))c.Focus(round?disc.Grow(3.1f):Box{b.x-3.5f,b.y-1.4f,b.w+7,b.h+2.8f});
        if(c.Click(hit)){
            r.carried=e;r.team=tab;r.moved=false;
            r.press=mouse;
            r.grab={b.x-mouse.x,b.y-mouse.y};
        }
        if(r.carried==e&&r.team==tab&&!r.moved&&!io.MouseDown[0]&&c.live){
            // pressed and released without moving: settings of this element
            r.carried=-1;
            c.Open(id,!Fraction(e)||m.shape==Text?Box{b.x+1.5f,b.y-.9f,b.w-5.7f,b.h}:Box{b.x-.8f,b.y+1.6f,b.w-5.7f,b.h},6.6f);
        }
        c.Popup(id,198.6f,icon::hexgear,names[e],[this,&team,e](Rows& o){MarkerRows(o,team,e);});
    }
    // the boxes and the skeleton are only hit on their lines
    auto near=[&](ImVec2 a,ImVec2 b){
        const ImVec2 m=io.MousePos,q=ImLineClosestPoint(a,b,m);
        return std::hypot(q.x-m.x,q.y-m.y)<4.6f*c.z;
    };
    const Box stage{areaLeft-.5f,120,areaRight-areaLeft+1.5f,tray-121};
    int touched=-1;
    if(idle&&!r.active&&c.Hot(stage)&&!r.taken){
        const ImVec2 p[]{c.P(box.x,box.y),c.P(box.Right(),box.y),c.P(box.Right(),box.Bottom()),c.P(box.x,box.Bottom())};
        if(team.markers[Box2D].on)for(int i=0;i<4;i++)if(near(p[i],p[(i+1)%4]))touched=Box2D;
        if(touched<0&&team.markers[Box3D].on){
            ImVec2 q[8];
            for(int i=0;i<8;i++)q[i]=figure.Project({i&1?.28f:-.28f,i&2?1.f:0.f,(i&4?.14f:-.14f)-Figure::axis});
            for(int i=0;i<8;i++)for(int bit:{1,2,4})if(!(i&bit)&&near(q[i],q[i|bit]))touched=Box3D;
        }
        if(touched<0&&team.markers[Skeleton].on)for(const auto& limb:limbs)
            if(near(figure.Project(bones[limb[0]]),figure.Project(bones[limb[1]])))touched=Skeleton;
    }
    if(touched>=0){
        c.Focus(stage);
        if(c.Click(stage)){
            r.carried=touched;r.team=tab;r.moved=false;
            r.press=mouse;
        }
    }
    for(int e:{Box2D,Box3D,Skeleton}){
        const auto id=c.Id(names[e]);
        if(r.carried==e&&r.team==tab&&!r.moved&&!io.MouseDown[0]&&c.live&&team.markers[e].on){
            r.carried=-1;
            c.Open(id,{mouse.x-3.4f,mouse.y-.7f,0,2.5f},6.6f);
        }
        c.Popup(id,198.6f,icon::hexgear,names[e],[this,&team,e](Rows& o){MarkerRows(o,team,e);});
    }

    // a drag on the free area turns the figure
    const auto spin=c.Id("turn");
    if(c.Click(stage)){r.active=spin;r.press=mouse;r.turnStart=g.turnGoal;}
    if(r.active==spin)g.turnGoal=r.turnStart+(mouse.x-r.press.x)*.01524f;

    // The tray hides at once while it is the bin and comes back at once above the fading red.
    if(const float bin=c.Ease(c.Id("bin"),trash?1.f:0.f,motion::zone);bin>.01f){
        c.Fill(bay,alpha(rgb(96,32,30),bin),5);
        c.Icon(bay.x+bay.w/2,bay.y+bay.h/2,icon::trash,alpha(rgb(255,236,234),bin),15.5f);
    }
    if(!trash){
        const Box head{areaLeft,title-12.5f,areaRight-areaLeft+1,25};
        const bool over=c.Hot(head);
        c.Fill(head,rgb(10,10,10,120),6);
        c.Text(553,title,"ESP elements",mix(light,coral,c.Ease(c.Id("title"),over?1.f:0.f,motion::label)),Small);
        const float flip=c.Ease(c.Id("flip"),team.tray?-1.f:1.f,motion::tray);
        c.Chevron(835.5f,title,8.4f,flip,coral,true);
        if(idle&&over)c.Focus(head);
        if(c.Click(head))team.tray=!team.tray;
        const float open=unit(lift/24);
        auto below=c;
        below.Clip({x+1,title+12.5f,w-2,y+h-1-title-12.5f});
        for(int i=0;i<count;i++){
            const int e=chips[i].element;
            Box b=chips[i].box;
            b.y=title+14.5f+24.5f*chips[i].row;
            const bool hot=team.tray&&c.Hot(b);
            const float v=c.Ease(c.Id(names[e])+1,hot?1.f:0.f,motion::label);
            below.Fill(b,alpha(rgb(10,10,10,120),open),4);
            below.Text(b.x+7.3f,b.y+10.6f,names[e],alpha(mix(light,coral,v),open),Small);
            if(hot&&(idle||(r.carried==e&&!r.moved)))c.Focus(b,-.5f);
            if(team.tray&&c.Click(b)){
                r.carried=e;r.team=tab;r.moved=false;
                r.press=mouse;
                // labels hang centred on the pointer, the boxes and the skeleton have no label
                const auto room=Placeable(e)?Natural(c,team,e):ImVec2{};
                r.grab={-room.x*s/2,-room.y*s/2};
            }
        }
        below.Pop();
    }

    if(r.carried<0||r.team!=tab||!c.live)return;
    if(!r.moved&&std::hypot(mouse.x-r.press.x,mouse.y-r.press.y)>io.MouseDragThreshold/c.z)r.moved=true;
    const int e=r.carried;
    if(r.moved&&!trash){
        if(zone>=0){
            const int symbol[]{icon::arrow_left,icon::arrow_right,icon::arrow_up,icon::arrow_down};
            c.Icon(gap.arrow.x,gap.arrow.y,symbol[gap.near<0?(zone==Top?Top:Bottom):gap.way],alpha(rgb(232,92,84),lit[zone]),10);
        }
        if(Placeable(e)){
            const auto room=Natural(c,team,e);
            form(e,team.markers[e].shape,{mouse.x+r.grab.x,mouse.y+r.grab.y,room.x*s,room.y*s},1);
        }else c.Text(mouse.x,mouse.y,names[e],coral,Small,.5f);
    }
    if(io.MouseDown[0])return;
    // dropped
    if(r.moved){
        if(trash)Attach(team,-1-e);
        else if(zone>=0)Attach(team,e,zone,gap.near,gap.way);
        else if(!Placeable(e)&&!team.markers[e].on&&mouse.y<tray&&mouse.y>110&&mouse.x>areaLeft)Attach(team,e);
    }
    r.carried=-1;
    r.moved=false;
}
}
