#include <SFML/Graphics.hpp>
#include <iostream>
#include <vector>
#include <random>
#include <cmath>
#include <algorithm>
#include <iomanip>
#include <sstream>
#include "../include/MatrixLoader.hpp"
#include "../include/ColorMapper.hpp"
#include "../include/Slider.hpp"

int main() {
    std::cout << "Initializing Advanced Adaptive Optics Engine..." << std::endl;

    const int gridSize = 20;
    sf::RenderWindow window(sf::VideoMode(1060, 880), "Adaptive Optical Matrix Engine");
    window.setFramerateLimit(60);

    sf::Font font;
    bool fontLoaded =
        font.loadFromFile("assets/font.ttf") ||
        font.loadFromFile("../assets/font.ttf") ||
        font.loadFromFile("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf") ||
        font.loadFromFile("/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf");

    if (!fontLoaded) {
        std::cout << "Warning: Could not load any TTF font. HUD text rendering disabled.\n";
    }

    sf::Text hudText;
    if (fontLoaded) {
        hudText.setFont(font);
        hudText.setCharacterSize(16);
        hudText.setFillColor(sf::Color::White);
        hudText.setPosition(560.0f, 620.0f);
    }

    sf::Clock updateClock;
    float currentFPS = 0.0f;

    std::string csvPath = "../matlab/baseline_matrix.csv";
    std::vector<std::vector<double>> wavefrontMatrix = MatrixLoader::loadCSV(csvPath, gridSize);

    // Separate EKF state estimate, per-cell covariance matrix, and visible noise damper
    std::vector<std::vector<double>> estimatedMatrix = wavefrontMatrix;
    std::vector<std::vector<double>> kalmanP(gridSize, std::vector<double>(gridSize, 1.0));
    const double kalmanQ = 0.02;      // Process noise covariance
    double filteredNoiseScale = 1.0;  // Damps live screen noise as C is pressed
    double lastAvgK = 0.0;
    double lastR = 0.001;

    float originX = 60.0f;
    float originY = 80.0f;

    // Interactive control sliders on the right sidebar
    Slider prescriptionSlider(560.0f, 100.0f, 240.0f, 10.0f, -6.00f, 6.00f, 1.0f, "Prescription Power", "D", false, 2);
    Slider noiseSlider(560.0f, 195.0f, 240.0f, 10.0f, 0.0f, 50.0f, 0.0f, "Noise Injection", "dB", false, 2);
    float lastNoiseDB = noiseSlider.currentValue;

    // Live EKF telemetry sliders & value boxes
    Slider kSlider(560.0f, 295.0f, 240.0f, 10.0f, -1.00f, 1.00f, static_cast<float>(lastAvgK), "Kalman Gain (avg K)", "", true, 4);
    Slider rSlider(560.0f, 385.0f, 240.0f, 10.0f, 0.00f, 2.00f, static_cast<float>(lastR), "Measurement Noise (R)", "", true, 4);
    Slider noiseScaleSlider(560.0f, 475.0f, 240.0f, 10.0f, 0.00f, 1.00f, static_cast<float>(filteredNoiseScale), "Noise Scale", "", true, 4);

    // Live opposing correction bar (magnitude needed to counteract the scaled wavefront estimate)
    Slider lcCorrectionSlider(560.0f, 565.0f, 240.0f, 10.0f, 0.00f, 12.00f, 0.0f, "Opposing LC Correction (avg)", "", true, 3);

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
                    double noiseDB = static_cast<double>(noiseSlider.currentValue);
                    double noiseStdDev = (noiseDB > 0.0) ? (noiseDB / 50.0) : 0.0;
                    double kalmanR = std::max(0.001, noiseStdDev * noiseStdDev);
                    double totalGain = 0.0;

                    for (int i = 0; i < gridSize; ++i) {
                        for (int j = 0; j < gridSize; ++j) {
                            // 1. Predict covariance
                            double pPred = kalmanP[i][j] + kalmanQ;

                            // 2. Nonlinear sensor measurement z = sin(x_true) + noise
                            double scaledTrue = wavefrontMatrix[i][j] * static_cast<double>(prescriptionSlider.currentValue);
                            double z = std::sin(scaledTrue) + noiseStdDev * noiseDistribution(generator);

                            // 3. Nonlinear measurement prediction h(x_hat) and Jacobian H = dh/dx
                            double xHat = estimatedMatrix[i][j];
                            double hPred = std::sin(xHat);
                            double H = std::cos(xHat);

                            // 4. Per-cell Extended Kalman Gain
                            double S = (H * pPred * H) + kalmanR;
                            double K = (pPred * H) / S;

                            // 5. Update state estimate and covariance
                            estimatedMatrix[i][j] = xHat + K * (z - hPred);
                            kalmanP[i][j] = (1.0 - K * H) * pPred;
                            totalGain += K;
                        }
                    }

                    // Visibly calm live rendered noise on screen
                    filteredNoiseScale *= 0.65;
                    double avgK = totalGain / (gridSize * gridSize);

                    lastAvgK = avgK;
                    lastR = kalmanR;
                    kSlider.setValue(static_cast<float>(avgK));
                    rSlider.setValue(static_cast<float>(kalmanR));
                    noiseScaleSlider.setValue(static_cast<float>(filteredNoiseScale));

                    std::cout << "EKF step applied (avg K=" << avgK << ", R=" << kalmanR
                              << ", noiseScale=" << filteredNoiseScale << ").\n";
                }
                else if (event.key.code == sf::Keyboard::Up) {
                    prescriptionSlider.adjustValue(0.2f);
                }
                else if (event.key.code == sf::Keyboard::Down) {
                    prescriptionSlider.adjustValue(-0.2f);
                }
                else if (event.key.code == sf::Keyboard::Left) {
                    csvPath = "../matlab/baseline_matrix.csv";
                    wavefrontMatrix = MatrixLoader::loadCSV(csvPath, gridSize);
                    estimatedMatrix = wavefrontMatrix;
                    kalmanP.assign(gridSize, std::vector<double>(gridSize, 1.0));
                    filteredNoiseScale = 1.0;
                    noiseScaleSlider.setValue(static_cast<float>(filteredNoiseScale));
                    std::cout << "Switched to baseline wavefront profile." << std::endl;
                }
                else if (event.key.code == sf::Keyboard::Right) {
                    csvPath = "../matlab/astigmatism_matrix.csv";
                    wavefrontMatrix = MatrixLoader::loadCSV(csvPath, gridSize);
                    estimatedMatrix = wavefrontMatrix;
                    kalmanP.assign(gridSize, std::vector<double>(gridSize, 1.0));
                    filteredNoiseScale = 1.0;
                    noiseScaleSlider.setValue(static_cast<float>(filteredNoiseScale));
                    std::cout << "Switched to astigmatism wavefront profile." << std::endl;
                }
                else if (event.key.code == sf::Keyboard::R) {
                    prescriptionSlider.setValue(1.0f);
                    noiseSlider.setValue(0.0f);
                    lastNoiseDB = noiseSlider.currentValue;
                    estimatedMatrix = wavefrontMatrix;
                    kalmanP.assign(gridSize, std::vector<double>(gridSize, 1.0));
                    filteredNoiseScale = 1.0;
                    lastAvgK = 0.0;
                    lastR = 0.001;
                    kSlider.setValue(static_cast<float>(lastAvgK));
                    rSlider.setValue(static_cast<float>(lastR));
                    noiseScaleSlider.setValue(static_cast<float>(filteredNoiseScale));
                    std::cout << "Reset parameters and EKF state to default.\n";
                }
            }
        }

        prescriptionSlider.update(window);
        noiseSlider.update(window);

        if (std::abs(noiseSlider.currentValue - lastNoiseDB) > 0.01f) {
            filteredNoiseScale = 1.0;
            noiseScaleSlider.setValue(static_cast<float>(filteredNoiseScale));
            lastNoiseDB = noiseSlider.currentValue;
        }

        window.clear(sf::Color(15, 15, 25));

        double cellSize = 420.0 / gridSize;
        double minVal = -7.0;
        double maxVal = 7.0;

        double centerX = gridSize / 2.0;
        double centerY = gridSize / 2.0;
        double radius = gridSize / 2.0;

        double correctionSum = 0.0;
        double residualSum = 0.0;
        int pupilCellCount = 0;

        for (int i = 0; i < gridSize; ++i) {
            for (int j = 0; j < gridSize; ++j) {
                sf::RectangleShape cell(sf::Vector2f(cellSize - 2.0f, cellSize - 2.0f));
                cell.setPosition(originX + j * cellSize, originY + i * cellSize);

                double dx = j - centerX + 0.5;
                double dy = i - centerY + 0.5;
                if ((dx * dx + dy * dy) <= (radius * radius)) {
                    double noiseDB = static_cast<double>(noiseSlider.currentValue);
                    double noiseFactor = (noiseDB > 0.0)
                        ? (noiseDB / 50.0) * noiseDistribution(generator) * filteredNoiseScale
                        : 0.0;

                    double prescription = static_cast<double>(prescriptionSlider.currentValue);
                    double actualWavefront = wavefrontMatrix[i][j] * prescription + noiseFactor;
                    double estimatedWavefront = estimatedMatrix[i][j] * prescription;
                    double opposingCorrection = -estimatedWavefront;
                    double residualAfterCorrection = actualWavefront + opposingCorrection;

                    correctionSum += std::abs(opposingCorrection);
                    residualSum += std::abs(residualAfterCorrection);
                    pupilCellCount++;

                    double val = estimatedWavefront + noiseFactor;
                    cell.setFillColor(valueToColor(val, minVal, maxVal));
                } else {
                    cell.setFillColor(sf::Color(35, 35, 55));
                }
                window.draw(cell);
            }
        }

        double avgCorrection = (pupilCellCount > 0) ? (correctionSum / pupilCellCount) : 0.0;
        double avgResidual = (pupilCellCount > 0) ? (residualSum / pupilCellCount) : 0.0;
        lcCorrectionSlider.setValue(static_cast<float>(avgCorrection));

        prescriptionSlider.draw(window, font, fontLoaded);
        noiseSlider.draw(window, font, fontLoaded);
        kSlider.draw(window, font, fontLoaded);
        rSlider.draw(window, font, fontLoaded);
        noiseScaleSlider.draw(window, font, fontLoaded);
        lcCorrectionSlider.draw(window, font, fontLoaded);

        if (fontLoaded) {
            float currentTime = updateClock.restart().asSeconds();
            currentFPS = 1.0f / (currentTime > 0.0f ? currentTime : 0.001f);

            std::ostringstream oss;
            oss << std::fixed << std::setprecision(3);
            oss << "=== System & Compensation ===\n"
                << "FPS: " << static_cast<int>(currentFPS) << "\n"
                << "Profile: " << (csvPath.find("baseline") != std::string::npos ? "Baseline" : "Astigmatism") << "\n"
                << "Avg LC Correction: " << avgCorrection << "\n"
                << "Post-Correction Residual: " << avgResidual;

            hudText.setString(oss.str());
            window.draw(hudText);
        }

        window.display();
    }
    return 0;
}
