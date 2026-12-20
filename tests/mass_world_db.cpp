// Fixed routes shared by all random spawn runs. No ODBC link.
#include "../TP_2023192003/TP_2023192003/game_database.hpp"
bool initializeDB(){return true;}
void finalizeDB(){}
LoginLookupResult get_DB_login_info(int& id,int& x,int& y,int& hp,int& level,int& exp,int& seed,int& maxHp,int& damage){
    const int slot=id-920000000;
    if(slot<0 || slot>=1000) return LoginLookupResult::Error;
    // 40 x 25 cells with enough separation for independent monster audiences.
    x=world_regions::fieldOrigin+25+(slot%40)*50;
    y=40+(slot/40)*80;
    hp=maxHp=30; level=1; exp=0; seed=40; damage=1;
    return LoginLookupResult::Found;
}
bool insert_new_user(int,const char*){return false;}
bool update_user_info(int,int,int,int,int,int,int,int,int){return true;}
