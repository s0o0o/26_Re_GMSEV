#pragma once
#include "ui_alignment.hpp"
namespace profile_layout {
inline constexpr float scale=.9f;
inline constexpr float selfTop(){return 785.f-121.f*scale;}
inline sf::RenderStates selfStates(){sf::RenderStates s;s.transform.translate(15,785).scale(scale,scale).translate(-15,-785);return s;}
inline sf::FloatRect monsterSlot(int index) {
    return {15.f, 24.f + 76.f * index, 300.f, 70.f};
}
// The legacy profile raster owns NAME and SEED labels. Keep the dynamic name
// inside its own slot; coordinates are in the existing 900x800 logical view.
inline constexpr unsigned valueTextSize=24;
inline constexpr unsigned nameTextSize=23;
inline constexpr float leftValue=240.f,rightValue=453.f;
inline sf::FloatRect nameSlot() { return {leftValue,675,126,32}; }
inline sf::FloatRect seedSlot() { return {rightValue,675,60,32}; }
inline sf::FloatRect levelSlot() { return {leftValue,707,126,32}; }
inline sf::FloatRect hpSlot() { return {leftValue,739,126,32}; }
inline sf::FloatRect expSlot() { return {rightValue,707,60,32}; }
inline void placeValue(PixelText& value,const sf::FloatRect& slot,bool isName=false) {
    value.setCharacterSize(isName?nameTextSize:valueTextSize);
    value.setStyle(sf::Text::Regular);
    value.setFillColor({36,28,22});
    if(isName)value.keepSlotFontSize();else value.useExactPixelSize();
    auto textArea=slot;
    textArea.top+=(slot.top==hpSlot().top?1.f:2.f)/scale; // Framebuffer pixels at 900x800.
    leftText(value,textArea);
}
inline void placeName(sf::Text& text) { leftText(text,nameSlot()); }
}
