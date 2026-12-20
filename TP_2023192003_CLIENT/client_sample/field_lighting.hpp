#pragma once
#include <SFML/Graphics.hpp>
#include <cmath>

namespace field_lighting {

enum class Surface { Terrain, OutdoorActor, IndoorActor, IndoorTerrain, Home };

class TerrainLight {
    sf::Shader shader_;
    bool ready_ = false;
    bool attempted_ = false;
public:
    void load() {
        if(attempted_) return;
        attempted_=true;
        ready_ = sf::Shader::isAvailable() && shader_.loadFromMemory(R"(
            uniform vec2 camera;
            varying vec2 world;
            void main() {
                gl_Position = gl_ModelViewProjectionMatrix * gl_Vertex;
                gl_TexCoord[0] = gl_TextureMatrix[0] * gl_MultiTexCoord0;
                gl_FrontColor = gl_Color;
                world = (gl_ModelViewMatrix * gl_Vertex).xy / 50.0 + camera;
            }
        )", R"(
            uniform sampler2D terrain;
            uniform float cloudTime;
            uniform int surface;
            varying vec2 world;

            // Write the shade in map coordinates so it stays attached to the roots.
            float trunkShadow(vec2 p) {
                float along = p.y - 4.65;
                float distance = clamp(along / 4.8, 0.0, 1.0);
                float across = abs(p.x - 12.65 - along * 1.18);
                float width = mix(1.77, 1.24, distance);
                float softness = mix(0.16, 0.92, distance);
                return smoothstep(-0.14, 0.18, along)
                    * (1.0 - smoothstep(2.0, 4.8, along))
                    * (1.0 - smoothstep(width - softness, width + softness, across));
            }

            float smallPropShade(vec2 p, vec2 foot, vec2 size) {
                vec2 point = p - foot;
                // Align each footprint with the main tree's down-right light direction.
                point.x -= point.y * 1.18;
                return 1.0 - smoothstep(0.48, 1.0, length(point / size));
            }

            float sunlight(vec2 p) {
                float broad = 0.5 + 0.5 * cos(dot(p, vec2(0.104, 0.134)) - 2.05);
                float across = p.x - p.y * 1.18;
                float reach = smoothstep(1.0, 5.0, p.y) * (1.0 - smoothstep(10.0, 17.0, p.y));
                // Light through two openings in the canopy above the starter clearing.
                float leftRay = 1.0 - smoothstep(0.35, 2.55, abs(across - 0.5));
                float rightRay = 1.0 - smoothstep(0.22, 2.1, abs(across - 4.65));
                float breaks = 0.78 + 0.22 * sin(p.x * 1.36 + sin(p.y * 1.3));
                return 0.37 * broad + reach * breaks * (0.69 * leftRay + 0.55 * rightRay);
            }

            float cloudShadow(vec2 p) {
                // Broad, irregular lobes drifting diagonally over several tiles.
                vec2 wind = p - vec2(0.34, 0.16) * cloudTime;
                float outline = sin(wind.x * 0.43 + sin(wind.y * 0.56) * 0.86)
                              + cos(wind.y * 0.53 - wind.x * 0.17) * 0.68
                              + sin(dot(wind, vec2(0.83, 0.66))) * 0.25;
                return smoothstep(0.0, 0.95, outline);
            }

            void main() {
                vec4 texel = texture2D(terrain, gl_TexCoord[0].xy) * gl_Color;
                if(surface == 3) {
                    // A steady, warm indoor pool of light across the room.
                    vec2 p = floor(world * 16.0) / 16.0;
                    vec2 delta = p - vec2(9.0, 6.0);
                    float glow = exp(-dot(delta, delta)*0.012);
                    float value = dot(texel.rgb, vec3(0.299, 0.587, 0.114));
                    vec3 base = mix(texel.rgb, vec3(value), 0.13);
                    vec3 ambient = base * mix(vec3(0.96,0.91,0.87),vec3(1.06,1.00,0.91),glow);
                    gl_FragColor = vec4(mix(ambient,vec3(1.0,0.84,0.62),glow*value*0.09),texel.a);
                    return;
                }
                if(surface == 4) {
                    // Warm title art without filtering its pixel edges.
                    vec2 uv = gl_TexCoord[0].xy;
                    float center = 1.0-smoothstep(0.22,0.76,length(uv-vec2(0.5,0.38)));
                    float value = dot(texel.rgb,vec3(0.299,0.587,0.114));
                    vec3 base = mix(texel.rgb,vec3(value),0.10);
                    vec3 ambient = base*mix(vec3(0.96,0.91,0.86),vec3(1.04,0.99,0.92),center);
                    gl_FragColor = vec4(mix(ambient,vec3(1.0,0.85,0.65),center*value*0.07),texel.a);
                    return;
                }
                if(surface == 2) {
                    gl_FragColor = vec4(texel.rgb * vec3(1.045, 0.993, 0.925), texel.a);
                    return;
                }
                vec2 pixel = floor(world * 16.0) / 16.0;
                float shade = trunkShadow(pixel);
                // The smaller trunk is behind the hedge; the low stones cast a short shade.
                shade = max(shade, 0.54 * smallPropShade(pixel, vec2(8.65, 3.0), vec2(0.87, 1.08)));
                float stones = 0.61 * smallPropShade(pixel, vec2(12.85, 6.66), vec2(1.12, 0.47));
                shade += stones * (1.0 - shade);
                float sun = sunlight(pixel) * (1.0 - shade * 0.85);
                float value = dot(texel.rgb, vec3(0.299, 0.587, 0.114));
                vec3 base = mix(texel.rgb, vec3(value), 0.24);
                vec3 ambient = base * mix(vec3(0.96, 0.88, 0.77),
                                          vec3(1.02, 0.99, 0.92), sun);
                vec3 warm = mix(ambient, vec3(1.0, 0.83, 0.51), sun * (0.16 + 0.32 * value));
                vec3 shaded = warm * mix(vec3(1.0), vec3(0.62, 0.68, 0.72), shade);
                float cloud = cloudShadow(pixel);
                shaded *= mix(vec3(1.0), vec3(0.79, 0.86, 0.91), cloud);
                gl_FragColor = vec4(mix(texel.rgb, shaded, surface == 1 ? 0.52 : 1.0), texel.a);
            }
        )");
        if (ready_) shader_.setUniform("terrain", sf::Shader::CurrentTexture);
    }

