#pragma once
#include <SFML/Graphics.hpp>

class ITab {
public:
    virtual ~ITab() = default;

    // Metoda inicjalizująca zasoby zakładki
    virtual void Init() = 0;

    // Obsługa zdarzeń SFML specyficznych dla danej zakładki
    virtual void ProcessEvent(const sf::Event& event, const sf::RenderWindow& window) = 0;

    // Renderowanie kontrolek GUI w oknie ImGui
    virtual void RenderUI() = 0;

    // Renderowanie elementów 2D/3D na płótnie SFML
    virtual void RenderScene(sf::RenderWindow& window) = 0;
};