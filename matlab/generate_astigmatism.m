% Makes a 20x20 astigmatism grid and saves it as a CSV for the C++ app
clear; clc;

n = 20;
[gx, gy] = meshgrid(linspace(-1, 1, n));

% Saddle shape (x^2 - y^2) plus a slight wave along x for an astigmatism test pattern
astig_grid = 2.5 * (gx.^2 - gy.^2) + 0.5 * sin(pi * gx);

csvwrite('astigmatism_matrix.csv', astig_grid);
disp('Saved astigmatism_matrix.csv');
