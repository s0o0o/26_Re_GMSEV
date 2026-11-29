#pragma once
#include "npc_script.hpp"
#include "../../shared/town_behaviour.hpp"

namespace town_resident_script {
class Policy {
    npc_script::Handle state_;
public:
    bool load(const char* source,std::string& error,bool file=true) {
        state_.reset();
        npc_script::Handle candidate(luaL_newstate(),lua_close);
        if(!candidate) { error="Lua allocation failed"; return false; }
        auto* lua=candidate.get();
        const int status=file ? luaL_loadfile(lua,source) : luaL_loadstring(lua,source);
        if(status!=LUA_OK) { error=lua_tostring(lua,-1); return false; }
        if(!npc_script::protectedCall(lua,0,0,error)) return false;
        lua_getglobal(lua,"should_walk");
        if(!lua_isfunction(lua,-1)) { error="missing should_walk callback"; return false; }
        lua_pop(lua,1);
        state_=std::move(candidate);
        return true;
    }
    town_behaviour::Choice choose(int type,int roll,std::string& error) {
        using Choice=town_behaviour::Choice;
        if(!state_) return Choice::Default;
        {
            auto* lua=state_.get();
            npc_script::StackScope stack(lua);
            if(npc_script::invoke(lua,"should_walk",{type,roll},1,error)){
                if(lua_isboolean(lua,-1)) return lua_toboolean(lua,-1) ? Choice::Walk : Choice::Rest;
                error="should_walk must return a boolean";
            }
        }
        state_.reset();
        return Choice::Default;
    }
};
}
