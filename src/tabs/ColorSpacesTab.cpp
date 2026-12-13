#include "ColorSpacesTab.h"
#include <imgui.h>
#include <algorithm>
#include <cmath>
#include <vector>
#include <array>

void ColorSpacesTab::Init() {
    ConvertRgbToCmyk();
}

void ColorSpacesTab::ConvertRgbToCmyk() {
    float r = std::clamp(rgb[0], 0, 255) / 255.0f;
    float g = std::clamp(rgb[1], 0, 255) / 255.0f;
    float b = std::clamp(rgb[2], 0, 255) / 255.0f;

    float k = 1.0f - std::max({ r, g, b });
    if (k >= 0.9999f) {
        cmyk[0] = 0.0f;
        cmyk[1] = 0.0f;
        cmyk[2] = 0.0f;
        cmyk[3] = 100.0f;
    } else {
        cmyk[0] = ((1.0f - r - k) / (1.0f - k)) * 100.0f; // 1 - R - K / 1 - K
        cmyk[1] = ((1.0f - g - k) / (1.0f - k)) * 100.0f;
        cmyk[2] = ((1.0f - b - k) / (1.0f - k)) * 100.0f;
        cmyk[3] = k * 100.0f;
    }
}

void ColorSpacesTab::ConvertCmykToRgb() {
    float c = std::clamp(cmyk[0], 0.0f, 100.0f) / 100.0f;
    float m = std::clamp(cmyk[1], 0.0f, 100.0f) / 100.0f;
    float y = std::clamp(cmyk[2], 0.0f, 100.0f) / 100.0f;
    float k = std::clamp(cmyk[3], 0.0f, 100.0f) / 100.0f;

    rgb[0] = static_cast<int>(std::round(255.0f * (1.0f - c) * (1.0f - k))); // (255 * (1 - C) * (1 - K))
    rgb[1] = static_cast<int>(std::round(255.0f * (1.0f - m) * (1.0f - k)));
    rgb[2] = static_cast<int>(std::round(255.0f * (1.0f - y) * (1.0f - k)));
}

void ColorSpacesTab::ProcessEvent(const sf::Event& event, const sf::RenderWindow& window) {
    // Obracanie kostki 3D przeciąganiem lewym przyciskiem myszy po płótnie
    if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left) {
        isDraggingCube = true;
        lastMousePos = sf::Vector2i(event.mouseButton.x, event.mouseButton.y);
    }

    if (event.type == sf::Event::MouseButtonReleased && event.mouseButton.button == sf::Mouse::Left) {
        isDraggingCube = false;
    }

    if (event.type == sf::Event::MouseMoved && isDraggingCube) {
        sf::Vector2i currentPos(event.mouseMove.x, event.mouseMove.y);
        int dx = currentPos.x - lastMousePos.x;
        int dy = currentPos.y - lastMousePos.y;

        rotY += dx * 0.5f;
        rotX += dy * 0.5f;

        // Zawijanie kątów do przedziału [0, 360]
        rotX = std::fmod(rotX + 360.0f, 360.0f);
        rotY = std::fmod(rotY + 360.0f, 360.0f);

        lastMousePos = currentPos;
    }
}

