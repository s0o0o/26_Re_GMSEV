#pragma once
#include <SFML/Graphics.hpp>
#include <algorithm>
#include <cmath>
#include "pixel_text.hpp"

// SFML glyph bounds have nonzero left/top offsets; position their visible center.
inline void centerText(sf::Text& text, const sf::FloatRect& area) {
    if(auto* pixel=dynamic_cast<PixelText*>(&text))pixel->align(area,false);
    auto bounds = text.getLocalBounds();
    const float scale = std::min(1.f, std::min(
        (area.width - 12.f) / std::max(1.f, bounds.width),
        (area.height - 4.f) / std::max(1.f, bounds.height)));
    text.setScale(scale, scale);
    text.setOrigin(bounds.left + bounds.width / 2.f, bounds.top + bounds.height / 2.f);
    text.setPosition(std::round(area.left + area.width / 2.f),
        std::round(area.top + area.height / 2.f));
}

inline void leftText(sf::Text& text,const sf::FloatRect& area){
    centerText(text,area);
    const auto b=text.getLocalBounds();text.setOrigin(b.left,b.top+b.height/2.f);
    text.setPosition(std::round(area.left),std::round(area.top+area.height/2.f));
    if(auto* pixel=dynamic_cast<PixelText*>(&text))pixel->align(area,true);
}

// The name slot follows the actual animation frame, not the map tile origin.
inline sf::FloatRect npcNameArea(const sf::FloatRect& spriteBounds){
    const float width=(std::max)(160.f,spriteBounds.width);
    return {spriteBounds.left+(spriteBounds.width-width)/2.f,spriteBounds.top-24.f,width,20.f};
}
