% lc_correction_demo.m
% Companion script to demonstrate how an opposing correction flattens
% a simulated 20x20 wavefront profile across a circular pupil.

clear; clc; close all;

gridSize = 20;
prescriptionD = 1.0;   % Matches default prescriptionSlider value
noiseDB = 0.0;         % Matches default noiseSlider value (0 to 50 dB)
csvPath = 'baseline_matrix.csv';  % Switch to 'astigmatism_matrix.csv' to compare

if ~isfile(csvPath)
    error('Could not find %s. Run MATLAB from the matlab/ folder.', csvPath);
end

rawMatrix = readmatrix(csvPath);
if ~isequal(size(rawMatrix), [gridSize, gridSize])
    error('Expected a %dx%d matrix in %s.', gridSize, gridSize, csvPath);
end

% Build circular pupil mask matching the C++ grid geometry
center = gridSize / 2.0;
radius = gridSize / 2.0;
pupilMask = false(gridSize, gridSize);
for i = 1:gridSize
    for j = 1:gridSize
        dx = (j - 1) - center + 0.5;
        dy = (i - 1) - center + 0.5;
        if (dx^2 + dy^2) <= (radius^2)
            pupilMask(i, j) = true;
        end
    end
end

% Scale wavefront by prescription and add optional noise
noiseStdDev = 0.0;
if noiseDB > 0.0
    noiseStdDev = noiseDB / 50.0;
end

wavefront = rawMatrix * prescriptionD + noiseStdDev * randn(gridSize, gridSize);
wavefront(~pupilMask) = NaN;

% Ideal opposing correction and resulting residual
opposingCorrection = -wavefront;
residualWavefront = wavefront + opposingCorrection;
residualWavefront(pupilMask) = 0.0;

% Summary metrics across active pupil cells
avgBefore = mean(abs(wavefront(pupilMask)), 'omitnan');
avgCorrection = mean(abs(opposingCorrection(pupilMask)), 'omitnan');
avgAfter = mean(abs(residualWavefront(pupilMask)), 'omitnan');

fprintf('Profile: %s | Prescription: %.2f D | Noise: %.1f dB\n', csvPath, prescriptionD, noiseDB);
fprintf('Avg |Wavefront Before|: %.4f\n', avgBefore);
fprintf('Avg |Opposing Correction|: %.4f\n', avgCorrection);
fprintf('Avg |Residual After|: %.4f\n', avgAfter);

% Plot Before, Opposing Correction, and After
figure('Name', 'Adaptive Optics Opposing Correction Demo', 'Color', 'w');

subplot(1, 3, 1);
imagesc(wavefront, [-7, 7]);
axis equal tight;
colorbar;
title('1. Wavefront (Before)');
xlabel('X Grid'); ylabel('Y Grid');

subplot(1, 3, 2);
imagesc(opposingCorrection, [-7, 7]);
axis equal tight;
colorbar;
title('2. Opposing LC Correction');
xlabel('X Grid'); ylabel('Y Grid');

subplot(1, 3, 3);
imagesc(residualWavefront, [-7, 7]);
axis equal tight;
colorbar;
title('3. Residual (After)');
xlabel('X Grid'); ylabel('Y Grid');
