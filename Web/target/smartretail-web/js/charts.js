/* ============================================================
   SmartRetail-AI Web管理端 ECharts 图表配置
   科技风格 - 暗色主题
   ============================================================ */

// 通用图表主题配置
const CHART_THEME = {
    backgroundColor: 'transparent',
    textStyle: {
        color: '#94A3B8',
        fontFamily: '-apple-system, BlinkMacSystemFont, "Segoe UI", "PingFang SC", sans-serif'
    },
    title: {
        textStyle: { color: '#E2E8F0', fontSize: 14, fontWeight: 600 }
    },
    legend: {
        textStyle: { color: '#94A3B8', fontSize: 12 }
    },
    grid: {
        left: '3%',
        right: '4%',
        bottom: '3%',
        top: '15%',
        containLabel: true
    },
    tooltip: {
        backgroundColor: 'rgba(15, 23, 42, 0.95)',
        borderColor: '#2D3A4A',
        borderWidth: 1,
        textStyle: { color: '#E2E8F0', fontSize: 13 },
        extraCssText: 'box-shadow: 0 4px 20px rgba(0,0,0,0.4); border-radius: 8px;'
    }
};

// 颜色方案
const COLORS = {
    primary: '#00E5FF',
    primaryLight: 'rgba(0, 229, 255, 0.3)',
    success: '#10B981',
    warning: '#F59E0B',
    danger: '#EF4444',
    info: '#3B82F6',
    purple: '#8B5CF6',
    pink: '#EC4899',
    gradient: ['#00E5FF', '#3B82F6', '#8B5CF6', '#EC4899', '#F59E0B', '#10B981']
};

/* ============================================================
   7日销售趋势折线图
   ============================================================ */
function initSalesTrendChart(domId, dates, salesData, orderData) {
    const dom = document.getElementById(domId);
    if (!dom) return;
    const chart = echarts.init(dom);

    const option = {
        ...CHART_THEME,
        tooltip: {
            ...CHART_THEME.tooltip,
            trigger: 'axis',
            axisPointer: { type: 'cross', lineStyle: { color: '#2D3A4A' } }
        },
        legend: {
            ...CHART_THEME.legend,
            data: ['营业额', '订单数'],
            right: 20,
            top: 0
        },
        grid: { left: '3%', right: '4%', bottom: '3%', top: '15%', containLabel: true },
        xAxis: {
            type: 'category',
            data: dates,
            axisLine: { lineStyle: { color: '#2D3A4A' } },
            axisTick: { show: false },
            axisLabel: { color: '#64748B', fontSize: 11 }
        },
        yAxis: [
            {
                type: 'value',
                name: '营业额(元)',
                nameTextStyle: { color: '#64748B', fontSize: 11 },
                axisLine: { show: false },
                axisTick: { show: false },
                splitLine: { lineStyle: { color: 'rgba(45, 58, 74, 0.5)', type: 'dashed' } },
                axisLabel: { color: '#64748B', fontSize: 11 }
            },
            {
                type: 'value',
                name: '订单数',
                nameTextStyle: { color: '#64748B', fontSize: 11 },
                axisLine: { show: false },
                axisTick: { show: false },
                splitLine: { show: false },
                axisLabel: { color: '#64748B', fontSize: 11 }
            }
        ],
        series: [
            {
                name: '营业额',
                type: 'line',
                smooth: true,
                symbol: 'circle',
                symbolSize: 8,
                lineStyle: { width: 3, color: COLORS.primary },
                itemStyle: { color: COLORS.primary, borderWidth: 2, borderColor: '#fff' },
                areaStyle: {
                    color: new echarts.graphic.LinearGradient(0, 0, 0, 1, [
                        { offset: 0, color: 'rgba(0, 229, 255, 0.3)' },
                        { offset: 1, color: 'rgba(0, 229, 255, 0.02)' }
                    ])
                },
                data: salesData
            },
            {
                name: '订单数',
                type: 'bar',
                yAxisIndex: 1,
                barWidth: 24,
                itemStyle: {
                    color: new echarts.graphic.LinearGradient(0, 0, 0, 1, [
                        { offset: 0, color: 'rgba(59, 130, 246, 0.8)' },
                        { offset: 1, color: 'rgba(59, 130, 246, 0.2)' }
                    ]),
                    borderRadius: [4, 4, 0, 0]
                },
                data: orderData
            }
        ]
    };

    chart.setOption(option);
    window.addEventListener('resize', () => chart.resize());
    return chart;
}

