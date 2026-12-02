#pragma once
#include <SFML/Graphics.hpp>
#include <array>
#include <algorithm>

namespace profile_portraits {
class Portraits {
    std::array<sf::Texture,4> textures_;
public:
    bool load(const std::string& file) {
        sf::Image sheet;
        if(!sheet.loadFromFile(file) || sheet.getSize().x!=709 || sheet.getSize().y!=574) return false;
        // Bijou, Boss, Pashmina, Snoozer; non-overlapping authored cells.
        const sf::IntRect cells[]={{64,5,54,52},{179,3,56,54},{412,4,56,53},{530,4,54,53}};
        for(unsigned i=0;i<textures_.size();++i){
            sf::Image cell;
            cell.create(cells[i].width,cells[i].height,sf::Color::Transparent);
            cell.copy(sheet,0,0,cells[i]);
            cell.createMaskFromColor(sf::Color::White);
            if(!textures_[i].loadFromImage(cell))return false;
            textures_[i].setSmooth(false);
        }
        return true;
    }
    bool draw(sf::RenderTarget& out,unsigned index,sf::FloatRect area,sf::RenderStates states={}) const {
        if(index>=textures_.size() || !textures_[index].getSize().x)return false;
        const auto& texture=textures_[index];
        const auto size=texture.getSize();
        const float scale=(std::min)(area.width/size.x,area.height/size.y);
        sf::Sprite face(texture);
        face.setScale(scale,scale);
        face.setPosition(area.left+(area.width-size.x*scale)/2,area.top+(area.height-size.y*scale)/2);
        out.draw(face,states);
        return true;
    }
    bool hasBijou() const {return textures_[0].getSize().x!=0;}
    void drawBijouHud(sf::RenderTarget& out,sf::Vector2f origin,const sf::RenderStates& states) const {
        // Tight visible bounds in the authored cell, including both ribbons.
        const sf::IntRect ink{3,6,48,44};
        constexpr float panelWidth=126.f,baseline=114.f;
        const float scale=baseline/ink.height;
        sf::Sprite face(textures_[0],ink);
        face.setScale(scale,scale);
        face.setPosition(origin.x+(panelWidth-ink.width*scale)/2,origin.y);
        out.draw(face,states);
    }
};
inline Portraits& atlas(){static Portraits value;return value;}
inline void drawSelf(sf::RenderTarget& out,const sf::Sprite& original,bool bijou,const sf::RenderStates& states) {
    if(!bijou || !atlas().hasBijou() || !original.getTexture() || original.getTextureRect().width<=126){out.draw(original,states);return;}
    constexpr int split=126;
    const auto position=original.getPosition();
    auto bounds=original.getTextureRect();
    bounds.left+=split; bounds.width-=split;
    sf::Sprite labels(*original.getTexture(),bounds);
    labels.setPosition(position.x+split,position.y);
    sf::RectangleShape frame({110,106});
    frame.setPosition(position.x+11,position.y+8);
    frame.setFillColor({255,248,228});frame.setOutlineColor({151,91,47});frame.setOutlineThickness(2);
    out.draw(frame,states);
    out.draw(labels,states);
    // Draw after the frame so the ears overlap its upper edge like Hamtaro.
    atlas().drawBijouHud(out,position,states);
}
}
