#ifndef COLOR_MAPPER_HPP
#define COLOR_MAPPER_HPP

#include <SFML/Graphics.hpp>
#include <algorithm>
#include <cmath>

inline sf::Color valueToColor(double val, double minVal, double maxVal){
    if (std::abs(maxVal - minVal) < 0.00001) {
        return sf::Color(0, 255, 255);
    }

    //Normalize value between set parameters
    double normalized = (val - minVal) / (maxVal - minVal);
    normalized = std::clamp(normalized, 0.0, 1.0);

    //Color mapping [blue->cyan->green->yellow->red]
    double r = std::clamp(1.5 - std::abs(normalized * 4.0 - 3.0), 0.0, 1.0);
    double g = std::clamp(1.5 - std::abs(normalized * 4.0 - 2.0), 0.0, 1.0);
    double b = std::clamp(1.5 - std::abs(normalized * 4.0 - 1.0), 0.0, 1.0);

    sf::Uint8 r_col = static_cast<sf::Uint8>(r * 255.0);
    sf::Uint8 g_col = static_cast<sf::Uint8>(g * 255.0);
    sf::Uint8 b_col = static_cast<sf::Uint8>(b * 255.0);

    return sf::Color(r_col, g_col, b_col);
}

#endif // COLOR_MAPPER_HPP
