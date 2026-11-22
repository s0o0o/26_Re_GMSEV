#include "../shared/resident_dialogue.hpp"
#include <cassert>
#include <string>
#include <algorithm>
#include <cstdio>
int main(){using namespace resident_dialogue;unsigned cases=0;
    auto valid=[&](const wchar_t* value){const std::wstring text=value;assert(!text.empty());assert(std::count(text.begin(),text.end(),L'\n')==1);++cases;};
    for(int type:{100,101,102})for(int page:{0,1}){valid(greeting(type,page));assert(std::wstring(greeting(type,page))==greeting(type,page));assert(std::wstring(greeting(type,0))!=greeting(type,1));}
    for(auto stage:{Stage::Available,Stage::Active,Stage::Ready,Stage::Reported})for(unsigned progress:{0u,1u,2u})for(int page:{0,1}){valid(walk(stage,progress,page));assert(std::wstring(walk(stage,progress,0))!=walk(stage,progress,1));}
    for(int type:{100,101})for(auto stage:{Stage::Available,Stage::Active,Stage::Ready,Stage::Reported})for(int bits=0;bits<4;++bits)for(int page:{0,1}){valid(experience(type,stage,bits&1,bits&2,page));assert(std::wstring(experience(type,stage,bits&1,bits&2,0))!=experience(type,stage,bits&1,bits&2,1));}
    assert(std::wstring(experience(100,Stage::Active,false,true)).find(L"(1)")!=std::wstring::npos);
    assert(std::wstring(experience(100,Stage::Active,true,false)).find(L"(2)")!=std::wstring::npos);
    assert(std::wstring(experience(101,Stage::Active,false,true)).find(L"(3)")!=std::wstring::npos);
    assert(std::wstring(experience(101,Stage::Active,true,false)).find(L"(4)")!=std::wstring::npos);
    for(int type:{100,101})assert(std::wstring(experience(type,Stage::Ready,true,true)).find(L"[Q]")!=std::wstring::npos);
    for(int type:{-1,0,99,103,999}){assert(std::wstring(greeting(type,0)).empty());assert(std::wstring(experience(type,Stage::Active,false,false)).empty());}
    assert(std::wstring(experience(102,Stage::Available,false,false)).empty());
    assert(std::wstring(walk(static_cast<Stage>(255),0)).empty());
    assert(std::wstring(experience(100,static_cast<Stage>(255),false,false)).empty());
    assert(std::wstring(greeting(102,-1))==greeting(102,0));assert(std::wstring(walk(Stage::Active,1,999))==walk(Stage::Active,1,0));
    std::printf("Resident dialogue pure content: %u cases, pages/status/progress/resident isolation/invalid/determinism PASS\n",cases);
}
