#pragma once
#include "Includes.h"
#include "Vectors.h"
#include "SimCFG.h"

class Renderer {
private:
	double m_width;
	double m_height;
    std::chrono::time_point<std::chrono::steady_clock> startTime;
public:
	Renderer(double width, double height) : m_width(width), m_height(height) {
        startTime = std::chrono::steady_clock::now();
    }


    sf::Color getColorByMagnitude(double magnitude) {
        if (magnitude < 0.5) {
            // Cyan
			return sf::Color(0, 255, 255);
        }
        else if (magnitude < 1.5) {
            // Green
            return sf::Color(0, 255, 0);
        }
        else if (magnitude < 3.0) {
            // Yellow
            return sf::Color(255, 255, 0);
        }
        else {
            // Red
			return sf::Color(255, 0, 0);
        }
    }
	
	// Convert rect coords to SFML screen coords
	sf::Vector2f toScreen(double x, double y) {
        x = (x + (Config::gridSizeX / 2.0f)) / Config::gridSizeX;
		y = (y + (Config::gridSizeY / 2.0f)) / Config::gridSizeY;
		return sf::Vector2f(x * m_width, -(y * m_height) + m_height);
	}

    void drawArrow(sf::RenderWindow& window, sf::Vector2f start, sf::Vector2f end, sf::Color color, sf::Vector2f direction) {
        // Draw main line
        sf::Vertex line[] = {
            sf::Vertex(start, color),
            sf::Vertex(end, color)
		};

        window.draw(line, 2, sf::Lines);

        const float arrowHeadSize = 10.f;
        // Create triangle for arrowhead
        sf::Vertex triangle[] = {
            // Make middle point at the end
            sf::Vertex(end + direction , color),
			// Go backwards by the direction vector, find the perpendicular vector by swapping x and y and negating one, then scale by arrow head size
            sf::Vertex(end - direction * arrowHeadSize + sf::Vector2f(-direction.y, direction.x) * (arrowHeadSize / 2.f), color),
            sf::Vertex(end - direction * arrowHeadSize - sf::Vector2f(-direction.y, direction.x) * (arrowHeadSize / 2.f), color)
		};
		window.draw(triangle, 3, sf::Triangles);
	}

	void renderVectorField(const VectorEquation& fieldVectors, sf::RenderWindow& window) {
        for (const Vector2D& vector : fieldVectors.m_fieldVectors) {

            // Prevent null vectors from being rendered
			if (vector.magnitude < 0.01f) continue;

            sf::Vector2f start = toScreen(vector.x, vector.y);

            const float scale = 12.f;

			// Cos is the x component and sin is the y component, but negate sin because of screen coords
            sf::Vector2f direction(std::cos(vector.direction), -std::sin(vector.direction));

            // Scale by length and some constant for visibilty
            float length = std::clamp(vector.magnitude * scale, 10.0, 30.0);

            // End coordinate is the start + direction scaled by length
            sf::Vector2f end = start + direction * length;

			sf::Color color = getColorByMagnitude(vector.magnitude);

			drawArrow(window, start, end, color, direction);
        }
	}


    void renderGrid(sf::RenderWindow& window) {
		if (!Config::showGrid) return;

        const int linesX = static_cast<int>(Config::gridSizeX);
        const int linesY = static_cast<int>(Config::gridSizeY);

	    const sf::Color lightGrey = sf::Color(50, 50, 50);

        // Remember lines x and y are the total numbers from -a -> a, so divide by 2

        // From negatie to positve 
        for (int i = -linesX / 2; i <= linesX / 2; ++i) {
            sf::Vertex line[] = {
                // Start/end
                sf::Vertex(toScreen(i, -1 * Config::gridSizeY / 2), lightGrey),
                sf::Vertex(toScreen(i, Config::gridSizeY / 2), lightGrey)
            };
            window.draw(line, 2, sf::Lines);
		}


        for (int i = -linesY / 2; i <= linesY / 2; ++i) {
            sf::Vertex line[] = {
                // Start/end
                sf::Vertex(toScreen(-1 * Config::gridSizeX / 2, i), lightGrey),
                sf::Vertex(toScreen(Config::gridSizeX / 2, i), lightGrey)
            };
            window.draw(line, 2, sf::Lines);
        }
    }


    void renderParticles(const std::vector<Particle>& particles, sf::RenderWindow& window) {
        for (const Particle& currentParticle : particles) {

            if (Config::showTrails && currentParticle.history.size() > 1) {
                std::vector<sf::Vertex> trailVertices;

                for (size_t i = 0; i < currentParticle.history.size(); ++i) {
                    sf::Vector2f screenPos = toScreen(currentParticle.history[i].first, currentParticle.history[i].second);

                    // Fade out the trail based on how far back in history it is
                    sf::Uint8 alpha = static_cast<sf::Uint8>(255.0f * (1.0f - (static_cast<float>(i) / currentParticle.history.size())));
                    trailVertices.push_back(sf::Vertex(screenPos, sf::Color(255, 255, 255, alpha)));
                }
                window.draw(&trailVertices[0], trailVertices.size(), sf::LineStrip);
            }

            sf::CircleShape circle(4.0f);
            circle.setFillColor(sf::Color::White);
            sf::Vector2f screenPos = toScreen(currentParticle.x, currentParticle.y);
            // Center the circle on the coordinate
            circle.setPosition(screenPos.x - 4.0f, screenPos.y - 4.0f);
            window.draw(circle);
        }
    }


    void renderPath(const std::vector<std::pair<double, double>>& path, sf::RenderWindow& window) {
        if (path.size() < 2) return;
        std::vector<sf::Vertex> vertices;
        for (const auto& point : path) {
            vertices.push_back(sf::Vertex(toScreen(point.first, point.second), sf::Color::Magenta));
        }
        window.draw(&vertices[0], vertices.size(), sf::LineStrip);
    }

    void renderInteractionIndicator(sf::RenderWindow& window, sf::Vector2i mousePos) {
        auto now = std::chrono::steady_clock::now();
        float elapsed = std::chrono::duration<float>(now - startTime).count();

        float pulse = (std::sin(elapsed * 5.0f) + 1.0f) / 2.0f;

        float radius = 7.0f + (pulse * 5.0f);
        sf::CircleShape indicator(radius);
        indicator.setOrigin(radius, radius); // Center it on the mouse
        indicator.setPosition(static_cast<float>(mousePos.x), static_cast<float>(mousePos.y));

        sf::Color pulseColor(255, 0, 255, static_cast<sf::Uint8>(100 + (pulse * 100)));
        indicator.setFillColor(pulseColor);
        indicator.setOutlineColor(sf::Color::Magenta);
        indicator.setOutlineThickness(1.0f);

        window.draw(indicator);
    }
};