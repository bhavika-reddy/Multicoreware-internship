@echo off
setlocal enabledelayedexpansion

cd /d "c:\Users\BHAVI\OneDrive\Desktop\MWC\deep learning\Part3\build\Debug"

echo Testing QNN CIFAR10 Inference...
echo.

qnn_cifar10.exe ^
  --model "..\..\data\libs\x64\cifar10_qnn.dll" ^
  --backend "C:\Qualcomm\qairt\2.26.2.240911\lib\x86_64-windows-msvc\QnnCpu.dll" ^
  --input "..\..\data\images" ^
  --output "..\output" ^
  --num 10 ^
  --eval ^
  --labels "..\..\data\labels.txt"

echo.
echo Test completed!
pause
