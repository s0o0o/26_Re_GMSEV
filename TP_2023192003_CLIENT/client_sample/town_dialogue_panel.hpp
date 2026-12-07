#pragma once
#include "town_npc_renderer.hpp"
#include "hud_menu_icons.hpp"
#include "profile_portraits.hpp"
#include "../../shared/town_dialogue.hpp"
#include "../../shared/exploration_guidance.hpp"
#include "../../shared/town_walk_quest.hpp"
#include "../../shared/resident_experience_quest.hpp"
#include "../../shared/resident_dialogue.hpp"
class TownDialoguePanel {
    bool eDown_=false,enterDown_=false,spaceDown_=false;
    int armed_=0;
    int promptTarget_=-1;
    bool guideRequested_=false;
    sf::String guideReply_;
    bool qDown_=false,questRequested_=false,questEnabled_=false,questReply_=false;
    town_walk_quest::Stage questStage_=town_walk_quest::Stage::Available;
    unsigned questProgress_=0;
    bool experienceMode_=false;
    bool pashminaMode_=false;
    bool questResident()const{return state.type==100 || (state.type==101 && pashminaMode_);}
    bool flowerInspected_=false,riverCompleted_=false;
    static void box(sf::RenderTarget& target,sf::FloatRect r,sf::Color color) {
        sf::RectangleShape s({r.width,r.height});s.setPosition(r.left,r.top);s.setFillColor(color);
        s.setOutlineColor({130,86,54});s.setOutlineThickness(2);target.draw(s);
    }
    static void text(sf::RenderTarget& target,const sf::Font& font,const sf::String& value,sf::FloatRect r,unsigned size=20) {
        PixelText t(value,font,size);t.setFillColor({72,46,37});centerText(t,r);target.draw(t);
    }
public:
    town_dialogue::State state;
    inline static const sf::FloatRect nextButton{460,600,145,40},closeButton{706,596,48,48},guideButton{245,600,195,40};
    inline static const sf::FloatRect questButton{245,556,525,36};
    bool visible() const {return state.visible();}
    void reset() {state.close();eDown_=enterDown_=spaceDown_=guideRequested_=qDown_=questRequested_=questReply_=false;armed_=0;promptTarget_=-1;guideReply_.clear();}
    void setQuestContext(const town_walk_quest::State& quest,const field_discovery::Record& record) {
        experienceMode_=pashminaMode_=false;
        questStage_=quest.stage();questProgress_=quest.progress(record);questEnabled_=record.active() && questStage_!=town_walk_quest::Stage::Reported;
    }
    void setExperienceContext(const resident_experience_quest::State& quest,const field_investigation::State& actions,bool active) {
        experienceMode_=true;pashminaMode_=quest.residentType()==101;questStage_=quest.stage();questProgress_=quest.progress(actions);
        flowerInspected_=actions.inspected(quest.inspectId());riverCompleted_=actions.completed(quest.experienceId());
        questEnabled_=active && questStage_!=town_walk_quest::Stage::Reported;
    }
    sf::String experienceBody(int page=0) const {
        return resident_dialogue::experience(pashminaMode_?101:100,questStage_,flowerInspected_,riverCompleted_,page);
    }
    sf::String bodyText() const {
        if(!guideReply_.isEmpty())return guideReply_;
        if(questResident() && experienceMode_)return experienceBody(state.page);
        if(state.type==100)return resident_dialogue::walk(questStage_,questProgress_,state.page);
        return resident_dialogue::greeting(state.type,state.page);
    }
    void showExperience(){questReply_=true;guideReply_=experienceBody();}
    bool takeQuestRequest(){const bool value=questRequested_;questRequested_=false;return value;}
    void showQuest(const town_walk_quest::State& quest,const field_discovery::Record& record) {
        questReply_=true;
        guideReply_=resident_dialogue::walk(quest.stage(),quest.progress(record));
    }
    bool takeGuideRequest() {const bool value=guideRequested_;guideRequested_=false;return value;}
    void showGuide(const exploration_guidance::State& guide) {
        questReply_=false;
        if(const auto* goal=guide.landmark()) guideReply_=sf::String(std::to_string(goal->id)+"  "+goal->name)+L"\uc73c\ub85c \uac00 \ubcf4\uc790!\nM \uc9c0\ub3c4\uc5d0\uc11c \ubaa9\ud45c\ub97c \ud655\uc778\ud574.";
        else guideReply_=guide.active()?L"\ubaa8\ub4e0 \ud0d0\ud5d8 \uc9c0\uc810\uc744 \ub458\ub7ec\ubd24\uc5b4!\n\ucc9c\ucc9c\ud788 \uc26c\uc5c8\ub2e4\uac00 \ub610 \ub9cc\ub098.":L"\uc811\uc18d \uc0c1\ud0dc\ub97c \ud655\uc778\ud55c \ub4a4\n\ub2e4\uc2dc \uc774\uc57c\uae30\ud574 \uc918.";
    }
    static const wchar_t* line(int type,int page) {
        return resident_dialogue::greeting(type,page);
    }
    bool handle(const sf::Event& e,sf::Vector2f mouse,world_regions::Position p,const town_dialogue::Candidates& candidates,bool blocked,bool connected,sf::FloatRect prompt={}) {
        const bool wasOpen=visible();state.reconcile(p,candidates,connected);
        if(e.type==sf::Event::LostFocus) {eDown_=enterDown_=spaceDown_=qDown_=false;armed_=0;}
        if(e.type==sf::Event::KeyReleased) {
            if(e.key.code==sf::Keyboard::E)eDown_=false;
            if(e.key.code==sf::Keyboard::Enter)enterDown_=false;
            if(e.key.code==sf::Keyboard::Space)spaceDown_=false;
            if(e.key.code==sf::Keyboard::Q)qDown_=false;
        }
        bool freshE=false,freshEnter=false;
        const bool spacePressed=e.type==sf::Event::KeyPressed && e.key.code==sf::Keyboard::Space;
        const bool freshSpace=spacePressed && !spaceDown_;
        if(spacePressed)spaceDown_=true;
        if(e.type==sf::Event::KeyPressed && e.key.code==sf::Keyboard::E){freshE=!eDown_;eDown_=true;}
        if(e.type==sf::Event::KeyPressed && e.key.code==sf::Keyboard::Enter){freshEnter=!enterDown_;enterDown_=true;}
        bool freshQ=false;if(e.type==sf::Event::KeyPressed && e.key.code==sf::Keyboard::Q){freshQ=!qDown_;qDown_=true;}
        if(wasOpen && !visible()){armed_=0;return true;}
        if(blocked){if(wasOpen)reset();armed_=0;return wasOpen;}
        if(visible()) {
            if(freshQ && questResident() && questEnabled_){questRequested_=true;return true;}
            if(e.type==sf::Event::KeyPressed && e.key.code==sf::Keyboard::G){guideRequested_=true;return true;}
            if(e.type==sf::Event::KeyPressed && e.key.code==sf::Keyboard::Escape){state.close();armed_=0;return true;}
            if(freshE || freshEnter){state.next();guideReply_.clear();armed_=0;return true;}
            if(e.type==sf::Event::MouseButtonPressed && e.mouseButton.button==sf::Mouse::Left)
                armed_=nextButton.contains(mouse)?2:closeButton.contains(mouse)?3:guideButton.contains(mouse)?4:
                    (questResident() && questEnabled_ && questButton.contains(mouse)?5:0);
            if(e.type==sf::Event::MouseButtonReleased && e.mouseButton.button==sf::Mouse::Left) {
                if(armed_==2 && nextButton.contains(mouse)){state.next();guideReply_.clear();}
                if(armed_==3 && closeButton.contains(mouse))state.close();
                if(armed_==4 && guideButton.contains(mouse))guideRequested_=true;
                if(armed_==5 && questResident() && questEnabled_ && questButton.contains(mouse))questRequested_=true;
                armed_=0;
            }
            return true;
        }
        if(blocked || !connected){armed_=0;return false;}
        const auto* candidate=town_dialogue::nearest(p,candidates);
        if(e.type==sf::Event::MouseButtonPressed && e.mouseButton.button==sf::Mouse::Left){
            armed_=candidate && prompt.contains(mouse)?1:0;
            promptTarget_=armed_?candidate->id:-1;
        }
        bool clicked=false;
        if(e.type==sf::Event::MouseButtonReleased && e.mouseButton.button==sf::Mouse::Left){clicked=armed_==1 && candidate && candidate->id==promptTarget_ && prompt.contains(mouse);armed_=0;}
        if((freshE || freshSpace || clicked) && candidate && state.open(p,candidates)){guideReply_.clear();questReply_=false;return true;}
        return spacePressed && candidate;
    }
    void drawPrompt(sf::RenderTarget& target,sf::FloatRect area) const {
        static const sf::Texture icon=[]{
            sf::Texture t;
            const char* path="assets/ui/menu/resident-talk.png";
            t.loadFromFile(std::filesystem::exists(path)?path:"TP_2023192003_CLIENT/client_sample/assets/ui/menu/resident-talk.png");
            t.setSmooth(false);return t;
        }();
        const auto size=icon.getSize();
        if(!size.x || !size.y || !area.width)return;
        sf::Sprite sprite(icon);sprite.setPosition(area.left,area.top);
        sprite.setScale(area.width/size.x,area.height/size.y);target.draw(sprite);
    }
    void draw(sf::RenderTarget& target,const sf::Font& font,const TownNpcRenderer& renderer,float seconds) const {
        if(!visible())return;
        box(target,{100,440,700,220},{255,248,228});
        const auto rect=TownNpcRenderer::frame(state.type,seconds);
        if(!profile_portraits::atlas().draw(target,1+state.type-town_npcs::firstType,{130,464,100,94})){
            sf::Sprite portrait(renderer.texture(state.type),rect);portrait.setScale(2,2);
            portrait.setPosition(130+(100-rect.width*2)/2.f,474);target.draw(portrait);
        }
        if(questResident())text(target,font,L"\uc811\uc18d \uc911\n\uc7ac\uc811\uc18d \ucd08\uae30\ud654",{120,570,110,58},13);
        PixelText residentName(town_npcs::byType(state.type)->name,font,23);residentName.setFillColor({72,46,37});
        leftText(residentName,{245,455,400,30});target.draw(residentName);
text(target,font,guideReply_.isEmpty()?sf::String(std::to_string(state.page+1)+" / 2"):sf::String(questReply_?(experienceMode_?L"체험":L"\uc0b0\ucc45"):L"\uc548\ub0b4"),{690,460,80,24},16);
        const auto body=bodyText();
        text(target,font,body,{245,495,525,58},21);
        if(questResident()) {
            auto label=questStage_==town_walk_quest::Stage::Available?sf::String(L"[Q] \uc0b0\ucc45 \uc758\ub8b0 \ubc1b\uae30 (\ubcf4\uc0c1 \uc5c6\uc74c)"):
                questStage_==town_walk_quest::Stage::Ready?sf::String(L"[Q] Boss\uc5d0\uac8c \ubcf4\uace0\ud558\uae30"):
                questStage_==town_walk_quest::Stage::Reported?sf::String(L"\uc0b0\ucc45 \ubcf4\uace0 \uc644\ub8cc (\uc811\uc18d \uc911)"):
                sf::String(L"[Q] \uc9c4\ud589 \ud655\uc778 ")+std::to_string(questProgress_)+"/2"+L" (\uc811\uc18d \uc911)";
            if(experienceMode_)label=questStage_==town_walk_quest::Stage::Available?sf::String(L"[Q] 체험 의뢰 받기 (보상 없음)"):
                questStage_==town_walk_quest::Stage::Ready?sf::String(L"[Q] Boss에게 체험 보고하기"):
                questStage_==town_walk_quest::Stage::Reported?sf::String(L"체험 보고 완료 (재접속 초기화)"):
                sf::String(L"[Q] 체험 진행 확인 ")+std::to_string(questProgress_)+L"/2 (접속 중)";
            if(pashminaMode_ && questStage_==town_walk_quest::Stage::Ready)label=L"[Q] Pashmina에게 체험 보고하기";
            box(target,questButton,questEnabled_?sf::Color(242,212,155):sf::Color(221,213,191));text(target,font,label,questButton,18);
        } else text(target,font,state.page?L"E / Enter: \ub9c8\uce58\uae30   Esc: \ub2eb\uae30":L"E / Enter: \ub2e4\uc74c   Esc: \ub2eb\uae30",{245,566,525,25},15);
        box(target,guideButton,{242,212,155});text(target,font,L"[G] \ud0d0\ud5d8 \uc548\ub0b4",guideButton,19);
        box(target,nextButton,{242,212,155});text(target,font,state.page?L"\ub9c8\uce58\uae30":L"\ub2e4\uc74c",nextButton,21);
        hud_menu::icons().drawClose(target,closeButton,armed_==3);
    }
};
