#include "RasterViewerTab.h"
#include <imgui.h>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <format>

#include "core/FileDialog.h"
#include "graphics/PpmLoader.h"
#include <stb_image_write.h>

void RasterViewerTab::Init() {
    // Inicjalizacja domyślnego stanu kamery
}

void RasterViewerTab::HandleResize(const sf::Vector2u& newSize) {
    imageView.setSize(static_cast<float>(newSize.x) * zoomLevel, static_cast<float>(newSize.y) * zoomLevel);
}

void RasterViewerTab::ProcessEvent(const sf::Event& event, const sf::RenderWindow& window) {
    if (!hasRasterLoaded) {
        return;
    }

    // 1. ZOOM (KÓŁKO MYSZY)
    if (event.type == sf::Event::MouseWheelScrolled && event.mouseWheelScroll.wheel == sf::Mouse::VerticalWheel) {
        float delta = event.mouseWheelScroll.delta;
        sf::Vector2i mousePixel(event.mouseWheelScroll.x, event.mouseWheelScroll.y);
        sf::Vector2f beforeZoomWorld = window.mapPixelToCoords(mousePixel, imageView);

        float zoomFactor = (delta > 0) ? 0.85f : 1.15f;
        zoomLevel *= zoomFactor;
        zoomLevel = std::clamp(zoomLevel, 0.005f, 10.0f);

        imageView.setSize(window.getSize().x * zoomLevel, window.getSize().y * zoomLevel);

        sf::Vector2f afterZoomWorld = window.mapPixelToCoords(mousePixel, imageView);
        imageView.move(beforeZoomWorld - afterZoomWorld);
    }

    // 2. PRZESUWANIE (PAN)
    if (event.type == sf::Event::MouseButtonPressed && 
       (event.mouseButton.button == sf::Mouse::Right || event.mouseButton.button == sf::Mouse::Middle)) {
        isPanning = true;
        panStartPixelPos = sf::Vector2i(event.mouseButton.x, event.mouseButton.y);
    }

    if (event.type == sf::Event::MouseButtonReleased && 
       (event.mouseButton.button == sf::Mouse::Right || event.mouseButton.button == sf::Mouse::Middle)) {
        isPanning = false;
    }

    if (event.type == sf::Event::MouseMoved && isPanning) {
        sf::Vector2i currentPixelPos(event.mouseMove.x, event.mouseMove.y);
        sf::Vector2f delta = window.mapPixelToCoords(panStartPixelPos, imageView) - 
                             window.mapPixelToCoords(currentPixelPos, imageView);
        imageView.move(delta);
        panStartPixelPos = currentPixelPos;
    }
}

void RasterViewerTab::RenderUI() {
    ImGui::Text("Wczytywanie obrazu (PPM P3/P6 lub JPEG):");
    ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x - 110.f);
    ImGui::InputText("##ppmPath", ppmPathBuffer, sizeof(ppmPathBuffer));

    ImGui::SameLine();
    if (ImGui::Button("Przegladaj...")) {
        std::string selected = FileDialog::OpenFile(
            "Obrazy PPM i JPEG (*.ppm;*.jpg;*.jpeg)\0*.ppm;*.jpg;*.jpeg\0"
            "Pliki PPM (*.ppm)\0*.ppm\0"
            "Pliki JPEG (*.jpg;*.jpeg)\0*.jpg;*.jpeg\0"
            "Wszystkie pliki (*.*)\0*.*\0"
        );
        if (!selected.empty()) {
            std::strncpy(ppmPathBuffer, selected.c_str(), sizeof(ppmPathBuffer) - 1);
            ppmPathBuffer[sizeof(ppmPathBuffer) - 1] = '\0';
        }
    }

    if (ImGui::Button("Wczytaj obraz (PPM / JPG)", ImVec2(-1, 0))) {
        std::string pathStr(ppmPathBuffer);
        std::string ext = "";
        size_t dotPos = pathStr.find_last_of('.');
        if (dotPos != std::string::npos) {
            ext = pathStr.substr(dotPos);
            std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
        }

        std::string err = "";
        if (ext == ".ppm") {
            err = PpmLoader::Load(pathStr, currentRaster);
        } else if (ext == ".jpg" || ext == ".jpeg") {
            sf::Image sfImg;
            if (!sfImg.loadFromFile(pathStr)) {
                err = "Blad: Nie udalo sie wczytac pliku JPEG (uszkodzony plik lub bledny format).";
            } else {
                currentRaster.width = static_cast<int>(sfImg.getSize().x);
                currentRaster.height = static_cast<int>(sfImg.getSize().y);
                currentRaster.maxColorValue = 255;
                const uint8_t* ptr = sfImg.getPixelsPtr();
                currentRaster.pixels.assign(ptr, ptr + (currentRaster.width * currentRaster.height * 4));
            }
        } else {
            err = "Blad: Nieobslugiwany format pliku (" + ext + "). Wybierz .ppm lub .jpg/.jpeg.";
        }

        if (err.empty() && currentRaster.isValid()) {
            ppmLoadError = false;
            ppmStatusMessage = "Zaladowano: " + std::to_string(currentRaster.width) + "x" +
                               std::to_string(currentRaster.height) + 
                               " (MaxVal: " + std::to_string(currentRaster.maxColorValue) + ")";

            if (rasterTexture.create(currentRaster.width, currentRaster.height)) {
                rasterTexture.update(currentRaster.pixels.data());
                rasterSprite.setTexture(rasterTexture, true);
                rasterSprite.setPosition(0.f, 0.f);
                hasRasterLoaded = true;

                zoomLevel = 1.0f;
                // Zakładamy domyślny rozmiar okna do wycentrowania kamery
                imageView.setSize(1250.f, 800.f);
                imageView.setCenter(currentRaster.width / 2.f, currentRaster.height / 2.f);
            }
        } else {
            ppmLoadError = true;
            ppmStatusMessage = err.empty() ? "Blad: Nieznany blad wczytywania." : err;
            hasRasterLoaded = false;
        }
    }

    ImGui::Separator();

    if (!ppmStatusMessage.empty()) {
        if (ppmLoadError) {
            ImGui::TextColored(ImVec4(1.f, 0.3f, 0.3f, 1.f), "%s", ppmStatusMessage.c_str());
        } else {
            ImGui::TextColored(ImVec4(0.3f, 1.f, 0.4f, 1.f), "%s", ppmStatusMessage.c_str());
        }
    }

    if (hasRasterLoaded) {
        ImGui::Spacing();
        ImGui::Text("Nawigacja i inspekcja:");
        ImGui::BulletText("Kolko myszy: Zoom (przyblizenie)");
        ImGui::BulletText("Prawy przycisk myszy: Przesuwanie");
        ImGui::BulletText("Skala podgladu: %.1f%%", (1.0f / zoomLevel) * 100.f);

        if (ImGui::Button("Reset widoku kamery", ImVec2(-1, 0))) {
            zoomLevel = 1.0f;
            imageView.setSize(1250.f, 800.f);
            imageView.setCenter(currentRaster.width / 2.f, currentRaster.height / 2.f);
        }

        ImGui::Separator();

        ImGui::Text("Eksport do formatu JPEG:");
        ImGui::SliderInt("Jakosc (kompresja)", &jpegQuality, 1, 100, "%d%%");

        if (ImGui::Button("Zapisz jako JPEG...", ImVec2(-1, 0))) {
            std::string savePath = FileDialog::SaveFile("Plik JPEG (*.jpg)\0*.jpg\0");
            if (!savePath.empty()) {
                if (savePath.find(".jpg") == std::string::npos && savePath.find(".jpeg") == std::string::npos) {
                    savePath += ".jpg";
                }

                int success = stbi_write_jpg(
                    savePath.c_str(),
                    currentRaster.width,
                    currentRaster.height,
                    4,
                    currentRaster.pixels.data(),
                    jpegQuality
                );

                if (success) {
                    ppmStatusMessage = "Zapisano JPEG: " + savePath;
                    ppmLoadError = false;
                } else {
                    ppmStatusMessage = "Blad zapisu pliku JPEG!";
                    ppmLoadError = true;
                }
            }
        }
    }
}

