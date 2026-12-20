#pragma once
#include "field_content.hpp"
#include "field_landmarks.hpp"
#include <cstdint>
#include <vector>

namespace field_pickups {
enum class Kind : std::uint8_t { None=0, Seed=4, Droppings=5, Potion=6 };

constexpr int width=world_regions::fieldWidth;
constexpr int height=world_regions::fieldHeight;
using Layout=std::vector<Kind>;

constexpr std::size_t index(int x,int y) { return y*width+x; }

constexpr std::uint32_t mix(std::uint32_t value) {
    value^=value>>16;
    value*=0x7feb352du;
    value^=value>>15;
    value*=0x846ca68bu;
    return value^(value>>16);
}

inline Layout makeLayout() {
    Layout items(width*height);
    for(auto point : field_content::seeds) {
        const auto seed=field_content::position(point);
        items[index(seed.x,seed.y)]=Kind::Seed;
    }
    constexpr int span=5, slots=span*span;
    // Pick at most one prop per cell cluster, with a stable but irregular layout.
    for(int top=0;top<height;top+=span) for(int left=0;left<width;left+=span) {
        const auto hash=mix(static_cast<std::uint32_t>(index(left,top))+0x74b6d42bu);
        const auto roll=mix(hash)%100;
        const auto kind=roll<70 ? Kind::Seed : (roll<93 ? Kind::Potion : Kind::Droppings);
        for(int n=0;n<slots;++n) {
            const int slot=(hash%slots+n*7u)%slots;
            const int x=left+slot%span,y=top+slot/span;
            if(field_terrain::starter(x,y) || field_terrain::at(x,y)!=field_terrain::Tile::Grass) continue;
            const auto detail=field_landmarks::detail(x,y);
            if(detail==1 || detail==3) continue;
            bool landmark=false;
            for(const auto& marker:field_landmarks::all) {
                if(x>=marker.x && x<=marker.x+5 && y>=marker.y && y<=marker.y+3) landmark=true;
            }
            if(landmark) continue;
            items[index(x,y)]=kind;
            break;
        }
    }
    return items;
}
}
