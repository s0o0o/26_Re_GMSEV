#pragma once
#include <SFML/Graphics.hpp>

namespace field_lighting {

class TerrainLight {
    sf::Shader shader_;
    bool ready_ = false;
public:
    void load() {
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
            varying vec2 world;

            // Ground footprint authored against the trunk in the original map crop.
            float trunkShadow(vec2 p) {
                float along = p.y - 4.65;
                float across = abs(p.x - 12.65 - along * 1.18);
                float width = mix(1.85, 1.15, clamp(along / 4.5, 0.0, 1.0));
                return smoothstep(-0.15, 0.24, along)
                    * (1.0 - smoothstep(3.2, 4.6, along))
                    * (1.0 - smoothstep(width - 0.24, width + 0.34, across));
            }

            void main() {
                vec4 texel = texture2D(terrain, gl_TexCoord[0].xy) * gl_Color;
                vec2 pixel = floor(world * 16.0) / 16.0;
                float sun = 0.5 + 0.5 * cos(dot(pixel, vec2(0.13, 0.17)) - 0.85);
                vec3 light = mix(vec3(0.83, 0.89, 0.87), vec3(1.10, 1.03, 0.91), sun);
                light *= mix(vec3(1.0), vec3(0.53, 0.65, 0.70), trunkShadow(pixel));
                gl_FragColor = vec4(texel.rgb * light, texel.a);
            }
        )");
        if (ready_) shader_.setUniform("terrain", sf::Shader::CurrentTexture);
    }

    const sf::Shader* prepare(int left, int top) {
        if (!ready_) return nullptr;
        shader_.setUniform("camera", sf::Glsl::Vec2(static_cast<float>(left), static_cast<float>(top)));
        return &shader_;
    }
};

inline void drawActorShadow(sf::RenderTarget& target, sf::Sprite sprite) {
    const auto foot = sprite.getPosition();
    sf::Transform projection(1.f, -.60f, .60f * foot.y,
                             0.f, -.50f, 1.50f * foot.y,
                             0.f, 0.f, 1.f);
    sprite.setColor({34, 34, 42, 106});
    target.draw(sprite, projection);
}

}
