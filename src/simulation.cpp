#include "simulation.hpp"
#include <cmath>
#include <cstdint>
#include <iostream>
#include <execution>
#include <thread>
#include <numeric>
#include <algorithm>
#include <utility>

namespace engine
{
    Simulation::Simulation()
    {
        end = std::chrono::high_resolution_clock::now();
        srand(time(NULL));
        liczbaWatkow = std::thread::hardware_concurrency();
        
        kawalki = std::max<uint16_t>(1, liczbaWatkow);
        numeryKawalkow.resize(kawalki);
        std::iota(numeryKawalkow.begin(), numeryKawalkow.end(), 0);
        pary.resize(kawalki);
    }

    void Simulation::Update()
    {
        CalcDeltaTime();
        czasPoruszaniaKulek = 0;
        czasSortowaniaKulek = 0;
        czasWyszukiwaniaKolizjiKulek = 0;
        czasRozwiazywaniaKolizjiKulek = 0;
        if (!symulacjaAktywna) return;

        const uint16_t size = static_cast<uint16_t>(balls.size());
        if (size == 0) return;

        auto startPoruszaniaKulek = std::chrono::high_resolution_clock::now();

        // poruszanie kulek wielowątkowo
        std::for_each(std::execution::par_unseq, balls.begin(), balls.end(),
        [&](Ball& b)
        {
            b.vy += 0.5f * g * dt;
            b.px += b.vx * dt;
            b.py += b.vy * dt;
            b.vy += 0.5f * g * dt;
            if (b.px - b.radius < minX)
            {
                b.px = minX + b.radius;
                b.vx = -b.vx;
            }
            else if (b.px + b.radius > maxX)
            {
                b.px = maxX - b.radius;
                b.vx = -b.vx;
            }
            if (b.py - b.radius < minY)
            {
                b.py = minY + b.radius;
                b.vy = -b.vy;
            }
            else if (b.py + b.radius > maxY)
            {
                b.py = maxY - b.radius;
                b.vy = -b.vy;
            }
        }
        );

        // poruszanie kulek jednowątkowo
        /*for (Ball& ball : balls)
        {
            ball.vy += 0.5f * g * dt;
            ball.px += ball.vx * dt;
            ball.py += ball.vy * dt;
            ball.vy += 0.5f * g * dt;
            if (ball.px - ball.radius < minX)
            {
                ball.px = minX + ball.radius;
                ball.vx = -ball.vx;
            }
            else if (ball.px + ball.radius > maxX)
            {
                ball.px = maxX - ball.radius;
                ball.vx = -ball.vx;
            }
            if (ball.py - ball.radius < minY)
            {
                ball.py = minY + ball.radius;
                ball.vy = -ball.vy;
            }
            else if (ball.py + ball.radius > maxY)
            {
                ball.py = maxY - ball.radius;
                ball.vy = -ball.vy;
            }
        }*/

        auto koniecPoruszaniaKulek = std::chrono::high_resolution_clock::now();
        auto dtPoruszaniaKulek = std::chrono::duration_cast<std::chrono::microseconds>(koniecPoruszaniaKulek - startPoruszaniaKulek);
        czasPoruszaniaKulek = dtPoruszaniaKulek.count();

        for (uint8_t k = 0; k < krokiFizyki; k++)
        {
            auto startSortowaniaKulek = std::chrono::high_resolution_clock::now();

            // sortowanie wielowątkowe
            std::sort(std::execution::par_unseq, balls.begin(), balls.end(),
            [](const Ball& a, const Ball& b)
            {
                return a.px - a.radius < b.px - b.radius;
            });

            // sorotwanie jednowątkowe
            /*std::sort(balls.begin(), balls.end(),
            [](const Ball& a, const Ball& b) {
                return a.px - a.radius < b.px - b.radius;
            });*/

            auto koniecSortowaniaKulek = std::chrono::high_resolution_clock::now();
            auto dtSortowaniaKulek = std::chrono::duration_cast<std::chrono::microseconds>(koniecSortowaniaKulek - startSortowaniaKulek);
            czasSortowaniaKulek += dtSortowaniaKulek.count();

            
            auto startWyszukiwaniaKolizjiKulek = std::chrono::high_resolution_clock::now();

            // wielowątkowe wyszukiwanie kolizji
            std::for_each(std::execution::par, numeryKawalkow.begin(), numeryKawalkow.end(), [&](size_t c)
            {
                std::vector<Para>& wynik = pary[c];
                wynik.clear();
                for (size_t i = c; i + 1 < size; i += kawalki) // co n-ta kulka
                {
                    const Ball& a = balls[i];
                    for (size_t j = i + 1; j < size && a.px + a.radius > balls[j].px - balls[j].radius; j++)
                    {
                        float dx = a.px - balls[j].px;
                        float dy = a.py - balls[j].py;
                        float sumR = a.radius + balls[j].radius;
                        if (dx * dx + dy * dy < sumR * sumR)
                            wynik.emplace_back(static_cast<uint16_t>(i), static_cast<uint16_t>(j));
                    }
                }
            });
            auto koniecWyszukiwaniaKolizjiKulek = std::chrono::high_resolution_clock::now();
            auto dtWyszukiwaniaKolizjiKulek = std::chrono::duration_cast<std::chrono::microseconds>(koniecWyszukiwaniaKolizjiKulek - startWyszukiwaniaKolizjiKulek);
            czasWyszukiwaniaKolizjiKulek += dtWyszukiwaniaKolizjiKulek.count();

            auto startRozwiazywaniaKolizjiKulek = std::chrono::high_resolution_clock::now();
            // rozwiązywanie kolizji na jednym wątku
            for (const auto& lista : pary)
                for (const auto& [i, j] : lista)
                    Collision(balls[i], balls[j]);
            auto koniecRozwiazywaniaKolizjiKulek = std::chrono::high_resolution_clock::now();
            auto dtRozwiazywaniaKolizjiKulek = std::chrono::duration_cast<std::chrono::microseconds>(koniecRozwiazywaniaKolizjiKulek - startRozwiazywaniaKolizjiKulek);
            czasRozwiazywaniaKolizjiKulek += dtRozwiazywaniaKolizjiKulek.count();

            // sprawdzanie kolizji według posortowanej listy
            /*for (uint16_t i = 0; i < size - 1; i++)
            {
                for (uint16_t j = i+1; balls[i].px + balls[i].radius > balls[j].px - balls[j].radius and j < size; j++)
                {
                    Simulation::Collision(balls[i], balls[j]);
                }
            }*/

            // proste sprawdzanie kolizji bez żadnych optymalizacji wersja z iteratorem albo nie
            /*for (auto it = balls.begin(); it != std::prev(balls.end()); it++)
            {
                for (auto it2 = std::next(it); it2 != balls.end(); it2++)
                {
                    Simulation::Collision(*it, *it2);
                }
            }*/
            /*for (uint16_t i = 0; i < size - 1; i++)
            {
                for (uint16_t j = i+1; j < size; j++)
                {
                    Simulation::Collision(balls[i], balls[j]);
                }
            }*/
        }
    }

