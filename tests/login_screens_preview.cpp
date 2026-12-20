// Render the actual client's login/customization screens without connecting to a server.
#define main hamster_game_main
#include "../TP_2023192003_CLIENT/client_sample/client.cpp"
#undef main
#include <cassert>
#include <filesystem>
#include "../shared/field_content.hpp"

int main() {
    std::cout << "Preparing login screen assets" << std::endl;
    const auto root = std::filesystem::current_path();
    std::filesystem::current_path(root / "TP_2023192003_CLIENT/client_sample");
    assert(gameFont().loadFromFile("neodgm.ttf"));
    for (const auto& value : {sf::String("Bijou"), sf::String("Connecting..."), sf::String(L"\uD584\uCC0C")}) {
        sf::Text centered(value,gameFont(),22);
        const auto area=customization_layout::button(0);
        centerText(centered,area);
        const auto bounds = centered.getGlobalBounds();
        assert(std::abs(bounds.left+bounds.width/2-(area.left+area.width/2)) < 0.01f);
        assert(std::abs(bounds.top+bounds.height/2-(area.top+area.height/2)) < 0.01f);
    }
    initStartScreenInit();
    assert(hamsterCustomizer().load("assets/characters"));
    assert(hamsterCustomizer().setBackdrop(*startMainTx));
    assert(clubhouseRenderer().load("assets/maps/clubhouse-sheet.png"));
    assert(clubhouseRenderer().loadOutdoor("assets/maps/sunny-peak-sheet.png"));
    std::cout << "Backdrop prepared" << std::endl;
    sf::RenderTexture frame;
    assert(frame.create(900,800));
    auto compareScreens=[&](const std::string& name,const auto& draw) {
        std::array<sf::Image,2> images;
        for(int i=0;i<2;++i) {
            frame.clear();
            draw(i!=0);
            frame.display();
            images[i]=frame.getTexture().copyToImage();
            assert(images[i].saveToFile((root/"build/tests"/(name+(i?"-after.png":"-before.png"))).string()));
        }
        assert(std::memcmp(images[0].getPixelsPtr(),images[1].getPixelsPtr(),900*800*4)!=0);
        return images;
    };
    const auto home=compareScreens("cozy-home",[&](bool lighting) {
        drawStartScreen(frame,sf::String(),lighting);
    });
    assert(home[0].getPixel(240,647)==home[1].getPixel(240,647));
    frame.clear();
    frame.draw(startBgSprite,field_lighting::menuLight(field_lighting::Surface::Home));
    frame.display();
    const auto background=frame.getTexture().copyToImage();
    for(unsigned y=550;y<595;++y) for(unsigned x=125;x<775;++x)
        assert(home[1].getPixel(x,y)==background.getPixel(x,y));
    const auto room=compareScreens("cozy-clubhouse",[&](bool lighting) {
        clubhouseRenderer().draw(frame,world_regions::Id::Clubhouse,3,2,lighting);
        sf::Sprite actor(hamsterCustomizer().worldTexture(0,0,0,0),{48,0,48,48});
        world_character::place(actor,(clubhouse::spawnX-3)*50.f,(clubhouse::spawnY-2)*50.f);
        frame.draw(actor,clubhouseRenderer().prepareActorLight(world_regions::Id::Clubhouse,3,2,0.f));
        clubhouseRenderer().drawLabel(frame,gameFont(),world_regions::Id::Clubhouse);
    });
    assert(room[0].getPixel(450,35)==room[1].getPixel(450,35));
    frame.clear();
    clubhouseRenderer().draw(frame,3,2);
    sf::Sprite resident(hamsterCustomizer().worldTexture(0,0,0,0),{48,0,48,48});
    world_character::place(resident,(clubhouse::spawnX-3)*50.f,(clubhouse::spawnY-2)*50.f);
    frame.draw(resident);
    frame.display();
    assert(frame.getTexture().copyToImage().saveToFile((root / "build/tests/clubhouse-map.png").string()));
    frame.clear();
    const int outsideX=world_layout::fieldX+10,outsideY=10;
    const int outsideLeft=world_layout::cameraX(outsideX),outsideTop=world_layout::cameraY(outsideY);
    clubhouseRenderer().draw(frame,outsideLeft,outsideTop);
    int pickupTiles[16][18]{};
    for (auto point : field_content::seeds) {
        int px=point.x-outsideLeft,py=point.y-outsideTop;
        if(px>=0 && px<18 && py>=0 && py<16) pickupTiles[py][px]=4;
    }
    clubhouseRenderer().drawPickups(frame,&pickupTiles[0][0],18,16);
    world_character::place(resident,(outsideX-outsideLeft)*50.f,(outsideY-outsideTop)*50.f);
    frame.draw(resident);
    clubhouseRenderer().drawLabel(frame,gameFont(),outsideX);
    frame.display();
    assert(frame.getTexture().copyToImage().saveToFile((root / "build/tests/sunny-peak-map.png").string()));
    sf::Texture enemyTexture;
    assert(enemyTexture.loadFromFile("monHam.png"));
    monHamster=&enemyTexture;
    g_myid=1; avatar._seedNum=22;
    moveAvatar({world_regions::Id::SunnyPeak,10,10});
    sc_packet_enter enemy{};
    enemy.size=sizeof(enemy); enemy.type=S2C_P_ENTER; enemy.id=MAX_USER+1;
    enemy.monType=1; enemy.region=2; enemy.x=10; enemy.y=8; enemy.hp=3; enemy.max_hp=5;
    std::strcpy(enemy.name,"HAM");
    process_data(reinterpret_cast<char*>(&enemy),sizeof(enemy));
    assert(combatHud().hp(enemy.id) == 3);
    sc_packet_attack_success damage{};
    damage.size=sizeof(damage); damage.type=S2C_P_ATTACK_PtoN; damage.targetId=enemy.id;
    damage.attackerId=99; damage.seedNum=100; damage.targetHp=2;
    const float impactStart=combatClock.getElapsedTime().asSeconds();
    process_data(reinterpret_cast<char*>(&damage),sizeof(damage));
    assert(avatar._seedNum == 22 && combatHud().hp(enemy.id) == 2);
    sc_packet_attack_feedback notice{};
    notice.size=sizeof(notice); notice.type=S2C_P_ATTACK_FEEDBACK;
    notice.reason=static_cast<std::uint8_t>(AttackFeedback::NoSeeds);
    process_data(reinterpret_cast<char*>(&notice),sizeof(notice));
    frame.clear();
    clubhouseRenderer().draw(frame,outsideLeft,outsideTop);
    sf::Sprite enemySprite(enemyTexture,{monTextureWidth,0,monTextureWidth,monTextureWidth});
    enemySprite.setPosition(420,350); frame.draw(enemySprite);
    combatHud().drawMonster(frame,gameFont(),enemy.id,420,350,combatClock.getElapsedTime().asSeconds());
    combatHud().drawMessage(frame,gameFont(),combatClock.getElapsedTime().asSeconds());
    frame.display();
    assert(frame.getTexture().copyToImage().saveToFile((root / "build/tests/combat-feedback.png").string()));
    const sf::Vector2f camera{g_left_x*50.f,g_top_y*50.f};
    const auto effectOnly=[&](float time,sf::Vector2f offset) {
        frame.clear(sf::Color::Transparent);
        combatHud().drawImpacts(frame,offset,time);
        frame.display();
        return frame.getTexture().copyToImage();
    };
    const auto first=effectOnly(impactStart+.05f,camera);
    const auto later=effectOnly(impactStart+.15f,camera);
    const auto expired=effectOnly(impactStart+.32f,camera);
    const auto countVisible=[](const sf::Image& image) {
        int count=0;
        const auto size=image.getSize();
        for(unsigned y=0;y<size.y;++y) for(unsigned x=0;x<size.x;++x)
            count+=image.getPixel(x,y).a!=0;
        return count;
    };
    assert(countVisible(first)>0 && countVisible(first)<=80);
    assert(countVisible(later)>0 && countVisible(expired)==0);
    assert(std::memcmp(first.getPixelsPtr(),later.getPixelsPtr(),900*800*4)!=0);
    const auto panned=effectOnly(impactStart+.05f,{camera.x+50.f,camera.y});
    world_character::placeMonster(enemySprite,(enemy.x-g_left_x)*50.f,(enemy.y-g_top_y)*50.f);
    const auto head=enemySprite.getGlobalBounds().top;
    for(unsigned y=0;y<800;++y) for(unsigned x=0;x<900;++x)
        if(first.getPixel(x,y).a) assert(y<head);
    for(unsigned y=230;y<290;++y) for(unsigned x=430;x<520;++x)
        assert(first.getPixel(x,y)==panned.getPixel(x-50,y));
    for(int i=0;i<4;++i) {
        const float time=impactStart+.035f+i*.08f;
        frame.clear();
        clubhouseRenderer().draw(frame,avatar.position.region,g_left_x,g_top_y);
        world_character::placeMonster(enemySprite,(enemy.x-g_left_x)*50.f,(enemy.y-g_top_y)*50.f);
        frame.draw(enemySprite);
        combatHud().drawMonster(frame,gameFont(),enemy.id,enemySprite.getGlobalBounds(),time);
        combatHud().drawImpacts(frame,camera,time);
        frame.display();
        assert(frame.getTexture().copyToImage().saveToFile((root / ("build/tests/monster-pixel-hit-"+std::to_string(i)+".png")).string()));
    }
    damage.attackerId=1; damage.seedNum=21; damage.targetHp=0;
    const float lethalStart=combatClock.getElapsedTime().asSeconds();
    process_data(reinterpret_cast<char*>(&damage),sizeof(damage));
    assert(avatar._seedNum == 21);
    sc_packet_monster_die dead{};
    dead.size=sizeof(dead); dead.type=S2C_P_MONSTER_DIE; dead.id=enemy.id;
    nearMonCnt=1; nearMonsters[0]={enemy.id,2,1};
    process_data(reinterpret_cast<char*>(&dead),sizeof(dead));
    assert(players.count(enemy.id) == 0 && combatHud().hp(enemy.id) == -1 && nearMonCnt == 0);
    assert(countVisible(effectOnly(lethalStart+.05f,camera))>0);
    combatHud().clear();
    assert(countVisible(effectOnly(lethalStart+.05f,camera))==0);
    sc_packet_monster_near lateList{};
    lateList.size=static_cast<std::uint8_t>(offsetof(sc_packet_monster_near,monsters)+sizeof(nearMonsterInfo));
    lateList.type=S2C_P_MONSTER_NEAR; lateList.monCount=1; lateList.monsters[0]={enemy.id,0,1};
    process_data(reinterpret_cast<char*>(&lateList),lateList.size);
    assert(nearMonCnt == 0);
    sc_packet_move stale{};
    stale.size=sizeof(stale); stale.type=S2C_P_MOVE; stale.id=enemy.id; stale.region=2; stale.x=10; stale.y=8;
    process_data(reinterpret_cast<char*>(&stale),sizeof(stale));
    assert(players.count(enemy.id) == 0);
    id_input = 321;
    inputNickname = sf::String(L"\uD584\uCC0C");
    inputAccountId = "1234567";
    choosingNickname = true;
    frame.clear();
    drawStartScreen(frame,inputNickname);
    frame.display();
    assert(frame.getTexture().copyToImage().saveToFile((root / "build/tests/login-credentials.png").string()));
    std::cout << "Credentials rendered" << std::endl;
    assert(loginFlow.finishCredentials());
    const auto custom=compareScreens("cozy-customizer",[&](bool lighting) {
        drawCustomizationScreen(frame,lighting,0.f);
    });
    for(unsigned y=391;y<646;++y) for(unsigned x=111;x<789;++x)
        assert(custom[0].getPixel(x,y)==custom[1].getPixel(x,y));
    assert(custom[0].getPixel(550,300)==custom[1].getPixel(550,300)); // Inactive character.

    frame.clear();
    drawCustomizationScreen(frame);
    frame.display();
    assert(frame.getTexture().copyToImage().saveToFile((root / "build/tests/customization-flow.png").string()));
    std::cout << "Customization rendered" << std::endl;
    sf::Event choose{};
    choose.type = sf::Event::KeyPressed;
    choose.key.code = sf::Keyboard::F5;
    sf::RenderWindow inputWindow;
    hamsterCustomizer().handleEvent(choose,inputWindow);
    assert(hamsterCustomizer().selectedCharacter() == 1);
    frame.clear();
    drawCustomizationScreen(frame);
    frame.display();
    assert(frame.getTexture().copyToImage().saveToFile((root / "build/tests/bijou-login-flow.png").string()));
    assert(loginFlow.connect());
    loadingPhase = LoadingPhase::Waiting;
    frame.clear();
    drawCustomizationScreen(frame);
    frame.display();
    assert(frame.getTexture().copyToImage().saveToFile((root / "build/tests/login-connecting.png").string()));
    for (int i=0;i<4;++i) {
        frame.clear();
        hamsterCustomizer().drawBackdrop(frame);
        drawLoadingScreen(frame,gameFont(),hamsterCustomizer().texture(0,0,0,1),inputNickname,
            static_cast<LoadingPhase>(i),i*.3f);
        frame.display();
        assert(frame.getTexture().copyToImage().saveToFile((root / ("build/tests/loading-phase-"+std::to_string(i)+".png")).string()));
    }
    const sf::String errorMessage=L"\uC11C\uBC84 \uC751\uB2F5\uC774 \uC62C\uBC14\uB974\uC9C0 \uC54A\uC544\uC694. \uD504\uB85C\uADF8\uB7A8 \uBC84\uC804\uC744 \uD655\uC778\uD574 \uC8FC\uC138\uC694.";
    const auto errorUtf8=toUtf8(errorMessage);failLogin(errorUtf8.c_str());
    frame.resetGLStates();frame.clear();drawCustomizationScreen(frame);frame.display();assert(frame.getTexture().copyToImage().saveToFile((root/"build/tests/customizer90-error.png").string()));
    PixelText errorText(errorMessage,gameFont(),19);centerText(errorText,customization_layout::status());const auto errorRaster=errorText.raster(frame);const auto errorBounds=errorRaster.getGlobalBounds();assert(errorText.getString()==errorMessage && errorRaster.getString()==errorMessage);
    const auto statusArea=customization_layout::status();assert(errorBounds.left>=statusArea.left && errorBounds.left+errorBounds.width<=statusArea.left+statusArea.width && errorBounds.top>=statusArea.top && errorBounds.top+errorBounds.height<=statusArea.top+statusArea.height);
    for(int i=0;i<2;++i){auto button=customization_layout::button(i);button.left-=3;button.top-=3;button.width+=6;button.height+=6;assert(!statusArea.intersects(button));}assert(statusArea.top>646);
    assert(loginFlow.stage() == GAMESTATE::CustomizeScreen);
    assert(hamsterCustomizer().selectedCharacter() == 1);
    assert(inputNickname == sf::String(L"\uD584\uCC0C"));
    assert(s_socket.getRemotePort() == 0);
    assert(!gameResourcesReady);
    // Exercise the actual client connection/send/framing/state path, without a DB.
    sf::TcpListener listener;
    assert(listener.listen(0,sf::IpAddress::LocalHost) == sf::Socket::Done);
    gameResourcesReady = true; // Rendering resources above suffice for packet handling.
    const auto connectPeer = [&](sf::TcpSocket& peer) {
        loginFlow = LoginFlow{};
        assert(loginFlow.finishCredentials());
        assert(loginFlow.connect());
        beginLoginConnection(listener.getLocalPort());
        assert(loginFlow.stage() == GAMESTATE::ConnectingScreen);
        assert(listener.accept(peer) == sf::Socket::Done);
        peer.setBlocking(false);
        cs_packet_login request{};
        std::size_t total = 0;
        sf::Clock limit;
        while (total < sizeof(request) && limit.getElapsedTime() < sf::seconds(2)) {
            pumpLogin();
            std::size_t count = 0;
            peer.receive(reinterpret_cast<char*>(&request)+total,sizeof(request)-total,count);
            total += count;
            sf::sleep(sf::milliseconds(1));
        }
        assert(total == sizeof(request));
        assert(is_valid_client_packet(request.type,request.size));
        assert(request.inputId == 321 && request.character_kind == 1);
        assert(std::string(request.name) == toUtf8(inputNickname));
        peer.setBlocking(true);
    };
    const auto waitForReply = [&]() {
        sf::Clock limit;
        while (loginFlow.stage() == GAMESTATE::ConnectingScreen && limit.getElapsedTime() < sf::seconds(2)) {
            pumpLogin();
            sf::sleep(sf::milliseconds(1));
        }
        assert(loginFlow.stage() != GAMESTATE::ConnectingScreen);
    };
    for (bool fragment : {false,true}) {
        sf::TcpSocket peer;
        connectPeer(peer);
        sc_packet_avatar_info info{};
        info.size = sizeof(info); info.type = S2C_P_AVATAR_INFO;
        info.id = 1; info.x = 10; info.y = 12; info.character_kind = 1;
        info.level=1; info.exp=15;
        sc_packet_avatar_login_ok ok{};
        ok.size = sizeof(ok); ok.type = S2C_P_AVATAR_LOGIN_OK; ok.id = 1;
        std::vector<char> reply(sizeof(info)+sizeof(ok));
        std::memcpy(reply.data(),&info,sizeof(info));
        std::memcpy(reply.data()+sizeof(info),&ok,sizeof(ok));
        if (fragment) {
            assert(peer.send(reply.data(),1) == sf::Socket::Done);
            sf::Clock limit;
            while (loginBytesReceived == 0 && limit.getElapsedTime() < sf::seconds(2)) { pumpLogin(); sf::sleep(sf::milliseconds(1)); }
            assert(saved_packet_size == 1);
        }
        const std::size_t offset = fragment ? 1 : 0;
        assert(peer.send(reply.data()+offset,reply.size()-offset) == sf::Socket::Done);
        waitForReply();
        assert(loginFlow.stage() == GAMESTATE::GameScreen);
        assert(g_myid == 1 && g_left_x == world_layout::cameraX(10) && g_top_y == world_layout::cameraY(12));
        profileFontInit();
        assert(levelText.getString()=="1" && expText.getString()=="15");
        sc_packet_stat_change reward{};
        reward.size=sizeof(reward); reward.type=S2C_P_STAT_CHANGE; reward.id=1;
        reward.level=2; reward.exp=5;
        process_data(reinterpret_cast<char*>(&reward),sizeof(reward));
        profileFontInit();
        assert(levelText.getString()=="2" && expText.getString()=="5");
        sc_packet_move move{};
        move.size=sizeof(move); move.type=S2C_P_MOVE; move.id=1;
        players.emplace(77,OBJECT{}); combatHud().enter(77,3,5);
        clientMapData[0][0]=4; nearMonCnt=1;
        move.region=2; move.x=10; move.y=10;
        process_data(reinterpret_cast<char*>(&move),sizeof(move));
        assert(avatar.position.region==world_regions::Id::SunnyPeak && avatar.position.x==10 && avatar.position.y==10);
        assert(g_left_x==1 && g_top_y==2);
        assert(players.empty() && nearMonCnt==0 && clientMapData[0][0]==0 && combatHud().hp(77)==-1);
        players.emplace(78,OBJECT{}); players.at(78).position=avatar.position;
        sc_packet_move staleMove=move; staleMove.id=78; staleMove.region=1; staleMove.x=11;
        ProcessPacket(reinterpret_cast<char*>(&staleMove));
        assert(players.at(78).position.region==world_regions::Id::SunnyPeak && players.at(78).position.x==10);
        sc_packet_enter staleEnter{}; staleEnter.size=sizeof(staleEnter); staleEnter.type=S2C_P_ENTER;
        staleEnter.id=79; staleEnter.x=10; staleEnter.y=10;
        ProcessPacket(reinterpret_cast<char*>(&staleEnter)); assert(!players.count(79));
        clientMapData[0][0]=4;
        sc_packet_mapInfo staleMap{}; staleMap.size=sizeof(staleMap); staleMap.type=S2C_P_MAPINFO;
        staleMap.left_x=1; staleMap.top_y=2; staleMap.tiles[0][0]=8;
        ProcessPacket(reinterpret_cast<char*>(&staleMap)); assert(clientMapData[0][0]==4);
        move.region=1; move.x=10; move.y=10; // Same local coordinate, different region.
        process_data(reinterpret_cast<char*>(&move),sizeof(move));
        assert(avatar.position.region==world_regions::Id::Clubhouse && avatar.position.x==10 && avatar.position.y==10);
        assert(players.empty() && clientMapData[0][0]==0);
        move.region=1; move.x=10; move.y=14;
        process_data(reinterpret_cast<char*>(&move),sizeof(move));
        assert(avatar.position.x==10 && avatar.position.y==14 && g_left_x==world_layout::cameraX(avatar.position));
        const auto original=move;
        move.region=255;
        ProcessPacket(reinterpret_cast<char*>(&move));
        assert(avatar.position.x==10 && avatar.position.y==14); // Invalid wire cannot mutate rendered position.
        move=original;
        sc_packet_mapInfo map{};
        map.size=sizeof(map); map.type=S2C_P_MAPINFO;
        map.left_x=world_layout::cameraX(10); map.top_y=world_layout::cameraY(14);
        map.tiles[0][0]=4;
        process_data(reinterpret_cast<char*>(&map),sizeof(map));
        assert(g_left_x == world_layout::cameraX(10) && g_top_y == world_layout::cameraY(14));
        assert(clientMapData[0][0] == 4);
        const auto snapshot=avatar.position.x;
        map.region=255; map.tiles[0][0]=8;
        ProcessPacket(reinterpret_cast<char*>(&map));
        assert(avatar.position.x==snapshot && clientMapData[0][0]==4);
    }
    {
        sf::TcpSocket peer;
        connectPeer(peer);
        sc_packet_avatar_info wrongVersion{};
        wrongVersion.size=sizeof(wrongVersion); wrongVersion.type=S2C_P_AVATAR_INFO;
        wrongVersion.version=1;
        assert(peer.send(&wrongVersion,sizeof(wrongVersion))==sf::Socket::Done);
        waitForReply();
    assert(loginFlow.stage()==GAMESTATE::CustomizeScreen && fromUtf8(loginStatus.c_str())==L"\uC11C\uBC84\uC640 \uAC8C\uC784 \uBC84\uC804\uC774 \uB2EC\uB77C\uC694. \uBC84\uC804\uC744 \uD655\uC778\uD574 \uC8FC\uC138\uC694.");
    }
    {
        sf::TcpSocket peer;
        connectPeer(peer);
        sc_packet_login_fail rejected{};
        rejected.size = sizeof(rejected); rejected.type = S2C_P_LOGIN_FAIL;
        assert(peer.send(&rejected,sizeof(rejected)) == sf::Socket::Done);
        waitForReply();
        assert(fromUtf8(loginStatus.c_str()).find(L"\uC811\uC18D\uC774 \uAC70\uC808") != sf::String::InvalidPos);
    }
    {
        sf::TcpSocket peer;
        connectPeer(peer);
        const char malformed[] = {2,127};
        assert(peer.send(malformed,sizeof(malformed)) == sf::Socket::Done);
        waitForReply();
        assert(fromUtf8(loginStatus.c_str()).find(L"\uBC84\uC804\uC774 \uB2EC\uB77C") != sf::String::InvalidPos);
    }
    {
        sf::TcpSocket peer;
        connectPeer(peer);
        pumpLogin(sf::Time::Zero);
        assert(loginFlow.stage() == GAMESTATE::CustomizeScreen);
        assert(fromUtf8(loginStatus.c_str()).find(L"\uC11C\uBC84 \uC751\uB2F5\uC774 \uC5C6") != sf::String::InvalidPos);
    }
    {
        sf::TcpSocket peer;
        connectPeer(peer);
        peer.disconnect();
        waitForReply();
        assert(fromUtf8(loginStatus.c_str()).find(L"\uC11C\uBC84 \uC5F0\uACB0\uC774 \uB04A") != sf::String::InvalidPos);
    }
    {
        sf::TcpSocket peer;
        connectPeer(peer);
        const char header = sizeof(sc_packet_avatar_info);
        assert(peer.send(&header,1) == sf::Socket::Done);
        sf::Clock limit;
        while (loginBytesReceived == 0 && limit.getElapsedTime() < sf::seconds(2)) { pumpLogin(); sf::sleep(sf::milliseconds(1)); }
        assert(saved_packet_size == 1);
        pumpLogin(sf::Time::Zero);
        assert(fromUtf8(loginStatus.c_str()).find(L"\uC11C\uBC84 \uC751\uB2F5\uC774 \uC644\uB8CC\uB418\uC9C0") != sf::String::InvalidPos);
    }
    s_socket.disconnect();
    std::cout << "Loopback login success/failure/framing checks passed" << std::endl;
    std::filesystem::current_path(root);
    std::cout << "Login screen previews passed" << std::endl;
}
