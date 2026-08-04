// ThorVG GPU Benchmark Charts
(function() {
  var style = getComputedStyle(document.documentElement);
  var accent = style.getPropertyValue('--accent').trim();
  var accent2 = style.getPropertyValue('--accent2').trim();
  var ink = style.getPropertyValue('--ink').trim();
  var muted = style.getPropertyValue('--muted').trim();
  var rule = style.getPropertyValue('--rule').trim();
  var bg2 = style.getPropertyValue('--bg2').trim();
  var warn = style.getPropertyValue('--warn').trim();

  var axisLabelColor = muted;
  var axisLineColor = rule;
  var textColor = ink;

  // --- Chart 1: FPS Comparison (bar chart) ---
  var chartFps = echarts.init(document.getElementById('chart-fps'), null, { renderer: 'svg' });
  chartFps.setOption({
    animation: false,
    color: [accent2, warn, accent],
    tooltip: {
      trigger: 'axis',
      appendToBody: true,
      axisPointer: { type: 'shadow' },
      formatter: function(params) {
        var s = params[0].name + '<br/>';
        for (var i = 0; i < params.length; i++) {
          s += '<span style="display:inline-block;width:10px;height:10px;border-radius:50%;background:' + params[i].color + ';margin-right:6px;"></span>';
          s += params[i].seriesName + ': <b>' + params[i].value.toFixed(1) + ' FPS</b><br/>';
        }
        return s;
      }
    },
    legend: {
      data: ['SW (CPU)', 'VK (Vulkan)', 'GL (OpenGL)'],
      bottom: 0,
      textStyle: { color: muted, fontSize: 12 }
    },
    grid: { left: '3%', right: '4%', bottom: '15%', top: '10%', containLabel: true },
    xAxis: {
      type: 'category',
      data: ['Shapes (300形状)', 'Gradients (48渐变)', 'Paths (80路径)'],
      axisLabel: { color: axisLabelColor, fontSize: 12 },
      axisLine: { lineStyle: { color: axisLineColor } },
      axisTick: { show: false }
    },
    yAxis: {
      type: 'value',
      name: 'FPS',
      nameTextStyle: { color: muted },
      axisLabel: { color: axisLabelColor, fontSize: 11 },
      axisLine: { lineStyle: { color: axisLineColor } },
      splitLine: { lineStyle: { color: rule } }
    },
    series: [
      {
        name: 'SW (CPU)',
        type: 'bar',
        barWidth: '22%',
        data: [515.6, 473.1, 420.8],
        label: { show: true, position: 'top', color: accent2, fontSize: 10, fontWeight: 700,
          formatter: function(p) { return p.value.toFixed(0); }
        }
      },
      {
        name: 'VK (Vulkan)',
        type: 'bar',
        barWidth: '22%',
        data: [7.5, 45.3, 28.2],
        label: { show: true, position: 'top', color: warn, fontSize: 10, fontWeight: 700,
          formatter: function(p) { return p.value.toFixed(1); }
        }
      },
      {
        name: 'GL (OpenGL)',
        type: 'bar',
        barWidth: '22%',
        data: [442.3, 739.6, 406.5],
        label: { show: true, position: 'top', color: accent, fontSize: 10, fontWeight: 700,
          formatter: function(p) { return p.value.toFixed(0); }
        }
      }
    ]
  });
  window.addEventListener('resize', function() { chartFps.resize(); });

  // --- Chart 2: Speedup vs SW ---
  var chartSpeedup = echarts.init(document.getElementById('chart-speedup'), null, { renderer: 'svg' });
  chartSpeedup.setOption({
    animation: false,
    color: [warn, accent],
    tooltip: {
      trigger: 'axis',
      appendToBody: true,
      axisPointer: { type: 'shadow' },
      formatter: function(params) {
        var s = params[0].name + '<br/>';
        for (var i = 0; i < params.length; i++) {
          var val = params[i].value;
          var label = val >= 1 ? val.toFixed(2) + 'x 加速' : (1/val).toFixed(1) + 'x 慢于SW';
          s += '<span style="display:inline-block;width:10px;height:10px;border-radius:50%;background:' + params[i].color + ';margin-right:6px;"></span>';
          s += params[i].seriesName + ': <b>' + label + '</b><br/>';
        }
        return s;
      }
    },
    legend: {
      data: ['VK/SW', 'GL/SW'],
      bottom: 0,
      textStyle: { color: muted, fontSize: 12 }
    },
    grid: { left: '3%', right: '4%', bottom: '15%', top: '10%', containLabel: true },
    xAxis: {
      type: 'category',
      data: ['Shapes (300形状)', 'Gradients (48渐变)', 'Paths (80路径)'],
      axisLabel: { color: axisLabelColor, fontSize: 12 },
      axisLine: { lineStyle: { color: axisLineColor } },
      axisTick: { show: false }
    },
    yAxis: {
      type: 'value',
      name: '倍率 (vs SW)',
      nameTextStyle: { color: muted },
      axisLabel: { color: axisLabelColor, fontSize: 11, formatter: '{value}x' },
      axisLine: { lineStyle: { color: axisLineColor } },
      splitLine: { lineStyle: { color: rule } },
      min: 0
    },
    series: [
      {
        name: 'VK/SW',
        type: 'bar',
        barWidth: '25%',
        data: [0.015, 0.096, 0.067],
        label: { show: true, position: 'top', color: warn, fontSize: 10, fontWeight: 700,
          formatter: function(p) { return p.value.toFixed(3) + 'x'; }
        }
      },
      {
        name: 'GL/SW',
        type: 'bar',
        barWidth: '25%',
        data: [0.86, 1.56, 0.97],
        label: { show: true, position: 'top', color: accent, fontSize: 10, fontWeight: 700,
          formatter: function(p) {
            var v = p.value;
            return v >= 1 ? v.toFixed(2) + 'x' : v.toFixed(2) + 'x';
          }
        }
      }
    ]
  });
  window.addEventListener('resize', function() { chartSpeedup.resize(); });

  // --- Chart 3: Geomean FPS ---
  var chartGeomean = echarts.init(document.getElementById('chart-geomean'), null, { renderer: 'svg' });
  chartGeomean.setOption({
    animation: false,
    color: [accent2, warn, accent],
    tooltip: {
      trigger: 'axis',
      appendToBody: true,
      axisPointer: { type: 'shadow' },
      formatter: function(params) {
        var s = '<b>几何平均 FPS</b><br/>';
        for (var i = 0; i < params.length; i++) {
          s += '<span style="display:inline-block;width:10px;height:10px;border-radius:50%;background:' + params[i].color + ';margin-right:6px;"></span>';
          s += params[i].seriesName + ': <b>' + params[i].value.toFixed(1) + ' FPS</b><br/>';
        }
        return s;
      }
    },
    legend: {
      data: ['SW (CPU)', 'VK (Vulkan)', 'GL (OpenGL)'],
      bottom: 0,
      textStyle: { color: muted, fontSize: 12 }
    },
    grid: { left: '3%', right: '4%', bottom: '15%', top: '10%', containLabel: true },
    xAxis: {
      type: 'category',
      data: ['几何平均 FPS'],
      axisLabel: { color: axisLabelColor, fontSize: 12 },
      axisLine: { lineStyle: { color: axisLineColor } },
      axisTick: { show: false }
    },
    yAxis: {
      type: 'value',
      name: 'FPS',
      nameTextStyle: { color: muted },
      axisLabel: { color: axisLabelColor, fontSize: 11 },
      axisLine: { lineStyle: { color: axisLineColor } },
      splitLine: { lineStyle: { color: rule } }
    },
    series: [
      {
        name: 'SW (CPU)',
        type: 'bar',
        barWidth: '35%',
        data: [469.8],
        label: { show: true, position: 'inside', color: '#fff', fontSize: 13, fontWeight: 700,
          formatter: function(p) { return p.value.toFixed(0) + ' FPS'; }
        }
      },
      {
        name: 'VK (Vulkan)',
        type: 'bar',
        barWidth: '35%',
        data: [27.0],
        label: { show: true, position: 'top', color: warn, fontSize: 13, fontWeight: 700,
          formatter: function(p) { return p.value.toFixed(0) + ' FPS'; }
        }
      },
      {
        name: 'GL (OpenGL)',
        type: 'bar',
        barWidth: '35%',
        data: [529.5],
        label: { show: true, position: 'top', color: accent, fontSize: 13, fontWeight: 700,
          formatter: function(p) { return p.value.toFixed(0) + ' FPS'; }
        }
      }
    ]
  });
  window.addEventListener('resize', function() { chartGeomean.resize(); });

  // --- Chart 4: Frame Time Stability (P95/P99) ---
  var chartStability = echarts.init(document.getElementById('chart-stability'), null, { renderer: 'svg' });
  chartStability.setOption({
    animation: false,
    color: [accent2, accent],
    tooltip: {
      trigger: 'axis',
      appendToBody: true,
      axisPointer: { type: 'shadow' },
      formatter: function(params) {
        var s = params[0].name + '<br/>';
        for (var i = 0; i < params.length; i++) {
          s += '<span style="display:inline-block;width:10px;height:10px;border-radius:50%;background:' + params[i].color + ';margin-right:6px;"></span>';
          s += params[i].seriesName + ': <b>' + params[i].value.toFixed(2) + ' ms</b><br/>';
        }
        return s;
      }
    },
    legend: {
      data: ['P95 (SW)', 'P95 (GL)', 'P99 (SW)', 'P99 (GL)'],
      bottom: 0,
      textStyle: { color: muted, fontSize: 11 }
    },
    grid: { left: '3%', right: '4%', bottom: '15%', top: '10%', containLabel: true },
    xAxis: {
      type: 'category',
      data: ['Shapes', 'Gradients', 'Paths'],
      axisLabel: { color: axisLabelColor, fontSize: 12 },
      axisLine: { lineStyle: { color: axisLineColor } },
      axisTick: { show: false }
    },
    yAxis: {
      type: 'value',
      name: '毫秒 (ms)',
      nameTextStyle: { color: muted },
      axisLabel: { color: axisLabelColor, fontSize: 11 },
      axisLine: { lineStyle: { color: axisLineColor } },
      splitLine: { lineStyle: { color: rule } }
    },
    series: [
      {
        name: 'P95 (SW)',
        type: 'bar',
        barWidth: '18%',
        data: [2.19, 2.59, 2.80],
        itemStyle: { color: accent2 + 'cc' },
        label: { show: false }
      },
      {
        name: 'P95 (GL)',
        type: 'bar',
        barWidth: '18%',
        data: [4.72, 2.97, 4.84],
        itemStyle: { color: accent + 'cc' },
        label: { show: false }
      },
      {
        name: 'P99 (SW)',
        type: 'bar',
        barWidth: '18%',
        data: [2.38, 2.87, 3.00],
        itemStyle: { color: accent2 },
        label: { show: false }
      },
      {
        name: 'P99 (GL)',
        type: 'bar',
        barWidth: '18%',
        data: [6.44, 3.04, 9.22],
        itemStyle: { color: accent },
        label: { show: false }
      }
    ]
  });
  window.addEventListener('resize', function() { chartStability.resize(); });
})();