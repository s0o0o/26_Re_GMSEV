// Fixed routes shared by all random spawn runs. No ODBC link.
#include "../TP_2023192003/TP_2023192003/game_database.hpp"
#include "../shared/field_content.hpp"
#include <cstdlib>

// Select one natural spawn nearest each cell centre. Only the DB start position
// changes, with no teleport, damage injection or suspension of the normal AI.
static std::array<field_content::Point,1000> starts{};
static bool combat=false;
bool initializeDB(){
    char setting[4]{};
    size_t size=0;
    combat=getenv_s(&size,setting,sizeof setting,"GMSEV_MASS_COMBAT")==0 && setting[0]=='1';
    if(!combat) return true;
    std::array<int,1000> best;
    best.fill(225);
    for(auto home:field_content::monsters) {
        auto p=field_content::position(home);
        const int i=(p.y/80)*40+p.x/50;
        const int dx=p.x%50-25,dy=p.y%80-40,d=dx*dx+dy*dy;
        if(d<best[i]) { starts[i]=home; best[i]=d; }
    }
    for(auto d:best) if(d==225) return false;
    return true;
}
void finalizeDB(){}
LoginLookupResult get_DB_login_info(int& id,int& x,int& y,int& hp,int& level,int& exp,int& seed,int& maxHp,int& damage){
    const int slot=id-920000000;
    if(slot<0 || slot>=1000) return LoginLookupResult::Error;
    // 40 x 25 cells with enough separation for independent monster audiences.
    x=world_regions::fieldOrigin+25+(slot%40)*50;
    y=40+(slot/40)*80;
    hp=maxHp=30; level=1; exp=0; seed=40; damage=1;
    if(combat) { x=starts[slot].x; y=starts[slot].y; damage=2; }
    return LoginLookupResult::Found;
}
bool insert_new_user(int,const char*){return false;}
bool update_user_info(int,int,int,int,int,int,int,int,int){return true;}
