#include "../TP_2023192003_CLIENT/client_sample/ui_alignment.hpp"
#include "../TP_2023192003_CLIENT/client_sample/profile_layout.hpp"
#include "../TP_2023192003_CLIENT/client_sample/display_layout.hpp"
#include "../TP_2023192003_CLIENT/client_sample/town_dialogue_panel.hpp"
#include "../TP_2023192003_CLIENT/client_sample/customization_layout.hpp"
#include "../TP_2023192003_CLIENT/client_sample/clubhouse_renderer.hpp"
#include "../TP_2023192003_CLIENT/client_sample/hud_menu_icons.hpp"
#include <cassert>
#include <filesystem>
#include <cstdio>
int main(){const auto root=std::filesystem::current_path();sf::Font font;assert(font.loadFromFile("TP_2023192003_CLIENT/client_sample/neodgm.ttf"));TownNpcRenderer residents;assert(residents.load("TP_2023192003_CLIENT/client_sample/assets/npcs/source"));unsigned checks=0;
    {
        auto& portraits=profile_portraits::atlas();
        assert(portraits.load("TP_2023192003_CLIENT/client_sample/assets/npcs/source/profile-portraits-rhian.png"));
        sf::Texture texture;assert(texture.loadFromFile("TP_2023192003_CLIENT/client_sample/profile.png"));
        sf::RenderTexture proof;assert(proof.create(540,258));proof.clear({96,140,84});
        sf::Sprite panel(texture);panel.setPosition(10,8);profile_portraits::drawSelf(proof,panel,true,{});
        for(unsigned i=1;i<=3;++i)assert(portraits.draw(proof,i,{16.f+(i-1)*120.f,143,104,104}));
        sf::Texture hun;assert(hun.loadFromFile("TP_2023192003_CLIENT/client_sample/hunProfile.png"));
        sf::Sprite hunFace(hun,{0,0,126,121});hunFace.setPosition(387,139);proof.draw(hunFace);
        proof.display();const auto image=proof.getTexture().copyToImage();
        assert(image.getPixel(145,17)!=sf::Color(96,140,84));
        bool aboveFrame=false;
        for(unsigned y=0;y<14;++y)for(unsigned x=12;x<136;++x)
            aboveFrame|=image.getPixel(x,y)!=sf::Color(96,140,84);
        assert(aboveFrame);
        bool bodyAtBaseline=false;
        for(unsigned y=119;y<122;++y)for(unsigned x=45;x<103;++x)
            bodyAtBaseline|=image.getPixel(x,y)!=sf::Color(255,248,228);
        assert(bodyAtBaseline);
        assert(image.saveToFile("build/tests/profile-portraits99.png"));
    }
    for(auto size:{sf::Vector2u{900,800},sf::Vector2u{1280,720},sf::Vector2u{800,900},sf::Vector2u{1920,1080},sf::Vector2u{3440,1440},sf::Vector2u{600,1000}}){
        sf::RenderTexture out;assert(out.create(size.x,size.y));out.clear({255,248,228});const auto fit=display_layout::fit(size.x,size.y);sf::View view({0,0,900,800});view.setViewport({fit.left/size.x,fit.top/size.y,fit.width/size.x,fit.height/size.y});out.setView(view);
        for(unsigned requested:{12u,13u,14u,15u,16u,17u,18u,19u,20u,21u,22u,23u,25u,27u,30u,38u}){
            const auto value=sf::String(L"Pashmina / \uC791\uC740 \uBC1C\uACAC\uB3C4 \uC18C\uC911\uD55C \uC774\uC57C\uAE30\uC57C.");PixelText text(value,font,requested);text.setFillColor({72,46,37});const sf::FloatRect area{40,30.f+(requested-12)*22.f,820,22};centerText(text,area);
            const auto raster=text.raster(out);const auto bounds=raster.getGlobalBounds();assert(raster.getScale()==sf::Vector2f(1,1));assert(std::abs(bounds.left-std::round(bounds.left))<.001f && std::abs(bounds.top-std::round(bounds.top))<.001f);assert(text.getString()==value);out.draw(text);assert(out.getView().getViewport()==view.getViewport() && out.getView().getSize()==view.getSize());++checks;
        }
        for(int index=0;index<3;++index){PixelText name(town_npcs::residents[index].name,font,23);name.setFillColor({72,46,37});const sf::FloatRect area{245,620+index*36.f,400,30};leftText(name,area);const auto raster=name.raster(out);const auto expected=out.mapCoordsToPixel({area.left,area.top});assert(std::abs(raster.getGlobalBounds().left-expected.x)<=1);out.draw(name);++checks;}
        for(int type:{100,101,102})for(auto facing:{town_motion::Down,town_motion::Up,town_motion::Left,town_motion::Right})for(float time:{0.f,.4f}){
            const auto rect=TownNpcRenderer::frame(type,time,facing);sf::Sprite sprite(residents.texture(type),rect);sprite.setScale(facing==town_motion::Right && type!=102?-2.f:2.f,2);sprite.setOrigin(rect.width/2.f,static_cast<float>(rect.height));sprite.setPosition(322.25f,376.75f);
            const auto head=sprite.getGlobalBounds();const auto area=npcNameArea(head);assert(area.left+area.width/2==head.left+head.width/2 && area.top+area.height<head.top);
            PixelText name(town_npcs::byType(type)->name,font,18);name.setOutlineThickness(2);centerText(name,area);const auto raster=name.raster(out);const auto ink=raster.getGlobalBounds();const auto expected=out.mapCoordsToPixel({head.left+head.width/2,head.top});assert(std::abs(ink.left+ink.width/2-expected.x)<=1 && ink.top+ink.height<=expected.y-1);++checks;
        }
        for(auto head:{sf::FloatRect{440.5f,220.5f,50,50},sf::FloatRect{120.25f,320.75f,52,52}}){PixelText name("Monster",font,30);centerText(name,npcNameArea(head));const auto ink=name.raster(out).getGlobalBounds();const auto expected=out.mapCoordsToPixel({head.left+head.width/2,head.top});assert(std::abs(ink.left+ink.width/2-expected.x)<=1 && ink.top+ink.height<=expected.y-1);++checks;}
        PixelText profile(L"Ham 20 / 80",font,30);profile.setFillColor({72,46,37});centerText(profile,{40,744,180,31});const auto scaled=profile.raster(out,profile_layout::selfStates());assert(scaled.getScale()==sf::Vector2f(1,1));out.draw(profile,profile_layout::selfStates());++checks;
        for(auto slot:{profile_layout::nameSlot(),profile_layout::seedSlot(),profile_layout::levelSlot(),profile_layout::hpSlot(),profile_layout::expSlot()}){
            PixelText value("99999",font,profile_layout::valueTextSize);leftText(value,slot);const auto r=value.raster(out,profile_layout::selfStates());const auto ink=r.getGlobalBounds();
            const auto parent=profile_layout::selfStates().transform;const auto a=out.mapCoordsToPixel(parent.transformPoint({slot.left,slot.top}));const auto b=out.mapCoordsToPixel(parent.transformPoint({slot.left+slot.width,slot.top+slot.height}));
            assert(ink.left>=a.x-1 && ink.top>=a.y-1 && ink.left+ink.width<=b.x+1 && ink.top+ink.height<=b.y+1);assert(std::abs(ink.left-a.x)<=1);++checks;
        }
        const auto card=profile_layout::monsterSlot(0);PixelText enemyValue("32767",font,20);leftText(enemyValue,{card.left+130,card.top+2,150,32});const auto enemyInk=enemyValue.raster(out).getGlobalBounds();const auto enemyAnchor=out.mapCoordsToPixel({card.left+130,card.top+2});assert(std::abs(enemyInk.left-enemyAnchor.x)<=1 && enemyInk.width<150*fit.width/900+1);++checks;
        PixelText normalName(L"\uC5F0\uB3D9\uC7741",font),number("20",font),longProfile(L"\uD584\uC2A4\uD130\uD584\uC2A4\uD130\uD584\uC2A4\uD130\uD584\uC2A4\uD130",font);
        profile_layout::placeValue(normalName,profile_layout::nameSlot(),true);
        profile_layout::placeValue(number,profile_layout::seedSlot());
        profile_layout::placeValue(longProfile,profile_layout::nameSlot(),true);
        const auto states=profile_layout::selfStates();
        const auto rendered=longProfile.raster(out,states);
        const auto nameSize=normalName.raster(out,states).getCharacterSize();
        const auto numberSize=number.raster(out,states).getCharacterSize();
        assert(nameSize<=numberSize);
        if(size.x==900){
            assert(nameSize==21 && numberSize==22);
            assert(normalName.getFillColor()==sf::Color(0x27,0x1e,0x12) && number.getFillColor()==normalName.getFillColor());
            auto oldSlot=profile_layout::nameSlot();
            oldSlot.left=240.f; oldSlot.width=126.f;
            auto oldName=normalName;
            profile_layout::placeValue(oldName,oldSlot,true);
            assert(normalName.raster(out,states).getPosition()-oldName.raster(out,states).getPosition()==sf::Vector2f(2,0));
            auto previous=normalName;
            leftText(previous,profile_layout::nameSlot());
            assert(normalName.raster(out,states).getPosition()-previous.raster(out,states).getPosition()==sf::Vector2f(0,2));
            for(auto slot:{profile_layout::levelSlot(),profile_layout::seedSlot(),profile_layout::expSlot(),profile_layout::hpSlot()}){
                auto value=number;
                profile_layout::placeValue(value,slot);
                previous=value;
                leftText(previous,slot);
                assert(value.raster(out,states).getPosition()-previous.raster(out,states).getPosition()
                    ==sf::Vector2f(0,slot.top==profile_layout::hpSlot().top?1.f:2.f));
            }
        }
        assert(rendered.getCharacterSize()==nameSize && rendered.getString()!=longProfile.getString());
        const auto slot=profile_layout::nameSlot();
        const auto end=out.mapCoordsToPixel(states.transform.transformPoint(slot.left+slot.width,slot.top));
        assert(rendered.getGlobalBounds().left+rendered.getGlobalBounds().width<=end.x+1);
        if(size.x==900){
            sf::Texture back;assert(back.loadFromFile("TP_2023192003_CLIENT/client_sample/profile.png"));
            sf::RenderTexture hud;assert(hud.create(900,800));hud.clear({80,133,78});
            sf::Sprite art(back);art.setPosition(15,664);hud.draw(art,states);
            auto drawValue=[&](const sf::String& input,const sf::FloatRect& area,bool isName=false){
                PixelText value(input,font);profile_layout::placeValue(value,area,isName);hud.draw(value,states);
            };
            drawValue(normalName.getString(),slot,true);drawValue("20",profile_layout::seedSlot());drawValue("14",profile_layout::levelSlot());
            drawValue("20 / 40",profile_layout::hpSlot());drawValue("20",profile_layout::expSlot());
            hud.display();const auto full=hud.getTexture().copyToImage();sf::Image preview;preview.create(478,126);preview.copy(full,0,0,{0,669,478,126});assert(preview.saveToFile("build/tests/profile-values-warm.png"));
        }
        ++checks;
        PixelText close(L"\uB2EB\uAE30",font,customization_layout::buttonTextSize),done(L"\uC644\uB8CC",font,customization_layout::buttonTextSize);
        centerText(close,customization_layout::button(0));centerText(done,customization_layout::button(1));assert(close.raster(out).getCharacterSize()==done.raster(out).getCharacterSize());
        for(int index=0;index<2;++index){const auto button=customization_layout::button(index);assert(button.contains(button.left+button.width/2,button.top+button.height/2));assert(!button.contains(button.left+10,620));assert(button.top>650 && button.top+button.height<760);}
        assert(!customization_layout::button(0).intersects(customization_layout::button(1)));out.draw(close);out.draw(done);++checks;
        out.display();assert(out.getTexture().copyToImage().saveToFile((root/("build/tests/pixel-text-roles-"+std::to_string(size.x)+"x"+std::to_string(size.y)+".png")).string()));
    }
    // Same native-size word must be pixel-identical despite old arbitrary sizes.
    sf::Image reference;
    for(unsigned size:{18u,20u,21u,23u}){sf::RenderTexture out;assert(out.create(500,100));out.clear(sf::Color::Transparent);PixelText text(L"Pashmina \uBC1C\uACAC",font,size);text.setFillColor({72,46,37});centerText(text,{0,0,500,32});const auto raster=text.raster(out);assert(raster.getCharacterSize()==16);out.draw(text);out.display();auto pixels=out.getTexture().copyToImage();if(size==18)reference=pixels;else for(unsigned y=0;y<100;++y)for(unsigned x=0;x<500;++x)assert(reference.getPixel(x,y)==pixels.getPixel(x,y));++checks;}
    // Display fitting must never mutate a stored long name.
    PixelText longName(std::string(119,'W'),font,23);leftText(longName,{10,10,80,20});sf::RenderTexture out;assert(out.create(100,50));const auto visible=longName.raster(out);assert(longName.getString().getSize()==119 && visible.getGlobalBounds().width<=80);++checks;
    // The logical viewport must continue clipping text away from letterbox bars.
    assert(out.create(1280,720));out.clear(sf::Color::Black);sf::View view({0,0,900,800});const auto fit=display_layout::fit(1280,720);view.setViewport({fit.left/1280,fit.top/720,fit.width/1280,fit.height/720});out.setView(view);PixelText clipped("WWWW",font,30);clipped.setFillColor(sf::Color::White);clipped.setPosition(-30,40);out.draw(clipped);out.display();const auto image=out.getTexture().copyToImage();const auto viewport=out.getViewport(view);for(int y=0;y<720;++y)for(int x=0;x<viewport.left;++x)assert(image.getPixel(x,y)==sf::Color::Black);++checks;
    std::filesystem::current_path(root/"TP_2023192003_CLIENT/client_sample");ClubhouseRenderer regions;assert(regions.load("assets/maps/clubhouse-sheet.png"));
    for(auto region:{world_regions::Id::Clubhouse,world_regions::Id::SunnyPeak}){sf::RenderTexture label;assert(label.create(900,800));const sf::Color sentinel(30,100,160);label.clear(sentinel);regions.drawLabel(label,font,region);label.display();const auto pixels=label.getTexture().copyToImage();assert(pixels.getPixel(330,12)==sentinel);assert(pixels.getPixel(329,20)==sentinel);assert(pixels.getPixel(570,20)==sentinel);assert(pixels.saveToFile((root/(region==world_regions::Id::Clubhouse?"build/tests/clubhouse-label86.png":"build/tests/sunny-label86.png")).string()));++checks;}
    for(auto icon:{hud_menu::Icon::Map,hud_menu::Icon::Wardrobe,hud_menu::Icon::Journal}){
        assert(hud_menu::icons().ready(icon));const auto crop=hud_menu::icons().crop(icon);assert(crop.width>500 && crop.width<1100 && crop.height>500 && crop.height<1100);
        const auto area=hud_menu::entry(icon);assert(area.left>=0 && area.left+area.width<=900 && area.top+area.height<650);
        for(auto size:{sf::Vector2u{900,800},sf::Vector2u{1280,720},sf::Vector2u{800,900}})for(bool disabled:{false,true}){
            sf::RenderTexture menu;assert(menu.create(size.x,size.y));const sf::Color sentinel(28,76,90);menu.clear(sentinel);const auto fit=display_layout::fit(size.x,size.y);sf::View view({0,0,900,800});view.setViewport({fit.left/size.x,fit.top/size.y,fit.width/size.x,fit.height/size.y});menu.setView(view);
            hud_menu::icons().draw(menu,font,icon,disabled,false,!disabled);menu.display();const auto pixels=menu.getTexture().copyToImage();const auto outside=menu.mapCoordsToPixel({area.left+1,area.top+1});assert(pixels.getPixel(outside.x,outside.y)==sentinel);const auto center=menu.mapCoordsToPixel({area.left+area.width/2,area.top+43});assert(pixels.getPixel(center.x,center.y)!=sentinel);
            assert(pixels.saveToFile((root/("build/tests/menu88-"+std::to_string(static_cast<int>(icon))+"-"+std::to_string(size.x)+"x"+std::to_string(size.y)+(disabled?"-disabled.png":".png"))).string()));++checks;
        }
    }
    assert(!hud_menu::entry(hud_menu::Icon::Map).intersects(hud_menu::entry(hud_menu::Icon::Journal)));
    std::filesystem::current_path(root);
    std::printf("Pixel text: %u checks; integer raster/viewport restore+clip/native-size identity/left names/profile90%%/long source preserved; six size fixtures PASS\n",checks);
}