void RasterViewerTab::RenderScene(sf::RenderWindow& window) {
    if (!hasRasterLoaded) return;

    sf::View originalView = window.getView();
    window.setView(imageView);
    window.draw(rasterSprite);

    sf::Vector2f topLeft = window.mapPixelToCoords(sf::Vector2i(0, 0), imageView);
    sf::Vector2f bottomRight = window.mapPixelToCoords(sf::Vector2i(window.getSize().x, window.getSize().y), imageView);

    int startX = std::max(0, static_cast<int>(std::floor(topLeft.x)));
    int endX = std::min(currentRaster.width, static_cast<int>(std::ceil(bottomRight.x)));
    int startY = std::max(0, static_cast<int>(std::floor(topLeft.y)));
    int endY = std::min(currentRaster.height, static_cast<int>(std::ceil(bottomRight.y)));

    sf::Vector2i screenP0 = window.mapCoordsToPixel(sf::Vector2f(0.f, 0.f), imageView);
    sf::Vector2i screenP1 = window.mapCoordsToPixel(sf::Vector2f(1.f, 1.f), imageView);
    float pixelScreenSize = static_cast<float>(screenP1.x - screenP0.x);

    if (pixelScreenSize >= 45.f) {
        ImDrawList* drawList = ImGui::GetForegroundDrawList();

        for (int y = startY; y < endY; ++y) {
            for (int x = startX; x < endX; ++x) {
                sf::Vector2i pTopLeft = window.mapCoordsToPixel(sf::Vector2f(static_cast<float>(x), static_cast<float>(y)), imageView);
                sf::Vector2i pBottomRight = window.mapCoordsToPixel(sf::Vector2f(static_cast<float>(x + 1), static_cast<float>(y + 1)), imageView);

                drawList->AddRect(
                    ImVec2(static_cast<float>(pTopLeft.x), static_cast<float>(pTopLeft.y)),
                    ImVec2(static_cast<float>(pBottomRight.x), static_cast<float>(pBottomRight.y)),
                    IM_COL32(0, 0, 0, 100)
                );

                sf::Color c = currentRaster.getPixel(x, y);
                float luminance = 0.299f * c.r + 0.587f * c.g + 0.114f * c.b;
                ImU32 textColor = (luminance > 140.f) ? IM_COL32(0, 0, 0, 255) : IM_COL32(255, 255, 255, 255);

                std::string rStr = std::format("R:{}", c.r);
                std::string gStr = std::format("G:{}", c.g);
                std::string bStr = std::format("B:{}", c.b);

                float textStartX = static_cast<float>(pTopLeft.x) + 4.f;
                float textStartY = static_cast<float>(pTopLeft.y) + 4.f;

                drawList->AddText(ImVec2(textStartX, textStartY), textColor, rStr.c_str());
                drawList->AddText(ImVec2(textStartX, textStartY + 14.f), textColor, gStr.c_str());
                drawList->AddText(ImVec2(textStartX, textStartY + 28.f), textColor, bStr.c_str());
            }
        }
    }

    window.setView(originalView);
}