/* ============================================================
   客流时段柱状图
   ============================================================ */
function initHourlyChart(domId, data) {
    const dom = document.getElementById(domId);
    if (!dom) return;
    const chart = echarts.init(dom);

    const hours = [];
    for (let i = 0; i < 24; i++) hours.push(i + ':00');

    const option = {
        ...CHART_THEME,
        tooltip: {
            ...CHART_THEME.tooltip,
            trigger: 'axis',
            formatter: function(params) {
                return params[0].name + '<br/>订单数: <b>' + params[0].value + '</b>';
            }
        },
        xAxis: {
            type: 'category',
            data: hours,
            axisLine: { lineStyle: { color: '#2D3A4A' } },
            axisTick: { show: false },
            axisLabel: { color: '#64748B', fontSize: 10, interval: 2 }
        },
        yAxis: {
            type: 'value',
            axisLine: { show: false },
            axisTick: { show: false },
            splitLine: { lineStyle: { color: 'rgba(45, 58, 74, 0.5)', type: 'dashed' } },
            axisLabel: { color: '#64748B', fontSize: 11 }
        },
        series: [{
            type: 'bar',
            barWidth: 16,
            itemStyle: {
                color: function(params) {
                    const val = params.value;
                    if (val >= 10) return new echarts.graphic.LinearGradient(0, 0, 0, 1, [
                        { offset: 0, color: '#00E5FF' },
                        { offset: 1, color: 'rgba(0, 229, 255, 0.2)' }
                    ]);
                    if (val >= 5) return new echarts.graphic.LinearGradient(0, 0, 0, 1, [
                        { offset: 0, color: '#3B82F6' },
                        { offset: 1, color: 'rgba(59, 130, 246, 0.2)' }
                    ]);
                    return new echarts.graphic.LinearGradient(0, 0, 0, 1, [
                        { offset: 0, color: '#64748B' },
                        { offset: 1, color: 'rgba(100, 116, 139, 0.2)' }
                    ]);
                },
                borderRadius: [4, 4, 0, 0]
            },
            data: data
        }]
    };

    chart.setOption(option);
    window.addEventListener('resize', () => chart.resize());
    return chart;
}

/* ============================================================
   告警类型饼图
   ============================================================ */
function initAlarmTypeChart(domId, data) {
    const dom = document.getElementById(domId);
    if (!dom) return;
    const chart = echarts.init(dom);

    const option = {
        ...CHART_THEME,
        tooltip: {
            ...CHART_THEME.tooltip,
            trigger: 'item',
            formatter: '{b}: {c} ({d}%)'
        },
        legend: {
            ...CHART_THEME.legend,
            orient: 'vertical',
            right: 10,
            top: 'center',
            itemWidth: 12,
            itemHeight: 12,
            itemGap: 12,
            textStyle: { fontSize: 12 }
        },
        series: [{
            type: 'pie',
            radius: ['45%', '70%'],
            center: ['40%', '50%'],
            avoidLabelOverlap: true,
            itemStyle: {
                borderRadius: 6,
                borderColor: '#1E293B',
                borderWidth: 2
            },
            label: { show: false },
            emphasis: {
                label: { show: true, fontSize: 14, fontWeight: 'bold', color: '#E2E8F0' },
                itemStyle: { shadowBlur: 20, shadowColor: 'rgba(0, 0, 0, 0.3)' }
            },
            data: data.map(function(item, idx) {
                return {
                    ...item,
                    itemStyle: { color: COLORS.gradient[idx % COLORS.gradient.length] }
                };
            })
        }]
    };

    chart.setOption(option);
    window.addEventListener('resize', () => chart.resize());
    return chart;
}

/* ============================================================
   告警趋势折线图
   ============================================================ */
