#include "app.hpp"
#include "imgui.h"
#include "simulation.hpp"
#include <chrono>
#include <cstdint>

#define GLM_FORCE_RADIANS
#define GLM_FROCE_DEPTH_ZERO_TO_ONE
#include <glm/glm.hpp>

#include <algorithm>
#include <array>
#include <execution>
#include <iostream>
#include <stdexcept>
#include <string>

namespace engine
{
    Simulation simulation;

    float aspect = 1;
    float rToPixels = 555;

    App::App()
    {
        simulation = Simulation();
        LoadModels();
        CreatePipelineLayout();
        RecreateSwapChain();
        CreateCommandBuffers();
        InitImGui();
    }
    App::~App()
    {
        ShutdownImGui();
        vkDestroyPipelineLayout(device.device(), pipelineLayout, nullptr);
    }

    void App::Run()
    {
        constexpr int minPanelWidth = 320;

        while (!window.ShouldClose())
        {
            simulation.Update();
            auto startRenderowaniaKlatki = std::chrono::high_resolution_clock::now();
            glfwPollEvents();

            GLFWwindow* win = window.GetGLFWwindow();

            static bool f11Pressed = false;
            static int winX, winY, winW, winH;

            bool f11 = glfwGetKey(win, GLFW_KEY_F11) == GLFW_PRESS;
            if (f11 && !f11Pressed)
            {
                if (glfwGetWindowMonitor(win) == nullptr) // włącz pełny ekran
                {
                    glfwGetWindowPos(win, &winX, &winY);
                    glfwGetWindowSize(win, &winW, &winH);

                    GLFWmonitor* monitor = glfwGetPrimaryMonitor();
                    const GLFWvidmode* mode = glfwGetVideoMode(monitor);
                    glfwSetWindowMonitor(win, monitor, 0, 0, mode->width, mode->height, mode->refreshRate);
                }
                else
                {
                    glfwSetWindowMonitor(win, nullptr, winX, winY, winW, winH, 0);
                }
            }
            f11Pressed = f11;

            int w, h;
            glfwGetWindowSize(win, &w, &h);

            if (w > 0 && h > 0)
            {
                int areaX, areaY, areaW, areaH;
                glfwGetMonitorWorkarea(glfwGetPrimaryMonitor(), &areaX, &areaY, &areaW, &areaH);

                int left, top, right, bottom;
                glfwGetWindowFrameSize(win, &left, &top, &right, &bottom);

                bool fullscreen = glfwGetWindowMonitor(win) != nullptr;
                int maxW = (fullscreen || glfwGetWindowAttrib(win, GLFW_MAXIMIZED)) ? w : areaW - left - right;

                float limitX = minX + (maxW - minPanelWidth) * (maxY - minY) / h;
                if (maxX > limitX)
                    maxX = limitX;

                int minW = static_cast<int>(h * ((maxX - minX) / (maxY - minY))) + minPanelWidth;
                if (!fullscreen && w < minW)
                    glfwSetWindowSize(win, minW, h);
            }

            DrawFrame();
            auto koniecRenderowaniaKlatki = std::chrono::high_resolution_clock::now();
            auto dtRenderowaniaKlatki = std::chrono::duration_cast<std::chrono::microseconds>(koniecRenderowaniaKlatki - startRenderowaniaKlatki);
            czasRenderowaniaKlatki = dtRenderowaniaKlatki.count();
        }

        vkDeviceWaitIdle(device.device());
    }

    void App::LoadModels()
    {
        std::vector<Model::Vertex> quad = {
            {{-1.0f, -1.0f}},
            {{ 1.0f, -1.0f}},
            {{ 1.0f,  1.0f}},
            {{-1.0f,  1.0f}},
        };
        modelCircle = std::make_unique<Model>(device, quad);
    }

