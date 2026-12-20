#pragma once
#include "ui_alignment.hpp"
#include "hud_menu_icons.hpp"
#include "../../shared/field_landmarks.hpp"
#include "../../shared/field_discovery.hpp"
#include "../../shared/resident_quest_map.hpp"
#include "resident_experience_hud.hpp"
#include <string>
class FieldMapPanel {
    bool open_=false,mDown_=false,ready_=false,wide_=false;
    int armed_=0;
    sf::Texture terrain_;
    static void box(sf::RenderTarget& target,sf::FloatRect r,sf::Color color) {
        sf::RectangleShape s({r.width,r.height});s.setPosition(r.left,r.top);s.setFillColor(color);
        s.setOutlineColor({130,86,54});s.setOutlineThickness(2);target.draw(s);
    }
    static void text(sf::RenderTarget& target,const sf::Font& font,const sf::String& value,sf::FloatRect r,unsigned size=20) {
        PixelText t(value,font,size);t.setFillColor({72,46,37});centerText(t,r);target.draw(t);
    }
    bool prepare(bool wide) {
        if(ready_ && wide_==wide) return true;
        wide_=wide;
        const int pixels=wide?432:256;
        sf::Image image;image.create(pixels,pixels);
        for(int y=0;y<pixels;++y) for(int x=0;x<pixels;++x) {
            sf::Color color;
            // Include thin obstacles and every fourth trail without nearest-sample aliasing.
            const auto sample=[pixels](int pixel,int extent) {
                const int begin=pixel*extent/pixels, end=(pixel+1)*extent/pixels;
                const int crossing=(begin+31)/32*32;
                return crossing<end ? crossing : (begin+end)/2;
            };
            const int tx=wide?sample(x,world_regions::fieldWidth):x;
            const int ty=wide?sample(y,world_regions::fieldHeight):y;
            auto tile=field_terrain::at(tx,ty);
            if(wide && tile==field_terrain::Tile::Trail && tx%128 && ty%128)
                tile=field_terrain::Tile::Grass;
            switch(tile) {
            case field_terrain::Tile::Grass: color={126,179,92};break;
            case field_terrain::Tile::Trail: color={228,195,121};break;
            case field_terrain::Tile::Water: color={79,151,220};break;
            case field_terrain::Tile::Bridge: color={182,135,76};break;
            default: color={116,101,76};break;
            }
            image.setPixel(x,y,color);
        }
        ready_=terrain_.loadFromImage(image);terrain_.setSmooth(false);return ready_;
    }
    static void marker(sf::RenderTarget& target,sf::Vector2f p,sf::Color color,float radius=5) {
        sf::RectangleShape s({radius*2,radius*2});s.setOrigin(radius,radius);s.setPosition(p);s.setFillColor(color);
        s.setOutlineColor({72,46,37});s.setOutlineThickness(2);target.draw(s);
    }
public:
    inline static const sf::FloatRect entry=hud_menu::entry(hud_menu::Icon::Map),closeButton{737,611,58,58};
    inline static const sf::FloatRect mapArea{105,160,432,432};
    bool visible() const { return open_; }
    void reset() { open_=mDown_=false;armed_=0; }
    void regionChanged(world_regions::Position p) { if(p.region!=world_regions::Id::SunnyPeak) reset(); }
    static sf::Vector2f mapPoint(world_regions::Position p,bool wide=true) {
        if(p.region!=world_regions::Id::SunnyPeak || !world_regions::valid(p)) return {-1,-1};
        return {mapArea.left+(p.x+.5f)*mapArea.width/(wide?world_regions::fieldWidth:256),mapArea.top+(p.y+.5f)*mapArea.height/(wide?world_regions::fieldHeight:256)};
    }
    bool handle(const sf::Event& event,sf::Vector2f mouse,world_regions::Position p,bool blocked,bool connected) {
        const bool wasOpen=open_;
        if(event.type==sf::Event::LostFocus) { armed_=0;mDown_=false; }
        if(event.type==sf::Event::KeyReleased && event.key.code==sf::Keyboard::M) mDown_=false;
        bool freshM=false;
        if(event.type==sf::Event::KeyPressed && event.key.code==sf::Keyboard::M) {freshM=!mDown_;mDown_=true;}
        if(!connected || p.region!=world_regions::Id::SunnyPeak || !world_regions::valid(p)) {open_=false;armed_=0;return wasOpen;}
        if(open_) {
            if(freshM || (event.type==sf::Event::KeyPressed && event.key.code==sf::Keyboard::Escape)) open_=false;
            if(event.type==sf::Event::MouseButtonPressed && event.mouseButton.button==sf::Mouse::Left) armed_=closeButton.contains(mouse)?2:0;
            if(event.type==sf::Event::MouseButtonReleased && event.mouseButton.button==sf::Mouse::Left) {if(armed_==2 && closeButton.contains(mouse))open_=false;armed_=0;}
            return true;
        }
        if(blocked) {armed_=0;return false;}
        if(event.type==sf::Event::MouseButtonPressed && event.mouseButton.button==sf::Mouse::Left) armed_=entry.contains(mouse)?1:0;
        bool clicked=false;
        if(event.type==sf::Event::MouseButtonReleased && event.mouseButton.button==sf::Mouse::Left) {clicked=armed_==1 && entry.contains(mouse);armed_=0;}
        if(freshM || clicked) {open_=true;return true;}
        return false;
    }
    void drawEntry(sf::RenderTarget& target,const sf::Font& font,bool disabled,const field_discovery::Record& record={}) const {
        (void)record;hud_menu::icons().draw(target,font,hud_menu::Icon::Map,disabled,armed_==1);
    }
    void draw(sf::RenderTarget& target,const sf::Font& font,world_regions::Position p,const field_discovery::Record& record={},int goal=0,const resident_quest_log::Snapshot& log={}) {
        if(!open_) return;
        const bool quest=log.active && log.goal.questId!=0;if(quest)goal=resident_quest_map::marker(log.goal);
        sf::RectangleShape dim({900,800});dim.setFillColor({25,24,19,155});target.draw(dim);
        box(target,{70,90,760,600},{255,248,228});
        text(target,font,L"Sunny Peak \uD0D0\uD5D8 \uC9C0\uB3C4",{90,105,720,36},27);
        if(quest)text(target,font,sf::String(log.pinned?L"추적: ":L"의뢰: ")+questGoalText(log.goal,p),{90,141,720,18},14);
        const bool wide=p.x>=256 || p.y>=256;
        if(prepare(wide)) {
            sf::Sprite map(terrain_);map.setPosition(mapArea.left,mapArea.top);map.setScale(mapArea.width/terrain_.getSize().x,mapArea.height/terrain_.getSize().y);target.draw(map);
        }
        for(const auto& landmark:field_landmarks::all) {
            const auto pt=mapPoint({world_regions::Id::SunnyPeak,landmark.x,landmark.y},wide);
            if(!wide && landmark.id==goal) {
                sf::RectangleShape ring({34,34});ring.setOrigin(17,17);ring.setPosition(pt);ring.setFillColor(sf::Color::Transparent);
                ring.setOutlineColor({124,62,20});ring.setOutlineThickness(3);target.draw(ring);
            }
            marker(target,pt,record.visited(landmark.id)?sf::Color(146,190,113):sf::Color(242,212,155),wide?3:7);
            const float labelLeft=std::clamp(pt.x-60.f,mapArea.left,mapArea.left+mapArea.width-120.f);
            if(!wide) text(target,font,landmark.name,{labelLeft,pt.y+10,120,18},13);
            text(target,font,landmark.name,{555,260+(landmark.id-1)*52.f,250,28},19);
            sf::String status=record.visited(landmark.id)?L"방문 완료":L"아직 미방문";
            if(landmark.id==goal){using K=resident_quest_log::GoalKind;status=quest?(log.goal.kind==K::Inspect?L"조사 목표":log.goal.kind==K::Experience?L"체험 목표":L"방문 목표"):L"목표";status+=record.visited(landmark.id)?L" / 방문 완료":L" / 미방문";}
            text(target,font,status,{555,288+(landmark.id-1)*52.f,250,20},15);
        }
        marker(target,mapPoint({world_regions::Id::SunnyPeak,10,12},wide),{191,140,77},wide?2:6);
        if(world_regions::valid(p) && p.region==world_regions::Id::SunnyPeak) {
            const auto pt=mapPoint(p,wide);
            sf::RectangleShape player({22,22});player.setOrigin(11,11);player.setPosition(pt);
            player.setFillColor(sf::Color::Transparent);player.setOutlineColor({45,83,158});player.setOutlineThickness(3);target.draw(player);
        }
        text(target,font,L"\uD30C\uB780 \uD14C\uB450\uB9AC: \uB0B4 \uC704\uCE58",{555,165,250,30},19);
        text(target,font,L"\uAC08\uC0C9 \uC810: \uAC70\uC810 \uCD9C\uAD6C",{555,205,250,30},19);
        text(target,font,sf::String(L"\uD0D0\uD5D8 ")+std::to_string(record.count())+" / 5",{555,540,250,30},22);
        hud_menu::icons().drawClose(target,closeButton,armed_==2);
    }
};
