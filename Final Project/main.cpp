#include "Includes.h"
#include "Vectors.h"	
#include "Renderer.h"
#include "SimCFG.h"

// Helper to convert screen clicks back to math coordinates
std::pair<double, double> screenToMath(int screenX, int screenY, double width, double height) {
    double mathX = (static_cast<double>(screenX) / width) * Config::gridSizeX - (Config::gridSizeX / 2.0);
    double mathY = -((static_cast<double>(screenY) - height) / height) * Config::gridSizeY - (Config::gridSizeY / 2.0);
    return { mathX, mathY };
}

int __stdcall wWinMain(
    HINSTANCE instance,
    HINSTANCE previousInstance,
    PWSTR arguments,
    int commandShow)
{
    vectorField.fillSymbolTable();

    sf::RenderWindow window(sf::VideoMode(800, 800), "VectorSIMEngine");
    Renderer fieldRender(800.0f, 800.0f);

    GUI::CreateHWindow("VectorSIM");
    GUI::CreateDevice();
    GUI::CreateImGui();

    while (GUI::isRunning && window.isOpen())
    {
        sf::Event event;
        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed) {
                window.close();
            }

            if (event.type == sf::Event::MouseButtonPressed) {
                auto mathCoords = screenToMath(event.mouseButton.x, event.mouseButton.y, 800.0, 800.0);

                // Left Click: Draw Path (Only if Freehand mode is active)
                if (event.mouseButton.button == sf::Mouse::Left && !Config::autoParameterize) {
                    Config::integrationPath.push_back(mathCoords);
                    Config::currentLineIntegral = vectorField.computeLineIntegral(Config::integrationPath);
                }
                // Right Click: Spawn Particle (Always active)
                else if (event.mouseButton.button == sf::Mouse::Right) {
                    vectorField.addParticle(mathCoords.first, mathCoords.second);
                }
            }
        }

        GUI::BeginRender();
        GUI::Render();
        GUI::EndRender();

        if (Config::enableParticles) {
            vectorField.updateParticles(Config::timeStep, Config::solverType);
        }

        window.clear(sf::Color(10, 10, 10));

        fieldRender.renderGrid(window);
        fieldRender.renderVectorField(vectorField, window);

        if (Config::enableParticles || !vectorField.m_particles.empty()) {
            fieldRender.renderParticles(vectorField.m_particles, window);
        }

        fieldRender.renderPath(Config::integrationPath, window);

        sf::Vector2i mousePos = sf::Mouse::getPosition(window);

        if (mousePos.x >= 0 && mousePos.x <= 800 && mousePos.y >= 0 && mousePos.y <= 800) {
            // Draw pulsing bubble if in freehand mode
            if (!Config::autoParameterize) {
                fieldRender.renderInteractionIndicator(window, mousePos);
            }
        }

        window.display();
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }

    GUI::DestroyImGui();
    GUI::DestroyDevice();
    GUI::DestroyHWindow();

    return EXIT_SUCCESS;
}