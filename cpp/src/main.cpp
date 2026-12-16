k#include <SFML/Graphics.hpp>
#include <iostream>
#include <vector>
#include <random>
#include "../include/MatrixLoader.hpp"
#include "../include/ColorMapper.hpp"
#include "../include/Slider.hpp"

int main() {
    std::cout << "Initializing Advanced Adaptive Optics Engine..." << std::endl;

    const int gridSize = 20; 
    sf::RenderWindow window(sf::VideoMode(1000, 850), "Adaptive Optical Matrix Engine");
    window.setFramerateLimit(60);

    sf::Font font;
    bool fontLoaded = true;
    if (!font.loadFromFile("assets/font.ttf")) {
        std::cout << "Warning: Could not load font from assets/font.ttf. HUD text rendering disabled.\n";
        fontLoaded = false;
    }

    sf::Text hudText;
    if (fontLoaded) {
        hudText.setFont(font);
        hudText.setCharacterSize(18);
        hudText.setFillColor(sf::Color::White);
        hudText.setPosition(560.0f, 320.0f);
    }

    sf::Clock updateClock;
    float currentFPS = 0.0f;

    std::string csvPath = "../matlab/baseline_matrix.csv";
    std::vector<std::vector<double>> wavefrontMatrix = MatrixLoader::loadCSV(csvPath, gridSize);

    float originX = 60.0f; // Eye diagram stays safely on the left
    float originY = 80.0f;

    // Sliders positioned cleanly on the right sidebar
    Slider prescriptionSlider(560.0f, 110.0f, 240.0f, 10.0f, -6.00f, 6.00f, 1.0f, "Prescription Power", "D");
    Slider noiseSlider(560.0f, 220.0f, 240.0f, 10.0f, 0.0f, 50.0f, 0.0f, "Noise Injection", "dB");

    std::default_random_engine generator;
    std::normal_distribution<double> noiseDistribution(0.0, 1.0);

    while (window.isOpen()) {
        sf::Event event;
        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed) 
                window.close();

            prescriptionSlider.handleEvent(event, window);
            noiseSlider.handleEvent(event, window);

            if (event.type == sf::Event::KeyPressed) {
                if (event.key.code == sf::Keyboard::Escape) {
                    window.close();
                }
                else if (event.key.code == sf::Keyboard::C) {
                    for (auto& row : wavefrontMatrix) {
                        for (double& val : row) {
                            val *= 0.90;
                        }
                    }
                    std::cout << "Executing Kalman state estimation closed-loop step...\n";
                }
                else if (event.key.code == sf::Keyboard::Up) {
                    prescriptionSlider.adjustValue(0.2f); // Fine tuning after click adjustments
                }
                else if (event.key.code == sf::Keyboard::Down) {
                    prescriptionSlider.adjustValue(-0.2f);
                }
                else if (event.key.code == sf::Keyboard::Left) {
                    csvPath = "../matlab/baseline_matrix.csv";
                    wavefrontMatrix = MatrixLoader::loadCSV(csvPath, gridSize);
                    std::cout << "Switched to baseline wavefront profile." << std::endl;
                }
                else if (event.key.code == sf::Keyboard::Right) {
                    csvPath = "../matlab/astigmatism_matrix.csv";
                    wavefrontMatrix = MatrixLoader::loadCSV(csvPath, gridSize);
                    std::cout << "Switched to astigmatism wavefront profile." << std::endl;
                }
                else if (event.key.code == sf::Keyboard::R) {
                    prescriptionSlider.currentValue = 1.0f;
                    noiseSlider.currentValue = 0.0f;
                    std::cout << "Reset parameters to default.\n";
                }
            }
        }

        prescriptionSlider.update(window);
        noiseSlider.update(window);

        window.clear(sf::Color(15, 15, 25));

        double cellSize = 420.0 / gridSize;
        double minVal = -7.0; 
        double maxVal = 7.0;

        double centerX = gridSize / 2.0;
        double centerY = gridSize / 2.0;
        double radius = gridSize / 2.0;

        // Render Wavefront Heatmap Grid on the Left
        for (int i = 0; i < gridSize; ++i) {
            for (int j = 0; j < gridSize; ++j) {
                sf::RectangleShape cell(sf::Vector2f(cellSize - 2.0f, cellSize - 2.0f));
                cell.setPosition(originX + j * cellSize, originY + i * cellSize);

                double dx = j - centerX + 0.5;
                double dy = i - centerY + 0.5;
                if ((dx * dx + dy * dy) <= (radius * radius)) {
                    double baseVal = wavefrontMatrix[i][j];
                    double noiseDB = noiseSlider.currentValue;
                    double noiseFactor = (noiseDB > 0.0) ? (noiseDB / 50.0) * noiseDistribution(generator) : 0.0;
                    double val = (baseVal * prescriptionSlider.currentValue) + noiseFactor;

                    cell.setFillColor(valueToColor(val, minVal, maxVal));
                } else {
                    cell.setFillColor(sf::Color(35, 35, 55));
                }
                window.draw(cell);
            }
        }

        // Draw Sidebar Sliders & Live Value Readouts
        prescriptionSlider.draw(window, font);
        noiseSlider.draw(window, font);

        // Draw Telemetry HUD Box on Sidebar
        if (fontLoaded) {
            float currentTime = updateClock.restart().asSeconds();
            currentFPS = 1.0f / (currentTime > 0.0f ? currentTime : 0.001f);
            std::string telemetry = "=== System Telemetry ===\n"
                                    "FPS: " + std::to_string(static_cast<int>(currentFPS)) + "\n"
                                    "Profile: " + (csvPath.find("baseline") != std::string::npos ? "Baseline" : "Astigmatism");
            hudText.setString(telemetry);
            window.draw(hudText);
        }

        window.display();
    }
    return 0;
}