    void App::CreatePipelineLayout()
    {
        VkPipelineLayoutCreateInfo pipelineLayoutInfo{};
        pipelineLayoutInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
        pipelineLayoutInfo.setLayoutCount = 0;
        pipelineLayoutInfo.pSetLayouts = nullptr;
        VkPushConstantRange pushRange{};
        pushRange.stageFlags = VK_SHADER_STAGE_VERTEX_BIT;
        pushRange.offset = 0;
        pushRange.size = sizeof(float); // aspect
        pipelineLayoutInfo.pushConstantRangeCount = 1;
        pipelineLayoutInfo.pPushConstantRanges = &pushRange;
        if (vkCreatePipelineLayout(device.device(), &pipelineLayoutInfo, nullptr, &pipelineLayout) != 0)
        {
            throw std::runtime_error("failed to create pipeline layout");
        }
    }

    void App::CreatePipeline()
    {
        assert(swapChain != nullptr && "can not create pipeline before swapchain");
        assert(pipelineLayout != nullptr && "can not create pipeline before pipeline layout");

        PipelineConfigInfo pipelineConfig {};
        Pipeline::DefaultPipelineConfigInfo(pipelineConfig);
        pipelineConfig.renderPass = swapChain->GetRenderPass();
        pipelineConfig.pipelineLayout = pipelineLayout;
        pipeline = std::make_unique<Pipeline>(device, "shaders/triangle.vert.spv", "shaders/triangle.frag.spv", pipelineConfig);
    }

    void App::RecreateSwapChain()
    {
        auto extent = window.GetExtent();
        while (extent.width == 0 || extent.height == 0)
        {
            extent = window.GetExtent();
            glfwWaitEvents();
        }

        vkDeviceWaitIdle(device.device());

        if (swapChain == nullptr)
        {
            swapChain = std::make_unique<SwapChain>(device, extent);
        }
        else
        {
            swapChain = std::make_unique<SwapChain>(device, extent, std::move(swapChain));
            if (swapChain->ImageCount() != commandBuffers.size())
            {
                FreeCommandBuffers();
                CreateCommandBuffers();
            }
        }
        aspect = static_cast<float>(swapChain->GetSwapChainExtent().width) / static_cast<float>(swapChain->GetSwapChainExtent().height);
        rToPixels = static_cast<float>(swapChain->GetSwapChainExtent().height) / 2.0f;
        modelCircle->SetFrameCount(swapChain->ImageCount()); // GPU jest tu bezczynne (vkDeviceWaitIdle wyżej)
        CreatePipeline();
    }

    void App::CreateCommandBuffers()
    {
        commandBuffers.resize(swapChain->ImageCount());

        VkCommandBufferAllocateInfo allocInfo{};
        allocInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
        allocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
        allocInfo.commandPool = device.getCommandPool();
        allocInfo.commandBufferCount = static_cast<uint32_t>(commandBuffers.size());
        if (vkAllocateCommandBuffers(device.device(), &allocInfo, commandBuffers.data()) != 0)
        {
            throw std::runtime_error("failed to allocate command buffers");
        }
    }

    void App::FreeCommandBuffers()
    {
        vkFreeCommandBuffers(device.device(), device.getCommandPool(), static_cast<uint32_t>(commandBuffers.size()), commandBuffers.data());
        commandBuffers.clear();
    }

    static void ScreenToWorld(ImVec2 mouse, float winH, float& x, float& y)
    {
        x = 2.0f * mouse.x / winH - 1.0f;
        y = 2.0f * mouse.y / winH - 1.0f;
    }

    static int FindBallAt(float x, float y)
    {
        for (size_t i = 0; i < simulation.balls.size(); i++)
        {
            const Ball& ball = simulation.balls[i];
            float dx = x - ball.px;
            float dy = y - ball.py;
            if (dx * dx + dy * dy < ball.radius * ball.radius)
                return static_cast<int>(i);
        }
        return -1;
    }

