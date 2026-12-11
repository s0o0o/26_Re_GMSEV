#pragma once
#include <cstdint>
#include <limits>

namespace player_progression {
constexpr int maxLevel=(std::numeric_limits<std::int16_t>::max)();

constexpr int requiredExperience(int level) {
    return level>=99 ? 1000 : 10*(1+(level<1?1:level));
}

constexpr int monsterExperience(int type) {
    return type==1 ? 10 : type==2 ? 20 : 0;
}

inline bool rewardKill(std::int16_t& level,std::int16_t& exp,int monsterType) {
    const int reward=monsterExperience(monsterType);
    if(reward==0 || level>=maxLevel) return false;
    int next=level<1 ? 1 : level;
    int progress=(exp<0?0:exp)+reward;
    while(next<maxLevel && progress>=requiredExperience(next)) {
        progress-=requiredExperience(next);
        ++next;
    }
    level=static_cast<std::int16_t>(next);
    exp=next==maxLevel ? 0 : static_cast<std::int16_t>(progress);
    return true;
}
}
