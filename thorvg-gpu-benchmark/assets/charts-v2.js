// ThorVG VK 性能优化图表 v2
(function() {
  var style = getComputedStyle(document.documentElement);
  var accent = style.getPropertyValue('--accent').trim();
  var accent2 = style.getPropertyValue('--accent2').trim();
  var ink = style.getPropertyValue('--ink').trim();
  var muted = style.getPropertyValue('--muted').trim();
  var rule = style.getPropertyValue('--rule').trim();
  var warn = style.getPropertyValue('--warn').trim();
  var danger = style.getPropertyValue('--danger').trim();

  // --- Chart 1: Before vs After ---
  var chart1 = echarts.init(document.getElementById('chart-before-after'), null, { renderer: 'svg' });
  chart1.setOption({
    animation: false,
    color: [danger, accent2],
    tooltip: { trigger: 'axis', appendToBody: true, axisPointer: { type: 'shadow' },
      formatter: function(p) {
        var s = p[0].name + '<br/>';
        for (var i = 0; i < p.length; i++)
          s += '<span style="display:inline-block;width:10px;height:10px;border-radius:50%;background:'+p[i].color+';margin-right:6px;"></span>'+p[i].seriesName+': <b>'+p[i].value.toFixed(1)+' FPS</b><br/>';
        return s;
      }
    },
    legend: { data: ['优化前 VK', '优化后 VK'], bottom: 0, textStyle: { color: muted, fontSize: 12 } },
    grid: { left: '3%', right: '4%', bottom: '15%', top: '10%', containLabel: true },
    xAxis: { type: 'category', data: ['Shapes\n300形状', 'Gradients\n48渐变', 'Paths\n80路径'], axisLabel: { color: muted, fontSize: 11 }, axisLine: { lineStyle: { color: rule } }, axisTick: { show: false } },
    yAxis: { type: 'value', name: 'FPS', nameTextStyle: { color: muted }, axisLabel: { color: muted, fontSize: 11 }, axisLine: { lineStyle: { color: rule } }, splitLine: { lineStyle: { color: rule } } },
    series: [
      { name: '优化前 VK', type: 'bar', barWidth: '30%', data: [7.5, 45.3, 28.2], label: { show: true, position: 'top', color: danger, fontSize: 9, fontWeight: 700, formatter: function(p) { return p.value.toFixed(0); } } },
      { name: '优化后 VK', type: 'bar', barWidth: '30%', data: [419.1, 1711.7, 1254.1], label: { show: true, position: 'top', color: accent2, fontSize: 10, fontWeight: 700, formatter: function(p) { return p.value.toFixed(0); } } }
    ]
  });
  window.addEventListener('resize', function() { chart1.resize(); });

  // --- Chart 2: Optimization Progress ---
  var chart2 = echarts.init(document.getElementById('chart-progress'), null, { renderer: 'svg' });
  chart2.setOption({
    animation: false,
    color: [accent],
    tooltip: { trigger: 'axis', appendToBody: true, axisPointer: { type: 'line' },
      formatter: function(p) { return p[0].name + '<br/>几何平均: <b>' + p[0].value.toFixed(0) + ' FPS</b>'; }
    },
    grid: { left: '3%', right: '4%', bottom: '10%', top: '10%', containLabel: true },
    xAxis: { type: 'category', data: ['原始骨架', '同步修复 (+8%)', 'VB缓存 (+2.5x)', 'RD缓存 (+42x)'], axisLabel: { color: muted, fontSize: 10 }, axisLine: { lineStyle: { color: rule } }, axisTick: { show: false } },
    yAxis: { type: 'value', name: '几何平均 FPS', nameTextStyle: { color: muted }, axisLabel: { color: muted, fontSize: 11 }, axisLine: { lineStyle: { color: rule } }, splitLine: { lineStyle: { color: rule } } },
    series: [{
      name: 'VK', type: 'line', smooth: true, symbol: 'circle', symbolSize: 12, lineStyle: { width: 3 }, areaStyle: { opacity: 0.15 },
      data: [27.0, 29.2, 56.1, 1128.3],
      label: { show: true, color: accent, fontSize: 11, fontWeight: 700, formatter: function(p) { return p.value.toFixed(0); } },
      markLine: { silent: true, symbol: 'none', lineStyle: { color: accent2, type: 'dashed', width: 2 }, label: { color: accent2, formatter: 'SW: 508 FPS' }, data: [{ yAxis: 508 }] }
    }]
  });
  window.addEventListener('resize', function() { chart2.resize(); });
})();