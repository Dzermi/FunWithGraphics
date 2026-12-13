#include <SFML/Graphics.hpp>
#include <imgui.h>
#include <imgui-SFML.h>

#include <vector>
#include <memory>

#include "tabs/RasterViewerTab.h"
#include "tabs/VectorEditorTab.h"
#include "tabs/ColorSpacesTab.h"

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include <stb_image_write.h>

int main() {
    sf::ContextSettings settings;
    settings.antialiasingLevel = 8;
    sf::RenderWindow window(sf::VideoMode(1250, 800), "Edytor Graficzny", sf::Style::Default, settings);
    window.setFramerateLimit(60);

    if (!ImGui::SFML::Init(window)) {
        return -1;
    }

    // Polimorficzna kolekcja zakładek aplikacji
    std::vector<std::unique_ptr<ITab>> tabs;
    tabs.push_back(std::make_unique<RasterViewerTab>());
    tabs.push_back(std::make_unique<VectorEditorTab>());
    tabs.push_back(std::make_unique<ColorSpacesTab>());
    

    for (auto& tab : tabs) {
        tab->Init();
    }

    size_t activeTabIndex = 0;
    sf::Clock deltaClock;

    while (window.isOpen()) {
        sf::Event event;
        while (window.pollEvent(event)) {
            ImGui::SFML::ProcessEvent(window, event);

            if (event.type == sf::Event::Closed) {
                window.close();
            }

            if (event.type == sf::Event::Resized) {
                auto* rasterTab = dynamic_cast<RasterViewerTab*>(tabs[0].get());
                if (rasterTab) {
                    rasterTab->HandleResize(window.getSize());
                }
            }

            if (ImGui::GetIO().WantCaptureMouse) {
                continue;
            }

            if (activeTabIndex < tabs.size()) {
                tabs[activeTabIndex]->ProcessEvent(event, window);
            }
        }

        ImGui::SFML::Update(window, deltaClock.restart());

        ImGui::SetNextWindowPos(ImVec2(10.f, 10.f), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSize(ImVec2(370.f, 740.f), ImGuiCond_FirstUseEver);

        ImGui::Begin("Sterowanie Projektem");

        if (ImGui::BeginTabBar("MainTabs")) {
            if (ImGui::BeginTabItem("Formaty PPM / JPEG")) {
                activeTabIndex = 0;
                tabs[0]->RenderUI();
                ImGui::EndTabItem();
            }

            if (ImGui::BeginTabItem("Edytor Wektorowy")) {
                activeTabIndex = 1;
                tabs[1]->RenderUI();
                ImGui::EndTabItem();
            }

            if(ImGui::BeginTabItem("Przestrzenie Barw")) {
                activeTabIndex = 2;
                tabs[2]->RenderUI();
                ImGui::EndTabItem();
            }


            ImGui::EndTabBar();
        }

        ImGui::End();

        // RENDEROWANIE
        window.clear(sf::Color(25, 25, 25));

        if (activeTabIndex < tabs.size()) {
            tabs[activeTabIndex]->RenderScene(window);
        }

        ImGui::SFML::Render(window);
        window.display();
    }

    ImGui::SFML::Shutdown();
    return 0;
}