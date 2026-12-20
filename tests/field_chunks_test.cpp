#include "../TP_2023192003/TP_2023192003/world_map.hpp"
#include "../TP_2023192003/TP_2023192003/pathfinder.hpp"
#include "../TP_2023192003/TP_2023192003/database_position.hpp"
#include "../shared/protocol.hpp"
#include <cassert>
#include <climits>
#include <queue>
#include <cstdio>
int main() {
    using world_regions::Id; using world_regions::Position; using field_terrain::Tile;
    initializeFieldMap(); assert(mapCacheStats().resident==0);
    assert(world_regions::fieldWidth==2000 && world_regions::fieldHeight==2000);
    sc_packet_avatar_info oldInfo{}; oldInfo.size=sizeof(oldInfo); oldInfo.type=S2C_P_AVATAR_INFO; oldInfo.version=3;
    assert(!is_valid_server_packet(reinterpret_cast<const std::uint8_t*>(&oldInfo),sizeof(oldInfo)));
    field_chunks::Cache cache(3);
    std::array<int,7> pickupCounts{};
    std::array<Position,7> firstPickup{};
    std::array<unsigned,16> sectorsWithPickups{};
    for(int y=0;y<2000;++y) for(int x=0;x<2000;++x) {
        const Position p{Id::SunnyPeak,x,y};
        assert(cache.at(p)==field_terrain::at(x,y));
        assert(playerCanMove(p)==field_terrain::walkable(x,y));
        const int tile=mapTileAt(p);
        assert((tile==3)==!field_terrain::walkable(x,y));
        if(tile>=4 && tile<=6) {
            ++pickupCounts[tile];
            firstPickup[tile]=p;
            assert(field_terrain::at(x,y)==Tile::Grass);
            assert(field_landmarks::detail(x,y)!=1 && field_landmarks::detail(x,y)!=3);
            ++sectorsWithPickups[(y/500)*4+x/500];
        }
        assert(cache.stats().resident<=3 && mapCacheStats().resident<=16);
    }
    assert(pickupCounts[4]>100000 && pickupCounts[4]<125000);
    assert(pickupCounts[5]>8000 && pickupCounts[5]<15000);
    assert(pickupCounts[6]>30000 && pickupCounts[6]<45000);
    for(auto count:sectorsWithPickups) assert(count>9600 && count<=10000);
    for(int kind=4;kind<=6;++kind) {
        const auto p=firstPickup[kind];
        assert(static_cast<int>(collectFieldPickup(p,10))==kind);
        assert(mapTileAt(p)==0 && collectFieldPickup(p,11)==field_pickups::Kind::None);
    }
    assert(restorePickups(20009).empty() && restorePickups(20010).size()==3);
    for(int kind=4;kind<=6;++kind) assert(mapTileAt(firstPickup[kind])==kind);
    std::printf("Pickup layout: %d seeds, %d droppings, %d potions\n",pickupCounts[4],pickupCounts[5],pickupCounts[6]);
    assert(cache.stats().evictions>0 && mapCacheStats().evictions>0);
    assert(field_terrain::at(81,32)==Tile::Bridge && field_terrain::at(81,30)==Tile::Water);
    assert(field_terrain::at(32,129)==Tile::Trail && field_terrain::at(40,129)==Tile::Cliff);
    assert(playerCanMove({Id::SunnyPeak,19,9}) && playerCanMove({Id::SunnyPeak,20,9}));
    assert(!playerCanMove({Id::SunnyPeak,19,7}));
    std::vector<bool> visited(2000*2000); std::queue<std::pair<int,int>> queue;
    visited[10*2000+10]=true; queue.push({10,10});
    while(!queue.empty()) {
        const auto p=queue.front(); queue.pop();
        for(auto d : {std::pair<int,int>{0,1},{0,-1},{1,0},{-1,0}}) {
            const int x=p.first+d.first,y=p.second+d.second;
            if(x<0 || y<0 || x>=2000 || y>=2000 || visited[y*2000+x] || !field_terrain::walkable(x,y)) continue;
            visited[y*2000+x]=true; queue.push({x,y});
        }
    }
    std::size_t reachable=0;
    for(int y=0;y<2000;++y) for(int x=0;x<2000;++x) {
        if(field_terrain::walkable(x,y)) { assert(visited[y*2000+x]); ++reachable; }
    }
    assert(reachable>3900000 && visited[1998*2000+1998] && visited[32*2000+81] && visited[224*2000+81]);
    const Position seed{Id::SunnyPeak,4,8};
    assert(collectSeed(seed,1000));
    for(int y=0;y<2000;y+=16) for(int x=0;x<2000;x+=16) mapTileAt(Position{Id::SunnyPeak,x,y});
    assert(mapTileAt(seed)==0 && !collectSeed(seed,1001));
    assert(restorePickups(1000+respawn_policy::seedDelay-1).empty());
    assert(restorePickups(1000+respawn_policy::seedDelay).size()==1 && mapTileAt(seed)==4);
    assert(!playerCanMove({Id::SunnyPeak,2000,255}) && mapTileAt(Position{})==8);
    const auto before=cache.stats().resident;
    assert(cache.at({Id::SunnyPeak,INT_MIN,INT_MAX})==Tile::Cliff && cache.stats().resident==before);
    assert(field_chunks::generate(INT_MAX,INT_MIN).cells[0]==Tile::Cliff);
    const auto bounds=field_chunks::visible(15,15); assert(bounds.left==0 && bounds.right==2 && bounds.bottom==1);
    const auto end=field_chunks::visible(250,250,INT_MAX,INT_MAX); assert(end.right==124 && end.bottom==124);
    assert(field_chunks::visible(-1,0).right==-1);
    assert(field_chunks::onScreen({Id::SunnyPeak,1998,1998},Id::SunnyPeak,1982,1984));
    assert(!field_chunks::onScreen({Id::Clubhouse,10,10},Id::SunnyPeak,0,0));
    assert(!field_chunks::onScreen({Id::SunnyPeak,10,10},Id::SunnyPeak,INT_MIN,0));
    world_regions::LegacyPosition legacy;
    assert(database_position::encodeLegacy({Id::SunnyPeak,1998,1998},legacy) && legacy.x==2030 && legacy.y==1998);
    auto restored=database_position::restoreLegacy(legacy.x,legacy.y); assert(!restored.recovered && restored.position.x==1998);
    PathSearchStats stats;
    assert(findPathAStar({Id::SunnyPeak,32,32},{Id::SunnyPeak,240,240},32,&stats).empty());
    assert(stats.exhausted && stats.expanded==32 && stats.allocated<=129);
    assert(!findPathAStar({Id::SunnyPeak,79,32},{Id::SunnyPeak,85,32},1024,&stats).empty());
    assert(!stats.exhausted && stats.expanded<1024);
    std::printf("chunks: full terrain/collision/connectivity (%zu tiles), bounded LRU, pickup eviction, camera/DB edges, path budget PASS\n",reachable);
}
