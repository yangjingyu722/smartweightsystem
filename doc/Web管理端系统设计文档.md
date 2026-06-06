# SmartRetail-AI Web 管理端系统设计文档

> **版本**: v2.1  
> **更新日期**: 2026-05-31  
> **实现状态**: ✅ 全部完成  
> **技术栈**: Servlet 4.0 + Thymeleaf 3.0 + MySQL 8.0 + ECharts 5.x + Eclipse Paho MQTT  
> **架构模式**: MVC（Model-View-Controller）  
> **运行环境**: Tomcat 9.0+ / JDK 8+

---

## 1. 系统概述

SmartRetail-AI Web 管理端是嵌入式智能收银终端的云端管理平台，面向门店管理员提供数据可视化、历史分析、设备管理、AI决策支持等功能。与嵌入式终端共用同一数据库，通过 Web 界面实现远程运营管控。

### 1.1 核心功能

| 模块 | 功能 | 说明 |
|------|------|------|
| Dashboard | 数据驾驶舱 | 实时营业额、订单数、告警数、客流趋势 |
| 订单管理 | 交易记录查询 | 多条件筛选、订单详情、导出 |
| 告警分析 | 防损数据分析 | 告警趋势、类型分布、风险热力图 |
| 商品管理 | 商品CRUD | 新增/编辑/删除商品、库存管理 |
| 用户管理 | 操作员管理 | 角色分配、登录日志、权限控制 |
| 环境监控 | 温湿度可视化 | 实时曲线、历史趋势、阈值告警 |
| AI决策 | 大模型建议 | 经营分析报告、补货建议、销量预测、智能问答 |
| 报表中心 | 数据报表 | 日报/周报/月报生成与导出 |

### 1.2 技术架构

```
┌──────────────────────────────────────────────────────┐
│                    Browser (PC/Pad)                   │
│           HTML5 + CSS3 + ECharts + AJAX              │
├──────────────────────────────────────────────────────┤
│                  Thymeleaf 模板引擎                    │
│            HTML模板 + 动态数据渲染                      │
├──────────────────────────────────────────────────────┤
│              Servlet Controller 层                    │
│       DashboardServlet / OrderServlet / ...          │
├──────────────────────────────────────────────────────┤
│                Service 业务逻辑层                      │
│       DashboardService / OrderService / ...          │
├──────────────────────────────────────────────────────┤
│               DAO 数据访问层                           │
│            DBUtil (JDBC 直连 MySQL)                   │
├──────────────────────────────────────────────────────┤
│                  MySQL 8.0                            │
│     intelligent_weight_db (与嵌入式终端共用)            │
└──────────────────────────────────────────────────────┘
```

---

## 2. 项目结构

```
Web/
├── pom.xml                                    # Maven 配置
├── src/main/
│   ├── java/com/smartretail/
│   │   ├── controller/                        # Servlet 控制器
│   │   │   ├── LoginServlet.java              # 登录/注销
│   │   │   ├── DashboardServlet.java          # 数据驾驶舱
│   │   │   ├── OrderServlet.java              # 订单管理
│   │   │   ├── AlarmServlet.java              # 告警分析
│   │   │   ├── GoodsServlet.java              # 商品管理
│   │   │   ├── UserServlet.java               # 用户管理
│   │   │   ├── EnvironmentServlet.java        # 环境监控
│   │   │   └── AIServlet.java                 # AI决策
│   │   ├── service/                           # 业务逻辑层
│   │   │   ├── DashboardService.java
│   │   │   ├── OrderService.java
│   │   │   ├── AlarmService.java
│   │   │   ├── GoodsService.java
│   │   │   ├── UserService.java
│   │   │   ├── EnvironmentService.java
│   │   │   ├── AIService.java
│   │   │   └── MqttSyncService.java           # MQTT数据同步（接收终端上报）
│   │   ├── model/                             # 数据模型
│   │   │   ├── User.java
│   │   │   ├── Goods.java
│   │   │   ├── Order.java
│   │   │   ├── Alarm.java
│   │   │   ├── Environment.java
│   │   │   ├── AIAdvice.java
│   │   │   └── DashboardStats.java
│   │   ├── dao/                               # 数据访问层
│   │   │   └── DBUtil.java                    # 数据库连接工具
│   │   ├── listener/                          # 应用监听器
│   │   │   └── AppInitializer.java            # 初始化Thymeleaf + 启动MQTT同步
│   │   │   └── AuthFilter.java                # 登录鉴权过滤器
│   │   └── util/
│   │       ├── JsonUtil.java                  # JSON 工具
│   │       ├── DateUtil.java                  # 日期工具
│   │       └── DeepSeekConfig.java            # DeepSeek API 配置
│   ├── resources/
│   │   ├── templates/                         # Thymeleaf 模板
│   │   │   ├── fragments/
│   │   │   │   ├── layout.html                # 公共布局（侧边栏+顶栏）
│   │   │   │   ├── sidebar.html               # 侧边栏组件
│   │   │   │   └── header.html                # 顶栏组件
│   │   │   ├── login/
│   │   │   │   └── login.html                 # 登录页
│   │   │   ├── dashboard/
│   │   │   │   └── index.html                 # 数据驾驶舱
│   │   │   ├── orders/
│   │   │   │   └── list.html                  # 订单列表
│   │   │   ├── alarms/
│   │   │   │   └── analysis.html              # 告警分析
│   │   │   ├── goods/
│   │   │   │   └── list.html                  # 商品管理
│   │   │   ├── users/
│   │   │   │   └── list.html                  # 用户管理
│   │   │   ├── environment/
│   │   │   │   └── monitor.html               # 环境监控
│   │   │   └── ai/
│   │   │       └── report.html                # AI决策报告
│   │   └── static/
│   │       ├── css/
│   │       │   └── style.css                  # 全局样式（科技风）
│   │       └── js/
│   │           └── charts.js                  # ECharts 图表配置
│   └── webapp/
│       └── WEB-INF/
│           └── web.xml                        # Servlet 配置
└── newaddsql/
    └── web_init.sql                           # Web端新增表与数据
```

