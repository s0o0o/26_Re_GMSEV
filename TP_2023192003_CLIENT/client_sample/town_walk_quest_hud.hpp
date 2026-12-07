#pragma once
#include "ui_alignment.hpp"
#include "../../shared/town_walk_quest.hpp"
#include "../../shared/resident_experience_quest.hpp"
#include "../../shared/exploration_guidance.hpp"
inline bool drawTownWalkQuest(sf::RenderTarget& target,const sf::Font& font,const town_walk_quest::State& quest,
    const field_discovery::Record& record,const exploration_guidance::State& guide,world_regions::Position p) {
    if(!record.active() || !world_regions::valid(p) || quest.stage()==town_walk_quest::Stage::Available || quest.stage()==town_walk_quest::Stage::Reported)return false;
    sf::String value=sf::String(L"\uc0b0\ucc45 ")+std::to_string(quest.progress(record))+"/2 | ";
    if(quest.stage()==town_walk_quest::Stage::Ready)value+=p.region==world_regions::Id::Clubhouse?L"Boss\uc5d0\uac8c \uc0b0\ucc45 \ubcf4\uace0":
        L"\uac70\uc810\uc73c\ub85c \ub3cc\uc544\uac00 Boss\uc5d0\uac8c \ubcf4\uace0";
    else if(const auto* goal=guide.landmark()) value+=sf::String(L"\ubaa9\ud45c ")+goal->name;
    else value+=L"\uaf43\uae38\uacfc \uac15\uac00\ub97c \ub458\ub7ec\ubd10\uc694";
    sf::RectangleShape panel({490,26});panel.setPosition(395,632);panel.setFillColor({255,248,228});
    panel.setOutlineColor({130,86,54});panel.setOutlineThickness(2);target.draw(panel);
    PixelText text(value,font,17);text.setFillColor({72,46,37});centerText(text,panel.getGlobalBounds());target.draw(text);return true;
}
