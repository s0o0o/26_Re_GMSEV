#include "legacy_position_fixture.hpp"
#include "../TP_2023192003/TP_2023192003/monster_lifecycle.hpp"
#include "../TP_2023192003/TP_2023192003/world_map.hpp"
#include <cassert>
#include <vector>
int main() {
    GameObjectState object;
    MonsterState monster;
    object._id=MAX_USER; object._hp=0; setTestLegacyX(object,40); setTestLegacyY(object,8);
    const auto oldTicket=monster.generation.load();
    markMonsterDead(monster,1000);
    const auto deadTicket=monster.generation.load();
    assert(!respawn_policy::accepts(oldTicket,deadTicket,true));
    assert(!reviveMonster(object,monster,30999));
    assert(reviveMonster(object,monster,31000));
    assert(object._hp == 5 && testLegacy(object).x == field_content::monsters[0].x && testLegacy(object).y == field_content::monsters[0].y);
    assert(!monster._isDie && !monster._isActive && !monster._isMonsterChase);
    assert(!respawn_policy::accepts(oldTicket,monster.generation.load(),false));
    assert(!respawn_policy::accepts(deadTicket,monster.generation.load(),false));
    assert(respawn_policy::accepts(monster.generation.load(),monster.generation.load(),false));
    assert(!reviveMonster(object,monster,999999));
    markMonsterDead(monster,40000);
    const auto deadline=monster.respawnAt;
    markMonsterDead(monster,41000);
    assert(monster.respawnAt == deadline);
    assert(reviveMonster(object,monster,70000));
    assert(field_content::monsters.size()==200000);
    std::vector<unsigned char> homes(2000*2000);
    std::vector<int> cells(100*100);
    for(int i=0;i<static_cast<int>(field_content::monsters.size());++i) {
        const auto p=field_content::position(field_content::monsters[i]);
        assert(field_content::monsterCanStand(p));
        assert(p.region==world_regions::Id::SunnyPeak);
        assert(!homes[p.y*2000+p.x]);
        homes[p.y*2000+p.x]=1;
        ++cells[(p.y/20)*100+p.x/20];
        if(i>=3) assert(field_terrain::at(p.x,p.y)==field_terrain::Tile::Grass);
        for(auto site:field_landmarks::all) assert(p.x!=site.x || p.y!=site.y);
        object._id=MAX_USER+i;
        markMonsterDead(monster,80000);
        assert(!reviveMonster(object,monster,109999));
        assert(reviveMonster(object,monster,110000));
        assert(object.position.region==p.region && object.position.x==p.x && object.position.y==p.y);
    }
    for(auto count:cells) assert(count==20);
    for(auto site:field_landmarks::all) {
        int nearby=0;
        for(int y=site.y-5;y<=site.y+5;++y) for(int x=site.x-5;x<=site.x+5;++x)
            nearby+=homes[y*2000+x];
        assert(nearby>=2);
    }
    auto first=field_content::spawnHomes(123),second=field_content::spawnHomes(456);
    int changed=0;
    for(int i=0;i<200000;++i)
        if(first[i].x!=second[i].x || first[i].y!=second[i].y) ++changed;
    assert(changed>190000);
    initializeFieldMap();
    auto seed=field_content::seeds[0];
    assert(collectSeed(seed.x,seed.y,100));
    assert(restorePickups(20099).empty());
    auto restored=restorePickups(20100);
    assert(restored.size() == 1 && mapTileAt(seed.x,seed.y) == 4);
    assert(restorePickups(99999).empty());
    assert(collectSeed(seed.x,seed.y,100000));
    assert(restorePickups(119999).empty());
    assert(restorePickups(120000).size() == 1);
}
