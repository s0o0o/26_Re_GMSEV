#include "../TP_2023192003/TP_2023192003/game_database.hpp"

// This binary does not link the production ODBC implementation.
bool initializeDB(){return true;}
void finalizeDB(){}
LoginLookupResult get_DB_login_info(int&,int& x,int& y,int& hp,int& level,int& exp,int& seed,int& maxHp,int& damage){
    x=11; y=12; hp=maxHp=10; level=1; exp=seed=0; damage=1;
    return LoginLookupResult::Found;
}
bool insert_new_user(int,const char*){return false;}
bool update_user_info(int,int,int,int,int,int,int,int,int){return true;}
