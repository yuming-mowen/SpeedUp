%% 加速比柱状图绘制
clear; clc;

% 加速比数据（来自实验结果）
% 行：SUM / MAX / SORT
% 列：多线程 | SIMD | SIMD+多线程 | 双端Socket
speedup = [
    9.968,   5.985, 21.879, 39.208;   % SUM
    11.27,   5.273, 29.285, 39.322;   % MAX
    6.87,    1.328, 7.973,  11.004    % SORT
];

% 任务类别与优化方式标签
taskNames = {'SUM', 'MAX', 'SORT'};
methodNames = {'Multi-thread', 'SIMD', 'SIMD + Thread', 'Dual Socket'};

% 绘制分组柱状图
figure;
bar(speedup, 'grouped');
grid on;

% 坐标轴与标题
xlabel('算法种类');
ylabel('加速比');
title('不同算法加速效果对比');

% X 轴刻度
set(gca, 'XTickLabel', taskNames, 'FontSize', 11);

% 图例
legend(methodNames, 'Location', 'northwest');

% 在柱子上标注数值
[numGroups, numBars] = size(speedup);
hold on;
for i = 1:numBars
    x = (1:numGroups) + (i - (numBars+1)/2) * 0.15;
    text(x, speedup(:,i), ...
        num2str(speedup(:,i), '%.2f'), ...
        'HorizontalAlignment', 'center', ...
        'VerticalAlignment', 'bottom', ...
        'FontSize', 9);
end
hold off;