void ColorSpacesTab::RenderUI() {
    ImGui::Text("A. Konwersja Przestrzeni Barw (RGB <-> CMYK)");
    ImGui::Separator();

    // Podgląd aktualnie wybranego koloru
    ImVec4 previewColor(rgb[0] / 255.0f, rgb[1] / 255.0f, rgb[2] / 255.0f, 1.0f);
    ImGui::ColorButton("##ColorPreview", previewColor, ImGuiColorEditFlags_NoTooltip, ImVec2(ImGui::GetContentRegionAvail().x, 45.0f));

    ImGui::Spacing();
    ImGui::Text("Wybierz aktywny model wejsciowy:");
    ImGui::RadioButton("Model RGB", &inputModel, 0);
    ImGui::SameLine();
    ImGui::RadioButton("Model CMYK", &inputModel, 1);

    ImGui::Separator();

    // --- SEKCJA RGB ---
    bool rgbDisabled = (inputModel != 0);
    if (rgbDisabled) ImGui::BeginDisabled();

    ImGui::Text("Parametry RGB [0 - 255]:");
    bool rgbChanged = false;

    const char* rgbLabels[3] = { "R", "G", "B" };
    for (int i = 0; i < 3; ++i) {
        ImGui::PushID(i);
        ImGui::SetNextItemWidth(160.0f);
        if (ImGui::SliderInt("##sliderRGB", &rgb[i], 0, 255)) {
            rgbChanged = true;
        }
        ImGui::SameLine();
        ImGui::SetNextItemWidth(95.0f);
        if (ImGui::InputInt(rgbLabels[i], &rgb[i], 1, 10)) {
            rgb[i] = std::clamp(rgb[i], 0, 255);
            rgbChanged = true;
        }
        ImGui::PopID();
    }

    if (rgbChanged && inputModel == 0) {
        ConvertRgbToCmyk();
    }
    if (rgbDisabled) ImGui::EndDisabled();

    ImGui::Spacing();
    ImGui::Separator();

    // --- SEKCJA CMYK ---
    bool cmykDisabled = (inputModel != 1);
    if (cmykDisabled) ImGui::BeginDisabled();

    ImGui::Text("Parametry CMYK [0 - 100%%]:");
    bool cmykChanged = false;

    const char* cmykLabels[4] = { "C", "M", "Y", "K" };
    for (int i = 0; i < 4; ++i) {
        ImGui::PushID(100 + i);
        ImGui::SetNextItemWidth(160.0f);
        if (ImGui::SliderFloat("##sliderCMYK", &cmyk[i], 0.0f, 100.0f, "%.1f%%")) {
            cmykChanged = true;
        }
        ImGui::SameLine();
        ImGui::SetNextItemWidth(95.0f);
        if (ImGui::InputFloat(cmykLabels[i], &cmyk[i], 1.0f, 5.0f, "%.1f")) {
            cmyk[i] = std::clamp(cmyk[i], 0.0f, 100.0f);
            cmykChanged = true;
        }
        ImGui::PopID();
    }

    if (cmykChanged && inputModel == 1) {
        ConvertCmykToRgb();
    }
    if (cmykDisabled) ImGui::EndDisabled();

    ImGui::Spacing();
    ImGui::Separator();

    // --- SEKCJA KOSTKI RGB 3D ---
    ImGui::Text("B. Kostka RGB 3D i Przekroj");
    ImGui::TextDisabled("(Mozesz tez obracac kostke mysza na plotnie)");

    ImGui::SliderFloat("Obrot X", &rotX, 0.0f, 360.0f, "%.0f deg");
    ImGui::SliderFloat("Obrot Y", &rotY, 0.0f, 360.0f, "%.0f deg");
    ImGui::SliderFloat("Obrot Z", &rotZ, 0.0f, 360.0f, "%.0f deg");

    if (ImGui::Button("Reset obrotu", ImVec2(-1, 0))) {
        rotX = 25.0f;
        rotY = -35.0f;
        rotZ = 0.0f;
    }

    ImGui::Spacing();
    ImGui::Text("Przekroj kostki:");
    ImGui::RadioButton("Os R (X)", &sliceAxis, 0);
    ImGui::SameLine();
    ImGui::RadioButton("Os G (Y)", &sliceAxis, 1);
    ImGui::SameLine();
    ImGui::RadioButton("Os B (Z)", &sliceAxis, 2);

    ImGui::SliderFloat("Pozycja ciecia", &sliceValue, 0.0f, 1.0f, "%.2f");
}

