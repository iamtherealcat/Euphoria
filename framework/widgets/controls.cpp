#include "../headers/widgets.hpp"

namespace euphoria {
namespace {
constexpr ImU32 well=rgb(10,10,10,110),rim=rgb(255,255,255,13),openRim=rgb(214,150,144),sheet=rgb(18,18,18);
}

Layer* Runtime::Find(ImGuiID id){
    for(auto& layer:layers)if(layer.id==id)return &layer;
    return nullptr;
}
void Runtime::Open(Layer layer){
    Close(layer.depth);
    std::erase_if(layers,[&](const Layer& l){return l.id==layer.id;});
    layers.push_back(layer);
}
void Runtime::Close(int depth){
    // popups inside a closing one are gone at once, only the outermost fades
    int outer=INT_MAX;
    for(const auto& layer:layers)if(layer.open&&layer.depth>=depth)outer=std::min(outer,layer.depth);
    for(auto& layer:layers)if(layer.open&&layer.depth>=depth){
        layer.open=false;
        if(layer.depth>outer)layer.time=0;
    }
}
void Runtime::Begin(){
    const auto& io=ImGui::GetIO();
    for(auto& layer:layers)layer.time=euphoria::unit(layer.time+(layer.open?io.DeltaTime/layer.in:-io.DeltaTime/layer.out));
    std::erase_if(layers,[](const Layer& l){return !l.drawn||(!l.open&&l.time<=0);});
    for(auto& layer:layers)layer.drawn=false;
    swallow=false;
    // A click beside an open popup closes it and reaches nothing else.
    if(ImGui::IsMouseClicked(0)&&!listening){
        int keep=0;
        for(const auto& layer:layers)if(layer.open&&layer.rect.Contains(io.MousePos))keep=std::max(keep,layer.depth);
        for(const auto& layer:layers)swallow|=layer.open&&layer.depth>keep;
        if(swallow)Close(keep+1);
    }
    if(!listening&&ImGui::IsKeyPressed(ImGuiKey_Escape,false)){
        Layer* top=nullptr;
        for(auto& layer:layers)if(layer.open&&(!top||layer.depth>top->depth))top=&layer;
        if(top)top->open=false;
    }
}

void Canvas::Open(ImGuiID id,Box anchor,float gap)const{
    Layer layer;
    layer.id=id;
    layer.depth=depth+1;
    const ImVec2 p=P(anchor.Right(),anchor.Bottom()+gap);
    layer.corner={(p.x-run->origin.x)/run->unit,(p.y-run->origin.y)/run->unit};
    run->Open(layer);
}
bool Canvas::Opened(ImGuiID id)const{
    const auto* layer=run->Find(id);
    return layer&&layer->open;
}
namespace {
// Draws later on a layer of its own and puts the sheet below. draw() returns the height it needed.
void Float(const Canvas& owner,ImGuiID id,float width,std::function<float(Canvas&)> draw){
    auto* layer=owner.run->Find(id);
    if(!layer)return;
    layer->drawn=true;
    owner.run->jobs.push_back([c=owner,id,width,draw=std::move(draw)]()mutable{
        auto* run=c.run;
        auto* own=run->Find(id);
        if(!own)return;
        const float shown=own->Shown();
        c.depth=own->depth;
        c.seed=id;
        c.opacity*=shown;
        c.live=c.live&&own->open;
        c.z=run->unit;
        c.pos={run->origin.x+(own->corner.x-width)*c.z,run->origin.y+(own->corner.y-own->slide*(1-shown))*c.z};
        c.clip={-FLT_MAX,-FLT_MAX,FLT_MAX,FLT_MAX};
        run->splitter.Split(c.dl,2);
        run->splitter.SetCurrentChannel(c.dl,1);
        const float height=draw(c);
        run->splitter.SetCurrentChannel(c.dl,0);
        c.Fill({0,0,width,height},sheet,6);
        run->splitter.Merge(c.dl);
        // drawing may have opened a nested popup, which moves the list in memory
        if((own=run->Find(id)))own->rect={c.P(0,0),c.P(width,height)};
    });
}
}
void Canvas::Popup(ImGuiID id,float width,int symbol,const char* title,const Options& content,float inset)const{
    if(!run->Find(id))return;
    Float(*this,id,width,[width,symbol,title,content,inset](Canvas& c){
        c.Icon(inset,12.7f,symbol,coral,12.3f);
        c.Text(inset+11.6f,12.8f,title,light,Small);
        Rows rows{c,0,31.1f,width,8.2f,4,8.3f};
        content(rows);
        return rows.y+7.5f;
    });
}
void Canvas::List(ImGuiID id,int& index,const char* const* names,int count)const{
    if(!run->Find(id))return;
    float width=0;
    for(int i=0;i<count;i++)width=std::max(width,Width(names[i],Body));
    Float(*this,id,width+13.3f+14,[&index,names,count,width](Canvas& c){
        for(int i=0;i<count;i++){
            const Box b{7,7+28.f*i,width+13.3f,28};
            const bool hot=c.Hot(b);
            if(i==index)c.Fill({b.x,b.y-.5f,b.w,b.h+1},rgb(119,58,53),3);
            else if(hot)c.Fill(b,rgb(255,255,255,12),3);
            c.Text(b.x+6.6f,b.y+14.6f,names[i],light);
            if(hot)c.Focus(b);
            if(c.Click(b)){index=i;c.run->Close(c.depth);}
        }
        return 14+28.f*count;
    });
}

void Canvas::Switch(ImGuiID id,float right,float y,bool on)const{
    const float v=Ease(id,on?1.f:0.f,motion::toggle);
    const Box b{right-28,y-7.7f,28,15.4f};
    Fill(b,well,7.7f);
    Frame(b,rim,7.7f,.8f);
    if(v>0){
        Fill(b,alpha(rgb(250,105,91),v),7.7f);
        Frame(b,alpha(rgb(255,162,152),v*.75f),7.7f,.8f);
    }
    const float x=lerp(b.x+7.7f,b.Right()-7.8f,v);
    if(v>.02f)Shade(x,y,4.8f,2.6f,.42f*v);
    Disc(x,y,4.85f,mix(rgb(165,165,164),white,v));
}
bool Canvas::Dot(ImGuiID id,float x,float y,float r,const char* title,Color& color,const Box* row)const{
    const Box b=row?*row:Box{x-12.5f,y-12.5f,25,25},reach=row?Rows::Reach(b):b;
    const bool hot=Hot(reach);
    if(hot)Focus(b);
    if(Click(reach)){
        Open(id,row?Box{x-7.8f,y-6.1f,19.2f,15.6f}:Box{x-9.6f,y-7.8f,19.2f,15.6f});
        auto& pick=run->picks[id];
        ImGui::ColorConvertRGBtoHSV(color.x,color.y,color.z,pick.h,pick.s,pick.v);
        pick.old=color;
        const float start[]{pick.h,pick.s,pick.v,color.w};
        std::copy(start,start+4,pick.shown);
    }
    if(color.w<.995f){
        Disc(x,y,r,rgb(178,178,178));
        for(int i=0;i<2;i++){
            dl->PathArcTo(P(x,y),r*z,IM_PI*i,IM_PI*(i+.5f),8);
            dl->PathLineTo(P(x,y));
            dl->PathFillConvex(C(rgb(104,104,104)));
        }
    }
    Disc(x,y,r,pack(color));
    const float open=Ease(id+1,Opened(id)?1.f:0.f,18);
    Ring(x,y,r-.4f,rgb(255,255,255,32),.8f);
    if(open>0)Ring(x,y,r+.9f,alpha(openRim,open),.9f);
    Picker(id,title,color);
    return hot;
}
bool Canvas::Gear(ImGuiID id,float x,float y,const char* title,const Options& content,const Box* row)const{
    const Box b=row?*row:Box{x-12.6f,y-12.4f,25.2f,24.8f},reach=row?Rows::Reach(b):b;
    const bool hot=Hot(reach);
    if(hot)Focus(b);
    if(Click(reach))Open(id,{x-5.2f,y-10.5f,10.4f,21});
    Icon(x,y,icon::hexgear,mix(rgb(163,163,162),coral,Ease(id+1,hot?1.f:0.f,18)),12);
    Popup(id,265.5f,icon::hexgear,title,content);
    return hot;
}
bool Canvas::Choice(ImGuiID id,float right,float y,int& index,const char* const* names,int count,const Box* row)const{
    index=std::clamp(index,0,count-1);
    // width and text glide to the new entry
    const float width=Ease(id+1,Width(names[index],Body)+26.6f,20);
    auto& change=run->changes[id];
    change.Set(index,.1f);
    const Box b{right-width,y-11.5f,width,23},area=row?*row:b,reach=row?Rows::Reach(area):b;
    const bool hot=Hot(reach);
    if(hot)Focus(area);
    if(Click(reach)){
        Open(id,b,4);
        auto* layer=run->Find(id);
        layer->in=motion::listIn;layer->out=motion::listOut;layer->slide=5;
    }
    const float open=Ease(id+5,Opened(id)?1.f:0.f,22);
    Fill(b,well,5);
    Frame(b,mix(rim,openRim,open),5,.9f);
    if(change.time<1)Text(b.x+7.2f,y,names[change.from],alpha(light,1-change.time));
    Text(b.x+7.2f,y,names[index],alpha(light,change.time));
    Icon(right-9.1f,y-.2f,icon::chevron,coral,11.4f);
    List(id,index,names,count);
    return hot;
}
bool Canvas::KeyButton(ImGuiID id,float right,float y,const char* title,Bind& bind)const{
    const char* name=KeyName(bind.key);
    const float width=Ease(id+1,Width(name,Key)+34.2f,20);
    const Box b{right-width,y-11.7f,width,23.4f};
    const bool hot=Hot(b);
    if(hot)Focus(b);
    if(Click(b)){
        Open(id,{b.x,b.y,b.w-1.7f,b.h},6.4f);
        auto* layer=run->Find(id);
        layer->in=motion::keyIn;layer->out=motion::keyOut;layer->slide=9;layer->exclusive=true;
    }
    const float open=Ease(id+2,Opened(id)?1.f:0.f,18);
    Fill(b,well,6);
    Frame(b,mix(rim,openRim,open),6,.9f);
    Text(b.x+7.7f,y,name,light,Key);
    Icon(right-13.8f,y-.1f,icon::keyboard,coral,11.8f);
    KeyPopup(id,title,bind);
    return hot;
}
void Canvas::KeyPopup(ImGuiID id,const char* title,Bind& bind)const{
    if(!run->Find(id)){
        if(run->listening==id)run->listening=0;
        return;
    }
    Float(*this,id,200,[id,title,&bind](Canvas& c){
        auto* run=c.run;
        const auto& io=ImGui::GetIO();
        c.Icon(15.2f,12.7f,icon::keyboard,coral,10.8f);
        c.Text(27.1f,12.8f,title,light,Small);
        const Box field{8.6f,30.8f,183.6f,28.2f};
        const bool hot=c.Hot(field);
        const bool waiting=run->listening==id;
        if(waiting){
            // The click that started listening is still down in its own frame, so only later presses count.
            ImGuiKey found=ImGuiKey_None;
            for(int key=ImGuiKey_NamedKey_BEGIN;key<ImGuiKey_NamedKey_END&&!found;key++){
                const auto k=static_cast<ImGuiKey>(key);
                if(k>=ImGuiKey_MouseWheelX&&k<=ImGuiKey_MouseWheelY)continue;
                if(k>=ImGuiKey_ReservedForModCtrl&&k<=ImGuiKey_ReservedForModSuper)continue;
                if(ImGui::IsKeyPressed(k,false))found=k;
            }
            if(found==ImGuiKey_Escape)run->listening=0;
            else if(found){
                // a left click on the field or beside the popup only stops listening
                if(found!=ImGuiKey_MouseLeft)bind.key=found;
                run->listening=0;
                if(found==ImGuiKey_MouseLeft&&!run->Find(id)->rect.Contains(io.MousePos))run->Close(c.depth);
            }
        }else if(c.Click(field))run->listening=id;
        const float glow=c.Ease(c.Id("field"),run->listening==id?1.f:hot?.18f:0.f,18);
        c.Fill(field,mix(rgb(20,20,20),rgb(72,45,43),glow),5);
        c.Frame(field,mix(rim,openRim,run->listening==id?glow:0),5,.9f);
        c.Icon(field.x+15,field.y+14,icon::keyboard,coral,14.6f);
        c.Text(field.x+29.4f,field.y+14.3f,run->listening==id?"Press a key...":KeyName(bind.key),light);
        if(hot)c.Focus(field,-.6f);
        static constexpr const char* modes[]{"Hold","Toggle"};
        int mode=bind.hold?0:1;
        c.Segment(c.Id("mode"),{8.6f,66.2f,183.6f,28},mode,modes,2,true);
        bind.hold=mode==0;
        return 101.5f;
    });
}
void Canvas::Segment(ImGuiID id,Box b,int& index,const char* const* names,int count,bool marks)const{
    const float inset=marks?.8f:2.9f,part=(b.w-2*inset)/count,r=marks?5.f:6.f;
    Frame(b,rim,marks?6.f:8.f,.9f);
    auto edges=[&](int i){return ImVec2{b.x+inset+part*i,b.x+inset+part*(i+1)};};
    ImVec2 span=edges(index);
    if(marks)span.x=Ease(id,span.x,motion::segment),span.y=span.x+part;
    else{
        // the leading edge arrives first, the other one follows
        auto& change=run->changes[id];
        constexpr float whole=motion::partWait+motion::partA+motion::partB;
        change.Set(index,whole);
        if(change.time<1){
            const float at=change.time*whole-motion::partWait,a=unit(at/motion::partA),e=unit((at-motion::partA)/motion::partB);
            const float lead=1-(1-a)*(1-a),trail=1-(1-e)*(1-e);
            const bool right=index>change.from;
            span={lerp(change.start.x,span.x,right?trail:lead),lerp(change.start.y,span.y,right?lead:trail)};
        }
        change.now=span;
    }
    const Box bar{span.x,b.y+inset,span.y-span.x,b.h-2*inset};
    for(int i=0;i<count;i++){
        const Box half{edges(i).x,b.y,part,b.h};
        const bool hot=Hot(half);
        if(hot)Focus(half,-.5f);
        if(Click(half))index=i;
    }
    if(marks)ActiveBar(bar,1,r);
    else{
        Fill(bar,rgb(255,107,93),r);
        Frame(bar,rgb(255,150,140,90),r,.8f);
    }
    for(int pass=0;pass<2;pass++){
        // text below the moving bar is white, the rest grey
        const ImVec2 a=P(bar.x,bar.y),e=P(bar.Right(),bar.Bottom());
        if(pass)dl->PushClipRect(a,e,true);
        for(int i=0;i<count;i++){
            const auto s=edges(i);
            const float lift=pass?0:Ease(id+10+i,Hot({s.x,b.y,part,b.h})?1.f:0.f,16);
            Text((s.x+s.y)/2,b.y+b.h/2,names[i],pass?white:mix(rgb(158,158,157),rgb(226,225,224),lift),Body,.5f);
        }
        if(pass)dl->PopClipRect();
    }
}
bool Canvas::Button(ImGuiID id,Box b,const char* text)const{
    const bool hot=Hot(b);
    const float v=Ease(id,hot?1.f:0.f,18);
    Fill(b,mix(well,rgb(34,31,30),v),5);
    Frame(b,rim,5,.9f);
    Text(b.x+b.w/2,b.y+b.h/2,text,light,Body,.5f);
    if(hot)Focus(b);
    return Click(b);
}
void Canvas::Edit(ImGuiID id,Box b,char* buffer,size_t size,const char* hint)const{
    const bool hot=Hot(b);
    auto* font=menu->assets.fonts[Body]?menu->assets.fonts[Body]:ImGui::GetFont();
    ImGui::PushID(static_cast<int>(id));
    const bool typing=ImGui::GetActiveID()==ImGui::GetID("##text");
    const float v=Ease(id,typing?1.f:0.f,18);
    Fill(b,well,5);
    Frame(b,mix(rim,openRim,v),5,.9f);
    if(!buffer[0]&&!typing)Text(b.x+7,b.y+b.h/2,hint,dim);
    if(live&&opacity>.5f){
        // the editing itself (caret, selection, clipboard) stays with ImGui
        const float px=faceSize[Body]*z,scale=px/font->FontSize;
        ImGui::PushFont(font);
        ImGui::SetWindowFontScale(scale);
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,ImVec2{7*z,std::max(0.f,(b.h*z-px)/2)});
        ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize,0);
        for(auto which:{ImGuiCol_FrameBg,ImGuiCol_FrameBgHovered,ImGuiCol_FrameBgActive,ImGuiCol_NavCursor})ImGui::PushStyleColor(which,0);
        ImGui::PushStyleColor(ImGuiCol_Text,C(light));
        ImGui::PushStyleColor(ImGuiCol_TextSelectedBg,C(rgb(255,107,93,90)));
        ImGui::SetCursorScreenPos(P(b.x,b.y));
        ImGui::SetNextItemWidth(b.w*z);
        ImGui::InputText("##text",buffer,size);
        ImGui::PopStyleColor(6);
        ImGui::PopStyleVar(2);
        ImGui::SetWindowFontScale(1);
        ImGui::PopFont();
    }
    ImGui::PopID();
    if(hot)Focus(b);
}

