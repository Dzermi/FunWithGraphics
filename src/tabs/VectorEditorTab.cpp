#include "VectorEditorTab.h"
#include <imgui.h>
#include <algorithm>
#include <cmath>

#include "graphics/shapes/Rectangle.h"
#include "graphics/shapes/Circle.h"
#include "graphics/shapes/Line.h"
#include "graphics/SceneSerializer.h"

void VectorEditorTab::Init() {
    // Ewentualna inicjalizacja początkowych obiektów sceny
}

void VectorEditorTab::ProcessEvent(const sf::Event& event, const sf::RenderWindow& window) {
    sf::View defaultView = window.getDefaultView();

    // 1. WCIŚNIĘCIE MYSZY
    if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left) {
        sf::Vector2f mousePos = window.mapPixelToCoords(
            sf::Vector2i(event.mouseButton.x, event.mouseButton.y), defaultView
        );

        if (currentMode == EditorMode::SelectAndMove) {
            activeControlPoint = -1;
            isDraggingShape = false;

            if (selectedShape != nullptr) {
                int hitPt = selectedShape->GetHitControlPointIndex(mousePos.x, mousePos.y);
                if (hitPt != -1) {
                    activeControlPoint = hitPt;
                }
            }

            if (activeControlPoint == -1) {
                selectedShape = nullptr;
                for (auto it = shapes.rbegin(); it != shapes.rend(); ++it) {
                    if ((*it)->Contains(mousePos.x, mousePos.y)) {
                        selectedShape = it->get();
                        isDraggingShape = true;
                        lastVectorMousePos = mousePos;
                        break;
                    }
                }
            }
        } else {
            selectedShape = nullptr;
            isDrawing = true;
            startPoint = mousePos;
        }
    }

    // 2. RUCH MYSZY
    if (event.type == sf::Event::MouseMoved) {
        sf::Vector2f currentMousePos = window.mapPixelToCoords(
            sf::Vector2i(event.mouseMove.x, event.mouseMove.y), defaultView
        );

        if (currentMode == EditorMode::SelectAndMove) {
            if (selectedShape != nullptr && activeControlPoint != -1) {
                selectedShape->MoveControlPoint(activeControlPoint, currentMousePos);
            } else if (selectedShape != nullptr && isDraggingShape) {
                float deltaX = currentMousePos.x - lastVectorMousePos.x;
                float deltaY = currentMousePos.y - lastVectorMousePos.y;
                selectedShape->Move(deltaX, deltaY);
                lastVectorMousePos = currentMousePos;
            }
        } else if (isDrawing) {
            if (currentMode == EditorMode::DrawRectangle) {
                float left = std::min(startPoint.x, currentMousePos.x);
                float top = std::min(startPoint.y, currentMousePos.y);
                float width = std::abs(currentMousePos.x - startPoint.x);
                float height = std::abs(currentMousePos.y - startPoint.y);
                previewShape = std::make_unique<Rectangle>(left, top, width, height);
            } else if (currentMode == EditorMode::DrawCircle) {
                float dx = currentMousePos.x - startPoint.x;
                float dy = currentMousePos.y - startPoint.y;
                float radius = std::sqrt(dx * dx + dy * dy);
                previewShape = std::make_unique<Circle>(startPoint.x - radius, startPoint.y - radius, radius);
            } else if (currentMode == EditorMode::DrawLine) {
                previewShape = std::make_unique<Line>(startPoint.x, startPoint.y, currentMousePos.x, currentMousePos.y);
            }
        }
    }

    // 3. ZWOLNIENIE MYSZY
    if (event.type == sf::Event::MouseButtonReleased && event.mouseButton.button == sf::Mouse::Left) {
        if (currentMode == EditorMode::SelectAndMove) {
            isDraggingShape = false;
            activeControlPoint = -1;
        } else if (isDrawing) {
            if (previewShape) {
                selectedShape = previewShape.get();
                shapes.push_back(std::move(previewShape));
                previewShape = nullptr;
            }
            isDrawing = false;
        }
    }
}

void VectorEditorTab::RenderUI() {
    ImGui::Text("Narzedzia myszy:");
    int modeInt = static_cast<int>(currentMode);
    ImGui::RadioButton("Zaznacz / Przesun / Skaluj", &modeInt, 0);
    ImGui::RadioButton("Rysuj Prostokat", &modeInt, 1);
    ImGui::RadioButton("Rysuj Okrag", &modeInt, 2);
    ImGui::RadioButton("Rysuj Linie", &modeInt, 3);
    currentMode = static_cast<EditorMode>(modeInt);

    ImGui::Separator();

    if (selectedShape != nullptr) {
        selectedShape->RenderInspectorUI();
        if (ImGui::Button("Usun zaznaczony obiekt")) {
            shapes.erase(
                std::remove_if(shapes.begin(), shapes.end(),
                    [this](const std::unique_ptr<Shape>& s) { return s.get() == selectedShape; }),
                shapes.end()
            );
            selectedShape = nullptr;
        }
    } else {
        ImGui::TextDisabled("Brak zaznaczenia");
    }

    ImGui::Separator();

    if (ImGui::CollapsingHeader("Dodaj Prostokat")) {
        ImGui::InputFloat2("X, Y##rect", &rectInput[0]);
        ImGui::InputFloat2("W, H##rect", &rectInput[2]);
        if (ImGui::Button("Wstaw Prostokat")) {
            shapes.push_back(std::make_unique<Rectangle>(rectInput[0], rectInput[1], rectInput[2], rectInput[3]));
            selectedShape = shapes.back().get();
        }
    }

    if (ImGui::CollapsingHeader("Dodaj Okrag")) {
        ImGui::InputFloat2("X, Y##circ", &circleInput[0]);
        ImGui::InputFloat("Promien##circ", &circleInput[2]);
        if (ImGui::Button("Wstaw Okrag")) {
            shapes.push_back(std::make_unique<Circle>(circleInput[0], circleInput[1], circleInput[2]));
            selectedShape = shapes.back().get();
        }
    }

    if (ImGui::CollapsingHeader("Dodaj Linie")) {
        ImGui::InputFloat2("X1, Y1##line", &lineInput[0]);
        ImGui::InputFloat2("X2, Y2##line", &lineInput[2]);
        if (ImGui::Button("Wstaw Linie")) {
            shapes.push_back(std::make_unique<Line>(lineInput[0], lineInput[1], lineInput[2], lineInput[3]));
            selectedShape = shapes.back().get();
        }
    }

    ImGui::Separator();

    ImGui::InputText("Plik sceny", filenameBuffer, sizeof(filenameBuffer));
    if (ImGui::Button("Zapisz scene")) {
        SceneSerializer::SaveToFile(filenameBuffer, shapes);
    }
    ImGui::SameLine();
    if (ImGui::Button("Wczytaj scene")) {
        selectedShape = nullptr;
        SceneSerializer::LoadFromFile(filenameBuffer, shapes);
    }
}

void VectorEditorTab::RenderScene(sf::RenderWindow& window) {
    for (const auto& shape : shapes) {
        shape->Draw(window);
    }
    if (previewShape) {
        previewShape->Draw(window);
    }
    if (selectedShape != nullptr) {
        selectedShape->DrawControlPoints(window);
    }
}