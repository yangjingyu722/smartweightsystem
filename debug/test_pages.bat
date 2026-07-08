@echo off
chcp 65001 >nul
echo === Login ===
curl -s -c cookies.txt -d "username=admin&password=admin123" -L http://127.0.0.1:8088/smartretail-web/login -o nul

echo === Orders Page ===
curl -s -b cookies.txt "http://127.0.0.1:8088/smartretail-web/orders" -o orders_test.html
for %%A in (orders_test.html) do echo Size: %%~zA bytes
findstr /C:"empty-state" /C:"暂无订单" /C:"ORD" /C:"500" /C:"error" orders_test.html

echo.
echo === Environment Page ===
curl -s -b cookies.txt "http://127.0.0.1:8088/smartretail-web/environment" -o env_test.html
for %%A in (env_test.html) do echo Size: %%~zA bytes
findstr /C:"tempChart" /C:"humiChart" /C:"envChart" /C:"500" /C:"error" /C:"todayData" env_test.html

echo.
echo === Environment Data API ===
curl -s -b cookies.txt "http://127.0.0.1:8088/smartretail-web/environment/data?type=today" -o env_data.json
for %%A in (env_data.json) do echo Size: %%~zA bytes
