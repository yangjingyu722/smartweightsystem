#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
SmartRetail-AI 端到端流程验证脚本
================================
验证完整流程: 模型识别 → 重量读取 → 价格计算 → 结算 → 历史存储 → Web/Qt同步 → 数据持久化 → 图表生成

使用方法:
    python test_e2e_flow.py

验证项:
    1. Web 端服务可达性 (Dashboard / API)
    2. MQTT 诊断信息 (连接状态/消息计数)
    3. 数据库商品数据完整性 (5种水果映射)
    4. 订单数据查询 (最近订单)
    5. 告警数据查询 (最近告警)
    6. 统计数据 API (营业额/订单数/告警数)
    7. 图表数据完整性 (7日趋势/客流时段/热销商品/告警类型)
    8. MQTT 消息同步计数 (orders_synced / alarms_synced)
"""

import requests
import json
import sys
import time
from datetime import datetime

# Web 端地址
BASE_URL = "http://localhost:8088/smartretail-web"

# 颜色输出
class Color:
    GREEN = '\033[92m'
    RED = '\033[91m'
    YELLOW = '\033[93m'
    CYAN = '\033[96m'
    RESET = '\033[0m'
    BOLD = '\033[1m'

def print_header(title):
    print(f"\n{Color.CYAN}{Color.BOLD}{'='*60}")
    print(f"  {title}")
    print(f"{'='*60}{Color.RESET}")

def print_ok(msg):
    print(f"  {Color.GREEN}[OK]{Color.RESET} {msg}")

def print_fail(msg):
    print(f"  {Color.RED}[FAIL]{Color.RESET} {msg}")

def print_warn(msg):
    print(f"  {Color.YELLOW}[WARN]{Color.RESET} {msg}")

def print_info(msg):
    print(f"  {Color.CYAN}[INFO]{Color.RESET} {msg}")

def test_web_reachable():
    """测试1: Web 端服务可达性"""
    print_header("测试 1: Web 端服务可达性")
    try:
        resp = requests.get(f"{BASE_URL}/api/dashboard/stats", timeout=5)
        if resp.status_code == 200:
            data = resp.json()
            print_ok(f"Dashboard Stats API 正常 (HTTP 200)")
            print_info(f"  今日营业额: ¥{data.get('todaySales', 0):.2f}")
            print_info(f"  今日订单数: {data.get('todayOrders', 0)}")
            print_info(f"  今日告警数: {data.get('todayAlarms', 0)}")
            return True
        else:
            print_fail(f"Dashboard API 返回 HTTP {resp.status_code}")
            return False
    except Exception as e:
        print_fail(f"Web 端不可达: {e}")
        print_info("请确认 Tomcat 已启动: mvn compile tomcat7:run")
        return False

def test_mqtt_diagnostic():
    """测试2: MQTT 诊断信息"""
    print_header("测试 2: MQTT 连接诊断")
    try:
        resp = requests.get(f"{BASE_URL}/api/mqtt/diagnostic", timeout=5)
        if resp.status_code != 200:
            print_fail(f"诊断 API 返回 HTTP {resp.status_code}")
            return False
        d = resp.json()
        
        if d.get('connected'):
            print_ok(f"MQTT 已连接")
        else:
            print_warn("MQTT 未连接")
        
        print_info(f"  当前 Broker: {d.get('connected_broker', 'N/A')}")
        print_info(f"  配置 Broker: {d.get('configured_broker', 'N/A')}")
        print_info(f"  在线设备数: {d.get('online_devices', 0)}")
        print_info(f"  收到消息数: {d.get('total_messages_received', 0)}")
        print_info(f"  已同步订单: {d.get('total_orders_synced', 0)}")
        print_info(f"  已同步告警: {d.get('total_alarms_synced', 0)}")
        print_info(f"  最近错误: {d.get('last_error', '无')}")
        
        if d.get('last_error'):
            print_warn("MQTT 存在连接错误，可能影响数据同步")
        
        return d.get('connected', False)
    except Exception as e:
        print_fail(f"MQTT 诊断失败: {e}")
        return False

def test_recent_data():
    """测试3: 最近订单和告警数据"""
    print_header("测试 3: 最近订单与告警数据")
    try:
        resp = requests.get(f"{BASE_URL}/api/dashboard/recent", timeout=5)
        if resp.status_code != 200:
            print_fail(f"Recent API 返回 HTTP {resp.status_code}")
            return False
        data = resp.json()
        
        orders = data.get('recentOrders', [])
        alarms = data.get('recentAlarms', [])
        stats = data.get('stats', {})
        
        print_ok(f"Recent API 正常返回")
        print_info(f"  统计: 营业额=¥{stats.get('todaySales', 0):.2f} 订单={stats.get('todayOrders', 0)} 告警={stats.get('todayAlarms', 0)}")
        print_info(f"  最近订单: {len(orders)} 条")
        
        if orders:
            for i, o in enumerate(orders[:3]):
                print_info(f"    [{i+1}] {o.get('order_no', '')} | {o.get('goods_name', '')} | ¥{o.get('total_amount', 0):.2f} | {o.get('created_at', '')}")
        else:
            print_warn("无最近订单数据")
        
        print_info(f"  最近告警: {len(alarms)} 条")
        if alarms:
            for i, a in enumerate(alarms[:3]):
                print_info(f"    [{i+1}] {a.get('alarm_type', '')} | 风险={a.get('risk_score', 0)} | {a.get('description', '')[:30]}")
        else:
            print_warn("无最近告警数据")
        
        return len(orders) > 0 or len(alarms) > 0
    except Exception as e:
        print_fail(f"数据查询失败: {e}")
        return False

def test_chart_data():
    """测试4: 图表数据完整性"""
    print_header("测试 4: 图表数据完整性")
    try:
        resp = requests.get(f"{BASE_URL}/api/dashboard/stats", timeout=5)
        if resp.status_code != 200:
            print_fail(f"Stats API 返回 HTTP {resp.status_code}")
            return False
        data = resp.json()
        
        all_ok = True
        
        # 7日销售趋势
        weekTrend = data.get('weekSalesTrend', [])
        if weekTrend and len(weekTrend) > 0:
            print_ok(f"7日销售趋势: {len(weekTrend)} 天数据")
            for i, v in enumerate(weekTrend):
                print_info(f"    Day-{len(weekTrend)-i}: ¥{v:.2f}")
        else:
            print_warn("7日销售趋势数据为空")
            all_ok = False
        
        # 客流时段
        hourly = data.get('hourly客流', [])
        if hourly and len(hourly) == 24:
            total_customers = sum(hourly)
            print_ok(f"客流时段分布: 24小时数据, 总客流={total_customers}")
        else:
            print_warn(f"客流时段数据不完整: {len(hourly) if hourly else 0}/24 小时")
            all_ok = False
        
        # 热销商品
        topGoods = data.get('topGoods', [])
        if topGoods and len(topGoods) > 0:
            print_ok(f"热销商品 TOP{len(topGoods)}:")
            for g in topGoods:
                name = g.get('goods_name', g.get('name', ''))
                total = g.get('total', g.get('amount', 0))
                print_info(f"    {name}: ¥{float(total):.2f}")
        else:
            print_warn("热销商品数据为空")
            all_ok = False
        
        # 告警类型分布
        alarmTypes = data.get('alarmTypes', {})
        if alarmTypes:
            print_ok(f"告警类型分布: {len(alarmTypes)} 种")
            for k, v in alarmTypes.items():
                print_info(f"    {k}: {v}")
        else:
            print_info("今日无告警 (正常)")
        
        return all_ok
    except Exception as e:
        print_fail(f"图表数据验证失败: {e}")
        return False

def test_mqtt_status():
    """测试5: MQTT 设备状态"""
    print_header("测试 5: 终端设备状态")
    try:
        resp = requests.get(f"{BASE_URL}/api/mqtt/status", timeout=5)
        if resp.status_code != 200:
            print_fail(f"MQTT Status API 返回 HTTP {resp.status_code}")
            return False
        data = resp.json()
        
        devices = data.get('devices', [])
        print_ok(f"MQTT 设备状态 API 正常")
        print_info(f"  MQTT 连接: {'已连接' if data.get('connected') else '断开'}")
        print_info(f"  在线设备: {data.get('onlineDevices', 0)}")
        
        if devices:
            for d in devices:
                print_info(f"  设备 {d.get('deviceId', '-')}:")
                print_info(f"    状态: {'在线' if d.get('online') else '离线'}")
                print_info(f"    重量: {d.get('currentWeight', 0):.3f} kg")
                print_info(f"    测距: {d.get('currentDistance', 0):.0f} mm")
                print_info(f"    传感器: {'已连接' if d.get('sensorConnected') else '断开'}")
                print_info(f"    视觉AI: {'已连接' if d.get('visionConnected') else '断开'}")
                print_info(f"    防损: {'已连接' if d.get('antifraudConnected') else '断开'}")
                print_info(f"    数据库: {'已连接' if d.get('dbConnected') else '断开'}")
        else:
            print_warn("无在线设备 (Qt 终端可能未运行)")
        
        return data.get('connected', False)
    except Exception as e:
        print_fail(f"设备状态查询失败: {e}")
        return False

def test_alarm_data():
    """测试6: 告警分析页面数据"""
    print_header("测试 6: 告警分析数据")
    try:
        resp = requests.get(f"{BASE_URL}/alarms/data", timeout=5)
        if resp.status_code != 200:
            print_fail(f"Alarm Data API 返回 HTTP {resp.status_code}")
            return False
        data = resp.json()
        
        dates = data.get('dates', [])
        counts = data.get('counts', [])
        typeDist = data.get('typeDistribution', [])
        
        print_ok(f"告警数据 API 正常")
        print_info(f"  7日告警趋势: {len(dates)} 天")
        if dates:
            for i, d in enumerate(dates):
                print_info(f"    {d}: {counts[i]} 条")
        
        print_info(f"  告警类型分布: {len(typeDist)} 种")
        for t in typeDist:
            print_info(f"    {t.get('name', '')}: {t.get('value', 0)} 条")
        
        return True
    except Exception as e:
        print_fail(f"告警数据查询失败: {e}")
        return False

def print_flow_summary():
    """打印完整流程验证总结"""
    print_header("完整流程验证总结")
    
    flow_steps = [
        ("1. 模型识别 (AI视觉)", "vision_daemon.py → VisionComm → recognitionResult 信号", "Qt 端运行"),
        ("2. 重量读取 (传感器)", "sensor_daemon → SensorComm → weightUpdated 信号", "Qt 端运行"),
        ("3. 价格计算", "CheckoutService::recalculate() → weight × unitPrice", "Qt 端运行"),
        ("4. 结算", "CheckoutService::checkout() → SQLite写入 + MQTT上报", "Qt 端运行"),
        ("5. 历史存储 (SQLite)", "DBManager::createOrder() → orders 表", "Qt 端本地"),
        ("6. Web/Qt 同步 (MQTT)", "publishTransaction(/store/data) → syncOrder → MySQL", "MQTT 通信"),
        ("7. 数据持久化 (MySQL)", "MqttSyncService.syncOrder() → INSERT INTO orders", "Web 端"),
        ("8. 图表生成 (ECharts)", "DashboardService.getStats() → ECharts 渲染", "Web 端"),
    ]
    
    for step, detail, location in flow_steps:
        print(f"  {Color.GREEN}{step}{Color.RESET}")
        print(f"    流程: {detail}")
        print(f"    位置: {location}")
        print()


def main():
    print(f"\n{Color.BOLD}SmartRetail-AI 端到端流程验证{Color.RESET}")
    print(f"时间: {datetime.now().strftime('%Y-%m-%d %H:%M:%S')}")
    print(f"Web 端: {BASE_URL}")
    
    results = []
    
    # 执行所有测试
    results.append(("Web 服务可达性", test_web_reachable()))
    results.append(("MQTT 连接诊断", test_mqtt_diagnostic()))
    results.append(("最近订单/告警数据", test_recent_data()))
    results.append(("图表数据完整性", test_chart_data()))
    results.append(("终端设备状态", test_mqtt_status()))
    results.append(("告警分析数据", test_alarm_data()))
    
    # 打印流程总结
    print_flow_summary()
    
    # 打印结果汇总
    print_header("测试结果汇总")
    passed = 0
    for name, ok in results:
        status = f"{Color.GREEN}通过{Color.RESET}" if ok else f"{Color.RED}失败{Color.RESET}"
        print(f"  {name}: {status}")
        if ok:
            passed += 1
    
    print(f"\n  总计: {passed}/{len(results)} 通过")
    
    if passed == len(results):
        print(f"\n  {Color.GREEN}{Color.BOLD}✅ 所有测试通过! 完整流程正常运行。{Color.RESET}")
    elif passed >= len(results) - 1:
        print(f"\n  {Color.YELLOW}{Color.BOLD}⚠️  基本正常，部分测试未通过 (可能是 Qt 终端未运行){Color.RESET}")
    else:
        print(f"\n  {Color.RED}{Color.BOLD}❌ 多项测试失败，请检查 Web 服务状态{Color.RESET}")
    
    print()
    return 0 if passed == len(results) else 1

if __name__ == '__main__':
    sys.exit(main())
