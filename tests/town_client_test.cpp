// Execute the real client ENTER/LEAVE path without running its network/login main.
#define main production_client_main_not_executed
#include "../TP_2023192003_CLIENT/client_sample/client.cpp"
#undef main
#include <cassert>
#include <filesystem>
int main() {
    assert(townNpcRenderer().load("TP_2023192003_CLIENT/client_sample/assets/npcs/source"));
    assert(gameFont().loadFromFile("TP_2023192003_CLIENT/client_sample/neodgm.ttf"));
    sf::RenderWindow window(sf::VideoMode(900,800),"Town client packet regression"); window.setVisible(false); g_window=&window;
    g_left_x=world_layout::cameraX(clubhouse::spawnX); g_top_y=world_layout::cameraY(clubhouse::spawnY);
    for(const auto& definition : town_npcs::residents) {
        sc_packet_enter packet{}; packet.size=sizeof(packet); packet.type=S2C_P_ENTER;
        packet.id=definition.id; packet.monType=definition.type; packet.x=definition.x; packet.y=definition.y;
        packet.hp=packet.max_hp=1; strcpy_s(packet.name,definition.name);
        ProcessPacket(reinterpret_cast<char*>(&packet));
        const auto& object=players.at(definition.id);
        assert(object._monType==definition.type && object.id==definition.id && std::strcmp(object.name,definition.name)==0);
        assert(object.position.region==world_regions::Id::Clubhouse && object.position.x==definition.x);
        assert(combatHud().hp(definition.id)==-1);
        sc_packet_move move{}; move.size=sizeof(move); move.type=S2C_P_MOVE; move.id=definition.id;
        move.x=definition.x+1; move.y=definition.y;
        ProcessPacket(reinterpret_cast<char*>(&move));
        assert(players.at(definition.id).townMotion.facing==town_motion::Right);
        const auto sample=players.at(definition.id).townMotion.sample(combatClock.getElapsedTime().asSeconds());
        assert(sample.x>=definition.x && sample.x<=definition.x+1);
        window.clear(); players.at(definition.id).draw(); window.display();
    }
    sc_packet_enter unknown{}; unknown.size=sizeof(unknown); unknown.type=S2C_P_ENTER;
    unknown.id=town_npcs::baseId+99; unknown.monType=999;
    ProcessPacket(reinterpret_cast<char*>(&unknown)); assert(!players.count(unknown.id));
    sf::Image pixels; pixels.create(104,52,sf::Color::White); sf::Texture texture; assert(texture.loadFromImage(pixels));
    sf::Image single;single.create(50,50,sf::Color::White);sf::Texture singleTexture;assert(singleTexture.loadFromImage(single));
    monHamster=&texture; hunHamster=&singleTexture;
    for(const auto& definition : town_npcs::residents) {
        sc_packet_leave leave{}; leave.size=sizeof(leave); leave.type=S2C_P_LEAVE; leave.id=definition.id;
        ProcessPacket(reinterpret_cast<char*>(&leave)); assert(!players.count(leave.id));
    }
    moveAvatar({world_regions::Id::SunnyPeak,10,10});
    for(int type : {1,2}) {
        sc_packet_enter monster{}; monster.size=sizeof(monster); monster.type=S2C_P_ENTER; monster.id=MAX_USER+type;
        monster.region=2; monster.x=11; monster.y=10;
        monster.monType=type; monster.hp=monster.max_hp=5; strcpy_s(monster.name,"Field");
        ProcessPacket(reinterpret_cast<char*>(&monster));
        assert(players.at(monster.id)._monType==type && combatHud().hp(monster.id)==5);
        const auto crop=players.at(monster.id).get_sprite().getTextureRect();
        assert(crop==(type==1 ? sf::IntRect(52,0,52,52) : sf::IntRect(0,0,50,50)));
    }
    players.clear();
    const std::string assets="TP_2023192003_CLIENT/client_sample/assets/";
    assert(hamsterCustomizer().load(assets+"characters"));
    const auto root=std::filesystem::current_path();
    std::filesystem::current_path("TP_2023192003_CLIENT/client_sample");
    assert(clubhouseRenderer().load("assets/maps/clubhouse-sheet.png"));
    assert(clubhouseRenderer().loadOutdoor("assets/maps/sunny-peak-sheet.png"));
    std::filesystem::current_path(root);
    g_left_x=4; g_top_y=4; g_myid=1;
    avatar=OBJECT(hamsterCustomizer().worldTexture(0,0,0,0),0,0,48,48);
    avatar.id=g_myid; avatar.show();
    auto& remote=players.emplace(2,OBJECT(hamsterCustomizer().worldTexture(0,0,0,1),0,0,48,48)).first->second;
    remote.id=2; remote.show(); remote.set_name("Bijou");
    sf::RenderTexture scene; assert(scene.create(400,400));
    auto capture=[&](int order) {
        scene.clear();
        clubhouseRenderer().draw(scene,avatar.position.region,g_left_x,g_top_y);
        if(order==0) drawWorldActors(scene,0.f);
        else {
            // Include the ground pass in both references so only body ordering differs.
            auto& back=remote.position.y<avatar.position.y?remote:avatar;
            auto& front=remote.position.y<avatar.position.y?avatar:remote;
            back.drawWorldShadow(scene,0.f);
            front.drawWorldShadow(scene,0.f);
            const auto* light=clubhouseRenderer().prepareActorLight(avatar.position.region,g_left_x,g_top_y,0.f);
            if(order==1) { remote.draw(&scene,0.f,light); avatar.draw(&scene,0.f,light); }
            else { avatar.draw(&scene,0.f,light); remote.draw(&scene,0.f,light); }
        }
        scene.display();
        return scene.getTexture().copyToImage();
    };
    auto verify=[&](int expected,int reversed) {
        const auto actual=capture(0), front=capture(expected), wrong=capture(reversed);
        constexpr auto bytes=400*400*4;
        assert(std::memcmp(actual.getPixelsPtr(),front.getPixelsPtr(),bytes)==0);
        assert(std::memcmp(actual.getPixelsPtr(),wrong.getPixelsPtr(),bytes)!=0);
        return actual;
    };
    avatar.position={world_regions::Id::SunnyPeak,8,8};
    remote.position={world_regions::Id::SunnyPeak,8,7};
    assert(verify(1,2).saveToFile("build/tests/actor-depth-order102.png"));
    std::swap(avatar.position.y,remote.position.y);
    verify(2,1);
    players.clear();combatHud().clear();
    sf::Texture fieldMonster,hunster;
    assert(fieldMonster.loadFromFile("TP_2023192003_CLIENT/client_sample/monHam.png"));
    assert(hunster.loadFromFile(std::filesystem::path(L"TP_2023192003_CLIENT/client_sample/\uD6C8\uC2A4\uD130\uC791\uC740\uBC84\uC804.png").string()));
    avatar.position={world_regions::Id::SunnyPeak,10,10};avatar.lastWorldMove=0.f;
    auto& hamster=players.emplace(MAX_USER+1,OBJECT(fieldMonster,52,0,52,52)).first->second;
    auto& hun=players.emplace(MAX_USER+2,OBJECT(hunster,0,0,hunster.getSize().x,hunster.getSize().y)).first->second;
    hamster.id=MAX_USER+1;hamster._monType=1;hamster.position={world_regions::Id::SunnyPeak,8,9};hamster.show();hamster.set_name("HAM");
    hun.id=MAX_USER+2;hun._monType=2;hun.position={world_regions::Id::SunnyPeak,12,10};hun.show();hun.set_name("HUN");
    combatHud().enter(hamster.id);combatHud().enter(hun.id);
    sf::RenderTexture field;assert(field.create(900,800));
    int tiles[16][18]{};tiles[5][5]=tiles[7][7]=tiles[5][9]=4;
    auto fieldFrame=[&](float time,const char* output){
        field.clear();clubhouseRenderer().draw(field,avatar.position.region,g_left_x,g_top_y);
        clubhouseRenderer().drawPickups(field,&tiles[0][0],18,16);
        drawWorldActors(field,time);field.display();
        assert(field.getTexture().copyToImage().saveToFile(output));
    };
    const auto verifyLight=[&](world_regions::Id region,const auto& draw,sf::FloatRect body) {
        auto take=[&](const sf::Shader* shader) {
            field.clear(sf::Color::Transparent);
            draw(shader);
            field.display();
            return field.getTexture().copyToImage();
        };
        const auto before=take(nullptr);
        const auto* shader=clubhouseRenderer().prepareActorLight(region,g_left_x,g_top_y,0.f);
        assert(shader);
        const auto after=take(shader);
        bool cloudChanged=false;
        for(float time:{8.f,24.f,48.f,80.f}) {
            const auto shiftedCloud=take(clubhouseRenderer().prepareActorLight(region,g_left_x,g_top_y,time));
            cloudChanged|=std::memcmp(after.getPixelsPtr(),shiftedCloud.getPixelsPtr(),900*800*4)!=0;
        }
        assert(cloudChanged==(region==world_regions::Id::SunnyPeak));
        unsigned litPixels=0;
        for(unsigned y=0;y<800;++y) for(unsigned x=0;x<900;++x) {
            const auto a=before.getPixel(x,y),b=after.getPixel(x,y);
            assert(a.a==b.a);
            if(a!=b) {
                assert(body.contains(static_cast<float>(x)+.5f,static_cast<float>(y)+.5f));
                ++litPixels;
            }
        }
        assert(litPixels>100);
    };
    for(auto* enemy:{&hamster,&hun}) {
        enemy->placeWorldSprite(0.f);
        verifyLight(world_regions::Id::SunnyPeak,[&](const sf::Shader* shader) { enemy->draw(&field,0.f,shader); },
                    enemy->worldSpriteBounds());
    }
    const auto npcBounds=townNpcRenderer().worldSprite(100,350,350,0.f,town_motion::Down).getGlobalBounds();
    verifyLight(world_regions::Id::Clubhouse,[&](const sf::Shader* shader) {
        townNpcRenderer().draw(field,100,350,350,gameFont(),"Boss",0.f,town_motion::Down,shader);
    },npcBounds);
    for(bool lighting:{false,true}) {
        field.clear();
        clubhouseRenderer().draw(field,avatar.position.region,g_left_x,g_top_y);
        const auto* shader=lighting ? clubhouseRenderer().prepareActorLight(avatar.position.region,g_left_x,g_top_y,0.f) : nullptr;
        for(auto* actor:{&hamster,&avatar,&hun}) actor->drawWorldShadow(field,0.f);
        for(auto* actor:{&hamster,&avatar,&hun}) actor->draw(&field,0.f,shader);
        field.display();
        assert(field.getTexture().copyToImage().saveToFile(lighting ? "build/tests/actor-light-after.png" : "build/tests/actor-light-before.png"));
    }
    fieldFrame(0.f,"build/tests/field-visual-105.png");
    assert(hamster.get_sprite().getScale()==sf::Vector2f(1.5f,1.5f));
    const auto standing=avatar.worldSpriteBounds();
    const auto feet=avatar.get_sprite().getPosition();
    fieldFrame(1.f,"build/tests/field-idle-105.png");
    assert(avatar.worldSpriteBounds().height<standing.height && avatar.get_sprite().getPosition()==feet);
    const auto hamAtRest=hamster.monsterSprite(200.f,250.f,0.f).getGlobalBounds();
    const auto hunAtRest=hun.monsterSprite(400.f,300.f,0.f).getGlobalBounds();
    float hamMin=hamAtRest.height,hunMin=hunAtRest.height;
    for(int i=0;i<32;++i) {
        const float time=i*.10f;
        const auto path="build/tests/monster-idle-"+std::to_string(i)+".png";
        fieldFrame(time,path.c_str());
        const auto ham=hamster.worldSpriteBounds(),hunBounds=hun.worldSpriteBounds();
        hamMin=(std::min)(hamMin,ham.height);
        hunMin=(std::min)(hunMin,hunBounds.height);
        assert(hamster.get_sprite().getPosition()==sf::Vector2f(225.f,296.f));
        assert(hun.get_sprite().getPosition()==sf::Vector2f(425.f,346.f));
        assert(std::abs(ham.top+ham.height-296.f)<.01f);
        assert(std::abs(hunBounds.top+hunBounds.height-346.f)<.01f);
    }
    assert(std::abs(hamAtRest.height-hamMin-3.f)<.01f);
    assert(std::abs(hunAtRest.height-hunMin-2.f)<.01f);
    hamster.move({world_regions::Id::SunnyPeak,9,9});
    hamster.placeWorldSprite(hamster.lastWorldMove+.1f);
    assert(hamster.get_sprite().getScale()==sf::Vector2f(1.5f,1.5f));
    assert(hamster.get_sprite().getPosition()==sf::Vector2f(275.f,296.f));
    players.clear(); window.close(); g_window=nullptr;
    std::cout<<"Production client: resident ENTER/draw/LEAVE, no HP HUD, unknown type rejection, hostile types retained passed\n";
}
