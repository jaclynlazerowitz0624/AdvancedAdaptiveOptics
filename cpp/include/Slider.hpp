k#ifndef SLIDER_HPP
#define SLIDER_HPP

#include <SFML/Graphics.hpp>
#include <string>
#include <iomanip>
#include <sstream>
#include <algorithm>

class Slider {
public:
    float x, y, width, height;
    float minValue, maxValue;
    float currentValue;
    std::string title;
    std::string unit;
    bool isDragging;

    Slider(float startX, float startY, float w, float h, float minV, float maxV, float initV, std::string t, std::string u)
        : x(startX), y(startY), width(w), height(h), minValue(minV), maxValue(maxV), currentValue(initV), title(t), unit(u), isDragging(false) {}

    void handleEvent(const sf::Event& event, const sf::RenderWindow& window) {
        if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left) {
            sf::Vector2i localMouse = sf::Mouse::getPosition(window);
            float mouseX = static_cast<float>(localMouse.x);
            float mouseY = static_cast<float>(localMouse.y);

            // Hitbox padding for easy clicking
            if (mouseX >= x - 10.0f && mouseX <= x + width + 10.0f && mouseY >= y - 30.0f && mouseY <= y + height + 30.0f) {
                isDragging = true;
                updateValueFromMouse(mouseX);
            }
        }
        else if (event.type == sf::Event::MouseButtonReleased && event.mouseButton.button == sf::Mouse::Left) {
            isDragging = false;
        }
    }

    void update(const sf::RenderWindow& window) {
        if (isDragging) {
            sf::Vector2i localMouse = sf::Mouse::getPosition(window);
            updateValueFromMouse(static_cast<float>(localMouse.x));
        }
    }

    void adjustValue(float delta) {
        currentValue = std::clamp(currentValue + delta, minValue, maxValue);
    }

    void draw(sf::RenderWindow& window, const sf::Font& font) {
        // 1. Draw Title and Range at the top in parentheses
        if (font.getInfo().family != "") {
            sf::Text titleText;
            titleText.setFont(font);
            titleText.setCharacterSize(15);
            titleText.setFillColor(sf::Color::White);
            
            std::stringstream rangeStream;
            rangeStream << std::fixed << std::setprecision(2);
            rangeStream << title << " (" << minValue << " to " << maxValue << " " << unit << ")";
            titleText.setString(rangeStream.str());
            titleText.setPosition(x, y - 26.0f);
            window.draw(titleText);
        }

        // 2. Draw slider track background
        sf::RectangleShape track(sf::Vector2f(width, height));
        track.setPosition(x, y);
        track.setFillColor(sf::Color(80, 80, 110));
        window.draw(track);

        // 3. Calculate handle position based on value (Click-to-Jump)
        float normalized = (currentValue - minValue) / (maxValue - minValue);
        float handleX = x + (normalized * width);

        // Draw handle
        sf::CircleShape handle(8.0f);
        handle.setPosition(handleX - 8.0f, y + (height / 2.0f) - 8.0f);
        handle.setFillColor(sf::Color(0, 220, 180));
        window.draw(handle);

        // 4. Draw Real-Time Value Display Box next to the slider
        sf::RectangleShape valBox(sf::Vector2f(75.0f, 26.0f));
        valBox.setPosition(x + width + 15.0f, y - 7.0f);
        valBox.setFillColor(sf::Color(25, 25, 40));
        valBox.setOutlineColor(sf::Color(0, 220, 180));
        valBox.setOutlineThickness(1.0f);
        window.draw(valBox);

        if (font.getInfo().family != "") {
            sf::Text valText;
            valText.setFont(font);
            valText.setCharacterSize(14);
            valText.setFillColor(sf::Color(0, 255, 200));
            
            std::stringstream valStream;
            valStream << std::fixed << std::setprecision(2) << currentValue;
            valText.setString(valStream.str());
            valText.setPosition(x + width + 23.0f, y - 3.0f);
            window.draw(valText);
        }
    }

private:
    void updateValueFromMouse(float mouseX) {
        float normalized = (mouseX - x) / width;
        normalized = std::clamp(normalized, 0.0f, 1.0f);
        currentValue = minValue + normalized * (maxValue - minValue);
    }
};

#endif // SLIDER_HPP
