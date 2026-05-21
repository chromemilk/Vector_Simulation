#pragma once
#include "Includes.h"
#include <string>
#include <fstream>
#include <sstream>
#include <vector>

namespace AnalysisSaver {

	std::string getTimestamp() {
		auto now = std::chrono::system_clock::now();
		std::time_t now_c = std::chrono::system_clock::to_time_t(now);
		char buf[20];
		tm timeinfo;
		localtime_s(&timeinfo, &now_c);
		strftime(buf, sizeof(buf), "%Y%m%d_%H%M%S", &timeinfo);
		return std::string(buf);
	}

	void writeSummary(double gridXSize, double gridYSize, std::tuple<double, double, double> curl, bool conservative, std::string eq1, std::string eq2) {
		std::ofstream outFile("configs.txt", std::ios::app); // Open in append mode

		if (!outFile.good()) {
			MessageBoxA(0, "Failed to open configs.txt", "Error", MB_ICONERROR);
			return;
		}

		if (outFile.is_open()) {
			outFile << "[CONFIG_" << getTimestamp() << "]" << std::endl;
			outFile << "P(x,y)=" << eq1 << std::endl;
			outFile << "Q(x,y)=" << eq2 << std::endl;
			outFile << "GridX=" << gridXSize << std::endl;
			outFile << "GridY=" << gridYSize << std::endl;
			outFile << "Conservative=" << (conservative ? "1" : "0") << std::endl;
			outFile << "CurlX=" << std::get<0>(curl) << std::endl;
			outFile << "CurlY=" << std::get<1>(curl) << std::endl;
			outFile << "CurlZ=" << std::get<2>(curl) << std::endl;
			outFile << "[END]" << std::endl << std::endl;
			outFile.close();
		}
	}

	std::vector<std::string> loadLatestField() {
		std::ifstream inFile("configs.txt");
		std::string eq1 = "";
		std::string eq2 = "";

		if (!inFile.good()) {
			MessageBoxA(0, "No configs.txt file found.", "Error", MB_ICONERROR);
			return {};
		}

		if (inFile.is_open()) {
			std::string line;
			// Since it's appended, we just overwrite our local variables until EOF
			// That way we end up with the last block's data
			while (std::getline(inFile, line)) {
				if (line.find("P(x,y)=") == 0) {
					eq1 = line.substr(7); // Length of "P(x,y)="
				}
				else if (line.find("Q(x,y)=") == 0) {
					eq2 = line.substr(7); // Length of "Q(x,y)="
				}
			}
		}
		inFile.close();

		if (eq1.empty() || eq2.empty()) return {};
		return { eq1, eq2 };
	}
}