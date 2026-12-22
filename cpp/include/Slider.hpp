#ifndef SLIDER_HPP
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
    bool readOnly;
    int precision;

    Slider(float startX, float startY, float w, float h, float minV, float maxV, float initV,
           std::string t, std::string u, bool isReadOnly = false, int decimals = 2)
        : x(startX), y(startY), width(w), height(h), minValue(minV), maxValue(maxV),
          currentValue(initV), title(t), unit(u), isDragging(false), readOnly(isReadOnly), precision(decimals) {}

    void setValue(float newVal) {
        currentValue = std::clamp(newVal, minValue, maxValue);
    }

    void handleEvent(const sf::Event& event, const sf::RenderWindow& window) {
        if (readOnly) return;

        if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left) {
            sf::Vector2i localMouse = sf::Mouse::getPosition(window);
            float mouseX = static_cast<float>(localMouse.x);
            float mouseY = static_cast<float>(localMouse.y);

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
        if (!readOnly && isDragging) {
            sf::Vector2i localMouse = sf::Mouse::getPosition(window);
            updateValueFromMouse(static_cast<float>(localMouse.x));
        }
    }

    void adjustValue(float delta) {
        if (readOnly) return;
        setValue(currentValue + delta);
    }

    void draw(sf::RenderWindow& window, const sf::Font& font, bool fontLoaded) {
        // 1. Title and range at the top in parentheses
        if (fontLoaded) {
            sf::Text titleText;
            titleText.setFont(font);
            titleText.setCharacterSize(14);
            titleText.setFillColor(sf::Color::White);

            std::stringstream rangeStream;
            rangeStream << std::fixed << std::setprecision(precision);
            if (!unit.empty()) {
                rangeStream << title << " (" << minValue << " to " << maxValue << " " << unit << ")";
            } else {
                rangeStream << title << " (" << minValue << " to " << maxValue << ")";
            }
            titleText.setString(rangeStream.str());
            titleText.setPosition(x, y - 24.0f);
            window.draw(titleText);
        }

        // 2. Slider track
        sf::RectangleShape track(sf::Vector2f(width, height));
        track.setPosition(x, y);
        track.setFillColor(readOnly ? sf::Color(55, 60, 80) : sf::Color(80, 80, 110));
        window.draw(track);

        // 3. Handle position
        float rangeSpan = (maxValue - minValue);
        float normalized = (rangeSpan != 0.0f) ? ((currentValue - minValue) / rangeSpan) : 0.0f;
        normalized = std::clamp(normalized, 0.0f, 1.0f);
        float handleX = x + (normalized * width);

        sf::CircleShape handle(7.5f);
        handle.setPosition(handleX - 7.5f, y + (height / 2.0f) - 7.5f);
        handle.setFillColor(readOnly ? sf::Color(110, 180, 255) : sf::Color(0, 220, 180));
        window.draw(handle);

        // 4. Real-time value display box next to the slider
        float boxX = x + width + 15.0f;
        float boxY = y - 10.0f;
        float boxW = 95.0f;
        float boxH = 30.0f;

        sf::RectangleShape valBox(sf::Vector2f(boxW, boxH));
        valBox.setPosition(boxX, boxY);
        valBox.setFillColor(sf::Color(25, 25, 40));
        valBox.setOutlineColor(readOnly ? sf::Color(110, 180, 255) : sf::Color(0, 220, 180));
        valBox.setOutlineThickness(1.5f);
        window.draw(valBox);

        if (fontLoaded) {
            sf::Text valText;
            valText.setFont(font);
            valText.setCharacterSize(13);
            valText.setFillColor(readOnly ? sf::Color(150, 210, 255) : sf::Color(0, 255, 200));

            std::stringstream valStream;
            valStream << std::fixed << std::setprecision(precision) << currentValue;
            valText.setString(valStream.str());
            valText.setPosition(boxX + 7.0f, boxY + 7.0f);
            window.draw(valText);
        }
    }

private:
    void updateValueFromMouse(float mouseX) {
        float rangeSpan = (maxValue - minValue);
        if (rangeSpan == 0.0f) return;
        float normalized = (mouseX - x) / width;
        normalized = std::clamp(normalized, 0.0f, 1.0f);
        currentValue = minValue + normalized * rangeSpan;
    }
};

#endif // SLIDER_HPP
