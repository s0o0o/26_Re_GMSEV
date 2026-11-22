#pragma once
#include "ui_alignment.hpp"
namespace profile_layout {
inline constexpr float scale=.9f;
inline constexpr float selfTop(){return 785.f-121.f*scale;}
inline sf::RenderStates selfStates(){sf::RenderStates s;s.transform.translate(15,785).scale(scale,scale).translate(-15,-785);return s;}
inline sf::FloatRect monsterSlot(int index) {
    return {15.f, 24.f + 66.f * index, 260.f, 60.f};
}
// The legacy profile raster owns NAME and SEED labels. Keep the dynamic name
// inside its own slot; coordinates are in the existing 900x800 logical view.
inline sf::FloatRect nameSlot() { return {242,678,128,31}; }
inline void placeName(sf::Text& text) { centerText(text,nameSlot()); }
}
