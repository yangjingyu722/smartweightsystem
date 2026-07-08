@echo off
chcp 65001 >nul
echo === 1. Login ===
curl -s -c cookies.txt -d "username=admin&password=admin123" -L http://127.0.0.1:8088/smartretail-web/login -o nul

echo === 2. Orders List Page ===
curl -s -b cookies.txt "http://127.0.0.1:8088/smartretail-web/orders?page=1&pageSize=10" -o orders_page.html
for %%A in (orders_page.html) do echo Page size: %%~zA bytes

echo === 3. Order Detail for Test MQTT Order (id=497) ===
curl -s -b cookies.txt "http://127.0.0.1:8088/smartretail-web/orders/detail?id=497" -o order_detail_497.json
type order_detail_497.json
echo.
echo.

echo === 4. Order Detail for Test MQTT Piece Order (id=498) ===
curl -s -b cookies.txt "http://127.0.0.1:8088/smartretail-web/orders/detail?id=498" -o order_detail_498.json
type order_detail_498.json
echo.

echo === 5. MQTT Status ===
curl -s -b cookies.txt http://127.0.0.1:8088/smartretail-web/api/mqtt/status -o mqtt_status.json
type mqtt_status.json
echo.

echo === Done ===
