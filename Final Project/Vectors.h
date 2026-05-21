#pragma once
#include "Includes.h"
#include "SimCFG.h"

// Define a simple Particle struct for the kinematic simulation
struct Particle {
	double x;
	double y;
	int age;
	int maxAge;
	std::deque<std::pair<double, double>> history;
	Particle(double x, double y) : x(x), y(y), age(0) {
		maxAge = 100 + (rand() % 200);
	}
};

struct Vector2D {
	double x;
	double y;
	double vx;
	double vy;
	double magnitude;
	double direction;

	Vector2D(double x, double y, double vx, double vy, double magnitude, double direction) : x(x), y(y), vx(vx), vy(vy), magnitude(magnitude), direction(direction) {
	}
};

struct VectorEquation {
	// The way this library works is you create a table, then you can 
	// Pass in variables, expressions, etc, and then it breaks it down into logic you can use
	exprtk::expression<double> m_expression1;
	exprtk::expression<double> m_expression2;

	exprtk::parser<double> m_parser;
	exprtk::symbol_table<double> m_symbolTable;

	double m_evalT = 0.0;
	exprtk::expression<double> m_pathExprX;
	exprtk::expression<double> m_pathExprY;
	exprtk::parser<double> m_pathParser;
	exprtk::symbol_table<double> m_pathSymbolTable;

	std::vector<Vector2D> m_fieldVectors;
	std::vector<Particle> m_particles; // Holds kinematic tracers

	std::tuple<double, double, double> m_curl;
	bool m_conservative = false;

	double m_evalX = 0.0;
	double m_evalY = 0.0;

	// Fill up our table with althe vars and functions so it an parse it 
	void fillSymbolTable() {
		m_symbolTable.add_constants();
		m_symbolTable.add_constant("e", 2.718281828459045);
		m_symbolTable.add_variable("x", m_evalX);
		m_symbolTable.add_variable("y", m_evalY);
		m_symbolTable.add_function("sqrt", [](double val) { return std::sqrt(val); });
		m_symbolTable.add_function("atan2", [](double y, double x) { return std::atan2(y, x); });
		m_symbolTable.add_function("sin", [](double val) { return std::sin(val); });
		m_symbolTable.add_function("cos", [](double val) { return std::cos(val); });
		m_symbolTable.add_function("tan", [](double val) { return std::tan(val); });
		m_symbolTable.add_function("log", [](double val) { return std::log(val); });
		m_expression1.register_symbol_table(m_symbolTable);
		m_expression2.register_symbol_table(m_symbolTable);

		m_pathSymbolTable.add_constants();
		m_pathSymbolTable.add_variable("t", m_evalT);
		m_pathSymbolTable.add_constant("e", 2.718281828459045);
		m_pathSymbolTable.add_function("sin", [](double val) { return std::sin(val); });
		m_pathSymbolTable.add_function("cos", [](double val) { return std::cos(val); });
		m_pathSymbolTable.add_function("tan", [](double val) { return std::tan(val); });
		m_pathSymbolTable.add_function("log", [](double val) { return std::log(val); });
		m_pathSymbolTable.add_function("sqrt", [](double val) { return std::sqrt(val); });
		m_pathSymbolTable.add_function("atan2", [](double y, double x) { return std::atan2(y, x); });
		m_pathExprX.register_symbol_table(m_pathSymbolTable);
		m_pathExprY.register_symbol_table(m_pathSymbolTable);
	}

	// Eval vector at point
	void evaluate(double x, double y, double& result1, double& result2) {
		m_evalX = x;
		m_evalY = y;
		result1 = m_expression1.value();
		result2 = m_expression2.value();
	}

	// For use in the main loop when we want to update the equations
	bool updateExpressions(const std::string& eq1, const std::string& eq2) {
		if (!m_parser.compile(eq1, m_expression1)) {
			return false;
		}
		if (!m_parser.compile(eq2, m_expression2)) {
			return false;
		}
		return true;
	}

	bool updatePathExpressions(const std::string& eqX, const std::string& eqY) {
		if (!m_pathParser.compile(eqX, m_pathExprX)) {
			return false;
		}
		if (!m_pathParser.compile(eqY, m_pathExprY)) {
			return false;
		}
		return true;
	}

	std::vector<std::pair<double, double>> generateParameterizedPath(double tStart, double tEnd, double step) {
		std::vector<std::pair<double, double>> path;
		for (m_evalT = tStart; m_evalT <= tEnd; m_evalT += step) {
			path.push_back({ m_pathExprX.value(), m_pathExprY.value() });
		}
		return path;
	}

	void addParticle(double x, double y) {
		m_particles.emplace_back(x, y);
	}