function initAlarmTrendChart(domId, dates, counts) {
    const dom = document.getElementById(domId);
    if (!dom) return;
    const chart = echarts.init(dom);

    const option = {
        ...CHART_THEME,
        tooltip: {
            ...CHART_THEME.tooltip,
            trigger: 'axis'
        },
        xAxis: {
            type: 'category',
            data: dates,
            axisLine: { lineStyle: { color: '#2D3A4A' } },
            axisTick: { show: false },
            axisLabel: { color: '#64748B', fontSize: 11 }
        },
        yAxis: {
            type: 'value',
            axisLine: { show: false },
            axisTick: { show: false },
            splitLine: { lineStyle: { color: 'rgba(45, 58, 74, 0.5)', type: 'dashed' } },
            axisLabel: { color: '#64748B', fontSize: 11 },
            minInterval: 1
        },
        series: [{
            type: 'line',
            smooth: true,
            symbol: 'circle',
            symbolSize: 8,
            lineStyle: { width: 3, color: COLORS.danger },
            itemStyle: { color: COLORS.danger, borderWidth: 2, borderColor: '#fff' },
            areaStyle: {
                color: new echarts.graphic.LinearGradient(0, 0, 0, 1, [
                    { offset: 0, color: 'rgba(239, 68, 68, 0.3)' },
                    { offset: 1, color: 'rgba(239, 68, 68, 0.02)' }
                ])
            },
            data: counts
        }]
    };

    chart.setOption(option);
    window.addEventListener('resize', () => chart.resize());
    return chart;
}

/* ============================================================
   温湿度实时曲线
   ============================================================ */
function initEnvChart(domId, times, tempData, humiData) {
    const dom = document.getElementById(domId);
    if (!dom) return;
    const chart = echarts.init(dom);

    const option = {
        ...CHART_THEME,
        tooltip: {
            ...CHART_THEME.tooltip,
            trigger: 'axis'
        },
        legend: {
            ...CHART_THEME.legend,
            data: ['温度(℃)', '湿度(%RH)'],
            right: 20,
            top: 0
        },
        grid: { left: '3%', right: '4%', bottom: '3%', top: '15%', containLabel: true },
        xAxis: {
            type: 'category',
            data: times,
            axisLine: { lineStyle: { color: '#2D3A4A' } },
            axisTick: { show: false },
            axisLabel: { color: '#64748B', fontSize: 10 }
        },
        yAxis: [
            {
                type: 'value',
                name: '温度(℃)',
                nameTextStyle: { color: '#64748B', fontSize: 11 },
                axisLine: { show: false },
                axisTick: { show: false },
                splitLine: { lineStyle: { color: 'rgba(45, 58, 74, 0.5)', type: 'dashed' } },
                axisLabel: { color: '#64748B', fontSize: 11 }
            },
            {
                type: 'value',
                name: '湿度(%RH)',
                nameTextStyle: { color: '#64748B', fontSize: 11 },
                axisLine: { show: false },
                axisTick: { show: false },
                splitLine: { show: false },
                axisLabel: { color: '#64748B', fontSize: 11 }
            }
        ],
        series: [
            {
                name: '温度(℃)',
                type: 'line',
                smooth: true,
                symbol: 'circle',
                symbolSize: 6,
                lineStyle: { width: 2, color: COLORS.warning },
                itemStyle: { color: COLORS.warning },
                areaStyle: {
                    color: new echarts.graphic.LinearGradient(0, 0, 0, 1, [
                        { offset: 0, color: 'rgba(245, 158, 11, 0.2)' },
                        { offset: 1, color: 'rgba(245, 158, 11, 0.01)' }
                    ])
                },
                data: tempData
            },
            {
                name: '湿度(%RH)',
                type: 'line',
                smooth: true,
                symbol: 'circle',
                symbolSize: 6,
                yAxisIndex: 1,
                lineStyle: { width: 2, color: COLORS.info },
                itemStyle: { color: COLORS.info },
                areaStyle: {
                    color: new echarts.graphic.LinearGradient(0, 0, 0, 1, [
                        { offset: 0, color: 'rgba(59, 130, 246, 0.2)' },
                        { offset: 1, color: 'rgba(59, 130, 246, 0.01)' }
                    ])
                },
                data: humiData
            }
        ]
    };

    chart.setOption(option);
    window.addEventListener('resize', () => chart.resize());
    return chart;
}

/* ============================================================
   温度趋势图（独立）
   ============================================================ */
