#include "hamster_customizer.hpp"
#include "background_blur.hpp"
#include "ui_alignment.hpp"
#include "world_character.hpp"
#include "field_lighting.hpp"

namespace {
const std::array<sf::Color, HAMSTER_FUR_COLORS> palette = {{
    {255, 184, 0}, {235, 212, 160}, {153, 101, 64}, {160, 170, 185}, {231, 155, 169}
}};
sf::FloatRect option(int i, float y) { return customization_layout::option(i,y==390?0:1); }
void label(sf::RenderTarget& target, const sf::Font& font, const sf::String& text,
    sf::FloatRect area, unsigned size, sf::Color color = sf::Color(72, 46, 37)) {
    PixelText t(text, font, size);
    t.useExactPixelSize();
    centerText(t, area);
    t.setFillColor(color);
    target.draw(t);
}
}

bool HamsterCustomizer::load(const std::string& root) {
    loaded_ = false; if(!decorations_.loadFromFile(root+"/../maps/region-names-source.png"))return false;decorations_.setSmooth(false);previewClock_.restart();
    const char* characterNames[] = {"hamtaro","bijou"};
    for(std::uint8_t kind=0;kind<HAMSTER_CHARACTER_KINDS;++kind) {
    const std::string directory = root + "/" + characterNames[kind] + "/";
    sf::Image original;
    if (!original.loadFromFile(directory+"character.png") || original.getSize() != sf::Vector2u(192, 48)) return false;
    sf::Image body;
    std::array<sf::Image, 3> eyes, scarves;
    const auto loadLayer = [&](sf::Image& image, const char* name) {
        return image.loadFromFile(directory + name + ".png") && image.getSize() == original.getSize();
    };
    if (!loadLayer(body, "body-eyeless")) return false;
    const char* eyeNames[] = {"eyes-classic", "eyes-round", "eyes-sleepy"};
    const char* scarfNames[] = {"scarf-none", "scarf-red", "scarf-blue"};
    for (int i=0;i<3;++i) if (!loadLayer(eyes[i], eyeNames[i]) || !loadLayer(scarves[i], scarfNames[i])) return false;
    for (int i=0;i<3;++i) {
        if (!scarfIcons_[kind][i].loadFromImage(scarves[i])) return false;
        scarfIcons_[kind][i].setSmooth(false);
    }
    for (std::uint8_t i = 0; i < HAMSTER_FUR_COLORS; ++i) {
      for (std::uint8_t e=0;e<HAMSTER_EYE_STYLES;++e) {
        sf::Image variant = body;
        variant.copy(eyes[e], 0, 0, sf::IntRect(), true);
        if (i != 0) {
            for (unsigned y = 0; y < 48; ++y) for (unsigned x = 0; x < 192; ++x) {
                const auto p = variant.getPixel(x, y);
                // Warm yellow fur only: preserve white belly, eyes, pink ears and outline.
                const bool golden = kind == 0 && p.r > 160 && p.g > 100 && p.b < 100 && p.r > p.g;
                const bool whiteFur = kind == 1 && (x/48 == 0 || y < 20) && p.r >= 220 && p.g >= 220 && p.b >= 200;
                if (p.a && (golden || whiteFur)) {
                    const float shade = p.r / 255.f;
                    variant.setPixel(x, y, sf::Color(
                        static_cast<sf::Uint8>((whiteFur ? 153.f+palette[i].r*.4f : palette[i].r) * shade),
                        static_cast<sf::Uint8>((whiteFur ? 153.f+palette[i].g*.4f : palette[i].g) * shade),
                        static_cast<sf::Uint8>((whiteFur ? 153.f+palette[i].b*.4f : palette[i].b) * shade), p.a));
                }
            }
        }
        for (std::uint8_t s=0;s<HAMSTER_SCARF_STYLES;++s) {
            sf::Image dressed = variant;
            dressed.copy(scarves[s], 0, 0, sf::IntRect(), true);
            // Keep the source silhouette, including any partially transparent edge pixels.
            for (unsigned y=0;y<48;++y) for (unsigned x=0;x<192;++x) {
                auto p = dressed.getPixel(x,y);
                p.a = original.getPixel(x,y).a;
                dressed.setPixel(x,y,p);
            }
            auto& texture = textures_[characterAppearanceIndex(kind,i,e,s)];
            if (!texture.loadFromImage(dressed)) return false;
            texture.setSmooth(false);
            sf::Image grey=dressed;
            for(unsigned y=0;y<48;++y)for(unsigned x=0;x<192;++x){auto p=grey.getPixel(x,y);const auto v=static_cast<sf::Uint8>((p.r*299+p.g*587+p.b*114)/1000);grey.setPixel(x,y,{v,v,v,static_cast<sf::Uint8>(p.a*0.65f)});}
            auto& inactive=inactiveTextures_[characterAppearanceIndex(kind,i,e,s)];if(!inactive.loadFromImage(grey))return false;inactive.setSmooth(false);
            auto& world=worldTextures_[characterAppearanceIndex(kind,i,e,s)];
            try {
                if(!world.loadFromImage(world_character::nativeAtlas(dressed,original,kind))) return false;
            } catch(const std::invalid_argument&) { return false; }
            world.setSmooth(false);
        }
      }
    }
    }
    loaded_ = true;
    return true;
}

