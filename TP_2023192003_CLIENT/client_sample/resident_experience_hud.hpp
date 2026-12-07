#pragma once
#include "field_investigation_panel.hpp"
#include "../../shared/resident_experience_guidance.hpp"
#include "../../shared/resident_quest_log.hpp"
inline sf::String experienceNextText(resident_experience_guidance::Goal goal,world_regions::Position p);
inline sf::String questPlaceName(int id){
    switch(id){case 1:return L"꽃길";case 2:return L"강가";case 3:return L"절벽 아래";case 4:return L"그루터기";default:return {};}
}
inline sf::String questGoalText(resident_quest_log::Goal goal,world_regions::Position p){
    using K=resident_quest_log::GoalKind;if(goal.kind==K::None)return {};
    if(goal.kind==K::Visit){const auto s=questPlaceName(goal.target)+L" 방문";return p.region==world_regions::Id::SunnyPeak?s:L"필드로 이동 · "+s;}
    return experienceNextText({goal.kind==K::Report?resident_experience_guidance::Kind::Report:goal.kind==K::Inspect?resident_experience_guidance::Kind::Inspect:resident_experience_guidance::Kind::Experience,goal.target,goal.residentType},p);
}
inline sf::String experienceNextText(resident_experience_guidance::Goal goal,world_regions::Position p){
    using Kind=resident_experience_guidance::Kind;
    if(goal.kind==Kind::Report){const sf::String name=goal.residentType==101?"Pashmina":"Boss";return p.region==world_regions::Id::Clubhouse?name+L"에게 체험 보고":L"거점으로 돌아가 "+name+L"에게 보고";}
    if(goal.kind==Kind::None)return {};
    sf::String value=questPlaceName(goal.target)+(goal.kind==Kind::Inspect?L" 조사":L" 체험");
    if(p.region!=world_regions::Id::SunnyPeak)value=L"필드로 이동 · "+value;
    return value;
}
inline bool drawResidentExperienceQuest(sf::RenderTarget& out,const sf::Font& font,const resident_experience_quest::State& quest,
    const field_investigation::State& actions,const field_discovery::Record& record,world_regions::Position p){
    const auto goal=resident_experience_guidance::next(record.active(),quest,actions);
    if(goal.kind==resident_experience_guidance::Kind::None || !world_regions::valid(p))return false;
    const sf::FloatRect r{395,632,490,26};FieldInvestigationPanel::box(out,r);
    FieldInvestigationPanel::text(out,font,sf::String(L"체험 ")+std::to_string(quest.progress(actions))+L"/2 | "+experienceNextText(goal,p),r,16);return true;
}
inline bool drawTrackedQuest(sf::RenderTarget& out,const sf::Font& font,const resident_quest_log::Snapshot& log,world_regions::Position p){
    if(!log.active || !log.goal.questId || !world_regions::valid(p))return false;const sf::FloatRect r{395,632,490,26};FieldInvestigationPanel::box(out,r);
    FieldInvestigationPanel::text(out,font,sf::String(log.pinned?L"추적 | ":L"자동 | ")+questGoalText(log.goal,p),r,16);return true;
}
