% Quick test script to check opposing correction behavior offline

clear; clc; close all;

n = 20;
rx = 1.0;
ndb = 0.0;
fname = 'baseline_matrix.csv';

if ~isfile(fname)
    error('Missing %s - run from matlab/ folder.', fname);
end

d = readmatrix(fname);
if ~isequal(size(d), [n, n])
    error('Bad grid size in %s.', fname);
end

c0 = n / 2.0;
r_max = n / 2.0;
mask = false(n, n);
for r = 1:n
    for c = 1:n
        if ((c - 1 - c0 + 0.5)^2 + (r - 1 - c0 + 0.5)^2) <= r_max^2
            mask(r, c) = true;
        end
    end
end

sig = 0;
if ndb > 0, sig = ndb / 50.0; end

w_pre = d * rx + sig * randn(n, n);
w_pre(~mask) = NaN;

w_fix = -w_pre;
w_post = w_pre + w_fix;
w_post(mask) = 0;

fprintf('Profile: %s | Rx: %.2f D | Noise: %.1f dB\n', fname, rx, ndb);
fprintf('Avg |Before|: %.4f\n', mean(abs(w_pre(mask)), 'omitnan'));
fprintf('Avg |Correction|: %.4f\n', mean(abs(w_fix(mask)), 'omitnan'));
fprintf('Avg |After|: %.4f\n', mean(abs(w_post(mask)), 'omitnan'));

figure('Name', 'Adaptive Optics Opposing Correction Demo', 'Color', 'w');
subplot(1, 3, 1); imagesc(w_pre, [-7, 7]); axis equal tight; colorbar;
title('1. Wavefront (Before)'); xlabel('X Grid'); ylabel('Y Grid');

subplot(1, 3, 2); imagesc(w_fix, [-7, 7]); axis equal tight; colorbar;
title('2. Opposing LC Correction'); xlabel('X Grid'); ylabel('Y Grid');

subplot(1, 3, 3); imagesc(w_post, [-7, 7]); axis equal tight; colorbar;
title('3. Residual (After)'); xlabel('X Grid'); ylabel('Y Grid');
