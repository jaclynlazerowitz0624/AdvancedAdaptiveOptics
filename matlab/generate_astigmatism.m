clear; clc;

n = 20;
[gx, gy] = meshgrid(linspace(-1, 1, n));

	astig_grid = 2.5 * (gx.^2 - gy.^2) + 0.5 * sin(pi * gx);

csvwrite('astigmatism_matrix.csv', astig_grid);
disp('Saved astigmatism_matrix.csv');
