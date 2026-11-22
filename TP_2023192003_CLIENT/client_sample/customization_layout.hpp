#pragma once
#include <SFML/Graphics.hpp>
namespace customization_layout {
inline constexpr unsigned buttonTextSize=18;
inline sf::FloatRect button(int index){return {index==0?190.f:480.f,494,230,40};}
}
