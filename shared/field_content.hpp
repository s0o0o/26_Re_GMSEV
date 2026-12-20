#pragma once
#include "world_layout.hpp"
#include "field_landmarks.hpp"
#include <array>
namespace field_content {
struct Point { int x,y; };
constexpr std::array<Point,3> seeds = {{{36,8},{46,7},{47,11}}};
constexpr bool monsterCanStand(int x,int y) {
    return world_layout::outdoors(x) && world_layout::walkable(x,y)
        && !(x == 42 && y >= 10); // Arrival / exit corridor stays clear.
}
constexpr bool monsterCanStand(world_regions::Position p) {
    return p.region==world_regions::Id::SunnyPeak && world_layout::walkable(p) && !(p.x==10 && p.y>=10);
}
constexpr world_regions::Position position(Point p) { return world_regions::decode(p.x,p.y); }

// Keep the original three IDs first for small, explicitly capped test servers.
constexpr int cellSize=16;
constexpr int columns=world_regions::fieldWidth/cellSize, rows=world_regions::fieldHeight/cellSize;
constexpr auto spawnHomes() {
    std::array<Point,3+2*field_landmarks::all.size()+columns*rows-4> homes{};
    int n=0;
    homes[n++]={36,6}; homes[n++]={47,6}; homes[n++]={48,10};
    for(auto site:field_landmarks::all) {
        homes[n++]={world_regions::fieldOrigin+site.x-5,site.y+2};
        homes[n++]={world_regions::fieldOrigin+site.x+4,site.y+4};
    }
    // Stagger grass spawns within each cell. Reserve the northwest 32x32 for onboarding.
    for(int cy=0;cy<rows;++cy) for(int cx=0;cx<columns;++cx) {
        if(cx<2 && cy<2) continue;
        unsigned hash=(cx+cy*columns+1u)*2654435761u;
        hash^=hash>>16;
        int x=cx*cellSize+4+hash%9, y=cy*cellSize+4+(hash/9)%9;
        if(x==10) x=9; // Keep the return corridor clear.
        for(auto site:field_landmarks::all)
            if(x==site.x+4 && y==site.y+4) y+=3;
        homes[n++]={world_regions::fieldOrigin+x,y};
    }
    return homes;
}
inline constexpr auto monsters=spawnHomes();
constexpr auto typesById() {
    std::array<int,monsters.size()> types{};
    for(std::size_t i=0;i<types.size();++i) types[i]=i%3==2?2:1;
    return types;
}
inline constexpr auto monsterTypes=typesById();
}