    const sf::Shader* prepare(int left, int top,float seconds,Surface surface=Surface::Terrain) {
        if (!ready_) return nullptr;
        shader_.setUniform("camera", sf::Glsl::Vec2(static_cast<float>(left), static_cast<float>(top)));
        shader_.setUniform("cloudTime", seconds);
        shader_.setUniform("surface", static_cast<int>(surface));
        return &shader_;
    }
};

inline const sf::Shader* menuLight(Surface surface) {
    static TerrainLight light;
    light.load();
    return light.prepare(0,0,0.f,surface);
}

inline void drawProjectedShadow(sf::RenderTarget& target,sf::Sprite sprite,float depth,sf::Uint8 opacity) {
    const auto foot = sprite.getPosition();
    sf::Transform projection(1.f, -1.2f*depth, 1.2f*depth*foot.y,
                             0.f, -depth, (1.f+depth)*foot.y,
                             0.f, 0.f, 1.f);
    sprite.setColor({54, 36, 41, opacity});
    target.draw(sprite, projection);
}

inline void drawContactShadow(sf::RenderTarget& target,sf::Vector2f center,sf::Vector2f radius,sf::Color color) {
    constexpr int segments = 12;
    sf::Vertex contact[segments + 2];
    contact[0] = {center,color};
    color.a=0;
    for (int i = 0; i < segments; ++i) {
        const float angle = i * 6.2831853f / segments;
        contact[i + 1] = {{center.x + radius.x * std::cos(angle), center.y + radius.y * std::sin(angle)},color};
    }
    contact[segments + 1] = contact[1];
    target.draw(contact, segments + 2, sf::TriangleFan);
}

inline void drawActorShadow(sf::RenderTarget& target, const sf::Sprite& sprite) {
    drawProjectedShadow(target,sprite,.50f,83);
    drawContactShadow(target,sprite.getPosition(),{18.f,6.f},{46,30,35,98});
}

}
