#define main hamster_game_main
#include "../TP_2023192003_CLIENT/client_sample/client.cpp"
#undef main
#include <cassert>
#include <filesystem>
#include <cstring>

int main() {
    const auto root=std::filesystem::current_path();
    std::filesystem::current_path(root/"TP_2023192003_CLIENT/client_sample");
    assert(gameFont().loadFromFile("neodgm.ttf"));
    assert(hamsterCustomizer().load("assets/characters"));
    assert(clubhouseRenderer().load("assets/maps/clubhouse-sheet.png"));
    assert(clubhouseRenderer().loadOutdoor("assets/maps/sunny-peak-sheet.png"));
    sf::RenderTexture scene,contact; assert(scene.create(900,800) && contact.create(1800,1600));
    g_myid=avatar.id=0;
    avatar.get_sprite().setTexture(hamsterCustomizer().worldTexture(0,0,0,0));
    avatar.get_sprite().setTextureRect({48,0,48,48});
    avatar.show();
    const world_regions::Position positions[]={{world_regions::Id::SunnyPeak,15,9},
        {world_regions::Id::SunnyPeak,81,32},{world_regions::Id::SunnyPeak,112,129},{world_regions::Id::SunnyPeak,250,250}};
    auto render=[&](world_regions::Position p,bool collision,bool lighting=true,bool shadows=true) {
        const auto left=world_layout::cameraX(p),top=world_layout::cameraY(p);
        avatar.move(p);
        g_left_x=left;
        g_top_y=top;
        scene.clear(); clubhouseRenderer().draw(scene,p.region,left,top,lighting);
        const auto stats=clubhouseRenderer().fieldRenderer().lastDraw();
        assert(stats.chunks<=6 && stats.tiles<=18*16 && stats.details<=288 && stats.landmarks<=5);
        assert(clubhouseRenderer().fieldRenderer().cacheStats().resident<=12);
        if(!field_terrain::starter(left,top)) assert(stats.tiles==18*16);
        if(collision) for(int y=0;y<16;++y) for(int x=0;x<18;++x) {
            if(!world_layout::walkable({p.region,left+x,top+y})) {
                sf::RectangleShape tile({50,50}); tile.setPosition(x*50.f,y*50.f); tile.setFillColor({190,24,24,105}); scene.draw(tile);
            }
        }
        if(shadows && lighting) drawWorldActors(scene,0.f);
        else avatar.draw(&scene,0.f);
        clubhouseRenderer().drawLabel(scene,gameFont(),p.region);
        travelPanel.draw(scene,gameFont(),p.region,{});
        scene.display();
    };
    render(positions[0],false,false);
    const auto before=scene.getTexture().copyToImage();
    render(positions[0],false);
    const auto after=scene.getTexture().copyToImage();
    assert(before.getPixel(390,310)!=after.getPixel(390,310)); // Shaded ground.
    const auto grass=before.getPixel(325,500);
    const auto sunlitGrass=after.getPixel(325,500);
    assert(int(sunlitGrass.g)-sunlitGrass.r < int(grass.g)-grass.r); // A warmer tint on grass.
    assert(before.getPixel(475,415)!=after.getPixel(475,415)); // Opaque avatar receives field lighting.
    assert(before.getPixel(450,35)==after.getPixel(450,35)); // Region HUD.
    render(positions[0],false,true,false);
    const auto terrainOnly=scene.getTexture().copyToImage();
    assert(after.getPixel(465,448).g<terrainOnly.getPixel(465,448).g); // Contact left of the cast silhouette.
    unsigned shadowPixels=0;
    for(unsigned y=446;y<480;++y) for(unsigned x=476;x<550;++x)
        shadowPixels += terrainOnly.getPixel(x,y)!=after.getPixel(x,y);
    assert(shadowPixels>100);
    auto mapImage=[&](world_regions::Id region,int left,bool lighting) {
        scene.clear();
        clubhouseRenderer().draw(scene,region,left,0,lighting);
        scene.display();
        return scene.getTexture().copyToImage();
    };
    const auto clubhouseBefore=mapImage(world_regions::Id::Clubhouse,0,false);
    const auto clubhouseAfter=mapImage(world_regions::Id::Clubhouse,0,true);
    assert(std::memcmp(clubhouseBefore.getPixelsPtr(),clubhouseAfter.getPixelsPtr(),900*800*4)!=0);
    assert(clubhouseBefore.getPixel(525,734)==clubhouseAfter.getPixel(525,734));
    const auto starter=mapImage(world_regions::Id::SunnyPeak,0,true);
    const auto shifted=mapImage(world_regions::Id::SunnyPeak,2,true);
    assert(starter.getPixel(690,330)==shifted.getPixel(590,330));
    assert(starter.getPixel(625,500)==shifted.getPixel(525,500)); // Canopy light stays in world space.
    sf::Image comparison;
    comparison.create(1800,800);
    comparison.copy(before,0,0);
    comparison.copy(after,900,0);
    assert(comparison.saveToFile((root/"build/tests/field-lighting-comparison.png").string()));
    // Bridge lip: only water pixels may change when the reflected sprite is composited.
    const world_regions::Position river{world_regions::Id::SunnyPeak,81,33};
    avatar.move(river);
    g_left_x=world_layout::cameraX(river);
    g_top_y=world_layout::cameraY(river);
    const int riverLeft=g_left_x, riverTop=g_top_y;
    auto waterFrame=[&](int left,float time,bool reflect,bool lighting=false) {
        scene.clear();
        clubhouseRenderer().draw(scene,river.region,left,riverTop,lighting,time);
        if(reflect) avatar.drawWaterReflection(scene,time);
        scene.display();
        return scene.getTexture().copyToImage();
    };
    const auto stillWater=waterFrame(riverLeft,0.f,false);
    const auto animatedWater=waterFrame(riverLeft,1.3f,false);
    const auto reflected=waterFrame(riverLeft,0.f,true);
    const auto movedCamera=waterFrame(riverLeft+1,0.f,false);
    unsigned changedSurface=0,changedReflection=0;
    for(unsigned y=0;y<800;++y) for(unsigned x=0;x<900;++x) {
        const auto oldPixel=stillWater.getPixel(x,y);
        const bool surfaceChange=oldPixel!=animatedWater.getPixel(x,y);
        const bool reflectionChange=oldPixel!=reflected.getPixel(x,y);
        const bool water=field_terrain::at(riverLeft+x/50,riverTop+y/50)==field_terrain::Tile::Water;
        assert(water || (!surfaceChange && !reflectionChange));
        if(water && x>=50) assert(oldPixel==movedCamera.getPixel(x-50,y));
        changedSurface+=surfaceChange;
        changedReflection+=reflectionChange;
    }
    assert(changedSurface>100 && changedReflection>100);
    const auto cloudStart=waterFrame(riverLeft,0.f,false,true);
    const auto cloudLater=waterFrame(riverLeft,4.f,false,true);
    const auto cloudPanned=waterFrame(riverLeft+1,0.f,false,true);
    unsigned changedGrass=0;
    for(unsigned y=0;y<800;y+=4) for(unsigned x=50;x<390;x+=4) {
        assert(cloudStart.getPixel(x,y)==cloudPanned.getPixel(x-50,y));
        changedGrass+=cloudStart.getPixel(x,y)!=cloudLater.getPixel(x,y);
    }
    assert(changedGrass>500);
    // Banks are brighter than the same source texel in the next water tile.
    assert(stillWater.getPixel(406,557).g > stillWater.getPixel(456,557).g);
    render(river,false);
    assert(scene.getTexture().copyToImage().saveToFile((root/"build/tests/field-water-preview.png").string()));
    for(int i=0;i<4;++i) {
        render(positions[i],false);
        const auto path=root/("build/tests/field-view-"+std::to_string(i)+".png");
        assert(scene.getTexture().copyToImage().saveToFile(path.string()));
        sf::Sprite sprite(scene.getTexture()); sprite.setPosition((i%2)*900.f,(i/2)*800.f); contact.draw(sprite);
    }
    contact.display(); assert(contact.getTexture().copyToImage().saveToFile((root/"build/tests/field-scenes.png").string()));
    for(const auto& landmark:field_landmarks::all) {
        render({world_regions::Id::SunnyPeak,landmark.x,landmark.y},false);
        assert(scene.getTexture().copyToImage().saveToFile((root/("build/tests/landmark-"+std::to_string(landmark.id)+".png")).string()));
    }
    render(positions[1],true);
    assert(scene.getTexture().copyToImage().saveToFile((root/"build/tests/field-collision-preview.png").string()));
    for(const auto size : {sf::Vector2u{1280,720},sf::Vector2u{800,900}}) {
        render(positions[1],false);
        sf::RenderTexture output; assert(output.create(size.x,size.y));
        const auto fit=display_layout::fit(size.x,size.y);
        sf::View view(sf::FloatRect(0,0,900,800));
        view.setViewport({fit.left/size.x,fit.top/size.y,fit.width/size.x,fit.height/size.y});
        output.setView(view); output.clear({32,24,24}); output.draw(sf::Sprite(scene.getTexture())); output.display();
        assert(output.getTexture().copyToImage().saveToFile((root/("build/tests/field-"+std::to_string(size.x)+"x"+std::to_string(size.y)+".png")).string()));
    }
    // Northwestern detail inset only (256 chunks). Full world is covered by field_map_test.
    sf::RenderTexture overview;
    assert(overview.create(1024,1024));
    overview.clear();
    sf::View chunkView(sf::FloatRect(0,0,800,800));
    for(int y=0;y<256;y+=16) for(int x=0;x<256;x+=16) {
        chunkView.setViewport({x/256.f,y/256.f,1.f/16.f,1.f/16.f});
        overview.setView(chunkView);
        clubhouseRenderer().draw(overview,world_regions::Id::SunnyPeak,x,y);
        const auto stats=clubhouseRenderer().fieldRenderer().lastDraw();
        assert(stats.chunks<=6 && stats.tiles<=288 && clubhouseRenderer().fieldRenderer().cacheStats().resident<=12);
    }
    overview.display();
    assert(overview.getTexture().copyToImage().saveToFile((root/"build/tests/field-overview.png").string()));
    const auto pickups=field_pickups::makeLayout();
    const world_regions::Position meadow{world_regions::Id::SunnyPeak,45,37};
    render(meadow,false);
    const int pickupLeft=g_left_x,pickupTop=g_top_y;
    int pickupTiles[16][18]{};
    for(int y=0;y<16;++y) for(int x=0;x<18;++x)
        pickupTiles[y][x]=static_cast<int>(pickups[field_pickups::index(pickupLeft+x,pickupTop+y)]);
    scene.clear();
    clubhouseRenderer().draw(scene,meadow.region,pickupLeft,pickupTop);
    const auto savePickups=[&](const char* file) {
        drawWorldActors(scene,0.f);
        clubhouseRenderer().drawLabel(scene,gameFont(),meadow.region);
        scene.display();
        assert(scene.getTexture().copyToImage().saveToFile((root/"build/tests"/file).string()));
    };
    savePickups("field-pickups-before.png");
    scene.clear();
    clubhouseRenderer().draw(scene,meadow.region,pickupLeft,pickupTop);
    clubhouseRenderer().drawPickups(scene,&pickupTiles[0][0],18,16);
    savePickups("field-pickups-preview.png");
    render({world_regions::Id::SunnyPeak,16,18},false);
    assert(scene.getTexture().copyToImage().saveToFile((root/"build/tests/field-starter-south.png").string()));
    assert(!field_chunks::onScreen({world_regions::Id::SunnyPeak,200,200},world_regions::Id::SunnyPeak,0,0,18,16,1));
    assert(field_chunks::onScreen({world_regions::Id::SunnyPeak,19,15},world_regions::Id::SunnyPeak,1,1,18,16,1));
    assert(!field_chunks::onScreen({world_regions::Id::SunnyPeak,20,15},world_regions::Id::SunnyPeak,1,1,18,16,1));
    std::filesystem::current_path(root);
    std::puts("field renderer: start/bridge/cliff/far edge, collision diagnostic, resized views, bounded visible chunks/tiles/cache/culling PASS");
}
