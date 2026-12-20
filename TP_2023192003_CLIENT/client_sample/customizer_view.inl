namespace {
void dotBox(sf::RenderTarget& out,sf::FloatRect r,sf::Color fill,sf::Color border={68,40,20}){
    sf::RectangleShape edge({r.width,r.height});edge.setPosition(r.left,r.top);edge.setFillColor(border);out.draw(edge);
    sf::RectangleShape inside({r.width-6,r.height-6});inside.setPosition(r.left+3,r.top+3);inside.setFillColor(fill);out.draw(inside);
}
void dotDisc(sf::RenderTarget& out,sf::Vector2f center,int radius,sf::Color color){
    for(int y=-radius;y<radius;y+=4){const float dy=y+2.f;const int half=static_cast<int>(std::sqrt((std::max)(0.f,float(radius*radius)-dy*dy))/2)*2;
        sf::RectangleShape row({float(half*2),4});row.setPosition(center.x-half,center.y+y);row.setFillColor(color);out.draw(row);}
}
void dotPill(sf::RenderTarget& out,sf::FloatRect r,sf::Color color){
    const float radius=r.height/2;
    for(float y=0;y<r.height;y+=4){const float dy=y+2-radius;const float inset=std::ceil((radius-std::sqrt((std::max)(0.f,radius*radius-dy*dy)))/4)*4;
        sf::RectangleShape row({r.width-2*inset,4});row.setPosition(r.left+inset,r.top+y);row.setFillColor(color);out.draw(row);}
}
void dotArrow(sf::RenderTarget& out,sf::FloatRect r,bool right,sf::Color color){
    const float x=std::round(r.left+(r.width-16)/2),y=r.top+(r.height-4)/2;
    for(int i=0;i<4;++i){sf::RectangleShape row({float((4-i)*4),4});row.setPosition(x+(right?0.f:float(i*4)),y+i*4);row.setFillColor(color);out.draw(row);
        if(i){row.setPosition(row.getPosition().x,y-i*4);out.draw(row);}}
}
}
const sf::Texture& HamsterCustomizer::inactiveTexture(std::uint8_t color,std::uint8_t eyes,std::uint8_t scarf,std::uint8_t kind)const{
    return inactiveTextures_[characterAppearanceIndex(kind,color,eyes,scarf)];
}
void HamsterCustomizer::draw(sf::RenderTarget& target,const sf::Font& font,bool lighting)const{drawAt(target,font,previewClock_.getElapsedTime().asSeconds(),lighting);}
void HamsterCustomizer::drawAt(sf::RenderTarget& target,const sf::Font& font,float seconds,bool lighting)const{
    drawBackdrop(target,lighting);dotBox(target,{70,80,760,680},{255,248,228});
    label(target,font,L"\uB2F9\uC2E0\uC758 \uD584\uC2A4\uD130\uB97C \uCEE4\uC2A4\uD130\uB9C8\uC774\uC9D5 \uD558\uC138\uC694",{110,108,680,36},26);
    if(!loaded_){label(target,font,L"\uCE90\uB9AD\uD130\uB97C \uBD88\uB7EC\uC62C \uC218 \uC5C6\uC5B4\uC694",{110,260,680,36},24);return;}
    const auto decor=[&](sf::IntRect crop,float x,float y,float scale){sf::Sprite sprite(decorations_,crop);sprite.setPosition(x,y);sprite.setScale(scale,scale);target.draw(sprite);};
    for(auto p:{sf::Vector2f{97,55},{45,173},{715,51},{791,75},{45,727},{511,729},{797,729}})decor(customization_layout::sunflowerCrop(),p.x,p.y,3);
    decor(customization_layout::cameoCrop(),388,28,3);
    for(int kind=0;kind<2;++kind){
        const bool selected=kind==character_;const auto tab=customization_layout::character(kind);const float cx=kind==0?350.f:550.f;
        if(selected){
            for(int y=214;y<338;y+=4){const float half=42.f+(y-214)*.32f;sf::RectangleShape light({std::floor(half/2)*4,4});light.setPosition(cx-std::floor(half/2)*2,float(y));light.setFillColor({255,192,137,static_cast<sf::Uint8>(60-(y-214)/3)});target.draw(light);}
        }
        dotPill(target,tab,selected?sf::Color(74,54,27):sf::Color(255,219,123));
        dotPill(target,{tab.left+4,tab.top+4,tab.width-8,tab.height-8},selected?sf::Color(248,184,16):sf::Color(255,219,123));
        label(target,font,kind==0?L"\uD584\uD1A0\uB9AC":L"\uB9AC\uBCF8",tab,17,selected?sf::Color(74,54,27):sf::Color(100,96,86));
        for(int row=0;row<3;++row){sf::RectangleShape shadow({float(80-row*12),2});shadow.setPosition(cx-40+row*6,350.f+row*2);shadow.setFillColor(selected?sf::Color(50,24,18):sf::Color(150,136,125));target.draw(shadow);}
        const float phase=std::fmod(seconds+kind*.73f,4.f);const auto eyes=static_cast<std::uint8_t>(phase>3.6f && phase<3.82f?2:eyes_);
        sf::Sprite preview(selected?texture(selected_,eyes,scarf_,kind):inactiveTexture(selected_,eyes,scarf_,kind),{direction_*48,0,48,48});
        preview.setScale(2.5f,2.5f);preview.setPosition(cx-60,238.f+idleOffset(seconds,kind));
        const auto* light=lighting && selected ? field_lighting::menuLight(field_lighting::Surface::IndoorActor) : nullptr;
        target.draw(preview,light);
    }
    const wchar_t* titles[]={L"\uD138",L"\uB208",L"\uC561\uC138\uC11C\uB9AC"};
    for(int row=0;row<3;++row){const float y=390.f+92*row;sf::RectangleShape band({680,72});band.setPosition(110,y);band.setFillColor({45,37,26});target.draw(band);
        const float dividerX=customization_layout::optionContentLeft-2;
        sf::RectangleShape divider({2,56});divider.setPosition(dividerX,y+8);divider.setFillColor({255,248,228});target.draw(divider);label(target,font,titles[row],{110,y+8,dividerX-110,56},21,{255,248,228});}
    for(int i=0;i<5;++i){const auto r=customization_layout::color(i);const sf::Vector2f c{r.left+24,r.top+24};
        dotDisc(target,c,24,i==selected_?sf::Color(255,235,177):sf::Color(110,88,58));dotDisc(target,c,20,character_==1 && i==0?sf::Color(255,248,232):palette[i]);
        if(i==selected_){sf::RectangleShape marker({12,4});marker.setPosition(c.x-6,453);marker.setFillColor({255,235,177});target.draw(marker);}}
    for(int row=0;row<2;++row){for(int side=0;side<2;++side)dotArrow(target,customization_layout::arrow(row,side),side==1,{255,248,228});
        for(int i=0;i<3;++i){const auto r=customization_layout::option(i,row);const bool selected=i==(row==0?eyes_:scarf_);dotBox(target,r,selected?sf::Color(255,219,123):sf::Color(255,248,228),selected?sf::Color(200,137,40):sf::Color(91,69,44));
            if(row==1 && i==0){const sf::Vector2f c{r.left+r.width/2,r.top+r.height/2};dotDisc(target,c,16,{130,86,54});dotDisc(target,c,12,selected?sf::Color(255,219,123):sf::Color(255,248,228));for(int d=-10;d<=10;d+=4){sf::RectangleShape pixel({4,4});pixel.setPosition(c.x+d,c.y-d);pixel.setFillColor({130,86,54});target.draw(pixel);}}
            else {const sf::IntRect crop=row==0?sf::IntRect(56,18,32,14):sf::IntRect(56,31,32,17);sf::Sprite icon(row==0?texture(selected_,i,0,character_):scarfIcons_[character_][i],crop);icon.setScale(2,2);icon.setPosition(r.left+(r.width-64)/2,r.top+(r.height-crop.height*2)/2);target.draw(icon);}
        }
    }
}
