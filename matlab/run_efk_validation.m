% Checks how the EKF converges over several steps on a CSV wavefront grid

function run_ekf_validation(csvPath, noiseDB, steps)
    if nargin < 1, csvPath = 'baseline_matrix.csv'; end
    if nargin < 2, noiseDB = 35; end
    if nargin < 3, steps = 25; end

    wf = readmatrix(csvPath);
    [nr, nc] = size(wf);

    % Same tuning numbers used in main.cpp so offline checks match the window
    qStep = 0.02;
    sig = noiseDB / 50.0;
    rNoise = max(0.001, sig^2);

    est = zeros(nr, nc);
    pErr = ones(nr, nc);

    measRmse = zeros(1, steps);
    estRmse = zeros(1, steps);

    for k = 1:steps
        % Wrapped sensor reading with random noise added
        obs = sin(wf) + sig * randn(nr, nc);

        pPred = pErr + qStep;
        predObs = sin(est);
        jac = cos(est);

        gain = (pPred .* jac) ./ ((jac .* pPred .* jac) + rNoise);
        est = est + gain .* (obs - predObs);
        pErr = (1 - gain .* jac) .* pPred;

        measRmse(k) = sqrt(mean((obs(:) - sin(wf(:))).^2));
        estRmse(k) = sqrt(mean((est(:) - wf(:)).^2));
    end

    % Quick finite-diff sanity check so we know cos(x) matches d/dx sin(x)
    x0 = 0.7;
    h = 1e-6;
    numGrad = (sin(x0 + h) - sin(x0 - h)) / (2 * h);
    exactGrad = cos(x0);
    fprintf('Jacobian check | Exact: %.6f | Num: %.6f | Diff: %.2e\n', ...
            exactGrad, numGrad, abs(exactGrad - numGrad));

    figure;
    plot(1:steps, measRmse, 'r--', 'LineWidth', 1.5); hold on;
    plot(1:steps, estRmse, 'b-', 'LineWidth', 2);
    xlabel('EKF Step (C Key Press)');
    ylabel('RMSE');
    title(sprintf('EKF Convergence at %.0f dB Noise', noiseDB));
    legend('Measurement Noise RMSE', 'EKF Estimate RMSE');
    grid on;
end
