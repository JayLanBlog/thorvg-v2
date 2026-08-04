// assets/charts.js
(function() {
  var style = getComputedStyle(document.documentElement);
  var accent = style.getPropertyValue('--accent').trim();
  var accent2 = style.getPropertyValue('--accent2').trim();
  var ink = style.getPropertyValue('--ink').trim();
  var muted = style.getPropertyValue('--muted').trim();
  var rule = style.getPropertyValue('--rule').trim();
  var bg2 = style.getPropertyValue('--bg2').trim();
  var bg = style.getPropertyValue('--bg').trim();
  var success = style.getPropertyValue('--success').trim();
  var warning = style.getPropertyValue('--warning').trim();

  // ========== Chart 1: Radar ==========
  var radarChart = echarts.init(document.getElementById('chart-radar'), null, { renderer: 'svg' });
  radarChart.setOption({
    animation: false,
    legend: {
      data: ['ThorVG', 'Taichi'],
      bottom: 0,
      textStyle: { color: muted }
    },
    radar: {
      center: ['50%', '48%'],
      radius: '65%',
      indicator: [
        { name: '矢量渲染', max: 100 },
        { name: '物理模拟', max: 100 },
        { name: '粒子系统', max: 100 },
        { name: 'GPU计算', max: 100 },
        { name: '后处理', max: 100 },
        { name: '跨平台', max: 100 },
        { name: 'AOT部署', max: 100 },
        { name: '性能', max: 100 }
      ],
      axisName: { color: muted, fontSize: 11 },
      splitArea: { areaStyle: { color: [bg, bg2] } },
      splitLine: { lineStyle: { color: rule } },
      axisLine: { lineStyle: { color: rule } }
    },
    series: [{
      type: 'radar',
      name: 'ThorVG',
      data: [{ value: [95, 5, 5, 60, 85, 90, 95, 85], name: 'ThorVG' }],
      symbol: 'circle',
      symbolSize: 6,
      lineStyle: { color: accent, width: 2 },
      areaStyle: { color: accent + '22' },
      itemStyle: { color: accent }
    }, {
      type: 'radar',
      name: 'Taichi',
      data: [{ value: [15, 95, 95, 98, 10, 85, 80, 90], name: 'Taichi' }],
      symbol: 'circle',
      symbolSize: 6,
      lineStyle: { color: accent2, width: 2 },
      areaStyle: { color: accent2 + '22' },
      itemStyle: { color: accent2 }
    }],
    tooltip: { appendToBody: true }
  });
  window.addEventListener('resize', function() { radarChart.resize(); });

  // ========== Chart 2: Memory Bandwidth ==========
  var memChart = echarts.init(document.getElementById('chart-memory'), null, { renderer: 'svg' });
  memChart.setOption({
    animation: false,
    tooltip: {
      trigger: 'axis',
      appendToBody: true,
      axisPointer: { type: 'shadow' }
    },
    legend: {
      data: ['CPU→GPU拷贝', 'GPU计算', 'GPU渲染', '同步开销'],
      bottom: 0,
      textStyle: { color: muted }
    },
    grid: { left: '3%', right: '4%', bottom: '15%', top: '10%', containLabel: true },
    xAxis: {
      type: 'category',
      data: ['L1 松耦合', 'L2 Vulkan互操作', 'L3 统一调度'],
      axisLabel: { color: muted },
      axisLine: { lineStyle: { color: rule } }
    },
    yAxis: {
      type: 'value',
      name: '耗时 (ms)',
      nameTextStyle: { color: muted },
      axisLabel: { color: muted },
      splitLine: { lineStyle: { color: rule } },
      axisLine: { lineStyle: { color: rule } }
    },
    series: [
      {
        name: 'CPU→GPU拷贝',
        type: 'bar',
        stack: 'total',
        data: [12, 0.5, 0.2],
        itemStyle: { color: accent2 + 'cc' }
      },
      {
        name: 'GPU计算',
        type: 'bar',
        stack: 'total',
        data: [8, 8, 6],
        itemStyle: { color: accent }
      },
      {
        name: 'GPU渲染',
        type: 'bar',
        stack: 'total',
        data: [6, 5, 4],
        itemStyle: { color: success }
      },
      {
        name: '同步开销',
        type: 'bar',
        stack: 'total',
        data: [2, 1.5, 0.8],
        itemStyle: { color: warning }
      }
    ]
  });
  window.addEventListener('resize', function() { memChart.resize(); });

})();