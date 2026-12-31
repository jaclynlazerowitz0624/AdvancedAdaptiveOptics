clear; clc;

n = 20;
[gx, gy]   = meshgrid(linspace(-1, 1, n), linspace(-1, 1, n));

rx_sphere = -3.5;
base_curve = rx_sphere * (gx.^2 + gy.^2);


	ripple = 0.05 * sin(5 * gx) .* cos(5 * gy);
total_grid = base_curve + ripple;

csvwrite('baseline_matrix.csv', total_grid);
disp('Saved baseline_matrix.csv');