function initTempChart(domId, times, tempData) {
    const dom = document.getElementById(domId);
    if (!dom) return;
    const chart = echarts.init(dom);

    const option = {
        ...CHART_THEME,
        tooltip: {
            ...CHART_THEME.tooltip,
            trigger: 'axis',
            formatter: function(params) {
                return params[0].name + '<br/>温度: <b style="color:#F59E0B">' + params[0].value + '℃</b>';
            }
        },
        grid: { left: '3%', right: '4%', bottom: '3%', top: '12%', containLabel: true },
        xAxis: {
            type: 'category',
            data: times,
            axisLine: { lineStyle: { color: '#2D3A4A' } },
            axisTick: { show: false },
            axisLabel: { color: '#64748B', fontSize: 10 }
        },
        yAxis: {
            type: 'value',
            name: '温度(℃)',
            nameTextStyle: { color: '#64748B', fontSize: 11 },
            axisLine: { show: false },
            axisTick: { show: false },
            splitLine: { lineStyle: { color: 'rgba(45, 58, 74, 0.5)', type: 'dashed' } },
            axisLabel: { color: '#64748B', fontSize: 11,
                formatter: '{value}℃' }
        },
        series: [{
            name: '温度',
            type: 'line',
            smooth: true,
            symbol: 'circle',
            symbolSize: 6,
            lineStyle: { width: 3, color: COLORS.warning },
            itemStyle: { color: COLORS.warning, borderWidth: 2, borderColor: '#fff' },
            areaStyle: {
                color: new echarts.graphic.LinearGradient(0, 0, 0, 1, [
                    { offset: 0, color: 'rgba(245, 158, 11, 0.4)' },
                    { offset: 1, color: 'rgba(245, 158, 11, 0.02)' }
                ])
            },
            markLine: {
                silent: true,
                lineStyle: { type: 'dashed', color: '#EF4444' },
                data: [
                    { yAxis: 28, label: { formatter: '高温阈值', color: '#EF4444', fontSize: 10 } },
                    { yAxis: 18, label: { formatter: '低温阈值', color: '#3B82F6', fontSize: 10 }, lineStyle: { color: '#3B82F6' } }
                ]
            },
            data: tempData
        }]
    };

    chart.setOption(option);
    window.addEventListener('resize', () => chart.resize());
    return chart;
}

/* ============================================================
   湿度趋势图（独立）
   ============================================================ */
function initHumiChart(domId, times, humiData) {
    const dom = document.getElementById(domId);
    if (!dom) return;
    const chart = echarts.init(dom);

    const option = {
        ...CHART_THEME,
        tooltip: {
            ...CHART_THEME.tooltip,
            trigger: 'axis',
            formatter: function(params) {
                return params[0].name + '<br/>湿度: <b style="color:#3B82F6">' + params[0].value + '%RH</b>';
            }
        },
        grid: { left: '3%', right: '4%', bottom: '3%', top: '12%', containLabel: true },
        xAxis: {
            type: 'category',
            data: times,
            axisLine: { lineStyle: { color: '#2D3A4A' } },
            axisTick: { show: false },
            axisLabel: { color: '#64748B', fontSize: 10 }
        },
        yAxis: {
            type: 'value',
            name: '湿度(%RH)',
            nameTextStyle: { color: '#64748B', fontSize: 11 },
            axisLine: { show: false },
            axisTick: { show: false },
            splitLine: { lineStyle: { color: 'rgba(45, 58, 74, 0.5)', type: 'dashed' } },
            axisLabel: { color: '#64748B', fontSize: 11,
                formatter: '{value}%' }
        },
        series: [{
            name: '湿度',
            type: 'line',
            smooth: true,
            symbol: 'circle',
            symbolSize: 6,
            lineStyle: { width: 3, color: COLORS.info },
            itemStyle: { color: COLORS.info, borderWidth: 2, borderColor: '#fff' },
            areaStyle: {
                color: new echarts.graphic.LinearGradient(0, 0, 0, 1, [
                    { offset: 0, color: 'rgba(59, 130, 246, 0.4)' },
                    { offset: 1, color: 'rgba(59, 130, 246, 0.02)' }
                ])
            },
            markLine: {
                silent: true,
                lineStyle: { type: 'dashed' },
                data: [
                    { yAxis: 70, label: { formatter: '高湿阈值', color: '#F59E0B', fontSize: 10 }, lineStyle: { color: '#F59E0B' } },
                    { yAxis: 40, label: { formatter: '低湿阈值', color: '#EF4444', fontSize: 10 }, lineStyle: { color: '#EF4444' } }
                ]
            },
            data: humiData
        }]
    };

    chart.setOption(option);
    window.addEventListener('resize', () => chart.resize());
    return chart;
}