    void App::UpdateInstanceBuffer(int imageIndex)
    {
        const uint32_t instanceCount = static_cast<uint32_t>(std::min<size_t>(simulation.balls.size(), Model::MAX_INSTANCES));
        Model::InstanceData* out = modelCircle->MapInstances(imageIndex);
        const Ball* first = simulation.balls.data();
        std::for_each(std::execution::par_unseq, first, first + instanceCount,
        [&](const Ball& ball)
        {
            out[&ball - first] = {
                {ball.px, ball.py},
                ball.radius,
                {ball.r, ball.g, ball.b, 255}
            };
        });
        modelCircle->SetInstanceCount(instanceCount);
    }

    void App::RecordCommandBuffer(int imageIndex)
    {
        VkCommandBuffer commandBuffer = commandBuffers[imageIndex];

        VkCommandBufferBeginInfo beginInfo{};
        beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
        if (vkBeginCommandBuffer(commandBuffer, &beginInfo) != 0)
        {
            throw std::runtime_error("failed to begin recording command buffer");
        }

        VkRenderPassBeginInfo renderPassInfo{};
        renderPassInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
        renderPassInfo.renderPass = swapChain->GetRenderPass();
        renderPassInfo.framebuffer = swapChain->GetFrameBuffer(imageIndex);
        renderPassInfo.renderArea.offset = {0, 0};
        renderPassInfo.renderArea.extent = swapChain->GetSwapChainExtent();

        std::array<VkClearValue, 2> clearValues {};
        clearValues[0].color = {0.03f, 0.03f, 0.03f, 1.0f};
        clearValues[1].depthStencil = {1.0f, 0};
        renderPassInfo.clearValueCount = static_cast<uint32_t>(clearValues.size());
        renderPassInfo.pClearValues = clearValues.data();

        vkCmdBeginRenderPass(commandBuffer, &renderPassInfo, VK_SUBPASS_CONTENTS_INLINE);

        VkViewport viewport {};
        viewport.x = 0.0f;
        viewport.y = 0.0f;
        viewport.width = static_cast<float>(swapChain->GetSwapChainExtent().width);
        viewport.height = static_cast<float>(swapChain->GetSwapChainExtent().height);
        viewport.minDepth = 0.0f;
        viewport.maxDepth = 1.0f;
        VkRect2D scissor{{0, 0}, swapChain->GetSwapChainExtent()};
        vkCmdSetViewport(commandBuffer, 0, 1, &viewport);
        vkCmdSetScissor(commandBuffer, 0, 1, &scissor);

        pipeline->Bind(commandBuffer);
        vkCmdPushConstants(commandBuffer, pipelineLayout, VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(float), &aspect);
        modelCircle->BindAndDraw(commandBuffer, imageIndex);

        ImGui_ImplVulkan_RenderDrawData(ImGui::GetDrawData(), commandBuffer);

        vkCmdEndRenderPass(commandBuffer);

        if (vkEndCommandBuffer(commandBuffer) != 0)
        {
            throw std::runtime_error("failed to record command buffer");
        }
    }

    #pragma region Interfejs i obsługa myszy

    void App::BuildUi()
    {
        ImGui_ImplVulkan_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        const float winW = static_cast<float>(swapChain->GetSwapChainExtent().width);
        const float winH = static_cast<float>(swapChain->GetSwapChainExtent().height);

        HandleMouseInput(winH);
        HandleFontScaleKeys();
        DrawControlPanel(winW, winH);

        ImGui::Render();
    }

