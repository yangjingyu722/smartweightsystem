@echo off
echo === 1. Login ===
curl -s -c cookies.txt -d "username=admin&password=admin123" -L http://127.0.0.1:8088/smartretail-web/login -o nul

echo === 2. Orders List Page ===
curl -s -b cookies.txt http://127.0.0.1:8088/smartretail-web/orders -o orders_page.html
for %%A in (orders_page.html) do echo Page size: %%~zA bytes

echo === 3. Order Detail API (id=457) ===
curl -s -b cookies.txt http://127.0.0.1:8088/smartretail-web/orders/detail?id=457 -o order_detail.json
type order_detail.json
echo.

echo === 4. Order Detail API (id=454, 计件商品) ===
curl -s -b cookies.txt http://127.0.0.1:8088/smartretail-web/orders/detail?id=454 -o order_detail2.json
type order_detail2.json
echo.

echo === 5. Check MQTT Status ===
curl -s -b cookies.txt http://127.0.0.1:8088/smartretail-web/api/mqtt/status -o mqtt_status.json
type mqtt_status.json
echo.

echo === Done ===
