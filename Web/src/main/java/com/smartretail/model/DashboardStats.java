package com.smartretail.model;

import java.util.List;
import java.util.Map;

public class DashboardStats {
    private double todaySales;
    private int todayOrders;
    private int todayAlarms;
    private List<Double> weekSalesTrend;
    private List<Integer> weekOrderTrend;
    private List<Integer> hourly客流;
    private List<Map<String, Object>> topGoods;
    private Map<String, Integer> alarmTypes;

    public double getTodaySales() { return todaySales; }
    public void setTodaySales(double todaySales) { this.todaySales = todaySales; }
    public int getTodayOrders() { return todayOrders; }
    public void setTodayOrders(int todayOrders) { this.todayOrders = todayOrders; }
    public int getTodayAlarms() { return todayAlarms; }
    public void setTodayAlarms(int todayAlarms) { this.todayAlarms = todayAlarms; }
    public List<Double> getWeekSalesTrend() { return weekSalesTrend; }
    public void setWeekSalesTrend(List<Double> weekSalesTrend) { this.weekSalesTrend = weekSalesTrend; }
    public List<Integer> getWeekOrderTrend() { return weekOrderTrend; }
    public void setWeekOrderTrend(List<Integer> weekOrderTrend) { this.weekOrderTrend = weekOrderTrend; }
    public List<Integer> getHourly客流() { return hourly客流; }
    public void setHourly客流(List<Integer> hourly客流) { this.hourly客流 = hourly客流; }
    public List<Map<String, Object>> getTopGoods() { return topGoods; }
    public void setTopGoods(List<Map<String, Object>> topGoods) { this.topGoods = topGoods; }
    public Map<String, Integer> getAlarmTypes() { return alarmTypes; }
    public void setAlarmTypes(Map<String, Integer> alarmTypes) { this.alarmTypes = alarmTypes; }
}
