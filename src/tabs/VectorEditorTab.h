#pragma once
#include "ITab.h"
#include <vector>
#include <memory>
#include <string>
#include <SFML/Graphics.hpp>
#include "graphics/shapes/Shape.h"

enum class EditorMode {
    SelectAndMove,
    DrawRectangle,
    DrawCircle,
    DrawLine
};

class VectorEditorTab : public ITab {
private:
    std::vector<std::unique_ptr<Shape>> shapes;
    EditorMode currentMode = EditorMode::SelectAndMove;

    Shape* selectedShape = nullptr;
    bool isDraggingShape = false;
    int activeControlPoint = -1;
    sf::Vector2f lastVectorMousePos;

    bool isDrawing = false;
    sf::Vector2f startPoint;
    std::unique_ptr<Shape> previewShape = nullptr;

    float rectInput[4] = { 450.f, 200.f, 150.f, 100.f };
    float circleInput[3] = { 650.f, 250.f, 60.f };
    float lineInput[4] = { 450.f, 450.f, 750.f, 500.f };
    char filenameBuffer[128] = "scena.txt";

public:
    VectorEditorTab() = default;
    ~VectorEditorTab() override = default;

    void Init() override;
    void ProcessEvent(const sf::Event& event, const sf::RenderWindow& window) override;
    void RenderUI() override;
    void RenderScene(sf::RenderWindow& window) override;
};