void ColorSpacesTab::RenderScene(sf::RenderWindow& window) {
    // 1. PRZYGOTOWANIE PROJEKCJI 3D -> 2D
    sf::Vector2f cubeCenter(650.0f, 400.0f);
    float scale = 230.0f;

    float radX = rotX * 3.14159265f / 180.0f;
    float radY = rotY * 3.14159265f / 180.0f;
    float radZ = rotZ * 3.14159265f / 180.0f;

    float cosX = std::cos(radX), sinX = std::sin(radX);
    float cosY = std::cos(radY), sinY = std::sin(radY);
    float cosZ = std::cos(radZ), sinZ = std::sin(radZ);

    struct Vec3 { float x, y, z; };
    struct ProjectedPoint {
        sf::Vector2f screenPos;
        float depthZ;
        sf::Color color;
    };

    // Transformacja punktu z przestrzeni RGB [0, 1]^3 na ekran
    auto transformPoint = [&](float r, float g, float b) -> ProjectedPoint {
        // Centrowanie kostki w (0, 0, 0)
        float x = r - 0.5f;
        float y = g - 0.5f;
        float z = b - 0.5f;

        // Obrót wokół osi X
        float y1 = y * cosX - z * sinX;
        float z1 = y * sinX + z * cosX;

        // Obrót wokół osi Y
        float x2 = x * cosY + z1 * sinY;
        float z2 = -x * sinY + z1 * cosY;

        // Obrót wokół osi Z
        float x3 = x2 * cosZ - y1 * sinZ;
        float y3 = x2 * sinZ + y1 * cosZ;

        // Lekka perspektywa
        float fov = 3.5f;
        float factor = fov / (fov - z2);

        sf::Vector2f screen(
            cubeCenter.x + x3 * scale * factor,
            cubeCenter.y - y3 * scale * factor
        );

        sf::Color col(
            static_cast<uint8_t>(std::clamp(r * 255.0f, 0.0f, 255.0f)),
            static_cast<uint8_t>(std::clamp(g * 255.0f, 0.0f, 255.0f)),
            static_cast<uint8_t>(std::clamp(b * 255.0f, 0.0f, 255.0f))
        );

        return { screen, z2, col };
    };

    // Zakresy przyciętej kostki w zależności od wybranej osi i pozycji przekroju
    float maxR = (sliceAxis == 0) ? sliceValue : 1.0f;
    float maxG = (sliceAxis == 1) ? sliceValue : 1.0f;
    float maxB = (sliceAxis == 2) ? sliceValue : 1.0f;

    // 8 wierzchołków przyciętego prostopadłościanu RGB
    Vec3 v[8] = {
        {0.0f, 0.0f, 0.0f}, {maxR, 0.0f, 0.0f}, {maxR, maxG, 0.0f}, {0.0f, maxG, 0.0f},
        {0.0f, 0.0f, maxB}, {maxR, 0.0f, maxB}, {maxR, maxG, maxB}, {0.0f, maxG, maxB}
    };

    // 6 ścian (indeksy wierzchołków)
    int faceIndices[6][4] = {
        {0, 1, 2, 3}, // Tył (B = 0)
        {4, 5, 6, 7}, // Przód (B = maxB)
        {0, 1, 5, 4}, // Dół (G = 0)
        {3, 2, 6, 7}, // Góra (G = maxG)
        {0, 3, 7, 4}, // Lewa (R = 0)
        {1, 2, 6, 5}  // Prawa (R = maxR)
    };

    struct Face {
        std::array<ProjectedPoint, 4> pts;
        float avgDepth;
    };

    std::vector<Face> faces;
    faces.reserve(6);

    for (int i = 0; i < 6; ++i) {
        Face f;
        float sumZ = 0.0f;
        for (int j = 0; j < 4; ++j) {
            Vec3 corner = v[faceIndices[i][j]];
            f.pts[j] = transformPoint(corner.x, corner.y, corner.z);
            sumZ += f.pts[j].depthZ;
        }
        f.avgDepth = sumZ / 4.0f;
        faces.push_back(f);
    }

    // Sortowanie od najdalszej ściany do najbliższej (Algorytm Malarza)
    std::sort(faces.begin(), faces.end(), [](const Face& a, const Face& b) {
        return a.avgDepth < b.avgDepth;
    });

    // Rysowanie ścian kostki 3D
    for (const auto& f : faces) {
        sf::VertexArray quad(sf::Quads, 4);
        for (int j = 0; j < 4; ++j) {
            quad[j].position = f.pts[j].screenPos;
            quad[j].color = f.pts[j].color;
        }
        window.draw(quad);

        // Obrys krawędzi ściany
        sf::VertexArray border(sf::LineStrip, 5);
        for (int j = 0; j < 5; ++j) {
            border[j].position = f.pts[j % 4].screenPos;
            border[j].color = sf::Color(255, 255, 255, 70);
        }
        window.draw(border);
    }

    // 2. RYSOWANIE PRZEKROJU 2D OBOK KOSTKI (Prawa strona ekranu)
    float sliceBoxSize = 220.0f;
    sf::Vector2f slicePos(960.0f, 290.0f);

    // Wyznaczamy 4 narożniki przekroju 2D w przestrzeni RGB
    sf::Color c00, c10, c11, c01;
    uint8_t fixedVal = static_cast<uint8_t>(sliceValue * 255.0f);

    if (sliceAxis == 0) {
        // Stałe R = sliceValue; Oś X przekroju = B, Oś Y przekroju = G
        c00 = sf::Color(fixedVal, 255, 0);   // Lewy górny (G=1, B=0)
        c10 = sf::Color(fixedVal, 255, 255); // Prawy górny (G=1, B=1)
        c11 = sf::Color(fixedVal, 0, 255);   // Prawy dolny (G=0, B=1)
        c01 = sf::Color(fixedVal, 0, 0);     // Lewy dolny (G=0, B=0)
    } else if (sliceAxis == 1) {
        // Stałe G = sliceValue; Oś X przekroju = R, Oś Y przekroju = B
        c00 = sf::Color(0, fixedVal, 255);
        c10 = sf::Color(255, fixedVal, 255);
        c11 = sf::Color(255, fixedVal, 0);
        c01 = sf::Color(0, fixedVal, 0);
    } else {
        // Stałe B = sliceValue; Oś X przekroju = R, Oś Y przekroju = G
        c00 = sf::Color(0, 255, fixedVal);
        c10 = sf::Color(255, 255, fixedVal);
        c11 = sf::Color(255, 0, fixedVal);
        c01 = sf::Color(0, 0, fixedVal);
    }

    sf::VertexArray sliceQuad(sf::Quads, 4);
    sliceQuad[0] = sf::Vertex(slicePos, c00);
    sliceQuad[1] = sf::Vertex({ slicePos.x + sliceBoxSize, slicePos.y }, c10);
    sliceQuad[2] = sf::Vertex({ slicePos.x + sliceBoxSize, slicePos.y + sliceBoxSize }, c11);
    sliceQuad[3] = sf::Vertex({ slicePos.x, slicePos.y + sliceBoxSize }, c01);
    window.draw(sliceQuad);

    // Biała ramka wokół widoku przekroju
    sf::RectangleShape frame(sf::Vector2f(sliceBoxSize, sliceBoxSize));
    frame.setPosition(slicePos);
    frame.setFillColor(sf::Color::Transparent);
    frame.setOutlineColor(sf::Color::White);
    frame.setOutlineThickness(2.0f);
    window.draw(frame);

    // Etykieta opisowa przekroju rysowana przez ImGui DrawList
    ImDrawList* drawList = ImGui::GetBackgroundDrawList();
    const char* axisNames[3] = { "R", "G", "B" };
    char label[64];
    std::snprintf(label, sizeof(label), "Przekroj 2D (Os %s = %.2f)", axisNames[sliceAxis], sliceValue);
    drawList->AddText(ImVec2(slicePos.x, slicePos.y - 24.0f), IM_COL32(255, 255, 255, 255), label);
}