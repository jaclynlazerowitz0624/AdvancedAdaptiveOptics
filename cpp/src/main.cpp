#include <SFML/Graphics.hpp>
#include <iostream>
#include <vector>
#include <random>
#include <cmath>
#include <algorithm>
#include <iomanip>
#include <sstream>
#include <cstdio>
#include "../include/MatrixLoader.hpp"
#include "../include/ColorMapper.hpp"
#include "../include/Slider.hpp"

int main() {
    printf("Starting pupil wavefront simulator...\n");

    const int sz = 20;
    sf::RenderWindow win(sf::VideoMode(1060, 880), "Adaptive Optical Matrix Engine");
    win.setFramerateLimit(60);

    sf::Font fnt;
    bool fontOk = fnt.loadFromFile("assets/font.ttf") || fnt.loadFromFile("../assets/font.ttf") ||
                  fnt.loadFromFile("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf") ||
                  fnt.loadFromFile("/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf");

    if (!fontOk) {
        std::cout << "No font loaded, skipping HUD text.\n";
    }

    sf::Text hud;
    if (fontOk) {
        hud.setFont(fnt);
        hud.setCharacterSize(16);
        hud.setFillColor(sf::Color::White);
        hud.setPosition(560.0f, 620.0f);
    }

    sf::Clock clk;
    float fps = 0.0f;

    std::string csv_path = "../matlab/baseline_matrix.csv";
    std::vector<std::vector<double>> wf_raw = MatrixLoader::loadCSV(csv_path, sz);

    // Keep a fallback grid so running from another folder doesn't break the window
    if ((int)wf_raw.size() != sz) {
        wf_raw.assign(sz, std::vector<double>(sz, 0.0));
        printf("CSV size mismatch, using zeros for now.\n");
    }

    std::vector<std::vector<double>> wf_est = wf_raw;
    std::vector<std::vector<double>> p_mat(sz, std::vector<double>(sz, 1.0));
    const double q_val = 0.02;
    double noise_mult = 1.0;
    double prev_k = 0.0;
    double prev_r = 0.001;

    float gx = 60.0f;
    float gy = 80.0f;

    Slider rxSlider(560.0f, 100.0f, 240.0f, 10.0f, -6.00f, 6.00f, 1.0f, "Prescription Power", "D", false, 2);
    Slider noiseSlider(560.0f, 195.0f, 240.0f, 10.0f, 0.0f, 50.0f, 0.0f, "Noise Injection", "dB", false, 2);
    float last_db = noiseSlider.currentValue;

    Slider kSlider(560.0f, 295.0f, 240.0f, 10.0f, -1.00f, 1.00f, (float)prev_k, "Kalman Gain (avg K)", "", true, 4);
    Slider rSlider(560.0f, 385.0f, 240.0f, 10.0f, 0.00f, 2.00f, (float)prev_r, "Measurement Noise (R)", "", true, 4);
    Slider scaleSlider(560.0f, 475.0f, 240.0f, 10.0f, 0.00f, 1.00f, (float)noise_mult, "Noise Scale", "", true, 4);
    Slider lcSlider(560.0f, 565.0f, 240.0f, 10.0f, 0.00f, 12.00f, 0.0f, "Opposing LC Correction (avg)", "", true, 3);

    std::default_random_engine rng;
    std::normal_distribution<double> norm_d(0.0, 1.0);

    while (win.isOpen()) {
        sf::Event ev;
        while (win.pollEvent(ev)) {
            if (ev.type == sf::Event::Closed) win.close();

            rxSlider.handleEvent(ev, win);
            noiseSlider.handleEvent(ev, win);

            if (ev.type == sf::Event::KeyPressed) {
                if (ev.key.code == sf::Keyboard::Escape) {
                    win.close();
                }
                else if (ev.key.code == sf::Keyboard::C) {
                    double db = (double)noiseSlider.currentValue;
                    double sig = (db > 0.0) ? (db / 50.0) : 0.0;
                    double r_now = std::max(0.001, sig * sig);
                    double k_acc = 0.0;

                    for (int i = 0; i < sz; ++i) {
                        for (int j = 0; j < sz; ++j) {
                            double p_pred = p_mat[i][j] + q_val;
                            double z_true = wf_raw[i][j] * (double)rxSlider.currentValue;
                            double z_obs = std::sin(z_true) + sig * norm_d(rng);

                            double x_now = wf_est[i][j];
                            double h_hat = std::sin(x_now);
                            double jac = std::cos(x_now);

                            double gain = (p_pred * jac) / ((jac * p_pred * jac) + r_now);
                            wf_est[i][j] = x_now + gain * (z_obs - h_hat);
                            p_mat[i][j] = (1.0 - gain * jac) * p_pred;
                            k_acc += gain;
                        }
                    }

                    // Tone down flicker each press so you can see the estimate settle
                    noise_mult *= 0.65;
                    double avg_k = k_acc / (sz * sz);

                    prev_k = avg_k;
                    prev_r = r_now;
                    kSlider.setValue((float)avg_k);
                    rSlider.setValue((float)r_now);
                    scaleSlider.setValue((float)noise_mult);

                    printf("Step C -> avg K: %.4f, R: %.4f, scale: %.4f\n", avg_k, r_now, noise_mult);
                }
                else if (ev.key.code == sf::Keyboard::Up) rxSlider.adjustValue(0.2f);
                else if (ev.key.code == sf::Keyboard::Down) rxSlider.adjustValue(-0.2f);
                else if (ev.key.code == sf::Keyboard::Left || ev.key.code == sf::Keyboard::Right) {
                    if (ev.key.code == sf::Keyboard::Left) {
                        csv_path = "../matlab/baseline_matrix.csv";
                    } else {
                        csv_path = "../matlab/astigmatism_matrix.csv";
                    }
                    wf_raw = MatrixLoader::loadCSV(csv_path, sz);
                    if ((int)wf_raw.size() != sz) wf_raw.assign(sz, std::vector<double>(sz, 0.0));
                    wf_est = wf_raw;
                    p_mat.assign(sz, std::vector<double>(sz, 1.0));
                    noise_mult = 1.0;
                    scaleSlider.setValue((float)noise_mult);
                    std::cout << "Loaded profile: " << csv_path << "\n";
                }
                else if (ev.key.code == sf::Keyboard::R) {
                    rxSlider.setValue(1.0f);
                    noiseSlider.setValue(0.0f);
                    last_db = noiseSlider.currentValue;
                    wf_est = wf_raw;
                    p_mat.assign(sz, std::vector<double>(sz, 1.0));
                    noise_mult = 1.0;
                    prev_k = 0.0;
                    prev_r = 0.001;
                    kSlider.setValue((float)prev_k);
                    rSlider.setValue((float)prev_r);
                    scaleSlider.setValue((float)noise_mult);
                    printf("Reset state and sliders.\n");
                }
            }
        }

        rxSlider.update(win);
        noiseSlider.update(win);

        if (std::abs(noiseSlider.currentValue - last_db) > 0.01f) {
            noise_mult = 1.0;
            scaleSlider.setValue((float)noise_mult);
            last_db = noiseSlider.currentValue;
        }

        win.clear(sf::Color(15, 15, 25));

        double px = 420.0 / sz;
        double vmin = -7.0, vmax = 7.0;
        double mid = sz / 2.0, rad = sz / 2.0;

        double corr_sum = 0.0, res_sum = 0.0;
        int n_inside = 0;

        for (int i = 0; i < sz; ++i) {
            for (int j = 0; j < sz; ++j) {
                sf::RectangleShape cell(sf::Vector2f((float)(px - 2.0), (float)(px - 2.0)));
                cell.setPosition((float)(gx + j * px), (float)(gy + i * px));

                double dx = j - mid + 0.5;
                double dy = i - mid + 0.5;
                if ((dx * dx + dy * dy) <= (rad * rad)) {
                    double db = (double)noiseSlider.currentValue;
                    double n_jit = (db > 0.0) ? (db / 50.0) * norm_d(rng) * noise_mult : 0.0;

                    double rx_now = (double)rxSlider.currentValue;
                    double actual_w = wf_raw[i][j] * rx_now + n_jit;
                    double est_w = wf_est[i][j] * rx_now;
                    double opp_corr = -est_w;
                    double rem_err = actual_w + opp_corr;

                    corr_sum += std::abs(opp_corr);
                    res_sum += std::abs(rem_err);
                    n_inside++;

                    cell.setFillColor(valueToColor(est_w + n_jit, vmin, vmax));
                } else {
                    cell.setFillColor(sf::Color(35, 35, 55));
                }
                win.draw(cell);
            }
        }

        double avg_corr = (n_inside > 0) ? (corr_sum / n_inside) : 0.0;
        double avg_res = (n_inside > 0) ? (res_sum / n_inside) : 0.0;
        lcSlider.setValue((float)avg_corr);

        rxSlider.draw(win, fnt, fontOk);
        noiseSlider.draw(win, fnt, fontOk);
        kSlider.draw(win, fnt, fontOk);
        rSlider.draw(win, fnt, fontOk);
        scaleSlider.draw(win, fnt, fontOk);
        lcSlider.draw(win, fnt, fontOk);

        if (fontOk) {
            float dt = clk.restart().asSeconds();
            fps = 1.0f / (dt > 0.0f ? dt : 0.001f);

            std::ostringstream oss;
            oss << std::fixed << std::setprecision(3);
            oss << "=== System & Compensation ===\n"
                << "FPS: " << (int)fps << "\n"
                << "Profile: " << (csv_path.find("baseline") != std::string::npos ? "Baseline" : "Astigmatism") << "\n"
                << "Avg LC Correction: " << avg_corr << "\n"
                << "Post-Correction Residual: " << avg_res;

            hud.setString(oss.str());
            win.draw(hud);
        }

        win.display();
    }
    return 0;
}
