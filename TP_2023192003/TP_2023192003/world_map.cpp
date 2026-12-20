#include "world_map.hpp"
#include <mutex>
#include <queue>

namespace {
std::mutex mapMutex;
field_chunks::Cache terrain;
using field_pickups::Kind;
field_pickups::Layout pickups(field_pickups::width*field_pickups::height);
struct Respawn {
    respawn_policy::Tick at;
    world_regions::Position position;
    Kind kind;
    bool operator<(const Respawn& other) const { return at>other.at; }
};
std::priority_queue<Respawn> pending;
bool walkableLocked(world_regions::Position p) {
    if(!world_regions::valid(p)) return false;
    return p.region==world_regions::Id::SunnyPeak ? field_terrain::walkable(terrain.at(p))
        : clubhouse::walkable(p.x,p.y);
}
Kind takePickup(world_regions::Position p,respawn_policy::Tick now,bool seedOnly) {
    if(p.region!=world_regions::Id::SunnyPeak || !world_regions::valid(p)) return Kind::None;
    std::lock_guard<std::mutex> lock(mapMutex);
    auto& kind=pickups[field_pickups::index(p.x,p.y)];
    if(kind==Kind::None || (seedOnly && kind!=Kind::Seed)) return Kind::None;
    const auto taken=kind;
    pending.push({now+respawn_policy::seedDelay,p,taken});
    kind=Kind::None;
    return taken;
}
}
int mapTileAt(world_regions::Position p) {
    if(!world_regions::valid(p)) return 8;
    std::lock_guard<std::mutex> lock(mapMutex);
    if(!walkableLocked(p)) return 3;
    return p.region==world_regions::Id::SunnyPeak
        ? static_cast<int>(pickups[field_pickups::index(p.x,p.y)]) : 0;
}
// One lock per four-row packet. Compute static collision directly for linear scans
// rather than evicting movement chunks for every distant observer.
void fillMapTiles(sc_packet_mapInfo& packet) {
    std::lock_guard<std::mutex> lock(mapMutex);
    const auto region=static_cast<world_regions::Id>(packet.region);
    for(int y=0;y<4;++y) for(int x=0;x<SCREEN_WIDTH;++x) {
        const world_regions::Position p{region,packet.left_x+x,packet.top_y+y};
        auto& tile=packet.tiles[y][x];
        if(!world_regions::valid(p)) tile=8;
        else if(!world_layout::walkable(p)) tile=3;
        else tile=region==world_regions::Id::SunnyPeak ?
            static_cast<std::uint8_t>(pickups[field_pickups::index(p.x,p.y)]) : 0;
    }
}
int mapTileAt(int x,int y) { return mapTileAt(world_regions::decode(x,y)); }
bool playerCanMove(world_regions::Position p) noexcept {
    if(!world_regions::valid(p)) return false;
    std::lock_guard<std::mutex> lock(mapMutex);
    return walkableLocked(p);
}
bool playerCanMove(int x,int y) noexcept { return playerCanMove(world_regions::decode(x,y)); }
bool collectSeed(world_regions::Position p,respawn_policy::Tick now) {
    return takePickup(p,now,true)==Kind::Seed;
}
bool collectSeed(int x,int y,respawn_policy::Tick now) { return collectSeed(world_regions::decode(x,y),now); }
Kind collectFieldPickup(world_regions::Position p,respawn_policy::Tick now) { return takePickup(p,now,false); }
std::vector<world_regions::Position> restorePickups(respawn_policy::Tick now) {
    std::lock_guard<std::mutex> lock(mapMutex);
    std::vector<world_regions::Position> restored;
    while(!pending.empty() && pending.top().at<=now) {
        const auto item=pending.top();
        restored.push_back(item.position);
        pickups[field_pickups::index(item.position.x,item.position.y)]=item.kind;
        pending.pop();
    }
    return restored;
}

void initializeFieldMap() {
    std::lock_guard<std::mutex> lock(mapMutex);
    pickups=field_pickups::makeLayout();
    pending={};
    terrain.clear();
}
field_chunks::Stats mapCacheStats() { std::lock_guard<std::mutex> lock(mapMutex); return terrain.stats(); }