    void App::HandleMouseInput(float winH)
    {
        if (ImGui::IsKeyPressed(ImGuiKey::ImGuiKey_MouseRight, false))
        {
            float x, y;
            ScreenToWorld(ImGui::GetMousePos(), winH, x, y);
            int i = FindBallAt(x, y);
            if (i >= 0)
                simulation.balls.erase(simulation.balls.begin() + i);
        }

        if (ImGui::IsKeyPressed(ImGuiKey::ImGuiKey_MouseLeft, false))
        {
            ImVec2 mPos = ImGui::GetMousePos();
            float x, y;
            ScreenToWorld(mPos, winH, x, y);
            int i = FindBallAt(x, y);
            if (i >= 0)
            {
                const Ball& ball = simulation.balls[i];
                przeciaganie = true;
                zaznaczony = true;
                zaznaczoneId = ball.id;

                edytowanyPromien = ball.radius;
                edytowanaMasa = ball.m;
                edytowanyKolor[0] = ball.r / 255.0f;
                edytowanyKolor[1] = ball.g / 255.0f;
                edytowanyKolor[2] = ball.b / 255.0f;

                poprzedniaPozycjaMyszy = mPos;
            }
        }

        if (przeciaganie && ImGui::IsKeyReleased(ImGuiKey::ImGuiKey_MouseLeft))
            przeciaganie = false;

        if (przeciaganie)
        {
            ImVec2 mPos = ImGui::GetMousePos();
            float dx = (mPos.x - poprzedniaPozycjaMyszy.x) / winH;
            float dy = (mPos.y - poprzedniaPozycjaMyszy.y) / winH;
            poprzedniaPozycjaMyszy = mPos;
            for (Ball& ball : simulation.balls)
            {
                if (ball.id == zaznaczoneId)
                {
                    ball.vx += dx * silaPrzeciagania;
                    ball.vy += dy * silaPrzeciagania;
                    break;
                }
            }
        }
    }

    void App::HandleFontScaleKeys()
    {
        bool minus = ImGui::IsKeyPressed(ImGuiKey::ImGuiKey_Minus);
        bool equal = ImGui::IsKeyPressed(ImGuiKey::ImGuiKey_Equal);
        if (!minus && !equal) return;

        skalaCzcionki += equal ? 0.0625f : -0.0625f;
        skalaCzcionki = std::clamp(skalaCzcionki, 0.5f, 2.0f);
        ImGui::GetIO().FontGlobalScale = skalaCzcionki;
    }

    void App::DrawControlPanel(float winW, float winH)
    {
        float simWidth = winH * ((maxX - minX) / (maxY - minY));
        float panelX = simWidth;
        float panelWidth = winW - simWidth;

        const Teksty& t = jezykPolski ? PL : EN;

        ImGui::SetNextWindowPos(ImVec2(panelX, 0.0f), ImGuiCond_Always);
        ImGui::SetNextWindowSize(ImVec2(panelWidth, winH), ImGuiCond_Always);
        ImGui::Begin("Symulacja", nullptr, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoTitleBar);

        DrawStats(t);
        ImGui::Separator();
        DrawSettings(t);
        ImGui::Separator();
        DrawAddBallSection(t);
        ImGui::Separator();
        DrawAddGasSection(t);
        ImGui::Separator();
        DrawActions(t);
        if (zaznaczony)
        {
            ImGui::Separator();
            DrawSelectedBallSection(t);
        }

        ImGui::End();
    }

    void App::DrawStats(const Teksty& t)
    {
        if (ImGui::Button(t.jezyk))
            jezykPolski = !jezykPolski;
        ImGui::Text(t.kulki, (int)simulation.balls.size());
        ImGui::SameLine();
        ImGui::Text(t.fps, ImGui::GetIO().Framerate);

        ImGui::Text(t.czasPoruszaniaKulek, simulation.czasPoruszaniaKulek);
        ImGui::SameLine();
        ImGui::Text(t.czasSortowaniaKulek, simulation.czasSortowaniaKulek);
        ImGui::SameLine();
        ImGui::Text(t.czasWyszukiwaniaKolizjiKulek, simulation.czasWyszukiwaniaKolizjiKulek);
        ImGui::SameLine();
        ImGui::Text(t.czasRozwiazywaniaKolizjiKulek, simulation.czasRozwiazywaniaKolizjiKulek);
        ImGui::SameLine();
        ImGui::Text(t.czasRenderowaniaKlatki, czasRenderowaniaKlatki);
    }

