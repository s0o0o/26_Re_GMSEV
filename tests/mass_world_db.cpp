// Fixed routes shared by all random spawn runs. No ODBC link.
#include "../TP_2023192003/TP_2023192003/game_database.hpp"
#include "../shared/field_content.hpp"
#include <cstdlib>

// Select one natural spawn nearest each cell centre. Only the DB start position
// changes, with no teleport, damage injection or suspension of the normal AI.
static std::array<field_content::Point,5000> starts{};
static bool large=false;
static bool combat=false;
bool initializeDB(){
    char setting[4]{};
    size_t size=0;
    large=getenv_s(&size,setting,sizeof setting,"GMSEV_LARGE_GRID")==0 && setting[0]=='1';
    combat=getenv_s(&size,setting,sizeof setting,"GMSEV_MASS_COMBAT")==0 && setting[0]=='1';
    if(!combat) return true;
    std::array<int,5000> best;
    best.fill(225);
    const int w=large?20:50,h=large?40:80;
    for(auto home:field_content::monsters) {
        auto p=field_content::position(home);
        const int i=(p.y/h)*(2000/w)+p.x/w;
        const int dx=p.x%w-w/2,dy=p.y%h-h/2,d=dx*dx+dy*dy;
        if(d<best[i]) { starts[i]=home; best[i]=d; }
    }
    for(int i=0;i<(large?5000:1000);++i) if(best[i]==225) return false;
    return true;
}
void finalizeDB(){}
LoginLookupResult get_DB_login_info(int& id,int& x,int& y,int& hp,int& level,int& exp,int& seed,int& maxHp,int& damage){
    const int slot=id-920000000;
    if(slot<0 || slot>=(large?5000:1000)) return LoginLookupResult::Error;
    // 40 x 25 cells with enough separation for independent monster audiences.
    x=world_regions::fieldOrigin+25+(slot%40)*50;
    y=40+(slot/40)*80;
    if(large) { x=world_regions::fieldOrigin+10+(slot%100)*20; y=20+(slot/100)*40; }
    hp=maxHp=30; level=1; exp=0; seed=40; damage=1;
    if(combat) { x=starts[slot].x; y=starts[slot].y; damage=2; }
    return LoginLookupResult::Found;
}
bool insert_new_user(int,const char*){return false;}
bool update_user_info(int,int,int,int,int,int,int,int,int){return true;}
