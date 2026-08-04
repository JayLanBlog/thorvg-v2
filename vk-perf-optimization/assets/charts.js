(function() {
  var style = getComputedStyle(document.documentElement);
  var accent = style.getPropertyValue('--accent').trim();
  var accent2 = style.getPropertyValue('--accent2').trim();
  var ink = style.getPropertyValue('--ink').trim();
  var muted = style.getPropertyValue('--muted').trim();
  var rule = style.getPropertyValue('--rule').trim();
  var bg2 = style.getPropertyValue('--bg2').trim();
  var gradEnd = '#bc8cff';

  // --- Chart 1: Before vs After ---
  var chart1 = echarts.init(document.getElementById('chart-before-after'), null, { renderer: 'svg' });
  chart1.setOption({
    color: [muted, accent],
    tooltip: { trigger: 'axis', appendToBody: true },
    legend: { data: ['优化前 VK', '优化后 VK'], textStyle: { color: muted }, bottom: 0 },
    grid: { left: 90, right: 30, top: 20, bottom: 40 },
    animation: false,
    xAxis: { type: 'category', data: ['Shapes (300)', 'Gradients (48)', 'Paths (80)'], axisLabel: { color: muted }, axisLine: { lineStyle: { color: rule } } },
    yAxis: { type: 'value', name: 'FPS', nameTextStyle: { color: muted }, axisLabel: { color: muted }, splitLine: { lineStyle: { color: rule } } },
    series: [
      { name: '优化前 VK', type: 'bar', data: [417.8, 1626.4, 1263.3], label: { show: true, position: 'top', color: muted, formatter: '{c}' } },
      { name: '优化后 VK', type: 'bar', data: [2475.2, 4969.3, 4449.1], label: { show: true, position: 'top', color: accent, fontWeight: 'bold', formatter: '{c}' } }
    ]
  });
  window.addEventListener('resize', function() { chart1.resize(); });

  // --- Chart 2: Three backends comparison ---
  var chart2 = echarts.init(document.getElementById('chart-backends'), null, { renderer: 'svg' });
  chart2.setOption({
    color: ['#8b949e', '#3fb950', accent],
    tooltip: { trigger: 'axis', appendToBody: true },
    legend: { data: ['SW', 'GL', 'VK'], textStyle: { color: muted }, bottom: 0 },
    grid: { left: 80, right: 30, top: 20, bottom: 40 },
    animation: false,
    xAxis: { type: 'category', data: ['Shapes', 'Gradients', 'Paths'], axisLabel: { color: muted }, axisLine: { lineStyle: { color: rule } } },
    yAxis: { type: 'value', name: 'FPS', nameTextStyle: { color: muted }, axisLabel: { color: muted }, splitLine: { lineStyle: { color: rule } } },
    series: [
      { name: 'SW', type: 'bar', data: [439.2, 423.0, 394.4], label: { show: true, position: 'top', color: muted, formatter: '{c}' } },
      { name: 'GL', type: 'bar', data: [1004.3, 1620.4, 1382.4], label: { show: true, position: 'top', color: '#3fb950', formatter: '{c}' } },
      { name: 'VK', type: 'bar', data: [2475.2, 4969.3, 4449.1], label: { show: true, position: 'top', color: accent, fontWeight: 'bold', formatter: '{c}' } }
    ]
  });
  window.addEventListener('resize', function() { chart2.resize(); });
})();
