#pragma once
#include "breach.h"
#include "floor_view.h"
namespace breach {
// Hit-test the last presented frame. The volume control stays on the bezel.
inline Input unproject(Input in,const View &v,const Life *s=nullptr){
    if(in.x<0||in.button||(in.x<28&&in.y>=98))return in;
    auto local=[&](Offset o){return Input{in.x-o.x,false,in.y-o.y};};
    auto moon=local(v.window()),rack=local(v.rack),pet=local(v.pet);
    if(s && s->home.glass>.45f && std::abs(in.x-s->x)<27 && in.y>30 && in.y<=105)
        return {int(s->x),false,80,s->z};
    if(rack.x>=67&&rack.x<135&&rack.y>=12&&rack.y<=40)return rack;
    auto lamp=local(v.lamp());
    if(s && s->studio.pieces[Studio::Lamp] && std::abs(lamp.x)<=9 && lamp.y>=-9 && lamp.y<=13)
        return {16,false,66,0,Studio::Lamp};
    if(moon.x>=14&&moon.x<=46&&moon.y>=25&&moon.y<=48)return moon;
    if(s){
        FloorView body(v,s->z);
        float hitX=(in.x-body.center)/body.scale+80;
        float hitY=(in.y-body.feet)/body.scale+95;
        auto pillow=local(v.mattress()),seat=local(v.seat(1));
        auto foot=v.point(65,95),head=v.point(30,85,11);
        bool bed=in.x>=std::min(head.x,v.point(30,95).x) && in.x<=std::max(foot.x,v.point(65,85).x)
            && in.y>=head.y && in.y<=foot.y;
        if(s->bedTime>0 && (bed || (std::abs(pillow.x)<=21&&pillow.y>=-24&&pillow.y<=6)))
            return {pillow.x+46,false,pillow.y+80,0};
        if(bed && (s->z>0 || std::abs(hitX-s->x)>16 || hitY<66 || hitY>96))
            return {int(Life::bedsideX),false,pet.y,0,Studio::Bed};
        auto desk=local(v.desk()),chest=local(v.chest());
        if(s->seat>.75f && std::abs(seat.x)<=12 && std::abs(seat.y+10)<=11)
            return {int(s->x),false,80,0};
        if(s->studio.pieces[Studio::Desk] && desk.x>=-17 && desk.x<=16 && desk.y>=-31 && in.y<=v.point(104,88,12).y &&
           (std::abs(hitX-s->x)>15 || hitY<66 || hitY>96))
            return {103,false,60,0,Studio::Desk};
        if((s->station()||s->studio.pieces[Studio::Storage]) && std::abs(chest.x)<=10 && chest.y<=0 &&
           chest.y>=(s->station()?-32:(s->studio.pieces[Studio::Storage]>>4)==5?-17:-25) &&
           (FloorView::depth(s->z)<94 || std::abs(hitX-s->x)>15 || hitY<66))
            return {132,false,76,0,Studio::Storage};
        if(pet.x>=140)return {std::min(W-1,pet.x),false,pet.y};
        if(std::abs(hitX-s->x)<=18&&hitY>62&&hitY<=96)
            return {int(std::round(hitX)),false,int(std::round(hitY)),s->z};
        float z=FloorView::depthAt(v,in.y);
        FloorView target(v,z);
        return {std::clamp(int(std::round((in.x-target.center)/target.scale+80)),0,139),
                false,std::max(pet.y,49),z};
    }
    pet.x=std::clamp(pet.x,0,W-1);
    if(pet.x>=67&&pet.x<135&&pet.y>=12&&pet.y<=40)pet.y=41;
    if(pet.x>=14&&pet.x<=46&&pet.y>=25&&pet.y<=48)pet.y=49;
    return pet;
}
}
