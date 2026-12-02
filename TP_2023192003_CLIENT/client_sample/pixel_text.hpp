#pragma once
#include <SFML/Graphics.hpp>
#include <algorithm>
#include <cmath>

// Layout stays in logical coordinates. Glyphs are rasterized once at final
// framebuffer resolution, never stretched by a fractional view/parent scale.
class PixelText : public sf::Text {
    bool aligned_=false,left_=false,exactSize_=false,fixedSlotSize_=false;
    sf::FloatRect area_;
public:
    using sf::Text::Text;
    void useExactPixelSize(){exactSize_=true;}
    void keepSlotFontSize(){exactSize_=true;fixedSlotSize_=true;}
    void align(sf::FloatRect area,bool left){aligned_=true;left_=left;area_=area;}
    sf::Text raster(const sf::RenderTarget& target,const sf::RenderStates& states=sf::RenderStates::Default) const {
        sf::Text result(static_cast<const sf::Text&>(*this));
        if(!getFont() || getString().isEmpty())return result;
        const auto view=target.getView();const auto viewport=target.getViewport(view);
        const auto parent=states.transform;
        auto project=[&](sf::Vector2f p){p=parent.transformPoint(p);const auto q=view.getTransform().transformPoint(p);return sf::Vector2f(viewport.left+(q.x+1)*viewport.width/2.f,viewport.top+(1-q.y)*viewport.height/2.f);};
        const auto slot=aligned_?area_:getGlobalBounds();
        const auto a=project({slot.left,slot.top}),b=project({slot.left+slot.width,slot.top+slot.height});
        sf::FloatRect pixels{(std::min)(a.x,b.x),(std::min)(a.y,b.y),std::abs(b.x-a.x),std::abs(b.y-a.y)};
        const auto p=project({0,0}),y=project({0,1});
        const float factor=std::hypot(y.x-p.x,y.y-p.y);
        const float desired=getCharacterSize()*factor*(aligned_?1.f:std::abs(getScale().y));
        unsigned size=(std::max)(16u,static_cast<unsigned>((std::max)(1.f,std::round(desired/16.f)))*16u);
        if(exactSize_)size=static_cast<unsigned>((std::max)(8.f,std::round(desired)));
        result.setScale(1,1);result.setRotation(0);result.setOrigin(0,0);
        result.setOutlineThickness(std::round(getOutlineThickness()*factor));
        const float padding=aligned_?(left_?0.f:12.f*factor):0.f;
        const float availableW=(std::max)(1.f,pixels.width-padding),availableH=(std::max)(1.f,pixels.height-(aligned_?4.f*factor:0.f));
        auto fits=[&](){const auto r=result.getLocalBounds();return r.width<=availableW && r.height<=availableH;};
        result.setCharacterSize(size);
        // Prefer the font's native 16px grid (or integer multiples). Tiny
        // containers fall back to integer raster sizes, not scaled geometry.
        while(!exactSize_ && size>16 && !fits()){size-=16;result.setCharacterSize(size);}
        while(!fixedSlotSize_ && size>8 && !fits()){--size;result.setCharacterSize(size);}
        if(!fits()){
            // Last-resort display-only elision; the model/source string remains intact.
            sf::String clipped=getString();
            while(clipped.getSize()>0 && !fits()){clipped.erase(clipped.getSize()-1);result.setString(clipped.isEmpty()?sf::String{}:clipped+L"...");}
        }
        const auto bounds=result.getLocalBounds();
        const float x=pixels.left+((aligned_ && !left_)?(pixels.width-bounds.width)/2.f:0.f);
        const float top=pixels.top+(aligned_?(pixels.height-bounds.height)/2.f:0.f);
        result.setOrigin(bounds.left,bounds.top);result.setPosition(std::round(x),std::round(top));
        return result;
    }
private:
    void draw(sf::RenderTarget& target,sf::RenderStates states) const override {
        if(!getFont() || getString().isEmpty() || !target.getSize().x || !target.getSize().y)return;
        const auto original=target.getView();const auto viewport=target.getViewport(original);const auto text=raster(target,states);
        if(viewport.width<=0 || viewport.height<=0)return;
        sf::View physical(sf::FloatRect(static_cast<float>(viewport.left),static_cast<float>(viewport.top),static_cast<float>(viewport.width),static_cast<float>(viewport.height)));
        physical.setViewport(original.getViewport());target.setView(physical);
        states.transform=sf::Transform::Identity;target.draw(text,states);target.setView(original);
    }
};
