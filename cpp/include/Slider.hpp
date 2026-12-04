#ifndef SLIDER_HPP
#define SLIDER_HPP

#include <SFML/Graphics.hpp>
#include <string>

class Slider {
public:
    float x, y, width, height;
    float minValue, maxValue;
    float currentValue;
    std::string label;
    bool isDragging;

    Slider(float startX, float startY, float w, float h, float minV, float maxV, float initV, std::string lbl) : x(startX), y(startY), width(w), height(h), minValue(minV), maxValue(maxV), currentValue(initV), label(lbl), isDragging(false) {}

    void handleEvent(const sf::Event& event, const sf::RenderWindow& window) {
        if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left) {
            sf::Vector2i localMouse = sf::Mouse::getPosition(window);
            float mouseX = static_cast<float>(localMouse.x);
            float mouseY = static_cast<float>(localMouse.y);

            if (mouseX >= x - 10.0f && mouseX <= x + width + 10.0f && mouseY >= y - 15.0f && mouseY <= y + height + 25.0f) {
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
        sf::RectangleShape track(sf::Vector2f(width, height));
        track.setPosition(x, y);
        track.setFillColor(sf::Color(80, 80, 110));
        window.draw(track);

        //Click-to-Jump tracking
        float normalized = (currentValue - minValue) / (maxValue - minValue);
        float handleX = x + (normalized * width);

        sf::CircleShape handle(8.0f);
        handle.setPosition(handleX - 8.0f, y + (height / 2.0f) - 8.0f);
        handle.setFillColor(sf::Color(0, 220, 180));
        window.draw(handle);

        //Draws label and telemetry value
        if (font.getInfo().family != "") {
            sf::Text text;
            text.setFont(font);
            text.setCharacterSize(16);
            text.setFillColor(sf::Color::White);
            text.setString(label + ": " + std::to_string(currentValue).substr(0, 5));
            text.setPosition(x, y - 22.0f);
            window.draw(text);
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
