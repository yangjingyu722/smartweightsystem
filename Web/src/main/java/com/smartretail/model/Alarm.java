package com.smartretail.model;

import java.sql.Timestamp;

public class Alarm {
    private int id;
    private String alarmType;
    private double riskScore;
    private double weightData;
    private String captureImg;
    private String sensorData;
    private String description;
    private int status;      // 0-未处理 1-已处理 2-已忽略
    private int operatorId;
    private Timestamp createdAt;

    public int getId() { return id; }
    public void setId(int id) { this.id = id; }
    public String getAlarmType() { return alarmType; }
    public void setAlarmType(String alarmType) { this.alarmType = alarmType; }
    public double getRiskScore() { return riskScore; }
    public void setRiskScore(double riskScore) { this.riskScore = riskScore; }
    public double getWeightData() { return weightData; }
    public void setWeightData(double weightData) { this.weightData = weightData; }
    public String getCaptureImg() { return captureImg; }
    public void setCaptureImg(String captureImg) { this.captureImg = captureImg; }
    public String getSensorData() { return sensorData; }
    public void setSensorData(String sensorData) { this.sensorData = sensorData; }
    public String getDescription() { return description; }
    public void setDescription(String description) { this.description = description; }
    public int getStatus() { return status; }
    public void setStatus(int status) { this.status = status; }
    public int getOperatorId() { return operatorId; }
    public void setOperatorId(int operatorId) { this.operatorId = operatorId; }
    public Timestamp getCreatedAt() { return createdAt; }
    public void setCreatedAt(Timestamp createdAt) { this.createdAt = createdAt; }
}
