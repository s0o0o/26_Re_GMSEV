#define main production_client_main
#include "../TP_2023192003_CLIENT/client_sample/client.cpp"
#undef main
#include <cassert>
#include <filesystem>
int main(){using Stage=town_walk_quest::Stage;const auto root=std::filesystem::current_path();std::filesystem::current_path(root/"TP_2023192003_CLIENT/client_sample");assert(gameFont().loadFromFile("neodgm.ttf") && townNpcRenderer().load("assets/npcs/source") && clubhouseRenderer().load("assets/maps/clubhouse-sheet.png"));
    TownDialoguePanel panel;unsigned checked=0,rendered=0;
    auto check=[&](const sf::String& expected,const char* capture){
        const auto target=panel.state.target;const auto page=panel.state.page;
        assert(panel.bodyText()==expected && panel.bodyText()==expected);
        sf::Text text(panel.bodyText(),gameFont(),21);const auto bounds=text.getLocalBounds();
        if(bounds.width>525 || bounds.height>58)std::fprintf(stderr,"Text bounds type=%d page=%d width=%f height=%f\n",panel.state.type,page,bounds.width,bounds.height);
        assert(bounds.width<=525 && bounds.height<=58);assert(panel.state.target==target && panel.state.page==page);++checked;
        if(!capture)return;
        for(auto size:{sf::Vector2u{900,800},sf::Vector2u{1280,720},sf::Vector2u{800,900}}){sf::RenderTexture out;assert(out.create(size.x,size.y));out.clear({32,24,24});auto fit=display_layout::fit(size.x,size.y);sf::View view({0,0,900,800});view.setViewport({fit.left/size.x,fit.top/size.y,fit.width/size.x,fit.height/size.y});out.setView(view);clubhouseRenderer().draw(out,world_regions::Id::Clubhouse,0,0);panel.draw(out,gameFont(),townNpcRenderer(),.4f);out.display();assert(out.getTexture().copyToImage().saveToFile((root/(std::string("build/tests/resident-content-")+capture+"-"+std::to_string(size.x)+"x"+std::to_string(size.y)+".png")).string()));++rendered;}
    };
    for(auto stage:{Stage::Available,Stage::Active,Stage::Ready,Stage::Reported})for(unsigned progress:{0u,1u,2u}){
        field_discovery::Record record;record.start();if(progress>=1)record.observe({world_regions::Id::SunnyPeak,32,32});if(progress>=2)record.observe({world_regions::Id::SunnyPeak,90,96});town_walk_quest::State walk;
        if(stage!=Stage::Available)assert(walk.accept(record,true));
        if(stage==Stage::Ready || stage==Stage::Reported){record.observe({world_regions::Id::SunnyPeak,32,32});record.observe({world_regions::Id::SunnyPeak,90,96});walk.update(record);if(stage==Stage::Reported)assert(walk.report(record,true));}
        const auto before=walk.stage();const auto beforeCount=record.count();panel.reset();panel.setQuestContext(walk,record);panel.state={town_npcs::baseId,100,0};
        for(int page:{0,1}){panel.state.page=page;check(resident_dialogue::walk(walk.stage(),walk.progress(record),page),stage==Stage::Active && progress==1 && page==0?"walk":nullptr);}
        assert(walk.stage()==before && record.count()==beforeCount);
    }
    for(int type:{100,101})for(auto stage:{Stage::Available,Stage::Active,Stage::Ready,Stage::Reported})for(int bits=0;bits<4;++bits){
        resident_experience_quest::State quest(type==100?1:3,type==100?2:4,type);field_investigation::State actions;
        auto prepare=[&](bool inspect,bool complete){if(inspect){const auto* l=field_investigation::byId(quest.inspectId());assert(actions.open({world_regions::Id::SunnyPeak,l->x,l->y},true));actions.close();}if(complete){const auto* l=field_investigation::byId(quest.experienceId());world_regions::Position p{world_regions::Id::SunnyPeak,l->x,l->y};assert(actions.open(p,true));assert(actions.begin(p,true,1000));actions.tick(1900,p,true);actions.close();}};
        prepare(bits&1,bits&2);if(stage!=Stage::Available)assert(quest.accept(true,true,true,actions));if(stage==Stage::Ready || stage==Stage::Reported){actions.reset();prepare(true,true);quest.update(true,actions);if(stage==Stage::Reported)assert(quest.report(true,true,actions));}
        const auto before=quest.stage();const auto progress=quest.progress(actions);panel.reset();panel.setExperienceContext(quest,actions,true);panel.state={town_npcs::baseId+type-100,type,0};
        for(int page:{0,1}){panel.state.page=page;const char* capture=type==100 && stage==Stage::Active && bits==1 && page==0?"boss":type==101 && stage==Stage::Ready && bits==3 && page==1?"pashmina":nullptr;check(resident_dialogue::experience(type,quest.stage(),actions.inspected(quest.inspectId()),actions.completed(quest.experienceId()),page),capture);}
        panel.showExperience();check(resident_dialogue::experience(type,quest.stage(),actions.inspected(quest.inspectId()),actions.completed(quest.experienceId())),nullptr);assert(quest.stage()==before && quest.progress(actions)==progress);
    }
    panel.reset();panel.state={town_npcs::baseId+2,102,1};check(resident_dialogue::greeting(102,1),"snoozer");exploration_guidance::State guide;field_discovery::Record record;record.start();guide.update(record);panel.showGuide(guide);assert(panel.bodyText()!=resident_dialogue::greeting(102,1));
    std::printf("Resident content production adapter/read-only/reply priority/font bounds: %u checks, %u existing-renderer fixtures PASS. No UI redesign.\n",checked,rendered);
}
