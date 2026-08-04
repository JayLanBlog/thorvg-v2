(function() {
  var style = getComputedStyle(document.documentElement);
  var accent = style.getPropertyValue('--accent').trim();
  var accent2 = style.getPropertyValue('--accent2').trim();
  var ink = style.getPropertyValue('--ink').trim();
  var muted = style.getPropertyValue('--muted').trim();
  var rule = style.getPropertyValue('--rule').trim();
  var bg2 = style.getPropertyValue('--bg2').trim();

  // ============================================
  // Chart 1: Longitudinal — FPS evolution by version
  // ============================================
  var chart1 = echarts.init(document.getElementById('chart-longitudinal'), null, { renderer: 'svg' });
  chart1.setOption({
    animation: false,
    tooltip: { trigger: 'axis', appendToBody: true },
    legend: {
      data: ['Shapes', 'Gradients', 'Paths', '几何平均'],
      bottom: 0,
      textStyle: { color: muted, fontFamily: 'Work Sans' },
      icon: 'roundRect'
    },
    grid: { left: 60, right: 30, top: 30, bottom: 50 },
    xAxis: {
      type: 'category',
      data: ['v1\n(基线)', 'v2\n(BindGroup+Wait)', 'v3\n(PersistMap)', 'v4\n(Barrier)'],
      axisLabel: { color: muted, fontSize: 11, fontFamily: 'JetBrains Mono' },
      axisLine: { lineStyle: { color: rule } }
    },
    yAxis: {
      type: 'value',
      name: 'FPS',
      nameTextStyle: { color: muted },
      axisLabel: { color: muted, fontFamily: 'JetBrains Mono' },
      splitLine: { lineStyle: { color: rule } }
    },
    series: [
      {
        name: 'Shapes', type: 'line',
        data: [1668, 2165, 3152, 3008],
        lineStyle: { color: accent, width: 2 },
        itemStyle: { color: accent },
        symbol: 'circle', symbolSize: 8
      },
      {
        name: 'Gradients', type: 'line',
        data: [1830, 3475, 7277, 4775],
        lineStyle: { color: accent2, width: 2 },
        itemStyle: { color: accent2 },
        symbol: 'circle', symbolSize: 8
      },
      {
        name: 'Paths', type: 'line',
        data: [1584, 5633, 7141, 4942],
        lineStyle: { color: '#f59e0b', width: 2 },
        itemStyle: { color: '#f59e0b' },
        symbol: 'circle', symbolSize: 8
      },
      {
        name: '几何平均', type: 'line',
        data: [1690, 3758, 5856, 5857],
        lineStyle: { color: '#ffffff', width: 3, type: 'dashed' },
        itemStyle: { color: '#ffffff' },
        symbol: 'diamond', symbolSize: 10,
        lineStyle: { color: '#ffffff', width: 3, type: 'dashed' }
      }
    ]
  });
  window.addEventListener('resize', function() { chart1.resize(); });

  // ============================================
  // Chart 2: Cross-backend FPS comparison (bar)
  // ============================================
  var chart2 = echarts.init(document.getElementById('chart-cross'), null, { renderer: 'svg' });
  chart2.setOption({
    animation: false,
    tooltip: { trigger: 'axis', appendToBody: true },
    legend: {
      data: ['SW', 'GL', 'VK'],
      bottom: 0,
      textStyle: { color: muted, fontFamily: 'Work Sans' },
      icon: 'roundRect'
    },
    grid: { left: 60, right: 30, top: 30, bottom: 50 },
    xAxis: {
      type: 'category',
      data: ['Shapes\n(300)', 'Gradients\n(48)', 'Paths\n(80)'],
      axisLabel: { color: muted, fontSize: 12, fontFamily: 'Work Sans' },
      axisLine: { lineStyle: { color: rule } }
    },
    yAxis: {
      type: 'value',
      name: 'FPS',
      nameTextStyle: { color: muted },
      axisLabel: { color: muted, fontFamily: 'JetBrains Mono' },
      splitLine: { lineStyle: { color: rule } }
    },
    series: [
      {
        name: 'SW', type: 'bar',
        data: [305, 324, 304],
        itemStyle: { color: muted },
        barWidth: '22%'
      },
      {
        name: 'GL', type: 'bar',
        data: [762, 991, 751],
        itemStyle: { color: accent },
        barWidth: '22%'
      },
      {
        name: 'VK', type: 'bar',
        data: [3008, 4775, 4942],
        itemStyle: { color: accent2 },
        barWidth: '22%',
        label: {
          show: true,
          position: 'top',
          color: accent2,
          fontFamily: 'JetBrains Mono',
          fontSize: 11,
          fontWeight: 700,
          formatter: '{c}'
        }
      }
    ]
  });
  window.addEventListener('resize', function() { chart2.resize(); });

  // ============================================
  // Chart 3: Speedup ratio vs SW
  // ============================================
  var chart3 = echarts.init(document.getElementById('chart-speedup'), null, { renderer: 'svg' });
  chart3.setOption({
    animation: false,
    tooltip: { trigger: 'axis', appendToBody: true, formatter: function(p) { return p[0].name + '<br/>' + p[0].seriesName + ': ' + p[0].value.toFixed(2) + '×'; } },
    legend: {
      data: ['VK vs SW', 'GL vs SW'],
      bottom: 0,
      textStyle: { color: muted, fontFamily: 'Work Sans' },
      icon: 'roundRect'
    },
    grid: { left: 60, right: 30, top: 30, bottom: 50 },
    xAxis: {
      type: 'category',
      data: ['Shapes', 'Gradients', 'Paths'],
      axisLabel: { color: muted, fontSize: 13, fontFamily: 'Work Sans' },
      axisLine: { lineStyle: { color: rule } }
    },
    yAxis: {
      type: 'value',
      name: '加速比 (×)',
      nameTextStyle: { color: muted },
      axisLabel: { color: muted, fontFamily: 'JetBrains Mono' },
      splitLine: { lineStyle: { color: rule } }
    },
    series: [
      {
        name: 'VK vs SW', type: 'bar',
        data: [9.85, 14.73, 16.26],
        itemStyle: { color: accent2 },
        barWidth: '28%',
        label: {
          show: true, position: 'top',
          color: accent2, fontFamily: 'JetBrains Mono',
          fontSize: 12, fontWeight: 700,
          formatter: '{c}×'
        }
      },
      {
        name: 'GL vs SW', type: 'bar',
        data: [2.50, 3.06, 2.47],
        itemStyle: { color: accent },
        barWidth: '28%',
        label: {
          show: true, position: 'top',
          color: accent, fontFamily: 'JetBrains Mono',
          fontSize: 11, fontWeight: 600,
          formatter: '{c}×'
        }
      }
    ]
  });
  window.addEventListener('resize', function() { chart3.resize(); });

})();
