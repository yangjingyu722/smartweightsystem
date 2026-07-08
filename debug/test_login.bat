@echo off
curl -s -c cookies.txt -d "username=admin&password=admin123" -L http://127.0.0.1:8088/smartretail-web/login -o login_resp.html
echo Login done, checking orders...
curl -s -b cookies.txt http://127.0.0.1:8088/smartretail-web/orders -o orders_page.html
echo Orders page size:
for %%A in (orders_page.html) do echo %%~zA bytes
echo Checking detail API...
curl -s -b cookies.txt http://127.0.0.1:8088/smartretail-web/orders/detail?id=457 -o order_detail.json
echo Detail done.