    void App::DrawSettings(const Teksty& t)
    {
        ImGui::Checkbox(t.symulacjaAktywna, &symulacjaAktywna);
        int tmpKroki = simulation.krokiFizyki;
        ImGui::InputInt(t.krokiSymulacji, &tmpKroki, 1, 10);
        simulation.krokiFizyki = static_cast<uint8_t>(tmpKroki);
        ImGui::InputFloat(t.skalaCzasu, &timeScale, 0.125f, 0.5f, "%.3f");
        timeScale = std::max(timeScale, 0.0f);
        ImGui::InputFloat(t.grawitacja, &g, 0.05f, 0.2f, "%.3f");
        ImGui::InputFloat(t.sila, &silaPrzeciagania, 0.5f, 1.0f, "%.1f");
        ImGui::InputFloat(t.maxX, &maxX, 0.01f, 0.25f, "%.2f");
    }

    void App::DrawAddBallSection(const Teksty& t)
    {
        ImGui::Text(t.dodajKulke);

        static float radius = 0.05f;
        static float mass = 1.0f;
        static float px = 0.0f;
        static float py = 0.0f;
        static float vx = 0.0f;
        static float vy = 0.0f;
        static float color[3] = {0.125f, 0.5f, 1.0f};

        ImGui::InputFloat(t.promien, &radius, 0.01f, 0.25f, "%.3f");
        ImGui::InputFloat(t.masa, &mass, 0.05f, 10.0f, "%.2f");
        ImGui::SliderFloat(t.pozX, &px, minX, maxX, "%.3f");
        ImGui::SliderFloat(t.pozY, &py, minY, maxY, "%.3f");
        ImGui::InputFloat(t.predkoscX, &vx, 0.1f, 1.0f, "%.3f");
        ImGui::InputFloat(t.predkoscY, &vy, 0.1f, 1.0f, "%.3f");
        ImGui::ColorEdit3(t.kolor, color);

        if (ImGui::Button(t.przyciskDodajKulke))
        {
            simulation.AddBall(
                radius,
                mass,
                px, py,
                vx, vy,
                (uint8_t)(color[0] * 255),
                (uint8_t)(color[1] * 255),
                (uint8_t)(color[2] * 255)
            );
        }
    }

    void App::DrawAddGasSection(const Teksty& t)
    {
        ImGui::Text(t.dodajGaz);

        static int ilosc = 100;
        static float radiusG = 0.03f;
        static float massG = 0.1f;
        static float left = minX;
        static float right = maxX;
        static float up = minY;
        static float down = maxY;
        static float colorG[3] = {0.35f, 0.35f, 0.35f};

        ImGui::InputInt(t.ilosc, &ilosc, 1, 100);
        ImGui::InputFloat(t.promienGazu, &radiusG, 0.001f, 0.1f, "%.4f");
        ImGui::InputFloat(t.masaGazu, &massG, 0.001f, 0.1f, "%.3f");
        ImGui::SliderFloat(t.lewo, &left, minX, maxX, "%.2f");
        ImGui::SliderFloat(t.prawo, &right, minX, maxX, "%.2f");
        ImGui::SliderFloat(t.gora, &up, minY, maxY, "%.2f");
        ImGui::SliderFloat(t.dol, &down, minY, maxY, "%.2f");
        ImGui::ColorEdit3(t.kolorGazu, colorG);

        if (ImGui::Button(t.przyciskDodajGaz))
        {
            simulation.AddGas(
                ilosc, radiusG, massG, left, right, up, down,
                (uint8_t)(colorG[0] * 255), (uint8_t)(colorG[1] * 255), (uint8_t)(colorG[2] * 255)
            );
        }
    }

