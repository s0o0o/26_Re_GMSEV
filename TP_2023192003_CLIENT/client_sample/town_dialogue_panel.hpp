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
    static void stepped(sf::RenderTarget& target,sf::FloatRect r,sf::Color color) {
        sf::VertexArray strips(sf::Quads);
        const auto strip=[&](float x,float y,float w,float h){
            strips.append({{x,y},color});strips.append({{x+w,y},color});
            strips.append({{x+w,y+h},color});strips.append({{x,y+h},color});
        };
        strip(r.left+4,r.top,r.width-8,2);
        strip(r.left+2,r.top+2,r.width-4,2);
        strip(r.left,r.top+4,r.width,r.height-8);
        strip(r.left+2,r.top+r.height-4,r.width-4,2);
        strip(r.left+4,r.top+r.height-2,r.width-8,2);
        target.draw(strips);
    }
    static void box(sf::RenderTarget& target,sf::FloatRect r,sf::Color color) {
        stepped(target,r,{130,86,54});
        stepped(target,{r.left+2,r.top+2,r.width-4,r.height-4},color);
    }
    static void left(sf::RenderTarget& target,const sf::Font& font,const sf::String& value,sf::FloatRect r,unsigned size) {
        PixelText t(value,font,size);t.setFillColor({72,46,37});leftText(t,r);target.draw(t);
    }
    static void text(sf::RenderTarget& target,const sf::Font& font,const sf::String& value,sf::FloatRect r,unsigned size=20) {
        PixelText t(value,font,size);t.setFillColor({72,46,37});centerText(t,r);target.draw(t);
    }
public:
    town_dialogue::State state;
    inline static const sf::FloatRect panel{460,655,425,130},nextButton{817,720,56,22},
        closeButton{843,748,30,30},guideButton{711,748,100,29},questButton{572,748,135,29};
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
        if(const auto* goal=guide.landmark()) guideReply_=sf::String(goal->name)+L"\uc73c\ub85c \uac00 \ubcf4\uc790!\n\uc9c0\ub3c4\uc5d0\uc11c \ubaa9\ud45c\ub97c \ud655\uc778\ud574.";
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
        const sf::IntRect bubble{30,27,50,52};
        sf::Sprite sprite(icon,bubble);sprite.setPosition(area.left,area.top);
        sprite.setScale(area.width/bubble.width,area.height/bubble.height);target.draw(sprite);
    }
    void draw(sf::RenderTarget& target,const sf::Font& font,const TownNpcRenderer& renderer,float seconds) const {
        if(!visible())return;
        box(target,panel,{252,247,235});
        const sf::FloatRect portraitFrame{468,671,98,98},face{472,675,90,90};
        box(target,portraitFrame,{255,239,213});
        const auto rect=TownNpcRenderer::frame(state.type,seconds);
        if(!profile_portraits::atlas().draw(target,1+state.type-town_npcs::firstType,face)){
            const auto scale=(std::min)(face.width/rect.width,face.height/rect.height);
            sf::Sprite portrait(renderer.texture(state.type),rect);portrait.setScale(scale,scale);
            portrait.setPosition(face.left+std::floor((face.width-rect.width*scale)/2),
                                 face.top+std::floor((face.height-rect.height*scale)/2));target.draw(portrait);
        }
        left(target,font,town_npcs::byType(state.type)->name,{574,660,195,22},18);
        text(target,font,guideReply_.isEmpty()?sf::String(std::to_string(state.page+1)+" / 2"):sf::String(questReply_?(experienceMode_?L"체험":L"산책"):L"안내"),{825,661,48,20},13);
        stepped(target,{572,683,301,60},{234,224,209});
        left(target,font,bodyText(),{580,685,285,35},16);
        if(questResident()) {
            auto label=questStage_==town_walk_quest::Stage::Available?sf::String(L"\uc0b0\ucc45 \uc758\ub8b0 \ubc1b\uae30 (\ubcf4\uc0c1 \uc5c6\uc74c)"):
                questStage_==town_walk_quest::Stage::Ready?sf::String(L"Boss\uc5d0\uac8c \ubcf4\uace0\ud558\uae30"):
                questStage_==town_walk_quest::Stage::Reported?sf::String(L"\uc0b0\ucc45 \ubcf4\uace0 \uc644\ub8cc (\uc811\uc18d \uc911)"):
                sf::String(L"\uc9c4\ud589 \ud655\uc778 ")+std::to_string(questProgress_)+"/2"+L" (\uc811\uc18d \uc911)";
            if(experienceMode_)label=questStage_==town_walk_quest::Stage::Available?sf::String(L"체험 의뢰 받기 (보상 없음)"):
                questStage_==town_walk_quest::Stage::Ready?sf::String(L"Boss에게 체험 보고하기"):
                questStage_==town_walk_quest::Stage::Reported?sf::String(L"체험 보고 완료 (재접속 초기화)"):
                sf::String(L"체험 진행 확인 ")+std::to_string(questProgress_)+L"/2 (접속 중)";
            if(pashminaMode_ && questStage_==town_walk_quest::Stage::Ready)label=L"Pashmina에게 체험 보고하기";
            const auto qualifier=label.find(L" (");
            if(qualifier!=sf::String::InvalidPos)label.erase(qualifier,label.getSize()-qualifier);
            stepped(target,questButton,questEnabled_?sf::Color(244,220,177):sf::Color(226,218,203));
            text(target,font,label,questButton,13);
        }
        stepped(target,guideButton,{244,220,177});text(target,font,L"탐험 안내",guideButton,14);
        text(target,font,state.page?L"마치기":L"다음",nextButton,14);
        hud_menu::icons().drawClose(target,closeButton,armed_==3);
    }
};
