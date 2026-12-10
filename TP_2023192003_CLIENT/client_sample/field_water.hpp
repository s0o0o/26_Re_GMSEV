#pragma once
#include <SFML/Graphics.hpp>
#include <algorithm>
#include <cmath>
#include "../../shared/field_terrain.hpp"

namespace field_water {

inline void strip(sf::VertexArray& mesh,float x,float y,float width,float height,
                  sf::Color start,sf::Color end) {
    mesh.append({{x,y},start});
    mesh.append({{x+width,y},start});
    mesh.append({{x+width,y+height},end});
    mesh.append({{x,y+height},end});
}

inline void surface(sf::VertexArray& mesh,int x,int y,int left,int top,float seconds) {
    const float px=(x-left)*50.f,py=(y-top)*50.f;
    const float phase=seconds*1.4f+x*0.71f+y*1.93f;
    const sf::Color waterTint(81,199,186,158);
    strip(mesh,px,py,50,50,waterTint,waterTint);
    const sf::Color shallows(178,238,202,92), clear(178,238,202,0);
    for(int side : {-1,1}) {
        if(field_terrain::at(x+side,y)==field_terrain::Tile::Water) continue;
        const float bank=side<0?px:px+50.f;
        const float deep=bank-side*20.f;
        const float edge=bank-side*3.f;
        mesh.append({{bank,py},shallows});
        mesh.append({{deep,py},clear});
        mesh.append({{deep,py+50},clear});
        mesh.append({{bank,py+50},shallows});
        strip(mesh,(std::min)(bank,edge),py,3,50,{238,230,171,46},{227,244,199,55});
    }
    for(int i=0;i<3;++i) {
        const float wave=std::sin(phase+i*2.1f);
        const float width=10.f+6.f*wave;
        const float row=py+8.f+i*14.f+std::floor(4.f*std::sin(x*1.27f+y*.83f+i*4.f));
        const float offset=8.f+std::floor(11.f*(1.f+std::sin(phase*.77f+i*3.7f)));
        const auto glow=static_cast<sf::Uint8>(27.f+76.f*std::pow((wave+1.f)*.5f,3.f));
        const sf::Color gold(249,226,163,glow);
        strip(mesh,px+offset,row,width,2.f,gold,gold);
        strip(mesh,px+offset+3.f,row+2.f,width*.5f,1.f,
              {161,219,209,36},{161,219,209,36});
    }
}

inline void drawReflection(sf::RenderTarget& target,const sf::Sprite& sprite,int left,int top,float seconds) {
    if(!sprite.getTexture()) return;
    const auto foot=sprite.getPosition();
    const int tileX=left+static_cast<int>(std::floor(foot.x/50.f));
    const int tileY=top+static_cast<int>(std::floor(foot.y/50.f));
    using field_terrain::Tile;
    if(field_terrain::at(tileX,tileY+1)!=Tile::Water
        && field_terrain::at(tileX-1,tileY)!=Tile::Water
        && field_terrain::at(tileX+1,tileY)!=Tile::Water) return;

    const auto frame=sprite.getTextureRect();
    const auto bounds=sprite.getGlobalBounds();
    const float height=(foot.y-bounds.top)*.70f;
    if(height<=0.f || bounds.width<=0.f) return;
    const float anchor=foot.y+2.f;
    const float uLeft=static_cast<float>(frame.left+(sprite.getScale().x<0.f?frame.width:0));
    const float uRight=static_cast<float>(frame.left+(sprite.getScale().x<0.f?0:frame.width));
    const float vFoot=frame.top+sprite.getOrigin().y;
    sf::VertexArray mesh(sf::Quads);

    // Each horizontal ripple band is clipped against the same 50 px cells used by the terrain.
    for(float y=anchor;y<anchor+height;) {
        const int row=static_cast<int>(std::floor(y/50.f));
        const float endY=(std::min)({y+3.f,(row+1)*50.f,anchor+height});
        const float depth=(y-anchor)/height;
        const float shift=std::round(3.f*std::sin((y+top*50.f)*.23f-seconds*3.2f));
        const float x=bounds.left+shift,endX=x+bounds.width;
        const int first=static_cast<int>(std::floor(x/50.f));
        const int last=static_cast<int>(std::ceil(endX/50.f));
        const float v0=vFoot-(y-anchor)/(.70f*sprite.getScale().y);
        const float v1=vFoot-(endY-anchor)/(.70f*sprite.getScale().y);
        const sf::Color tint(174,219,206,static_cast<sf::Uint8>(113.f*(1.f-depth)));
        for(int column=first;column<last;++column) {
            if(field_terrain::at(left+column,top+row)!=Tile::Water) continue;
            const float x0=(std::max)(x,column*50.f),x1=(std::min)(endX,(column+1)*50.f);
            const float u0=uLeft+(uRight-uLeft)*(x0-x)/bounds.width;
            const float u1=uLeft+(uRight-uLeft)*(x1-x)/bounds.width;
            mesh.append({{x0,y},tint,{u0,v0}});
            mesh.append({{x1,y},tint,{u1,v0}});
            mesh.append({{x1,endY},tint,{u1,v1}});
            mesh.append({{x0,endY},tint,{u0,v1}});
        }
        y=endY;
    }
    if(mesh.getVertexCount()) target.draw(mesh,sprite.getTexture());
}

}
