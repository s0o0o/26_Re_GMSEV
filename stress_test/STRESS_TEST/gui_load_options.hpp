#pragma once
#include "load_test_config.hpp"
#include <string>
#include "../../shared/isolated_gui_load.hpp"
inline bool isolatedGuiRange(const char* mode,bool ready,int count,int& start) {
    if(!mode || std::string(mode)!="1" || !ready || count<1 || count>MAX_LOAD_TEST_ATTEMPTS) return false;
    start=isolated_gui_load::firstAccount;
    return true;
}
inline bool approvedGuiRange(const char* confirmation,const char* start,int count,int& accountStart) {
    if(!confirmation || confirmation[0]!='1' || confirmation[1]!=0 || count<1 || count>300 || !start) return false;
    const std::string value(start);
    if(value=="900001000") accountStart=900001000;
    else if(value=="900000000") accountStart=900000000;
    else return false;
    return true;
}
