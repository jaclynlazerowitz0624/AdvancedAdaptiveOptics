% run_ekf_validation.m
% Validates the Extended Kalman Filter (EKF) against the baseline CSV matrix

function run_ekf_validation(csvPath, noiseDB, steps)
    if nargin < 1, csvPath = 'baseline_matrix.csv'; end
    if nargin < 2, noiseDB = 35; end
    if nargin < 3, steps = 25; end

    trueMatrix = readmatrix(csvPath);
    [rows, cols] = size(trueMatrix);

    % EKF parameters (matched to C++ engine)
    Q = 0.02;
    noiseStd = noiseDB / 50.0;
    R = max(0.001, noiseStd^2);

    xHat = zeros(rows, cols);
    P = ones(rows, cols);

    rawRMSE = zeros(1, steps);
    ekfRMSE = zeros(1, steps);

    for k = 1:steps
        % Nonlinear sensor measurement: z = sin(x_true) + noise
        z = sin(trueMatrix) + noiseStd * randn(rows, cols);

        % Predict
        pPred = P + Q;

        % Nonlinear measurement prediction and analytical Jacobian
        hPred = sin(xHat);
        H = cos(xHat);

        % Per-cell EKF update
        S = (H .* pPred .* H) + R;
        K = (pPred .* H) ./ S;

        xHat = xHat + K .* (z - hPred);
        P = (1 - K .* H) .* pPred;

        % Track error over time
        rawRMSE(k) = sqrt(mean((z(:) - sin(trueMatrix(:))).^2));
        ekfRMSE(k) = sqrt(mean((xHat(:) - trueMatrix(:)).^2));
    end

    % Verify analytical Jacobian vs finite difference at a sample point
    testX = 0.7;
    epsVal = 1e-6;
    numJ = (sin(testX + epsVal) - sin(testX - epsVal)) / (2 * epsVal);
    anaJ = cos(testX);
    fprintf('Jacobian check | Analytical: %.6f | Numerical: %.6f | Diff: %.2e\n', ...
            anaJ, numJ, abs(anaJ - numJ));

    % Plot convergence
    figure;
    plot(1:steps, rawRMSE, 'r--', 'LineWidth', 1.5); hold on;
    plot(1:steps, ekfRMSE, 'b-', 'LineWidth', 2);
    xlabel('EKF Step (C Key Press)');
    ylabel('RMSE');
    title(sprintf('EKF Convergence at %.0f dB Noise', noiseDB));
    legend('Measurement Noise RMSE', 'EKF Estimate RMSE');
    grid on;
end
