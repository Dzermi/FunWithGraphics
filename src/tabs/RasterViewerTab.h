#pragma once
#include "ITab.h"
#include <string>
#include <SFML/Graphics.hpp>
#include "graphics/RasterImage.h"

class RasterViewerTab : public ITab {
private:
    RasterImage currentRaster;
    sf::Texture rasterTexture;
    sf::Sprite rasterSprite;
    bool hasRasterLoaded = false;

    char ppmPathBuffer[256] = "test_p3.ppm";
    std::string ppmStatusMessage = "";
    bool ppmLoadError = false;
    int jpegQuality = 90;

    // Kamera: Zoom & Pan
    sf::View imageView;
    float zoomLevel = 1.0f;
    bool isPanning = false;
    sf::Vector2i panStartPixelPos;

public:
    RasterViewerTab() = default;
    ~RasterViewerTab() override = default;

    void Init() override;
    void ProcessEvent(const sf::Event& event, const sf::RenderWindow& window) override;
    void RenderUI() override;
    void RenderScene(sf::RenderWindow& window) override;

    // Pomocnicza metoda pozwalająca zresetować lub zaktualizować rozmiar widoku kamery przy zmianie rozmiaru okna
    void HandleResize(const sf::Vector2u& newSize);
};