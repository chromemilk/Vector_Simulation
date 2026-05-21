#pragma once

#include "Includes.h"

namespace Config {
	// Prevent multiple definitons
	inline std::string fieldEquation = "";

	inline double gridSizeX = 10;
	inline double gridSizeY = 10;

	inline bool showGrid = false;

    inline double stepSizeH = 0.001;

    inline bool enableParticles = false;
    inline int solverType = 2; // 0 = Euler, 1 = Midpoint, 2 = RK4

    inline double currentLineIntegral = 0.0;
    inline std::vector<std::pair<double, double>> integrationPath;

    inline bool autoParameterize = true; // True = Freehand draw, False = Equation driven
    inline double paramTStart = 0.0;
    inline double paramTEnd = 6.28; // 2 * PI
    inline double paramStep = 0.1;

    inline double timeStep = 0.016;
    inline bool showTrails = true;
    inline int trailLength = 50;
    inline bool continuousFlow = false; 

}