	// Generate the vector field by evaluating the equations at each point in the grid
	void generateField(double xMin, double xMax, double yMin, double yMax, double step = 1.0) {
		m_fieldVectors.clear();
		for (double x = xMin; x <= xMax; x += step) {
			for (double y = yMin; y <= yMax; y += step) {
				double vx;
				double vy;
				evaluate(x, y, vx, vy);
				double magnitude = std::sqrt(vx * vx + vy * vy);
				double direction = std::atan2(vy, vx);

				Vector2D fieldVector(x, y, vx, vy, magnitude, direction);
				m_fieldVectors.push_back(fieldVector);
			}
		}
	}

	// Kinematic Particle Solver (Euler, Midpoint, RK4)
	void updateParticles(double dt, int solverType) {
		for (Particle& particle : m_particles) {

			particle.history.push_front({ particle.x, particle.y });
			if (particle.history.size() > Config::trailLength) {
				particle.history.pop_back(); 
			}

			double P1, Q1, P2, Q2, P3, Q3, P4, Q4;

			if (solverType == 0) {
				// First-Order Euler Method
				evaluate(particle.x, particle.y, P1, Q1);
				particle.x += P1 * dt;
				particle.y += Q1 * dt;
			}
			else if (solverType == 1) {
				// Second-Order Midpoint (RK2)
				evaluate(particle.x, particle.y, P1, Q1);
				evaluate(particle.x + P1 * dt / 2.0, particle.y + Q1 * dt / 2.0, P2, Q2);
				particle.x += P2 * dt;
				particle.y += Q2 * dt;
			}
			else {
				// Fourth-Order Runge-Kutta (RK4)
				evaluate(particle.x, particle.y, P1, Q1);
				evaluate(particle.x + P1 * dt / 2.0, particle.y + Q1 * dt / 2.0, P2, Q2);
				evaluate(particle.x + P2 * dt / 2.0, particle.y + Q2 * dt / 2.0, P3, Q3);
				evaluate(particle.x + P3 * dt, particle.y + Q3 * dt, P4, Q4);

				particle.x += (dt / 6.0) * (P1 + 2.0 * P2 + 2.0 * P3 + P4);
				particle.y += (dt / 6.0) * (Q1 + 2.0 * Q2 + 2.0 * Q3 + Q4);
			}
			particle.age++;
		}

		if (Config::continuousFlow) {
			// Remove particles that exceed their max age or fly out of bounds
			m_particles.erase(std::remove_if(m_particles.begin(), m_particles.end(),
				[](const Particle& p) {
					return p.age > p.maxAge ||
						p.x < -Config::gridSizeX || p.x > Config::gridSizeX ||
						p.y < -Config::gridSizeY || p.y > Config::gridSizeY;
				}), m_particles.end());

			while (m_particles.size() < 150) {
				// Spawn randomly within the grid
				double rx = ((double)rand() / RAND_MAX) * Config::gridSizeX - (Config::gridSizeX / 2.0);
				double ry = ((double)rand() / RAND_MAX) * Config::gridSizeY - (Config::gridSizeY / 2.0);
				addParticle(rx, ry);
			}
		}
	}

	// Discrete Line Integration via Midpoint Riemann Sum
	double computeLineIntegral(const std::vector<std::pair<double, double>>& path) {
		if (path.size() < 2) return 0.0;

		double totalWork = 0.0;
		for (size_t i = 0; i < path.size() - 1; ++i) {
			double x1 = path[i].first, y1 = path[i].second;
			double x2 = path[i + 1].first, y2 = path[i + 1].second;

			double midX = (x1 + x2) / 2.0;
			double midY = (y1 + y2) / 2.0;
			double dx = x2 - x1;
			double dy = y2 - y1;

			double P, Q;
			evaluate(midX, midY, P, Q);

			// Dot product F * dr
			totalWork += (P * dx + Q * dy);
		}
		return totalWork;
	}

	// Dynamic Central Difference with adjustable 'h' for Error Profiling
	double evaluatePartialDerivative(double x, double y, bool respectToX, double h) {
		double originalValue;
		double shiftedValue;
		double notEvaluated;

		if (respectToX) {
			evaluate(x + h, y, notEvaluated, shiftedValue);
			evaluate(x - h, y, notEvaluated, originalValue);
		}
		else {
			evaluate(x, y + h, shiftedValue, notEvaluated);
			evaluate(x, y - h, originalValue, notEvaluated);
		}
		return (shiftedValue - originalValue) / (2.0 * h);
	}

	bool isConservative(double hStep) {
		const double epsilon = 0.005; // err threshold 

		// Recall formula from docs
		for (const Vector2D& vector : m_fieldVectors) {

			double dQ_dx = evaluatePartialDerivative(vector.x, vector.y, true, hStep);
			double dP_dy = evaluatePartialDerivative(vector.x, vector.y, false, hStep);

			if (std::abs(dQ_dx - dP_dy) > epsilon) {
				m_curl = std::make_tuple(dQ_dx - dP_dy, 0.0, 0.0);
				return false; // If any curl is found, it 's not conservative bcz it must be zero EVERYWHERE 
			}
		}
		m_curl = std::make_tuple(0.0, 0.0, 0.0);
		return true;
	}
};

inline VectorEquation vectorField;