---

## 3. 数据库设计

### 3.1 新增表（与原有表共存）

#### 登录日志表 (login_logs)

| 字段 | 类型 | 说明 |
|------|------|------|
| id | INT AUTO_INCREMENT | 主键 |
| user_id | INT | 用户ID |
| username | VARCHAR(50) | 用户名 |
| login_ip | VARCHAR(50) | 登录IP |
| login_time | DATETIME | 登录时间 |
| logout_time | DATETIME | 注销时间 |
| status | TINYINT | 1-成功 0-失败 |

#### 操作日志表 (operation_logs)

| 字段 | 类型 | 说明 |
|------|------|------|
| id | INT AUTO_INCREMENT | 主键 |
| user_id | INT | 操作员ID |
| username | VARCHAR(50) | 用户名 |
| action | VARCHAR(100) | 操作类型 |
| target | VARCHAR(100) | 操作对象 |
| detail | TEXT | 操作详情 |
| ip | VARCHAR(50) | 操作IP |
| created_at | DATETIME | 操作时间 |

#### AI建议记录表 (ai_advice_logs)

| 字段 | 类型 | 说明 |
|------|------|------|
| id | INT AUTO_INCREMENT | 主键 |
| advice_type | VARCHAR(50) | 建议类型 |
| request_data | TEXT | 请求数据(JSON) |
| response_data | TEXT | 返回建议(JSON) |
| model | VARCHAR(50) | 使用模型 |
| created_at | DATETIME | 生成时间 |

#### 日报表 (daily_reports)

| 字段 | 类型 | 说明 |
|------|------|------|
| id | INT AUTO_INCREMENT | 主键 |
| report_date | DATE | 报表日期 |
| total_sales | DECIMAL(12,2) | 总营业额 |
| order_count | INT | 订单数 |
| alarm_count | INT | 告警数 |
| top_goods | VARCHAR(255) | 热销商品 |
| peak_hour | VARCHAR(20) | 高峰时段 |
| avg_temperature | DECIMAL(5,2) | 平均温度 |
| avg_humidity | DECIMAL(5,2) | 平均湿度 |
| ai_summary | TEXT | AI总结 |
| created_at | DATETIME | 生成时间 |

---

## 4. 接口设计

### 4.1 页面路由

