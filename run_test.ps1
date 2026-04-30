#!/usr/bin/env pwsh

$exePath = "c:\Users\BHAVI\OneDrive\Desktop\MWC\deep learning\Part3\build\Debug\qnn_cifar10.exe"
$modelDll = "c:\Users\BHAVI\OneDrive\Desktop\MWC\deep learning\Part3\data\libs\x64\cifar10_qnn.dll"
$backendDll = "C:\Qualcomm\qairt\2.26.2.240911\lib\x86_64-windows-msvc\QnnCpu.dll"
$inputDir = "c:\Users\BHAVI\OneDrive\Desktop\MWC\deep learning\Part3\data\images"
$outputDir = "c:\Users\BHAVI\OneDrive\Desktop\MWC\deep learning\Part3\build\output"
$labelsFile = "c:\Users\BHAVI\OneDrive\Desktop\MWC\deep learning\Part3\data\labels.txt"

Write-Host "Testing QNN CIFAR10 Inference Application"
Write-Host "==========================================="
Write-Host "Model DLL:   $modelDll"
Write-Host "Backend DLL: $backendDll"
Write-Host "Input Dir:   $inputDir"
Write-Host ""

# Run the application
& $exePath --model $modelDll --backend $backendDll --input $inputDir --output $outputDir --num 10 --eval --labels $labelsFile

Write-Host ""
Write-Host "Test completed!"
Write-Host "Check output directory: $outputDir"
