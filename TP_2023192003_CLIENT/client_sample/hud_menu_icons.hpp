#pragma once
#include "ui_alignment.hpp"
#include <array>
#include <filesystem>

namespace hud_menu {
enum class Icon { Map, Wardrobe, Journal, ReturnHome, Close };
inline sf::FloatRect entry(Icon icon){
    if(icon==Icon::ReturnHome)return {774,12,84,84};
    return {752,icon==Icon::Journal?246.f:124.f,128,108};
}
class Icons {
    struct Asset {sf::Texture texture;sf::IntRect crop;bool ready=false;};
    std::array<Asset,5> assets_;
public:
    Icons(){
        const char* files[]={"map.png","wardrobe.png","journal.png","return-home.png","close.png"};
        for(unsigned i=0;i<assets_.size();++i){
            sf::Image source;const std::string relative=std::string("assets/ui/menu/")+files[i];
            const auto path=std::filesystem::exists(relative)?relative:std::string("TP_2023192003_CLIENT/client_sample/")+relative;
            if(!source.loadFromFile(path))continue;
            const auto size=source.getSize();unsigned left=size.x,top=size.y,right=0,bottom=0;bool any=false;
            // Ignore near-invisible export noise when locating the artwork.
            for(unsigned y=0;y<size.y;++y)for(unsigned x=0;x<size.x;++x)if(source.getPixel(x,y).a>16){any=true;left=(std::min)(left,x);top=(std::min)(top,y);right=(std::max)(right,x);bottom=(std::max)(bottom,y);}
            if(!any)continue;
            left=left>2?left-2:0;top=top>2?top-2:0;right=(std::min)(right+2,size.x-1);bottom=(std::min)(bottom+2,size.y-1);
            auto& asset=assets_[i];asset.crop={static_cast<int>(left),static_cast<int>(top),static_cast<int>(right-left+1),static_cast<int>(bottom-top+1)};
            asset.ready=asset.texture.loadFromImage(source);asset.texture.setSmooth(false);
        }
    }
    bool ready(Icon icon)const{return assets_[static_cast<int>(icon)].ready;}
    sf::IntRect crop(Icon icon)const{return assets_[static_cast<int>(icon)].crop;}
    void drawClose(sf::RenderTarget& target,sf::FloatRect area,bool pressed=false,bool disabled=false)const{
        const auto& asset=assets_[static_cast<int>(Icon::Close)];
        if(!asset.ready)return;
        sf::Sprite sprite(asset.texture,asset.crop);
        const float scale=(std::min)(area.width/asset.crop.width,area.height/asset.crop.height);
        sprite.setScale(scale,scale);
        sprite.setPosition(std::round(area.left+(area.width-asset.crop.width*scale)/2.f),
                           std::round(area.top+(area.height-asset.crop.height*scale)/2.f));
        sprite.setColor(disabled?sf::Color(165,165,165,170):pressed?sf::Color(220,185,145):sf::Color::White);
        target.draw(sprite);
    }
    void draw(sf::RenderTarget& target,const sf::Font& font,Icon icon,bool disabled=false,bool pressed=false,bool hovered=false)const{
        const auto area=entry(icon);const auto& asset=assets_[static_cast<int>(icon)];
        const float extent=icon==Icon::ReturnHome?area.height:86.f;
        if(asset.ready){
            sf::Sprite sprite(asset.texture,asset.crop);const float scale=(std::min)(extent/asset.crop.width,extent/asset.crop.height);
            sprite.setScale(scale,scale);sprite.setPosition(std::round(area.left+(area.width-asset.crop.width*scale)/2.f),std::round(area.top+(extent-asset.crop.height*scale)/2.f)-(hovered && !disabled && icon!=Icon::ReturnHome?2.f:0.f));
            sprite.setColor(disabled?sf::Color(165,165,165,170):pressed?sf::Color(220,185,145):sf::Color::White);target.draw(sprite);
        }
        if(icon==Icon::ReturnHome || icon==Icon::Close)return;
        const wchar_t* names[]={L"[M] \uC9C0\uB3C4",L"[W] \uC637\uC7A5",L"[J] \uC218\uCCA9"};
        PixelText label(names[static_cast<int>(icon)],font,16);label.setFillColor({72,46,37,static_cast<sf::Uint8>(disabled?160:255)});label.setOutlineColor({255,248,228});label.setOutlineThickness(1);
        centerText(label,{area.left,area.top+86,area.width,22});target.draw(label);
    }
};
inline const Icons& icons(){static Icons value;return value;}
}