| URL | 方法 | 说明 | 权限 |
|-----|------|------|------|
| `/login` | GET/POST | 登录页面 | 公开 |
| `/logout` | GET | 注销 | 已登录 |
| `/dashboard` | GET | 数据驾驶舱 | 已登录 |
| `/orders` | GET | 订单列表 | 已登录 |
| `/orders/detail?id=X` | GET | 订单详情 | 已登录 |
| `/orders/export` | GET | 导出CSV | admin |
| `/alarms` | GET | 告警分析 | 已登录 |
| `/alarms/data` | GET | 告警图表数据(JSON) | 已登录 |
| `/goods` | GET | 商品列表 | 已登录 |
| `/goods/add` | POST | 新增商品 | admin |
| `/goods/edit` | POST | 编辑商品 | admin |
| `/goods/delete` | POST | 删除商品 | admin |
| `/users` | GET | 用户列表 | admin |
| `/users/add` | POST | 新增用户 | admin |
| `/users/edit` | POST | 编辑用户 | admin |
| `/environment` | GET | 环境监控 | 已登录 |
| `/environment/data` | GET | 环境数据(JSON) | 已登录 |
| `/ai/report` | GET | AI决策报告 | 已登录 |
| `/ai/generate` | POST | 生成AI报告 | 已登录 |
| `/ai/chat` | POST | 智能问答（DeepSeek） | 已登录 |
| `/api/dashboard/stats` | GET | 仪表盘数据(JSON) | 已登录 |
| `/api/orders/trend` | GET | 订单趋势(JSON) | 已登录 |

### 4.2 JSON API（供 ECharts 图表调用）

#### GET /api/dashboard/stats

```json
{
  "todaySales": 12450.00,
  "todayOrders": 86,
  "todayAlarms": 3,
  "weekSalesTrend": [980, 1200, 1350, 1100, 1580, 2100, 1850],
  "hourly客流": [5, 12, 25, 38, 42, 30, 28, 35, 40, 45, 38, 20],
  "topGoods": [{"name": "苹果", "amount": 2340}, ...],
  "alarmTypes": {"压秤作弊": 2, "遮挡": 1}
}
```

#### GET /alarms/data

```json
{
  "dates": ["05-24", "05-25", "05-26", "05-27", "05-28", "05-29", "05-30"],
  "counts": [5, 3, 8, 2, 6, 4, 3],
  "typeDistribution": [
    {"name": "压秤作弊", "value": 12},
    {"name": "遮挡秤盘", "value": 8},
    {"name": "换货", "value": 5}
  ]
}
```

#### POST /ai/generate（AI 分析报告）

```json
// 请求
type=general  // general/sales_forecast/inventory

// 响应
{
  "type": "运营分析",
  "title": "门店经营综合分析报告",
  "content": "今日经营概况：\n• 营业额：xxx元\n• 建议：...",
  "suggestions": ["建议1", "建议2", "建议3"],
  "model": "deepseek-v4-flash"
}
```

#### POST /ai/chat（智能问答）

```json
// 请求
message=今天哪些商品卖得好？

// 响应
{
  "reply": "📊 今日热销商品 TOP5：\n1. 🥩 牛肉（¥86）\n2. ..."
}
```

### 4.3 DeepSeek API 集成

- **模型**: deepseek-v4-flash（推理模型）
- **API 地址**: https://api.deepseek.com/v1/chat/completions
- **认证方式**: Bearer Token
- **响应格式**: 推理模型使用 `reasoning_content` 字段返回思考过程，`content` 字段返回最终答案
- **降级策略**: API 不可用时自动降级为本地数据分析
- **配置管理**: `DeepSeekConfig.java` 统一管理 API 参数

---

## 5. 页面设计

### 5.1 科技风设计规范

- **主色调**: `#00E5FF`（青色）、`#0F172A`（深蓝背景）
- **辅助色**: `#10B981`（成功绿）、`#F59E0B`（警告黄）、`#EF4444`（危险红）
- **字体**: 系统默认无衬线字体，数据用 `Consolas` 等宽字体
- **图表**: ECharts 暗色主题，渐变色柱状图/折线图
- **动效**: 数据卡片数字滚动动画，图表渐入动画
- **布局**: 左侧固定侧边栏 + 右侧内容区，响应式

### 5.2 页面清单

| 页面 | 路径 | 核心组件 |
|------|------|----------|
| 登录 | `/login` | 居中登录卡片，背景粒子动画 |
| 驾驶舱 | `/dashboard` | 4个统计卡片 + 3个ECharts图 + 实时告警滚动 |
| 订单 | `/orders` | 搜索筛选 + 数据表格 + 分页 + 详情弹窗 |
| 告警 | `/alarms` | 趋势折线图 + 类型饼图 + 告警记录表格 |
| 商品 | `/goods` | 商品表格 + 新增/编辑弹窗 + 搜索 |
| 用户 | `/users` | 用户表格 + 角色标签 + 新增/编辑弹窗 |
| 环境 | `/environment` | 温湿度实时曲线 + 历史趋势图 |
| AI决策 | `/ai` | 数据分析仪表盘 + 智能问答（DeepSeek） + 历史记录 |