void Canvas::Header(Box b,float r,int symbol,const char* title,const char* note)const{
    Glow({b.x,b.y,std::min(b.w,222.f),b.h},r,rgb(255,107,93,120));
    Icon(b.x+25,b.y+25,symbol,coral,21.6f);
    Text(b.x+44.5f,b.y+(note?18.8f:25),title,rgb(245,244,243),Title);
    if(note)Text(b.x+44.5f,b.y+31,note,quiet,Small);
}
void Canvas::Plate(Box b,int symbol,const char* title,const char* note)const{
    constexpr float r=8;
    Fill(b,plate,r);
    Header({b.x,b.y,b.w,Group::head},r,symbol,title,note);
    Line(b.x+1,b.y+Group::head+.3f,b.Right()-1,b.y+Group::head+.3f,rgb(255,255,255,20),1);
    Frame(b,rgb(255,255,255,14),r,1);
}

void Rows::Toggle(const char* name,bool& on,const Extra& extra){
    const auto id=c.Id(name);
    const Box area=Area(row);
    const float middle=y+row/2,right=x+w-pad+.8f,level=middle+.3f;
    float next=right-28-14.3f;
    bool taken=false;
    const Box reach=Reach(area);
    const bool hot=c.Hot(reach);
    if(hot)c.Focus(area);                 // a control further right overrides this
    if(extra.bind)taken|=c.KeyButton(id+100,right-28-14.2f,level,name,*extra.bind);
    if(extra.choice)taken|=c.Choice(id+200,right-28-14.2f,level,*extra.choice,extra.names,extra.count);
    if(extra.color){taken|=c.Dot(id+300,next,level,dot,name,*extra.color);next-=23;}
    if(extra.options)taken|=c.Gear(id+400,next,level,name,extra.options);
    if(!taken&&c.Click(reach))on=!on;
    const float v=c.Ease(id+1,on||extra.bind||(hot&&!taken)?1.f:0.f,motion::label);   // rows with a key keep a light name
    c.Text(x+pad,middle,name,mix(dim,light,v));
    c.Switch(id,right,level,on);
    y+=row;
}
void Rows::Slider(const char* name,float& value,float low,float high,const char* format){
    const auto id=c.Id(name);
    const Box area=Area(track);
    const float left=x+pad,length=w-2*pad,line=y+30.4f;
    // only the track takes the pointer, the marks still go around the whole row
    const Box grab{left,line-7,length,14};
    const bool hot=c.Hot(grab);
    if(c.Click(grab))c.run->active=id;
    const bool held=c.run->active==id;
    if(held)value=low+(high-low)*unit((c.Mouse().x-left-4.8f)/(length-9.6f));
    if(hot||held)c.Focus(area);
    // the number runs along with the knob
    const float v=c.Ease(id,unit((value-low)/(high-low)),motion::slider),knob=left+4.8f+v*(length-9.6f);
    char text[32];
    std::snprintf(text,sizeof(text),format,std::abs(v-(value-low)/(high-low))<1e-3f?value:low+(high-low)*v);
    c.Text(left,y+11.6f,name,light);
    c.Text(left+length,y+11.6f,text,light,Body,1);
    c.Fill({left,line-3.7f,length,7.4f},well,3);
    c.Frame({left,line-3.7f,length,7.4f},rim,3,.8f);
    if(knob-left>5.2f){
        c.Fill({left,line-3.8f,knob-left,7.6f},coral,3);
        const ImU32 clear=c.C(rgb(90,20,16,0)),dark=c.C(rgb(90,20,16,120));
        c.dl->AddRectFilledMultiColor(c.P(std::max(left+2,knob-11),line-3.8f),c.P(knob-4,line+3.8f),clear,dark,dark,clear);
    }
    const Box grip{knob-4.85f,line-6.9f,9.7f,13.8f};
    c.Fill(grip,rgb(252,252,252),2);
    for(int i=-1;i<2;i++)c.Line(grip.x+2.3f,line+i*2.5f,grip.Right()-2.3f,line+i*2.5f,rgb(120,118,118),.9f);
    y+=track;
}
void Rows::Swatch(const char* name,Color& color){
    const Box area=Area(row);
    c.Text(x+pad,y+row/2,name,light);
    c.Dot(c.Id(name)+300,x+w-pad-9.4f,y+row/2,8.3f,name,color,&area);
    y+=row;
}
void Rows::Select(const char* name,int& index,const char* const* names,int count){
    const Box area=Area(row);
    c.Text(x+pad,y+row/2,name,light);
    c.Choice(c.Id(name)+200,x+w-pad,y+row/2,index,names,count,&area);
    y+=row;
}
void Rows::Gear(const char* name,const Options& options){
    const Box area=Area(row);
    c.Text(x+pad,y+row/2,name,light);
    c.Gear(c.Id(name)+400,x+w-pad-15.3f,y+row/2,name,options,&area);
    y+=row;
}
void Rows::Segment(const char* name,int& index,const char* const* names,int count){
    c.Text(x+pad,y+11.6f,name,light);
    c.Segment(c.Id(name),{x+pad,y+22,w-2*pad,34.8f},index,names,count,false);
    y+=61;
}
bool Rows::Danger(const char* name){
    const Box b{x+3,y+3.8f,w-6,27.3f};
    const bool hot=c.Hot(b);
    const float v=c.Ease(c.Id(name),hot?1.f:0.f,18);
    c.Fill(b,mix(danger,rgb(126,38,37),v),4);
    const float width=c.Width(name,Body);
    const float left=b.x+(b.w-width-19)/2;
    c.Icon(left+5.2f,b.y+13.2f,icon::trash,dangerText,13.5f);
    c.Text(left+19,b.y+14.2f,name,dangerText);
    if(hot)c.Focus(b);
    y+=33.6f;
    return c.Click(b);
}

Group::Group(const Canvas& canvas,const char* scope,float left,float& at,float width,int s,const char* heading,const char* text,bool tight)
    :Rows{canvas.In(scope),left,at+head+(tight?2.f:5.4f),width},cursor(at),top(at),bottom(tight?2.6f:7.1f),symbol(s),title(heading),note(text){
    c.run->splitter.Split(c.dl,2);
    c.run->splitter.SetCurrentChannel(c.dl,1);
}
Group::~Group(){
    const float end=std::max(y+bottom,least);
    c.run->splitter.SetCurrentChannel(c.dl,0);
    c.Plate({x,top,w,end-top},symbol,title,note);
    c.run->splitter.Merge(c.dl);
    cursor=end+gap;
}

const char* KeyName(ImGuiKey key){
    switch(key){
        case ImGuiKey_None:return "None";
        case ImGuiKey_MouseLeft:return "Mouse 1";
        case ImGuiKey_MouseRight:return "Mouse 2";
        case ImGuiKey_MouseMiddle:return "Mouse 3";
        case ImGuiKey_MouseX1:return "Mouse 4";
        case ImGuiKey_MouseX2:return "Mouse 5";
        default:return ImGui::GetKeyName(key);
    }
}
}
