#pragma once
#include <SFML/Graphics.hpp>
#include <filesystem>
#include <array>
#include "../../shared/world_layout.hpp"
#include "../../shared/field_pickups.hpp"
#include "ui_alignment.hpp"
#include "field_renderer.hpp"
#include "field_lighting.hpp"

class ClubhouseRenderer {
    sf::Texture texture_;
    sf::Texture outdoor_;
    sf::Texture outdoorEastEdge_;
    sf::Texture outdoorSouthEdge_;

    bool loadOutdoorEdges(const sf::Image& field) {
        // Continue the baked canopy and cliff on either side of the three-tile exit.
        // Silhouette widths are in source pixels, one control point per tile row.
        constexpr std::array<int,19> widths{{29,26,32,26,19,10,4,0,0,0,0,7,18,30,31,24,28,23,15}};
        constexpr unsigned width=32;
        sf::Image edge;
        edge.create(width,field.getSize().y,sf::Color::Transparent);
        for(unsigned y=0;y<field.getSize().y;++y) {
            const auto row=y/16;
            if(row>=8 && row<=10) continue;
            const int reach=(widths[row]*(16-y%16)+widths[row+1]*(y%16))/16;
            for(unsigned x=0;x<width;++x) {
                // Stagger the last few pixels so the map texture ends in small clumps.
                const int taper=reach-static_cast<int>(x);
                const unsigned dither=(x*13+y*7+(y/3)*5)%7;
                if(taper<=0 || (taper<7 && dither>=static_cast<unsigned>(taper))) continue;
                edge.setPixel(x,y,field.getPixel(field.getSize().x-1-x,y));
            }
        }
        if(!outdoorEastEdge_.loadFromImage(edge)) return false;
        outdoorEastEdge_.setSmooth(false);
        sf::Image south;
        constexpr unsigned length=24;
        south.create(field.getSize().x+width,length,sf::Color::Transparent);
        for(unsigned x=0;x<south.getSize().x;++x) {
            // Extend the cliff foot unevenly and taper it around the southeast corner.
            const int reach=x<field.getSize().x
                ? 12+static_cast<int>((x/5+x/17)%9)
                : (static_cast<int>(south.getSize().x-x)-10)*2/3;
            for(unsigned y=0;y<length;++y) {
                const int taper=reach-static_cast<int>(y);
                if(taper<=0 || (taper<6 && (x*7+y*11+x/3)%6>=static_cast<unsigned>(taper))) continue;
                const unsigned sourceY=field.getSize().y-1-y;
                const auto color=x<field.getSize().x ? field.getPixel(x,sourceY) : edge.getPixel(x-field.getSize().x,sourceY);
                south.setPixel(x,y,color);
            }
        }
        if(!outdoorSouthEdge_.loadFromImage(south)) return false;
        outdoorSouthEdge_.setSmooth(false);
        return true;
    }
    sf::Texture regionNames_;
    sf::Texture sunnyName_;
    FieldRenderer field_;
    mutable field_lighting::TerrainLight light_;
public:
    const FieldRenderer& fieldRenderer() const { return field_; }
    bool load(const std::string& path) {
        if(!regionNames_.loadFromFile("assets/maps/region-names-source.png")) return false;
        if(!sunnyName_.loadFromFile("assets/maps/sunny-name.png")) return false;
        regionNames_.setSmooth(false);
        sunnyName_.setSmooth(false);
        sf::Image source;
        if (!source.loadFromFile(path) || source.getSize().x < 865 || source.getSize().y < 597) return false;
        source.createMaskFromColor(source.getPixel(0,0));
        sf::Image room;
        room.create(clubhouse::width*16,clubhouse::height*16,sf::Color(48,32,37));
        room.copy(source,0,0,{505,323,360,274},true);
        if (!texture_.loadFromImage(room)) return false;
        texture_.setSmooth(false);
        light_.load();
        return true;
    }
    bool loadOutdoor(const std::string& path) {
        sf::Image source,field;
        if (!source.loadFromFile(path) || source.getSize().x < 1241 || source.getSize().y < 289) return false;
        field.create(320,288);
        field.copy(source,0,0,{921,1,320,288});
        if (!outdoor_.loadFromImage(field) || !loadOutdoorEdges(field)) return false;
        outdoor_.setSmooth(false);
        light_.load();
        return field_.load(source,std::filesystem::path(path).parent_path()/"field-ground-details.png");
    }
    void draw(sf::RenderTarget& target,world_regions::Id region,int left,int top,bool lighting=true,float sceneSeconds=0.f) const {
        const bool field = region==world_regions::Id::SunnyPeak;
        sf::RectangleShape backdrop(target.getView().getSize());
        backdrop.setFillColor({48,32,37}); target.draw(backdrop);
        sf::Sprite room(field ? outdoor_ : texture_);
        room.setScale(50.f/16,50.f/16);
        room.setPosition(-left*50.f,-top*50.f);
        const auto* shader=lighting ? light_.prepare(left,top,sceneSeconds,
            field ? field_lighting::Surface::Terrain : field_lighting::Surface::IndoorTerrain) : nullptr;
        target.draw(room,shader);
        if(field) {
            field_.draw(target,left,top,shader,sceneSeconds);
            if(left<22 && left+18>20 && top<18) {
                sf::Sprite eastEdge(outdoorEastEdge_);
                eastEdge.setScale(room.getScale());
                eastEdge.setPosition((20-left)*50.f,-top*50.f);
                target.draw(eastEdge,shader);
            }
            if(left<22 && top<20 && top+16>18) {
                sf::Sprite southEdge(outdoorSouthEdge_);
                southEdge.setScale(room.getScale());
                southEdge.setPosition(-left*50.f,(18-top)*50.f);
                target.draw(southEdge,shader);
            }
        }
        sf::RectangleShape portal({42,12});
        portal.setFillColor({242,212,155}); portal.setOutlineColor({130,86,54}); portal.setOutlineThickness(2);
        portal.setPosition((10-left)*50.f+4,(field ? 12-top : 14-top)*50.f+28);
        target.draw(portal);
    }
    const sf::Shader* prepareActorLight(world_regions::Id region,int left,int top,float seconds) const {
        using field_lighting::Surface;
        return light_.prepare(left,top,seconds,region==world_regions::Id::SunnyPeak
            ? Surface::OutdoorActor : Surface::IndoorActor);
    }
    // Compatibility for older diagnostic fixtures, not native client state.
    void draw(sf::RenderTarget& target,int legacyLeft,int top) const {
        const auto position=world_regions::decode(legacyLeft,top);
        draw(target,position.region,position.x,position.y);
    }
    void drawLabel(sf::RenderTarget& target,const sf::Font& font,world_regions::Id region) const {
        (void)font;
        const bool sunny=region==world_regions::Id::SunnyPeak;
        const sf::IntRect crop=sunny ? sf::IntRect(0,4,80,18) : sf::IntRect(196,216,80,18);
        sf::Sprite label(sunny?sunnyName_:regionNames_,crop); label.setScale(3,3);
        label.setPosition(450.f-crop.width*1.5f,12.f); target.draw(label);
    }
    void drawLabel(sf::RenderTarget& target,const sf::Font& font,int legacyPlayerX) const {
        drawLabel(target,font,world_regions::decode(legacyPlayerX,0).region);
    }
    void drawPickups(sf::RenderTarget& target,const int* tiles,int columns,int rows) const {
        static const sf::Texture seed=[]{
            sf::Texture t;
            t.loadFromFile(std::filesystem::exists("seed.png")?"seed.png":"TP_2023192003_CLIENT/client_sample/seed.png");
            t.setSmooth(false);return t;
        }();
        static const sf::Texture other=[]{
            sf::Texture t;
            constexpr auto file="assets/maps/field-pickups.png";
            t.loadFromFile(std::filesystem::exists(file)?file:"TP_2023192003_CLIENT/client_sample/assets/maps/field-pickups.png");
            t.setSmooth(false);
            return t;
        }();
        using field_pickups::Kind;
        sf::Sprite sprite;
        for(int y=0;y<rows;++y) for(int x=0;x<columns;++x) {
            sprite.setScale(.60f,.60f);
            sprite.setPosition(x*50.f+10.f,y*50.f+13.f);
            const auto kind=static_cast<Kind>(tiles[y*columns+x]);
            switch(kind) {
            case Kind::Seed:
                if(!seed.getSize().x) continue;
                sprite.setTexture(seed);
                sprite.setTextureRect({0,0,50,50});
                break;
            case Kind::Droppings:
                if(!other.getSize().x) continue;
                sprite.setTexture(other);
                sprite.setTextureRect({0,0,50,50});
                break;
            case Kind::Potion:
                if(!other.getSize().x) continue;
                sprite.setTexture(other);
                sprite.setTextureRect({50,0,11,13});
                sprite.setScale(2.f,2.f);
                sprite.setPosition(x*50.f+14.f,y*50.f+15.f);
                break;
            default: continue;
            }
            const float radius=kind==Kind::Potion ? 10.f : 13.f;
            field_lighting::drawContactShadow(target,{x*50.f+26.f,y*50.f+40.f},{radius,4.f},{54,44,32,110});
            target.draw(sprite);
        }
    }
};