const sf::Texture& HamsterCustomizer::texture(std::uint8_t color, std::uint8_t eyes, std::uint8_t scarf, std::uint8_t kind) const {
    return textures_[characterAppearanceIndex(validCharacterKind(kind) ? kind : 0,validFurColor(color) ? color : 0,
        validEyeStyle(eyes) ? eyes : 0, validScarfStyle(scarf) ? scarf : 0)];
}

const sf::Texture& HamsterCustomizer::worldTexture(std::uint8_t color,std::uint8_t eyes,std::uint8_t scarf,std::uint8_t kind) const {
    return worldTextures_[characterAppearanceIndex(validCharacterKind(kind)?kind:0,validFurColor(color)?color:0,
        validEyeStyle(eyes)?eyes:0,validScarfStyle(scarf)?scarf:0)];
}

bool HamsterCustomizer::setBackdrop(const sf::Texture& texture) {
    hasBackdrop_ = blurredBackdrop_.loadFromImage(blurBackground(texture.copyToImage()));
    return hasBackdrop_;
}

void HamsterCustomizer::handleEvent(const sf::Event& event, const sf::RenderWindow& window) {
    if (event.type == sf::Event::KeyPressed) {
        if (event.key.code == sf::Keyboard::Right) selected_ = (selected_ + 1) % HAMSTER_FUR_COLORS;
        if (event.key.code == sf::Keyboard::Left) selected_ = (selected_ + HAMSTER_FUR_COLORS - 1) % HAMSTER_FUR_COLORS;
        if (event.key.code == sf::Keyboard::Down) direction_ = (direction_ + 1) % 4;
        if (event.key.code == sf::Keyboard::Up) direction_ = (direction_ + 3) % 4;
        if (event.key.code == sf::Keyboard::F1) eyes_ = 0;
        if (event.key.code == sf::Keyboard::F2) eyes_ = 1;
        if (event.key.code == sf::Keyboard::F3) eyes_ = 2;
        if (event.key.code == sf::Keyboard::F4) scarf_ = (scarf_ + 1) % HAMSTER_SCARF_STYLES;
        if (event.key.code == sf::Keyboard::F5) character_ = (character_ + 1) % HAMSTER_CHARACTER_KINDS;
    }
    if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left) {
        const auto point = window.mapPixelToCoords({event.mouseButton.x, event.mouseButton.y});
        if(customization_layout::character(0).contains(point) || customization_layout::preview(0).contains(point)) character_=0;
        if(customization_layout::character(1).contains(point) || customization_layout::preview(1).contains(point)) character_=1;
        for (std::uint8_t i = 0; i < HAMSTER_FUR_COLORS; ++i) if (customization_layout::colorHit(i,point)) selected_ = i;
        for(int row=0;row<2;++row)for(int side=0;side<2;++side)if(customization_layout::arrow(row,side).contains(point)){auto& value=row==0?eyes_:scarf_;value=static_cast<std::uint8_t>((value+(side?1:2))%3);}
        for (std::uint8_t i=0;i<3;++i) {
            if (option(i,390).contains(point)) eyes_ = i;
            if (option(i,440).contains(point)) scarf_ = i;
        }
    }
}

void HamsterCustomizer::drawBackdrop(sf::RenderTarget& target,bool lighting) const {
    const auto* shader=lighting ? field_lighting::menuLight(field_lighting::Surface::Home) : nullptr;
    if (hasBackdrop_) target.draw(sf::Sprite(blurredBackdrop_),shader);
    sf::RectangleShape dim(target.getView().getSize());
    dim.setFillColor(lighting && shader ? sf::Color(35,23,16,100) : sf::Color(0,0,0,100));
    target.draw(dim);
}

#include "customizer_view.inl"
