#pragma once
#include <SFML/Graphics.hpp>
namespace customization_layout {
inline constexpr unsigned buttonTextSize=21;
inline sf::FloatRect button(int index){return index==0?sf::FloatRect{156,688,48,48}:sf::FloatRect{650,688,140,48};}
inline sf::FloatRect status(){return {110,652,680,28};}
inline sf::FloatRect character(int index){return {index==0?290.f:490.f,170,120,44};}
inline sf::FloatRect preview(int index){return {index==0?270.f:470.f,226,160,134};}
inline sf::IntRect cameoCrop(){return {234,240,41,21};}
inline sf::IntRect sunflowerCrop(){return {151,169,21,21};}
inline constexpr float optionContentLeft=256;
inline sf::FloatRect color(int index){return {299.f+100.f*index,402,48,48};}
inline sf::FloatRect option(int index,int row){return {305.f+156.f*index,row==0?492.f:584.f,124,52};}
inline sf::FloatRect arrow(int row,int side){const auto card=option(side==0?0:2,row);
    const float centerX=side==0?(optionContentLeft+card.left)/2:(card.left+card.width+790)/2;
    return {centerX-12,card.top+(card.height-32)/2,24,32};}
inline bool colorHit(int index,sf::Vector2f point){const auto r=color(index);const float x=point.x-r.left-24,y=point.y-r.top-24;return x*x+y*y<=24*24;}
}
