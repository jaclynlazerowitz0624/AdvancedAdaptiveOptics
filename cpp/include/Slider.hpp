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
    float minVal, maxVal;
    float val;
    std::string label;
    std::string unitStr;
    bool dragging;
    bool locked;
    int dec;

    Slider(float sx, float sy, float w, float h, float lo, float hi, float initVal,
           std::string lbl, std::string u = "", bool isReadOnly = false, int decimals = 2)
        : x(sx), y(sy), width(w), height(h), minVal(lo), maxVal(hi),
          val(initVal), label(lbl), unitStr(u), dragging(false), locked(isReadOnly), dec(decimals) {}

    // Keep public member names compatible with main.cpp
    float& currentValue = val;
    bool& isDragging = dragging;
    bool& readOnly = locked;

    void setValue(float v) {
        val = std::clamp(v, minVal, maxVal);
    }

    void handleEvent(const sf::Event& ev, const sf::RenderWindow& win) {
        if (locked) return;

        if (ev.type == sf::Event::MouseButtonPressed && ev.mouseButton.button == sf::Mouse::Left) {
            sf::Vector2i mp = sf::Mouse::getPosition(win);
            float mx = (float)mp.x;
            float my = (float)mp.y;

            // Generous hit box so clicking near the knob still feels responsive
            if (mx >= x - 10.0f && mx <= x + width + 10.0f && my >= y - 30.0f && my <= y + height + 30.0f) {
                dragging = true;
                moveFromMouse(mx);
            }
        }
        else if (ev.type == sf::Event::MouseButtonReleased && ev.mouseButton.button == sf::Mouse::Left) {
            dragging = false;
        }
    }

    void update(const sf::RenderWindow& win) {
        if (!locked && dragging) {
            sf::Vector2i mp = sf::Mouse::getPosition(win);
            moveFromMouse((float)mp.x);
        }
    }

    void adjustValue(float step) {
        if (!locked) setValue(val + step);
    }

    void draw(sf::RenderWindow& win, const sf::Font& fnt, bool hasFont) {
        if (hasFont) {
            sf::Text lblText;
            lblText.setFont(fnt);
            lblText.setCharacterSize(14);
            lblText.setFillColor(sf::Color::White);

            std::stringstream topStr;
            topStr << std::fixed << std::setprecision(dec);
            if (!unitStr.empty()) {
                topStr << label << " (" << minVal << " to " << maxVal << " " << unitStr << ")";
            } else {
                topStr << label << " (" << minVal << " to " << maxVal << ")";
            }
            lblText.setString(topStr.str());
            lblText.setPosition(x, y - 24.0f);
            win.draw(lblText);
        }

        sf::RectangleShape bar(sf::Vector2f(width, height));
        bar.setPosition(x, y);
        bar.setFillColor(locked ? sf::Color(55, 60, 80) : sf::Color(80, 80, 110));
        win.draw(bar);

        float span = maxVal - minVal;
        float frac = (span != 0.0f) ? ((val - minVal) / span) : 0.0f;
        frac = std::clamp(frac, 0.0f, 1.0f);
        float kx = x + frac * width;

        sf::CircleShape knob(7.5f);
        knob.setPosition(kx - 7.5f, y + height / 2.0f - 7.5f);
        knob.setFillColor(locked ? sf::Color(110, 180, 255) : sf::Color(0, 220, 180));
        win.draw(knob);

        float bx = x + width + 15.0f;
        float by = y - 10.0f;
        float bw = 95.0f;
        float bh = 30.0f;

        sf::RectangleShape numBox(sf::Vector2f(bw, bh));
        numBox.setPosition(bx, by);
        numBox.setFillColor(sf::Color(25, 25, 40));
        numBox.setOutlineColor(locked ? sf::Color(110, 180, 255) : sf::Color(0, 220, 180));
        numBox.setOutlineThickness(1.5f);
        win.draw(numBox);

        if (hasFont) {
            sf::Text numText;
            numText.setFont(fnt);
            numText.setCharacterSize(13);
            numText.setFillColor(locked ? sf::Color(150, 210, 255) : sf::Color(0, 255, 200));

            std::stringstream numStr;
            numStr << std::fixed << std::setprecision(dec) << val;
            numText.setString(numStr.str());
            numText.setPosition(bx + 7.0f, by + 7.0f);
            win.draw(numText);
        }
    }

private:
    void moveFromMouse(float mx) {
        float span = maxVal - minVal;
        if (span == 0.0f) return;
        float frac = std::clamp((mx - x) / width, 0.0f, 1.0f);
        val = minVal + frac * span;
    }
};

#endif // SLIDER_HPP
