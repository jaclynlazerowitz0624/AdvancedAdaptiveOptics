#ifndef MATRIX_LOADER_HPP
#define MATRIX_LOADER_HPP

#include <vector>
#include <string>
#include <fstream>
#include <sstream>
#include <iostream>
#include <cstdio>

class MatrixLoader {
public:
	static std::vector<std::vector<double>> loadCSV(const std::string& path, int sz = 20) {
		std::vector<std::vector<double>> grid(sz, std::vector<double>(sz, 0.0));
		std::ifstream fin(path);

		// Return zeros if the file isn't there instead of crashing right away
		if (!fin.is_open()) {
			printf("Couldn't open %s\n", path.c_str());
			return grid;
		}

		std::string ln;
		int r = 0;
		while (std::getline(fin, ln) && r < sz) {
			std::stringstream s(ln);
			std::string cell;
			int c = 0;
			while (std::getline(s, cell, ',') && c < sz) {
				try {
					grid[r][c] = std::stod(cell);
				} catch (...) {
					grid[r][c] = 0.0;
				}
				c++;
			}
			r++;
		}

		std::cout << "Loaded matrix from " << path << "\n";
		return grid;
	}
};

#endif
