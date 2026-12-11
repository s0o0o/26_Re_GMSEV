#pragma once
#include "ui_alignment.hpp"
#include "../../shared/combat_rules.hpp"
#include <map>
#include <array>
#include <cmath>

class CombatHud {
    struct Monster { int hp=5; int maxHp=5; int damage=0; float hitUntil=0; };
    std::map<int,Monster> monsters_;
    static constexpr float impactSeconds=.24f;
    struct Impact { sf::Vector2f origin; float started=-1.f; };
    std::array<Impact,24> impacts_{};
    std::size_t nextImpact_=0;
    sf::String message_;
    float messageUntil_=0;
public:
    void enter(int id,int hp=5,int maxHp=5) {
        Monster state; state.maxHp=maxHp > 0 ? maxHp : 1;
        state.hp=hp < 0 ? 0 : (hp > state.maxHp ? state.maxHp : hp);
        monsters_[id]=state;
    }
    void leave(int id) { monsters_.erase(id); }
    void clear() { monsters_.clear(); impacts_={}; nextImpact_=0; messageUntil_=0; }
    int hp(int id) const { auto it=monsters_.find(id); return it == monsters_.end() ? -1 : it->second.hp; }
    bool hit(int id,int hp,float now) {
        auto it=monsters_.find(id);
        if(it == monsters_.end()) return false;
        auto& m=it->second;
        const int value=hp < 0 ? 0 : (hp > m.maxHp ? m.maxHp : hp);
        const int damage=m.hp-value;
        m.hp=value;
        if(damage<=0) return false;
        m.damage=damage;
        m.hitUntil=now+.45f;
        return true;
    }
    void addImpact(sf::Vector2f worldOrigin,float now) {
        impacts_[nextImpact_]={worldOrigin,now};
        nextImpact_=(nextImpact_+1)%impacts_.size();
    }

    void drawImpacts(sf::RenderTarget& target,sf::Vector2f camera,float now) const {
        static const std::array<sf::Vector2f,5> velocities={{{-157,-48},{-94,-101},{92,-114},{133,-65},{181,-35}}};
        sf::VertexArray pixels(sf::Quads);
        for(const auto& hit:impacts_) {
            const float age=now-hit.started;
            if(hit.started<0.f || age<0.f || age>=impactSeconds) continue;
            const float life=age/impactSeconds;
            const auto origin=hit.origin-camera;
            for(std::size_t i=0;i<velocities.size();++i) {
                const float x=std::round(origin.x+velocities[i].x*(age+.09f));
                const float y=std::round(origin.y+velocities[i].y*(age+.09f)+260.f*age*age);
                const float size=life>.62f ? 2.f : 4.f;
                const auto alpha=static_cast<sf::Uint8>(255.f*(1.f-life*life));
                const auto color=i%2==0 ? sf::Color(170,40,47,alpha) : sf::Color(224,78,69,alpha);
                pixels.append({{x,y},color});
                pixels.append({{x+size,y},color});
                pixels.append({{x+size,y+size},color});
                pixels.append({{x,y+size},color});
            }
        }
        if(pixels.getVertexCount()) target.draw(pixels);
    }
    void feedback(AttackFeedback reason,float now) {
        switch(reason) {
        case AttackFeedback::NoSeeds: message_=L"\uC528\uC557\uC774 \uBD80\uC871\uD574\uC694. \uBA3C\uC800 \uCC44\uC9D1\uD574 \uC8FC\uC138\uC694!"; break;
        case AttackFeedback::NoTarget: message_=L"\uACF5\uACA9\uD560 \uBAAC\uC2A4\uD130\uAC00 \uAC00\uAE4C\uC774 \uC5C6\uC5B4\uC694."; break;
        default: message_=L"\uD074\uB7FD\uD558\uC6B0\uC2A4\uB294 \uC548\uC804 \uAD6C\uC5ED\uC774\uC5D0\uC694."; break;
        }
        messageUntil_=now+2.f;
    }
    void drawMonster(sf::RenderTarget& target,const sf::Font& font,int id,sf::FloatRect bounds,float now) const {
        auto it=monsters_.find(id);
        if(it == monsters_.end() || it->second.hp <= 0) return;
        const auto& m=it->second;
        const float x=bounds.left+bounds.width/2.f-23.f,y=bounds.top;
        sf::RectangleShape back({46,7}); back.setPosition(x,y-7);
        back.setFillColor({72,46,37}); target.draw(back);
        sf::RectangleShape fill({44.f*m.hp/m.maxHp,5}); fill.setPosition(x+1,y-6);
        fill.setFillColor({128,177,80}); target.draw(fill);
        if(now < m.hitUntil && m.damage > 0) {
            PixelText amount("-"+std::to_string(m.damage),font,22); amount.setFillColor({153,50,40});
            centerText(amount,{x-2,y-40,52,28}); target.draw(amount);
        }
    }
    void drawMonster(sf::RenderTarget& target,const sf::Font& font,int id,float x,float y,float now) const {
        drawMonster(target,font,id,{x,y,48,48},now);
    }
    void drawMessage(sf::RenderTarget& target,const sf::Font& font,float now) const {
        if(now >= messageUntil_) return;
        sf::RectangleShape panel({620,42}); panel.setPosition(140,585);
        panel.setFillColor({255,248,228,240}); panel.setOutlineColor({130,86,54}); panel.setOutlineThickness(2);
        target.draw(panel);
        PixelText text(message_,font,22); text.setFillColor({72,46,37}); centerText(text,panel.getGlobalBounds()); target.draw(text);
    }
};