    void Simulation::Collision(Ball& ball1, Ball& ball2)
    {
        float dx = ball1.px - ball2.px;
        float dy = ball1.py - ball2.py;
        float odleglosc = dx * dx + dy * dy;
        float sumR = ball1.radius + ball2.radius;
        if (odleglosc >= sumR * sumR) return;
        if (odleglosc == 0) return;
        odleglosc = std::sqrtf(odleglosc);

        float normalnyX = dx / odleglosc;
        float normalnyY = dy / odleglosc;
        float prostopadlyX = -normalnyY;
        float prostopadlyY = normalnyX;

        float predkoscWKolizje = ball1.vx * normalnyX + ball1.vy * normalnyY;
        float predkoscProstopadlaDoKolizji = ball1.vx * prostopadlyX + ball1.vy * prostopadlyY;
        float predkoscWKolizje2Kula = ball2.vx * normalnyX + ball2.vy * normalnyY;
        float predkoscProstopadlaDoKolizji2Kula = ball2.vx * prostopadlyX + ball2.vy * prostopadlyY;
        float sumaMas = ball1.m + ball2.m;

        if (predkoscWKolizje - predkoscWKolizje2Kula < 0)
        {
            float predkoscWKolizjePo = (predkoscWKolizje * (ball1.m - ball2.m) + 2 * ball2.m * predkoscWKolizje2Kula) / sumaMas;
            float predkoscWKolizjePo2Kula = (predkoscWKolizje2Kula * (ball2.m - ball1.m) + 2 * ball1.m * predkoscWKolizje) / sumaMas;

            ball1.vx = predkoscWKolizjePo * normalnyX + predkoscProstopadlaDoKolizji * prostopadlyX;
            ball1.vy = predkoscWKolizjePo * normalnyY + predkoscProstopadlaDoKolizji * prostopadlyY;
            ball2.vx = predkoscWKolizjePo2Kula * normalnyX + predkoscProstopadlaDoKolizji2Kula * prostopadlyX;
            ball2.vy = predkoscWKolizjePo2Kula * normalnyY + predkoscProstopadlaDoKolizji2Kula * prostopadlyY;
        }

        float nachodzenie = sumR - odleglosc;
        ball1.px += normalnyX * nachodzenie * ball2.m / sumaMas;
        ball1.py += normalnyY * nachodzenie * ball2.m / sumaMas;
        ball2.px -= normalnyX * nachodzenie * ball1.m / sumaMas;
        ball2.py -= normalnyY * nachodzenie * ball1.m / sumaMas;
    }

    void Simulation::AddGas(uint16_t amount, float radius, float m, float left, float right, float up, float down, uint8_t r, uint8_t g, uint8_t b)
    {
        for (uint16_t i = 0; i < amount; i++)
        {
            float px = rand()%10001 / 10000.0f * (right - left) + left;
            float py = rand()%10001 / 10000.0f * (down - up) + up;
            AddBall(radius, m, px, py, 0.0f, 0.0f, r, g, b);
        }
    }

    void Simulation::AddGas(uint16_t amount, float radius, float m, uint8_t r, uint8_t g, uint8_t b)
    {
        for (uint16_t i = 0; i < amount; i++)
        {
            float px = rand()%10001 / 10000.0f * (maxX - minX) + minX;
            float py = rand()%10001 / 10000.0f * (maxY - minY) + minY;
            AddBall(radius, m, px, py, 0.0f, 0.0f, r, g, b);
        }
    }

    void Simulation::AddBall(float radius, float m, float px, float py, float vx, float vy, uint8_t r, uint8_t g, uint8_t b)
    {
        if (static_cast<uint16_t>(balls.size()) < 65535)
        {
            balls.push_back(Ball{radius, m, px, py, vx, vy, nextId, r, g, b});
            nextId++;
        }
    }

    void Simulation::ClearAll()
    {
        balls.clear();
        nextId = 0;
    }

    void Simulation::CalcDeltaTime()
    {
        start = end;
        end = std::chrono::high_resolution_clock::now();
        auto elapsedTime = std::chrono::duration_cast<std::chrono::microseconds>(end - start);
        dt = std::min(elapsedTime.count() * 0.000001f, 0.0625f) * timeScale;
    }
}
