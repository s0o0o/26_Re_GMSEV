#include "../TP_2023192003_CLIENT/client_sample/hamster_customizer.hpp"
#include "../TP_2023192003_CLIENT/client_sample/background_blur.hpp"
#include <cassert>
#include <iostream>
#include "../TP_2023192003_CLIENT/client_sample/display_layout.hpp"

int main() {
    HamsterCustomizer customizer;
    assert(customizer.load("TP_2023192003_CLIENT/client_sample/assets/characters"));
    sf::Font font;
    assert(font.loadFromFile("TP_2023192003_CLIENT/client_sample/neodgm.ttf"));
    sf::RenderTexture target;
    assert(target.create(900, 800));
    sf::Texture background;
    assert(background.loadFromFile("TP_2023192003_CLIENT/client_sample/main.png"));
    assert(customizer.setBackdrop(background));
    sf::Image solid;
    solid.create(3,2,sf::Color(123,90,45,255));
    const auto uniform = blurBackground(solid);
    assert(uniform.getSize() == solid.getSize());
    assert(uniform.getPixel(0,0) == solid.getPixel(0,0));
    assert(uniform.getPixel(2,1) == solid.getPixel(2,1));
    sf::Image impulse;
    impulse.create(33,33,sf::Color::Black);
    impulse.setPixel(16,16,sf::Color::White);
    const auto blurred = blurBackground(impulse);
    assert(blurred.getPixel(16,16).r < 255);
    assert(blurred.getPixel(17,16).r > 0);
    assert(blurred.getPixel(16,17).r > 0);
    sf::RenderWindow inputWindow;
    sf::Event next{};
    next.type = sf::Event::KeyPressed;
    next.key.code = sf::Keyboard::Right;
    for (int i = 0; i < HAMSTER_FUR_COLORS; ++i) {
        assert(customizer.selected() == i);
        target.clear(sf::Color(226, 239, 213));
        target.draw(sf::Sprite(background));
        customizer.draw(target, font);
        target.display();
        assert(target.getTexture().copyToImage().saveToFile("build/tests/hamster-preview-" + std::to_string(i) + ".png"));
        customizer.handleEvent(next, inputWindow);
    }
    assert(customizer.selected() == 0);
    const auto original = customizer.texture(0).copyToImage();
    const auto silver = customizer.texture(3).copyToImage();
    int changed = 0;
    for (unsigned y = 0; y < 48; ++y) for (unsigned x = 0; x < 192; ++x) {
        const auto p = original.getPixel(x, y);
        const auto q = silver.getPixel(x, y);
        assert(p.a == q.a);
        if (p.r == p.g && p.g == p.b) assert(p == q);
        if (p != q) ++changed;
    }
    assert(changed > 0);
    assert(&customizer.texture(255) == &customizer.texture(0));
    assert(&customizer.texture(255,255,255) == &customizer.texture(0));
    sf::Image source;
    assert(source.loadFromFile("TP_2023192003_CLIENT/client_sample/assets/characters/hamtaro/character.png"));
    for (unsigned y=0;y<48;++y) for (unsigned x=0;x<192;++x)
        assert(original.getPixel(x,y) == source.getPixel(x,y));
    for(std::uint8_t kind=0;kind<HAMSTER_CHARACTER_KINDS;++kind) {
      assert(source.loadFromFile(std::string("TP_2023192003_CLIENT/client_sample/assets/characters/") + (kind == 0 ? "hamtaro" : "bijou") + "/character.png"));
      const auto natural = customizer.texture(0,0,0,kind).copyToImage();
      for(unsigned y=0;y<48;++y)for(unsigned x=0;x<192;++x)assert(natural.getPixel(x,y) == source.getPixel(x,y));
      for (std::uint8_t f=0;f<HAMSTER_FUR_COLORS;++f)
      for (std::uint8_t e=0;e<HAMSTER_EYE_STYLES;++e)
        for (std::uint8_t s=0;s<HAMSTER_SCARF_STYLES;++s) {
            const auto variant = customizer.texture(f,e,s,kind).copyToImage();
            assert(variant.getSize() == source.getSize());
            for (unsigned y=0;y<48;++y) for (unsigned x=0;x<192;++x)
                assert(variant.getPixel(x,y).a == source.getPixel(x,y).a);
        }
    }
    next.key.code = sf::Keyboard::F2;
    customizer.handleEvent(next,inputWindow);
    assert(customizer.selectedEyes() == 1);
    next.key.code = sf::Keyboard::F3;
    customizer.handleEvent(next,inputWindow);
    assert(customizer.selectedEyes() == 2);
    next.key.code = sf::Keyboard::F4;
    customizer.handleEvent(next,inputWindow);
    assert(customizer.selectedScarf() == 1);
    target.clear();
    target.draw(sf::Sprite(background));
    customizer.draw(target,font);
    target.display();
    assert(target.getTexture().copyToImage().saveToFile("build/tests/hamster-eyes-scarf.png"));
    customizer.handleEvent(next,inputWindow);
    customizer.handleEvent(next,inputWindow);
    assert(customizer.selectedScarf() == 0);

    sf::RenderTexture sheet;
    assert(sheet.create(960,720));
    sheet.clear(sf::Color(255,248,228));
    const char* labels[] = {"ROUND / RED SCARF", "SLEEPY / BLUE SCARF", "CLASSIC / NO SCARF"};
    for (int row=0;row<3;++row) {
        sf::Text label(labels[row],font,20);
        label.setFillColor(sf::Color(72,46,37));
        label.setPosition(20.f, row*240.f+8);
        sheet.draw(label);
        for (int direction=0;direction<4;++direction) {
            sf::Sprite sprite(customizer.texture(row == 1 ? 3 : 0, row == 2 ? 0 : row+1, row == 2 ? 0 : row+1), {direction*48,0,48,48});
            sprite.setScale(4,4);
            sprite.setPosition(direction*240.f+24,row*240.f+38);
            sheet.draw(sprite);
        }
    }
    sheet.display();
    assert(sheet.getTexture().copyToImage().saveToFile("build/tests/hamster-layer-contact-sheet.png"));
    next.key.code = sf::Keyboard::F5;
    customizer.handleEvent(next,inputWindow);
    assert(customizer.selectedCharacter() == 1);
    next.key.code = sf::Keyboard::F1;
    customizer.handleEvent(next,inputWindow);
    target.clear();
    customizer.draw(target,font);
    target.display();
    assert(target.getTexture().copyToImage().saveToFile("build/tests/bijou-customization.png"));
    sheet.clear(sf::Color(255,248,228));
    for(int row=0;row<3;++row) {
        sf::Text title(row == 0 ? "HAMTARO" : (row == 1 ? "BIJOU" : "BIJOU / ROUND / RED SCARF"),font,20);
        title.setPosition(20,row*240.f+8);
        title.setFillColor(sf::Color(72,46,37));
        sheet.draw(title);
        for(int d=0;d<4;++d) {
            sf::Sprite sprite(customizer.texture(0,row == 2 ? 1 : 0,row == 2 ? 1 : 0,row == 0 ? 0 : 1),{d*48,0,48,48});
            sprite.setScale(4,4);
            sprite.setPosition(d*240.f+24,row*240.f+38);
            sheet.draw(sprite);
        }
    }
    sheet.display();
    assert(sheet.getTexture().copyToImage().saveToFile("build/tests/two-character-contact-sheet.png"));
    next.key.code = sf::Keyboard::F5;
    customizer.handleEvent(next,inputWindow);
    assert(customizer.selectedCharacter() == 0);
    assert(&customizer.texture(0,0,0,255) == &customizer.texture(0));
    for(std::uint8_t kind=0;kind<2;++kind)for(std::uint8_t fur=0;fur<5;++fur)for(std::uint8_t eyes=0;eyes<3;++eyes)for(std::uint8_t scarf=0;scarf<3;++scarf){
        const auto grey=customizer.inactiveTexture(fur,eyes,scarf,kind).copyToImage();const auto normal=customizer.texture(fur,eyes,scarf,kind).copyToImage();
        for(unsigned y=0;y<48;++y)for(unsigned x=0;x<192;++x){const auto g=grey.getPixel(x,y);assert(g.r==g.g && g.g==g.b && g.a<=normal.getPixel(x,y).a);}
    }
    sf::Image decorations;assert(decorations.loadFromFile("TP_2023192003_CLIENT/client_sample/assets/maps/region-names-source.png"));const auto cameo=customization_layout::cameoCrop();unsigned facePixels=0;
    for(int y=0;y<cameo.height;++y)for(int x=0;x<cameo.width;++x){const auto p=decorations.getPixel(cameo.left+x,cameo.top+y);if(x==0 || y==0 || x==cameo.width-1 || y==cameo.height-1)assert(p.a<=16);if(p.a>16)++facePixels;}assert(facePixels>300);
    assert(HamsterCustomizer::idleOffset(0,0)!=HamsterCustomizer::idleOffset(.4f,0));
    inputWindow.create(sf::VideoMode(900,800),"Customizer layout regression",sf::Style::None);inputWindow.setVisible(false);
    for(auto size:{sf::Vector2u{900,800},sf::Vector2u{1280,720},sf::Vector2u{800,900}}){
        inputWindow.setSize(size);const auto fit=display_layout::fit(size.x,size.y);sf::View view({0,0,900,800});view.setViewport({fit.left/size.x,fit.top/size.y,fit.width/size.x,fit.height/size.y});inputWindow.setView(view);
        auto click=[&](sf::FloatRect r){sf::Event e{};e.type=sf::Event::MouseButtonPressed;e.mouseButton.button=sf::Mouse::Left;const auto pixel=inputWindow.mapCoordsToPixel({r.left+r.width/2,r.top+r.height/2});e.mouseButton.x=pixel.x;e.mouseButton.y=pixel.y;customizer.handleEvent(e,inputWindow);};
        for(int kind=0;kind<2;++kind){click(customization_layout::character(kind));assert(customizer.selectedCharacter()==kind);click(customization_layout::preview(1-kind));assert(customizer.selectedCharacter()==1-kind);click(customization_layout::character(kind));
            const auto first=customization_layout::color(0),last=customization_layout::color(4);
            assert(first.left-customization_layout::optionContentLeft==790-last.left-last.width);
            for(int fur=0;fur<5;++fur){click(customization_layout::color(fur));assert(customizer.selected()==fur);}assert(!customization_layout::colorHit(0,{first.left,first.top}));
            for(int row=0;row<2;++row)for(int side=0;side<2;++side){
                const auto arrow=customization_layout::arrow(row,side),card=customization_layout::option(0,row);
                assert(arrow.top+arrow.height/2==card.top+card.height/2);
            }
            for(int i=0;i<3;++i){click(customization_layout::option(i,0));assert(customizer.selectedEyes()==i);click(customization_layout::option(i,1));assert(customizer.selectedScarf()==i);}
            click(customization_layout::arrow(0,1));assert(customizer.selectedEyes()==0);click(customization_layout::arrow(0,0));assert(customizer.selectedEyes()==2);
            click(customization_layout::arrow(1,1));assert(customizer.selectedScarf()==0);click(customization_layout::arrow(1,0));assert(customizer.selectedScarf()==2);
            click(customization_layout::color(0));click(customization_layout::option(0,0));click(customization_layout::option(0,1));
            sf::RenderTexture rendered;assert(rendered.create(size.x,size.y));rendered.setActive(true);rendered.resetGLStates();rendered.setView(view);rendered.clear();customizer.drawAt(rendered,font,0);rendered.display();
            const auto still=rendered.getTexture().copyToImage();const auto panelPoint=rendered.mapCoordsToPixel({90,400});assert(still.getPixel(panelPoint.x,panelPoint.y)==sf::Color(255,248,228));const auto lit=rendered.mapCoordsToPixel({kind==0?350.f:550.f,230});const auto unlit=rendered.mapCoordsToPixel({kind==0?550.f:350.f,230});assert(still.getPixel(lit.x,lit.y)!=sf::Color(255,248,228) && still.getPixel(unlit.x,unlit.y)==sf::Color(255,248,228));assert(still.saveToFile("build/tests/customizer90-"+std::to_string(kind)+"-"+std::to_string(size.x)+"x"+std::to_string(size.y)+".png"));
            rendered.clear();customizer.drawAt(rendered,font,.4f);rendered.display();const auto moved=rendered.getTexture().copyToImage();unsigned differences=0;for(unsigned y=0;y<size.y;++y)for(unsigned x=0;x<size.x;++x)if(still.getPixel(x,y)!=moved.getPixel(x,y))++differences;assert(differences>20);
            if(size.x==900)assert(moved.saveToFile("build/tests/customizer90-idle-"+std::to_string(kind)+".png"));
        }
    }
    inputWindow.close();std::cout << "Customizer previews/palette/90 grayscale/3-size clicks/arrows/circle/dual idle PASS.\n";
}
