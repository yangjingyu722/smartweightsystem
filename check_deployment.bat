@echo off
echo ============================================================
echo Vision Daemon Deployment Verification
echo ============================================================
echo.

echo 1. Checking model files...
if exist "hand_model\outputs\hand_full_v1\weights\best.onnx" (
    echo    [OK] Hand detection model exists
) else (
    echo    [FAIL] Hand detection model NOT found
)

if exist "ai-models\fruit-classifier\new_by.onnx" (
    echo    [OK] Fruit classification model exists
) else (
    echo    [FAIL] Fruit classification model NOT found
)

echo.
echo 2. Checking Python dependencies...
python -c "import cv2; print('    [OK] OpenCV:', cv2.__version__)" 2>nul || echo    [FAIL] OpenCV not installed
python -c "import numpy; print('    [OK] NumPy:', numpy.__version__)" 2>nul || echo    [FAIL] NumPy not installed
python -c "import onnxruntime; print('    [OK] ONNXRuntime:', onnxruntime.__version__)" 2>nul || echo    [FAIL] ONNXRuntime not installed

echo.
echo 3. Checking vision_daemon ports...
netstat -ano | findstr "12346" >nul
if %errorlevel%==0 (
    echo    [OK] TCP port 12346 is listening
) else (
    echo    [FAIL] TCP port 12346 NOT listening
)

netstat -ano | findstr "8089" >nul
if %errorlevel%==0 (
    echo    [OK] HTTP port 8089 is listening
) else (
    echo    [FAIL] HTTP port 8089 NOT listening
)

echo.
echo ============================================================
echo Verification Complete
echo ============================================================
echo.
echo If all checks passed, your model is correctly deployed!
echo.
echo Next steps:
echo   1. Recompile Qt app: make clean ^&^& make
echo   2. Run Qt app: ./IntelligentWeighingSystem
echo   3. Place fruit in front of camera to test recognition
echo.
pause
