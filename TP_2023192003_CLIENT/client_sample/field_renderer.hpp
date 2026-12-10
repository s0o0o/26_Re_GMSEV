#pragma once
#include <SFML/Graphics.hpp>
#include "field_water.hpp"
#include "field_lighting.hpp"
#include "../../shared/field_chunks.hpp"
#include "../../shared/field_landmarks.hpp"

// Reuses the supplied Sunny Peak sheet; no world-sized texture is allocated.
class FieldRenderer {
    sf::Texture atlas_;
    sf::Texture stump_;
    sf::Texture petals_;
    mutable field_chunks::Cache cache_{12};
public:
    struct DrawStats { int chunks=0,tiles=0,details=0,landmarks=0; };
private:
    mutable DrawStats last_;
    static sf::Vector2i source(field_terrain::Tile tile,int x,int y) {
        using field_terrain::Tile;
        switch(tile) {
        case Tile::Trail: return {1680,185};
        case Tile::Water: return {280,150};
        case Tile::Cliff:
            return {665+(x%4)*16,y>=128 && y<=130 ? 12+(y-128)*16 : 28};
        case Tile::Bridge: return {1040,708};
        default: return {1050,145};
        }
    }
    static void quad(sf::VertexArray& mesh,int x,int y,int left,int top,sf::Vector2i uv) {
        const float px=(x-left)*50.f,py=(y-top)*50.f;
        const float u=static_cast<float>(uv.x),v=static_cast<float>(uv.y);
        mesh.append({{px,py},{u,v}}); mesh.append({{px+50,py},{u+16,v}});
        mesh.append({{px+50,py+50},{u+16,v+16}}); mesh.append({{px,py+50},{u,v+16}});
    }
    static void rail(sf::VertexArray& mesh,float x,float y,float w,float h) {
        const sf::Color wood(112,73,38);
        mesh.append({{x,y},wood}); mesh.append({{x+w,y},wood});
        mesh.append({{x+w,y+h},wood}); mesh.append({{x,y+h},wood});
    }
public:
    bool load(const sf::Image& sourceImage) {
        if(sourceImage.getSize().x<1696 || sourceImage.getSize().y<724 || !atlas_.loadFromImage(sourceImage)) return false;
        // Baked grass surrounds both crops. Keep the warm wood and petal pixels only.
        sf::Image stump;
        stump.create(92,51,sf::Color::Transparent);
        for(unsigned y=0;y<51;++y) for(unsigned x=0;x<92;++x) {
            const auto color=sourceImage.getPixel(360+x,421+y);
            if(color.r>color.g+8) stump.setPixel(x,y,color);
        }
        sf::Image petals;
        petals.create(32,16,sf::Color::Transparent);
        for(unsigned y=0;y<16;++y) for(unsigned x=0;x<16;++x) {
            const auto gold=sourceImage.getPixel(363+x,7+y);
            const auto pink=sourceImage.getPixel(277+x,63+y);
            if(gold.r>gold.g+14) petals.setPixel(x,y,gold);
            if(pink.r>pink.g+20) petals.setPixel(x+16,y,pink);
        }
        if(!stump_.loadFromImage(stump) || !petals_.loadFromImage(petals)) return false;
        stump_.setSmooth(false);
        petals_.setSmooth(false);
        atlas_.setSmooth(false);
        cache_.clear();
        return true;
    }
    DrawStats lastDraw() const { return last_; }
    field_chunks::Stats cacheStats() const { return cache_.stats(); }
    void draw(sf::RenderTarget& target,int left,int top,const sf::Shader* light=nullptr,float seconds=0.f) const {
        last_={};
        sf::VertexArray water(sf::Quads);
        const sf::RenderStates terrain(sf::BlendAlpha,sf::Transform::Identity,&atlas_,light);
        const auto bounds=field_chunks::visible(left,top);
        for(int cy=bounds.top;cy<=bounds.bottom;++cy) for(int cx=bounds.left;cx<=bounds.right;++cx) {
            ++last_.chunks; sf::VertexArray mesh(sf::Quads),edges(sf::Quads);
            const int beginX=(std::max)(left,cx*16),beginY=(std::max)(top,cy*16);
            const int endX=(std::min)({left+18,(cx+1)*16,world_regions::fieldWidth});
            const int endY=(std::min)({top+16,(cy+1)*16,world_regions::fieldHeight});
            for(int y=beginY;y<endY;++y) for(int x=beginX;x<endX;++x) {
                // Preserve the complete authored welcome screen, except its east exit.
                if(field_terrain::starter(x,y) && !(x>=17 && y>=8 && y<=10)) continue;
                const auto tile=cache_.at({world_regions::Id::SunnyPeak,x,y});
                quad(mesh,x,y,left,top,source(tile,x,y)); ++last_.tiles;
                if(tile==field_terrain::Tile::Water) field_water::surface(water,x,y,left,top,seconds);
                if(tile==field_terrain::Tile::Grass && !field_terrain::starter(x,y)) {
                    const sf::Color tones[]={{255,255,255},{247,255,238},{239,250,240},{255,250,226}};
                    for(unsigned i=0;i<4;++i) mesh[mesh.getVertexCount()-1-i].color=tones[field_landmarks::zone(x,y)];
                }
                if(tile==field_terrain::Tile::Bridge && (y%64==31 || y%64==33)) {
                    const float px=(x-left)*50.f,py=(y-top)*50.f+(y%64==31 ? 2.f : 45.f);
                    rail(edges,px,py,50,3); rail(edges,px+3,py-2,5,7);
                }
            }
            if(mesh.getVertexCount()) target.draw(mesh,terrain);
            if(edges.getVertexCount()) target.draw(edges);
        }
        if(water.getVertexCount()) target.draw(water);
        // Small authored patches are ground decoration, never collision objects.
        sf::VertexArray flowers(sf::Quads);
        for(int y=top;y<top+16;++y) for(int x=left;x<left+18;++x) {
            const auto detail=field_landmarks::detail(x,y);
            if(detail!=1 && detail!=3) continue;
            quad(flowers,x,y,left,top,detail==1 ? sf::Vector2i{0,0} : sf::Vector2i{16,0});
            ++last_.details;
        }
        if(flowers.getVertexCount())
            target.draw(flowers,sf::RenderStates(sf::BlendAlpha,sf::Transform::Identity,&petals_,light));
        for(const auto& landmark:field_landmarks::all) {
            if(!field_landmarks::nearby(landmark,left,top)) continue;
            ++last_.landmarks;
            const float x=(landmark.x-left)*50.f+55,y=(landmark.y-top)*50.f+55;
            sf::RectangleShape post({6,29});post.setPosition(x+22,y+17);post.setFillColor({112,73,38});target.draw(post);
            sf::RectangleShape sign({38,19});sign.setPosition(x+6,y+4);sign.setFillColor({191,140,77});
            sign.setOutlineColor({90,58,32});sign.setOutlineThickness(2);target.draw(sign);
            // One to five pale notches match the map legend without a font dependency.
            for(int n=0;n<landmark.id;++n) {
                sf::RectangleShape notch({3,9});notch.setPosition(x+10+n*6.f,y+9);notch.setFillColor({255,248,228});target.draw(notch);
            }
            // Surround the marker with a different piece of the original ground art.
            if(landmark.id==4) {
                sf::Sprite patch(stump_);
                patch.setScale(2,2);
                patch.setOrigin(46.f,45.f);
                patch.setPosition(x+136,y+98);
                if(light) field_lighting::drawProjectedShadow(target,patch,.27f,86);
                target.draw(patch,light);
            }
        }
    }
};
