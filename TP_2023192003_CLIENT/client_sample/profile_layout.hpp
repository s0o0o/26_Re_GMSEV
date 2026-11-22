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
inline constexpr unsigned valueTextSize=32;
inline sf::FloatRect nameSlot() { return {238,675,124,32}; }
inline sf::FloatRect seedSlot() { return {453,675,60,32}; }
inline sf::FloatRect levelSlot() { return {238,707,124,32}; }
inline sf::FloatRect hpSlot() { return {238,739,124,32}; }
inline sf::FloatRect expSlot() { return {453,707,60,32}; }
inline void placeName(sf::Text& text) { leftText(text,nameSlot()); }
}
