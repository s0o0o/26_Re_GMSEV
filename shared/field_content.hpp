#pragma once
#include "world_layout.hpp"
#include "field_landmarks.hpp"
#include <array>
#include <algorithm>
#include <random>
#include <vector>
#include <stdexcept>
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

// The first three slots also serve the explicit three-monster test profile.
inline constexpr std::array<Point,3> starterHomes = {{{36,6},{47,6},{48,10}}};
constexpr int spawnCount=200000;
constexpr int cellSize=20;
constexpr int columns=world_regions::fieldWidth/cellSize, rows=world_regions::fieldHeight/cellSize;
static_assert(columns*rows*20==spawnCount);

inline std::vector<Point> spawnHomes(unsigned seed) {
    std::mt19937 rng(seed);
    std::vector<Point> homes(starterHomes.begin(),starterHomes.end());
    homes.reserve(spawnCount);
    std::vector<unsigned char> occupied(world_regions::fieldWidth*world_regions::fieldHeight);
    std::vector<int> quota(columns*rows,20);
    quota[0]-=static_cast<int>(starterHomes.size());
    auto add=[&](int x,int y) {
        if(field_terrain::starter(x,y) || field_terrain::at(x,y)!=field_terrain::Tile::Grass ||
           !monsterCanStand(world_regions::Position{world_regions::Id::SunnyPeak,x,y})) return false;
        auto& used=occupied[y*world_regions::fieldWidth+x];
        auto& left=quota[(y/cellSize)*columns+x/cellSize];
        if(used || left==0) return false;
        for(auto site:field_landmarks::all) if(site.x==x && site.y==y) return false;
        used=1;
        --left;
        homes.push_back({world_regions::fieldOrigin+x,y});
        return true;
    };
    // Random offset, then bounded linear fallback if many tiles are blocked.
    auto sample=[&](int x,int y,int width) {
        const int area=width*width;
        std::uniform_int_distribution<int> offset(0,area-1);
        int slot=0;
        for(int i=0;i<16+area;++i) {
            slot=i<16 ? offset(rng) : (slot+1)%area;
            if(add(x+slot%width,y+slot/width)) return;
        }
        throw std::logic_error("Insufficient grass for monster spawn quota");
    };
    for(auto site:field_landmarks::all)
        for(int i=0;i<2;++i) sample(site.x-5,site.y-5,11);
    const auto fixedPrefix=homes.size();
    for(int cy=0;cy<rows;++cy) for(int cx=0;cx<columns;++cx)
        while(quota[cy*columns+cx]) sample(cx*cellSize,cy*cellSize,cellSize);
    // Lower runtime limits must not truncate the field to its northern rows.
    std::shuffle(homes.begin()+fixedPrefix,homes.end(),rng);
    return homes;
}

struct MonsterHomes {
    static const std::vector<Point>& data() {
#ifdef GMSEV_MASS_METRICS
        static const auto homes=spawnHomes(129u);
#else
        static const auto homes=spawnHomes(std::random_device{}());
#endif
        return homes;
    }
    constexpr std::size_t size() const { return spawnCount; }
    Point operator[](std::size_t i) const {
        return i<starterHomes.size()?starterHomes[i]:data()[i];
    }
    auto begin() const { return data().begin(); }
    auto end() const { return data().end(); }
};
inline constexpr MonsterHomes monsters{};
struct MonsterTypes {
    constexpr int operator[](std::size_t i) const { return i%3==2?2:1; }
};
inline constexpr MonsterTypes monsterTypes{};
}