/* ============================================================
   热销商品柱状图 (Dashboard)
   ============================================================ */
function initTopGoodsChart(domId, names, amounts) {
    const dom = document.getElementById(domId);
    if (!dom) return;
    const chart = echarts.init(dom);

    const option = {
        ...CHART_THEME,
        tooltip: {
            ...CHART_THEME.tooltip,
            trigger: 'axis',
            formatter: function(params) {
                return params[0].name + '<br/>销售额: <b>¥' + params[0].value.toFixed(2) + '</b>';
            }
        },
        xAxis: {
            type: 'category',
            data: names,
            axisLine: { lineStyle: { color: '#2D3A4A' } },
            axisTick: { show: false },
            axisLabel: { color: '#64748B', fontSize: 11, rotate: 15 }
        },
        yAxis: {
            type: 'value',
            axisLine: { show: false },
            axisTick: { show: false },
            splitLine: { lineStyle: { color: 'rgba(45, 58, 74, 0.5)', type: 'dashed' } },
            axisLabel: { color: '#64748B', fontSize: 11 }
        },
        series: [{
            type: 'bar',
            barWidth: 36,
            itemStyle: {
                color: new echarts.graphic.LinearGradient(0, 0, 0, 1, [
                    { offset: 0, color: '#00E5FF' },
                    { offset: 0.5, color: '#3B82F6' },
                    { offset: 1, color: '#8B5CF6' }
                ]),
                borderRadius: [6, 6, 0, 0]
            },
            emphasis: {
                itemStyle: {
                    color: new echarts.graphic.LinearGradient(0, 0, 0, 1, [
                        { offset: 0, color: '#33EFFF' },
                        { offset: 1, color: '#A78BFA' }
                    ])
                }
            },
            data: amounts
        }]
    };

    chart.setOption(option);
    window.addEventListener('resize', () => chart.resize());
    return chart;
}

/* ============================================================
   数据卡片数字滚动动画
   ============================================================ */
function animateNumber(element, target, prefix, suffix, duration) {
    prefix = prefix || '';
    suffix = suffix || '';
    duration = duration || 1500;

    const start = 0;
    const startTime = performance.now();

    function update(currentTime) {
        const elapsed = currentTime - startTime;
        const progress = Math.min(elapsed / duration, 1);
        // easeOutCubic
        const eased = 1 - Math.pow(1 - progress, 3);
        const current = start + (target - start) * eased;

        if (target % 1 !== 0) {
            element.textContent = prefix + current.toFixed(2) + suffix;
        } else {
            element.textContent = prefix + Math.round(current) + suffix;
        }

        if (progress < 1) {
            requestAnimationFrame(update);
        }
    }

    requestAnimationFrame(update);
}

/* ============================================================
   工具函数
   ============================================================ */

// 格式化日期
function formatDate(dateStr) {
    if (!dateStr) return '';
    const d = new Date(dateStr);
    return (d.getMonth() + 1).toString().padStart(2, '0') + '-' +
           d.getDate().toString().padStart(2, '0') + ' ' +
           d.getHours().toString().padStart(2, '0') + ':' +
           d.getMinutes().toString().padStart(2, '0');
}

// 格式化金额
function formatMoney(amount) {
    if (amount == null) return '¥0.00';
    return '¥' + parseFloat(amount).toFixed(2);
}

// 获取状态文本
function getStatusText(status) {
    const map = { 0: '未处理', 1: '已处理', 2: '已忽略' };
    return map[status] || '未知';
}

// 获取状态样式类
function getStatusBadgeClass(status) {
    const map = { 0: 'badge-warning', 1: 'badge-success', 2: 'badge-muted' };
    return map[status] || 'badge-muted';
}

// 获取结账状态文本
function getCheckoutStatusText(status) {
    const map = { 0: '未结算', 1: '已结算', 2: '已退款' };
    return map[status] || '未知';
}

// 获取结账状态样式
function getCheckoutBadgeClass(status) {
    const map = { 0: 'badge-warning', 1: 'badge-success', 2: 'badge-danger' };
    return map[status] || 'badge-muted';
}