---

## 6. 安全设计

### 6.1 登录鉴权

- `AuthFilter` 过滤器拦截所有请求（除 `/login` 和 `/static/*`）
- Session 中存储 `userId`、`username`、`role`
- 未登录自动跳转 `/login`
- 登录失败记录到 `login_logs` 表

### 6.2 权限控制

| 角色 | 可访问模块 |
|------|-----------|
| admin | 全部模块 + 用户管理 + 商品删除 + 报表导出 |
| operator | 驾驶舱 + 订单查看 + 告警查看 + 环境监控 |

### 6.3 操作审计

- 商品增删改、用户管理等操作记录到 `operation_logs` 表
- 记录操作人、操作类型、操作详情、IP地址

---

## 7. 依赖清单

| 依赖 | 版本 | 用途 |
|------|------|------|
| javax.servlet-api | 4.0.1 | Servlet API |
| thymeleaf | 3.0.15 | 模板引擎 |
| thymeleaf-servlet | 3.0.15 | Servlet集成 |
| mysql-connector-j | 8.0.33 | MySQL JDBC驱动 |
| jackson-databind | 2.15.2 | JSON序列化 |
| gson | 2.10.1 | JSON工具 |
| commons-lang3 | 3.12.0 | 字符串工具 |
| org.eclipse.paho.mqttv3 | 1.2.5 | MQTT客户端（接收终端上报数据） |

前端CDN：
- ECharts 5.4.3
- Font Awesome 6.4.0（图标）

---

## 8. 部署方式

### 8.1 完整部署流程

```bash
# === 第一步：开发板 (K1 Muse Pi Pro) ===

# 安装 Qt5（官方教程）
sudo apt-get update
sudo apt-get install build-essential qtbase5-gles-dev qtchooser \
    qt5-qmake qtbase5-dev-tools qtwayland5 \
    qtdeclarative5-dev qtquickcontrols2-5-dev libqt5sql5-sqlite

# 安装 MQTT Broker
sudo apt-get install mosquitto
mosquitto -d -p 1883

# 传输代码并编译
scp -r IntelligentWeighingSystem/ root@板子IP:/home/root/
ssh root@板子IP
cd ~/IntelligentWeighingSystem
qmake IntelligentWeighingSystem.pro && make -j$(nproc)

# 运行 Qt 终端
export QT_QPA_PLATFORM=wayland
./IntelligentWeighingSystem

# === 第二步：Windows PC ===

# 初始化 MySQL
mysql -u root -p intelligent_weight_db < Web/newaddsql/web_init.sql

# 启动 Web 管理端
cd Web && mvn tomcat7:run
# 访问 http://localhost:8088/smartretail-web/login

# === 数据同步自动生效 ===
# 开发板 Qt 终端 → MQTT → Windows Web 端
```

---

## 9. 与嵌入式终端的数据关系

```
┌─────────────────┐    MQTT同步上报    ┌─────────────────┐
│  嵌入式收银终端   │ ───────────────→  │   Web管理端      │
│  (SQLite本地)    │     订单/告警/     │   (MySQL云端)    │
│                 │     环境数据       │                 │
│  smartretail.db │                   │  intelligent_   │
│  (写入本地)      │ ←───────────────  │  weight_db      │
│                 │    商品/用户下发    │  (读取+管理)     │
└─────────────────┘                   └─────────────────┘
```

- **终端本地**: SQLite 嵌入式数据库，零依赖、自动建表、离线可用
- **Web 管理端**: MySQL 8.0 云端数据库，提供 Web 界面进行数据可视化和管理
- **数据同步**: 终端通过 MQTT 上报订单、告警、环境数据到云端；Web 端通过 MqttSyncService 自动接收并写入 MySQL
- **表结构一致**: 两端共用相同的表结构（goods/orders/alarms/environment/users），确保数据兼容
- **MQTT 同步主题**:
  - `/store/data` → orders 表（订单数据）
  - `/store/alarm` → alarms 表（告警数据）
  - `/store/environment` → environment 表（环境数据）
- **同步服务**: `MqttSyncService` 在 Web 应用启动时自动连接 MQTT Broker，接收终端数据并写入 MySQL
