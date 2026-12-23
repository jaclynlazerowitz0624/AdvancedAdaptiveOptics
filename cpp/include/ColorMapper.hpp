#ifndef COLOR_MAPPER_HPP
#define COLOR_MAPPER_HPP

#include <SFML/Graphics.hpp>
#include <algorithm>
#include <cmath>

// Turns grid numbers into a heat-style color so high and low spots stand out fast
inline sf::Color valueToColor(double v, double lo, double hi) {
    if (std::abs(hi - lo) < 0.00001) return sf::Color(0, 255, 255);

    double t = (v - lo) / (hi - lo);
    if (t < 0.0) t = 0.0;
    if (t > 1.0) t = 1.0;

    // Rough jet-like ramp so negative, zero, and positive values are easy to tell apart
    double rf = std::clamp(1.5 - std::abs(t * 4.0 - 3.0), 0.0, 1.0);
    double gf = std::clamp(1.5 - std::abs(t * 4.0 - 2.0), 0.0, 1.0);
    double bf = std::clamp(1.5 - std::abs(t * 4.0 - 1.0), 0.0, 1.0);

    return sf::Color((sf::Uint8)(rf * 255.0), (sf::Uint8)(gf * 255.0), (sf::Uint8)(bf * 255.0));
}

#endif // COLOR_MAPPER_HPP
