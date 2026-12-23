#pragma once
#include "window.hpp"
#include "pipeline.hpp"
#include "swap_chain.hpp"
#include "device.hpp"
#include "model.hpp"

#include <cstdint>
#include <memory>
#include <sys/types.h>
#include <vector>
#include <chrono>

#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_vulkan.h"

namespace engine
{
    class App
    {
        public:
        static constexpr int WIDTH = 1536;
        static constexpr int HEIGHT = 1024;
        App();
        ~App();
        App(const App&) = delete;
        App &operator=(const App&) = delete;

        void Run();

        private:
        uint32_t czasRenderowaniaKlatki = 0;
        const uint32_t dlugoscBenchmarka = 120;
        bool benchmark = false;
        bool pokazywanieWynikowBenchmarka = false;
        u_int32_t liczbaKlatek = 0;
        std::chrono::high_resolution_clock::time_point startBenchmarka;
        std::chrono::high_resolution_clock::time_point koniecBenchmarka;
        uint32_t wynikBenchmarka;
        void LoadModels();
        void CreatePipelineLayout();
        void CreatePipeline();
        void CreateCommandBuffers();
        void FreeCommandBuffers();
        void DrawFrame();
        void RecreateSwapChain();
        void RecordCommandBuffer(int imageIndex);
        void UpdateInstanceBuffer(int imageIndex);

        struct Teksty;
        void BuildUi();
        void HandleMouseInput(float winH);
        void HandleFontScaleKeys();
        void DrawControlPanel(float winW, float winH);
        void DrawStats(const Teksty& t);
        void DrawSettings(const Teksty& t);
        void DrawAddBallSection(const Teksty& t);
        void DrawAddGasSection(const Teksty& t);
        void DrawActions(const Teksty& t);
        void DrawSelectedBallSection(const Teksty& t);

        void InitImGui();
        void ShutdownImGui();

        Window window{WIDTH, HEIGHT, "Gra"};
        Device device{window};
        std::unique_ptr<SwapChain> swapChain;
        std::unique_ptr<Pipeline> pipeline;
        VkPipelineLayout pipelineLayout;
        std::vector<VkCommandBuffer> commandBuffers;
        std::unique_ptr<Model> modelCircle;

        bool zaznaczony = false;
        bool przeciaganie = false;
        uint16_t zaznaczoneId = 0;
        ImVec2 poprzedniaPozycjaMyszy{0.0f, 0.0f};
        float silaPrzeciagania = 0.0f;
        float edytowanyPromien = 0.0f;
        float edytowanaMasa = 0.0f;
        float edytowanyKolor[3] = {0.5f, 0.5f, 0.5f};

        float skalaCzcionki = 1.0f;

        #pragma region Texts
        struct Teksty
        {
            const char* kulki;
            const char* fps;
            const char* czasPoruszaniaKulek;
            const char* czasSortowaniaKulek;
            const char* czasWyszukiwaniaKolizjiKulek;
            const char* czasRozwiazywaniaKolizjiKulek;
            const char* czasRenderowaniaKlatki;
            const char* symulacjaAktywna;
            const char* krokiSymulacji;
            const char* skalaCzasu;
            const char* grawitacja;
            const char* sila;
            const char* maxX;
            const char* watki;
            const char* dodajKulke;
            const char* promien;
            const char* masa;
            const char* pozX;
            const char* pozY;
            const char* predkoscX;
            const char* predkoscY;
            const char* kolor;
            const char* przyciskDodajKulke;
            const char* dodajGaz;
            const char* ilosc;
            const char* promienGazu;
            const char* masaGazu;
            const char* lewo;
            const char* prawo;
            const char* gora;
            const char* dol;
            const char* kolorGazu;
            const char* przyciskDodajGaz;
            const char* usunWszystko;
            const char* wyzerujPredkosci;
            const char* odwrocPredkosci;
            const char* jezyk;
            const char* zmienKulke;
            const char* zastosuj;
            const char* wTrakcie;
            const char* wynik;
        };
        bool jezykPolski = true;
        static constexpr Teksty PL =
        {
            "Kulki: %d",
            "FPS: %.0f",
            "Poruszanie: %dus",
            "Sortowanie: %dus",
            "Szukanie kolizji: %dus",
            "Rozwiazywanie kolizji: %dus",
            "Render: %dus",
            "Symulacja aktywna",
            "Liczba kroków symulacji",
            "Skala czasu",
            "Grawitacja",
            "Siła przeciągania myszką",
            "Max X",
            "Liczba wątków",
            "Dodaj kulkę:",
            "Promień",
            "Masa",
            "Pozycja X",
            "Pozycja Y",
            "Prędkość X",
            "Prędkość Y",
            "Kolor",
            "Dodaj kulkę",
            "Dodaj gaz:",
            "Ilość",
            "Promień gazu",
            "Masa gazu",
            "Lewo",
            "Prawo",
            "Góra",
            "Dół",
            "Kolor gazu",
            "Dodaj gaz",
            "Usuń wszystko",
            "Wyzeruj predkości",
            "Odwróć predkości",
            "Switch to english",
            "Zmień kulkę",
            "Zastosuj",
            "W trakcie %d/%ds",
            "Wynik: %dfps średnio"
        };
        static constexpr Teksty EN =
        {
            "Balls: %d",
            "FPS: %.0f",
            "Moving: %dus",
            "Sorting: %dus",
            "Collision detection: %dus",
            "Collision solving: %dus",
            "Render: %dus",
            "Simulation active",
            "Number of simulation steps",
            "Time scale",
            "Gravity",
            "Mouse drag force",
            "Max X",
            "Number of threads",
            "Add ball:",
            "Radius",
            "Mass",
            "Position X",
            "Position Y",
            "Velocity X",
            "Velocity Y",
            "Color",
            "Add ball",
            "Add gas:",
            "Amount",
            "Gas radius",
            "Gas mass",
            "Left",
            "Right",
            "Up",
            "Down",
            "Gas color",
            "Add gas",
            "Clear all",
            "Reset speeds",
            "Reverse speeds",
            "Przełącz na polski",
            "Change the ball",
            "Apply",
            "In progress %d/%ds",
            "Result: %dfps average"
        };
        #pragma endregion
    };
}