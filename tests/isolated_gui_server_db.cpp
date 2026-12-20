#include "../TP_2023192003/TP_2023192003/game_database.hpp"

// This binary does not link the production ODBC implementation.
#include "../shared/field_terrain.hpp"
#include <cstdlib>
#include <random>

static bool fieldSpawn=false;
bool initializeDB(){
    char value[4]{};
    size_t size=0;
    fieldSpawn=getenv_s(&size,value,sizeof value,"GMSEV_GUI_FIELD")==0
        && size==2 && value[0]=='1';
    return true;
}
void finalizeDB(){}
LoginLookupResult get_DB_login_info(int& id,int& x,int& y,int& hp,int& level,int& exp,int& seed,int& maxHp,int& damage){
    x=11; y=12;
    if(fieldSpawn){
        std::mt19937 rng(static_cast<unsigned>(id));
        std::uniform_int_distribution<int> col(1,world_regions::fieldWidth-2);
        std::uniform_int_distribution<int> row(1,world_regions::fieldHeight-2);
        do {
            x=col(rng);
            y=row(rng);
        } while(!field_terrain::walkable(x,y));
        x+=world_regions::fieldOrigin;
    }
    hp=maxHp=10; level=1; exp=seed=0; damage=1;
    return LoginLookupResult::Found;
}
bool insert_new_user(int,const char*){return false;}
bool update_user_info(int,int,int,int,int,int,int,int,int){return true;}