    void App::DrawActions(const Teksty& t)
    {
        if (ImGui::Button(t.usunWszystko))
        {
            simulation.ClearAll();
        }
        ImGui::SameLine();
        if (ImGui::Button(t.wyzerujPredkosci))
        {
            for (Ball& ball : simulation.balls)
            {
                ball.vx = 0.0f;
                ball.vy = 0.0f;
            }
        }
        ImGui::SameLine();
        if (ImGui::Button(t.odwrocPredkosci))
        {
            for (Ball& ball : simulation.balls)
            {
                ball.vx = -ball.vx;
                ball.vy = -ball.vy;
            }
        }
        ImGui::SameLine();
        if (ImGui::Button("benchmark"))
        {
            pokazywanieWynikowBenchmarka = false;
            benchmark = true;
            simulation.ClearAll();
            maxX = 1.67f;
            simulation.krokiFizyki = 1;
            timeScale = 0.125f;
            symulacjaAktywna = true;
            silaPrzeciagania = 0.0f;
            srand(0);
            simulation.AddGas(
                65000, 0.0015f, 0.0625f, -1.0f, 1.67f, 0.0f, 1.0f,
                (uint8_t)(0.35f * 255), (uint8_t)(0.35f * 255), (uint8_t)(0.35f * 255)
            );
            simulation.AddBall(0.067f, 512.0f, -0.75f, -0.75f, 1.25f, 0.0f, 16, 225, 255);
            liczbaKlatek = 0;
            startBenchmarka = std::chrono::high_resolution_clock::now();
        }
        if (benchmark)
        {
            koniecBenchmarka = std::chrono::high_resolution_clock::now();
            auto dtBenchmark = std::chrono::duration_cast<std::chrono::milliseconds>(koniecBenchmarka - startBenchmarka);
            uint32_t czasBenchmarka = dtBenchmark.count();
            ImGui::SameLine();
            ImGui::Text(t.wTrakcie, czasBenchmarka / 1000, dlugoscBenchmarka);
            if (czasBenchmarka > dlugoscBenchmarka * 1000)
            {
                benchmark = false;
                pokazywanieWynikowBenchmarka = true;
                wynikBenchmarka = 1000 * liczbaKlatek / czasBenchmarka;
                srand(time(NULL));
            }
            liczbaKlatek++;
        }
        if (pokazywanieWynikowBenchmarka)
        {
            ImGui::SameLine();
            ImGui::Text(t.wynik, wynikBenchmarka);
        }
    }

    void App::DrawSelectedBallSection(const Teksty& t)
    {
        ImGui::Text(t.zmienKulke);

        // ##2 robi etykiety unikalne
        std::string promien = std::string(t.promien) + "##2";
        std::string masa = std::string(t.masa) + "##2";
        std::string kolor = std::string(t.kolor) + "##2";

        ImGui::InputFloat(promien.c_str(), &edytowanyPromien, 0.01f, 0.3f, "%.3f");
        ImGui::InputFloat(masa.c_str(), &edytowanaMasa, 0.01f, 100.0f, "%.2f");
        ImGui::ColorEdit3(kolor.c_str(), edytowanyKolor);

        if (ImGui::Button(t.zastosuj))
        {
            for (Ball& ball : simulation.balls)
            {
                if (ball.id == zaznaczoneId)
                {
                    ball.radius = edytowanyPromien;
                    ball.m = edytowanaMasa;
                    ball.r = edytowanyKolor[0] * 255.0f;
                    ball.g = edytowanyKolor[1] * 255.0f;
                    ball.b = edytowanyKolor[2] * 255.0f;
                    break;
                }
            }
        }
    }

    #pragma endregion

