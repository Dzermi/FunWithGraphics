#pragma once
#include "ITab.h"
#include <SFML/Graphics.hpp>

class ColorSpacesTab : public ITab {
private:
    // Aktywny tryb wprowadzania (0 = RGB, 1 = CMYK)
    int inputModel = 0;

    // Składowe RGB [0 - 255]
    int rgb[3] = { 255, 100, 50 };

    // Składowe CMYK [0.0 - 100.0 %]
    float cmyk[4] = { 0.0f, 60.8f, 80.4f, 0.0f };

    // Sterowanie kostką 3D
    float rotX = 25.0f;
    float rotY = -35.0f;
    float rotZ = 0.0f;

    bool isDraggingCube = false;
    sf::Vector2i lastMousePos;

    // Sterowanie przekrojem kostki
    int sliceAxis = 2;       // 0 = R (X), 1 = G (Y), 2 = B (Z)
    float sliceValue = 1.0f; // Wartość cięcia [0.0 - 1.0]

    void ConvertRgbToCmyk();
    void ConvertCmykToRgb();

public:
    ColorSpacesTab() = default;
    ~ColorSpacesTab() override = default;

    void Init() override;
    void ProcessEvent(const sf::Event& event, const sf::RenderWindow& window) override;
    void RenderUI() override;
    void RenderScene(sf::RenderWindow& window) override;
};