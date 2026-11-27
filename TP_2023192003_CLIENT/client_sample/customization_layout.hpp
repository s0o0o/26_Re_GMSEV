#pragma once
#include <SFML/Graphics.hpp>
namespace customization_layout {
inline constexpr unsigned buttonTextSize=22;
inline sf::FloatRect button(int index){return {index==0?110.f:650.f,688,140,48};}
inline sf::FloatRect status(){return {110,652,680,28};}
inline sf::FloatRect character(int index){return {index==0?290.f:490.f,170,120,44};}
inline sf::FloatRect preview(int index){return {index==0?270.f:470.f,226,160,134};}
inline sf::IntRect cameoCrop(){return {234,240,41,21};}
inline sf::FloatRect color(int index){return {256.f+100.f*index,402,48,48};}
inline sf::FloatRect option(int index,int row){return {268.f+156.f*index,row==0?492.f:584.f,124,52};}
inline sf::FloatRect arrow(int row,int side){return {side==0?234.f:750.f,row==0?502.f:594.f,24,32};}
inline bool colorHit(int index,sf::Vector2f point){const auto r=color(index);const float x=point.x-r.left-24,y=point.y-r.top-24;return x*x+y*y<=24*24;}
}