    void App::DrawFrame()
    {
        uint32_t imageIndex;
        auto result = swapChain->AcquireNextImage(&imageIndex);

        if (result == VK_ERROR_OUT_OF_DATE_KHR)
        {
            RecreateSwapChain();
            return;
        }

        if (result != 0 && result != VK_SUBOPTIMAL_KHR)
        {
            throw std::runtime_error("failed to get swap chain image");
        }

        BuildUi();
        UpdateInstanceBuffer(imageIndex);
        RecordCommandBuffer(imageIndex);
        result = swapChain->SubmitCommandBuffers(&commandBuffers[imageIndex], &imageIndex);
        if (result == VK_ERROR_OUT_OF_DATE_KHR || result == VK_SUBOPTIMAL_KHR || window.WasWindowResized())
        {
            window.ResetWindowResizedFlag();
            RecreateSwapChain();
            return;
        }
        if (result != 0)
        {
            throw std::runtime_error("failed to show swap chain image");
        }
    }

    void App::InitImGui()
    {
        IMGUI_CHECKVERSION();
        ImGui::CreateContext();
        ImGuiIO& io = ImGui::GetIO();
        io.IniFilename = nullptr;
        io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

        ImGuiStyle& style = ImGui::GetStyle();
        style.Colors[ImGuiCol_WindowBg] = ImVec4(0.03f, 0.03f, 0.5f, 0.0f);
        style.Colors[ImGuiCol_FrameBg] = ImVec4(0.125f, 0.125f, 0.125f, 1.0f);
        style.Colors[ImGuiCol_Button] = ImVec4(0.18f, 0.26f, 0.36f, 1.0f);
        style.Colors[ImGuiCol_ButtonHovered] = ImVec4(0.23f, 0.33f, 0.45f, 1.0f);
        style.Colors[ImGuiCol_ButtonActive]  = ImVec4(0.14f, 0.21f, 0.30f, 1.0f);
        style.Colors[ImGuiCol_Text] = ImVec4(1.0f, 1.0f, 1.0f, 1.0f);
        style.Colors[ImGuiCol_FrameBgHovered] = ImVec4(0.18f, 0.18f, 0.18f, 1.0f);
        style.Colors[ImGuiCol_FrameBgActive] = ImVec4(0.22f, 0.22f, 0.22f, 1.0f);
        style.Colors[ImGuiCol_CheckMark] = ImVec4(0.45f, 0.60f, 0.75f, 1.0f);
        style.Colors[ImGuiCol_SliderGrab] = ImVec4(0.30f, 0.42f, 0.55f, 1.0f);
        style.Colors[ImGuiCol_SliderGrabActive] = ImVec4(0.40f, 0.54f, 0.70f, 1.0f);

        static const ImWchar ranges[] = {
            0x0020, 0x00FF,
            0x0100, 0x017F,
            0,
        };

        io.Fonts->AddFontFromFileTTF(
            "font.ttf",
            16.0f,
            nullptr,
            ranges
        );

        ImGui_ImplGlfw_InitForVulkan(window.GetGLFWwindow(), true);

        ImGui_ImplVulkan_InitInfo initInfo{};
        initInfo.ApiVersion = VK_API_VERSION_1_0;
        initInfo.Instance = device.getInstance();
        initInfo.PhysicalDevice = device.getPhysicalDevice();
        initInfo.Device = device.device();
        initInfo.QueueFamily = device.findPhysicalQueueFamilies().graphicsFamily;
        initInfo.Queue = device.graphicsQueue();
        initInfo.DescriptorPool = device.getImGuiDescriptorPool();
        initInfo.MinImageCount = SwapChain::MAX_FRAMES_IN_FLIGHT;
        initInfo.ImageCount = SwapChain::MAX_FRAMES_IN_FLIGHT;

        initInfo.PipelineInfoMain.RenderPass = swapChain->GetRenderPass();
        initInfo.PipelineInfoMain.MSAASamples = VK_SAMPLE_COUNT_1_BIT;

        ImGui_ImplVulkan_Init(&initInfo);
    }

    void App::ShutdownImGui()
    {
        ImGui_ImplVulkan_Shutdown();
        ImGui_ImplGlfw_Shutdown();
        ImGui::DestroyContext();
    }
}