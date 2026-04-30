# QNN CIFAR10 Inference Application

A production-style C++ inference application that classifies images using a trained CIFAR-10 CNN model deployed via the Qualcomm Neural Network (QNN) SDK on the CPU backend.

**Accuracy: 83.8% | Avg Inference: 0.59ms/image | Platform: Windows x64**


## What This Project Does

1. Takes CIFAR-10 test images as input
2. Preprocesses them using OpenCV (resize, normalize, CHW format)
3. Runs inference through a compiled QNN model on the CPU backend
4. Outputs predicted class labels with timing and optional accuracy evaluation


## Project Structure

```
Part3/
├── src/
│   └── main.cpp                       # Main application (inference loop)
├── include/
│   ├── QnnInference.hpp               # QNN engine wrapper class
│   ├── Logger.hpp                     # Profiling and logging
│   └── AppConfig.hpp                  # CLI argument configuration
├── utilities/src/                     # QNN SDK utility files
├── data/
│   ├── CIFAR10_final.onnx             # Exported PyTorch model (FP32)
│   ├── cifar10_final_qnn.bin          # Compiled QNN model weights
│   ├── cifar10_final_qnn_net.json     # Model architecture metadata
│   ├── libs_final/x64/
│   │   └── cifar10_final_qnn.dll      # Compiled QNN model library
│   └── labels.txt                     # Ground truth labels
├── calibration/                       # Calibration images for INT8 quantization
├── Report/
│   ├── execution_log.txt              # Per-image inference log
│   ├── profiling_report.txt           # Layer-wise timing report
│   └── Performance_Report.md         # Full performance analysis
├── CMakeLists.txt                     # CMake build configuration
├── extract_cifar10_assets.py          # Generate test images from CIFAR-10
├── generate_calibration_list.py       # Generate INT8 calibration data
├── run_test.ps1                       # Quick PowerShell test runner
└── run_test.bat                       # Quick batch test runner
```

---

## Tools and Versions

- Windows 10/11 x64
- Visual Studio 2019+ (C++17)
- CMake 3.16+
- OpenCV 4.x with development headers
- Qualcomm QAIRT SDK 2.26+
- Python 3.8+ with PyTorch & torchvision

## Setup Steps

### Step 1 — Set QNN Environment Variable 

Open PowerShell and run:

```powershell
[System.Environment]::SetEnvironmentVariable("QNN_SDK_ROOT", "C:\Qualcomm\qairt\2.26.2.240911", "User")
$env:QNN_SDK_ROOT = "C:\Qualcomm\qairt\2.26.2.240911"
```

### Step 2 — Create Python Virtual Environment

```powershell
py -3.10 -m venv qnn_env
qnn_env\Scripts\activate.ps1
pip install pyyaml onnx==1.13.0 onnxruntime==1.16.0 numpy pandas scipy
pip install Pillow torchvision torch opencv-python
```

---

## Build the Application

```powershell
cd Part3
mkdir build && cd build
cmake .. -G "Visual Studio 17 2022" -A x64 -DOpenCV_DIR="C:/opencv/opencv/build"
cmake --build . --config Release
```

#### Note : "Copy QnnCpu.dll and opencv_world*.dll to Release folder"

---

## Prepare Test Data

### Extract CIFAR-10 Test Images

```powershell
qnn_env\Scripts\activate.ps1
python extract_cifar10_assets.py
```

This automatically downloads CIFAR-10 and extracts test images to `data\images\` with ground truth labels in `data\labels.txt`.

To change the number of images, edit the last line of `extract_cifar10_assets.py`:
```python
extract_cifar10_test_assets(num_samples=1000)  #by default its 100 you can change it
```

---

## Run the Application

```powershell
.\build\Release\qnn_cifar10.exe `
    --model   "data\libs_final\x64\cifar10_final_qnn.dll" `
    --backend "C:\Qualcomm\qairt\2.26.2.240911\lib\x86_64-windows-msvc\QnnCpu.dll" `
    --input   "data\images" `
    --output  "data\output" `
    --labels  "data\labels.txt" `
    --num     1000 ` #can change this accordingly
    --eval
```

### Output Files

After running, check Report directory:

execution_log.txt
Per-image inference results:

[LOG] Image_0 -> airplane -> 2.34ms -> PASS
[LOG] Image_1 -> cat -> 1.89ms -> PASS
...
[LOG] === SUMMARY ===
[LOG] Total images: 1000
[LOG] Avg latency: 2.15ms
[LOG] Correct: 838/1000
[LOG] Accuracy: 83.800003%

profiling_report.txt 

Detailed performance metrics:

- Per-layer execution time
- Memory usage
- CPU cycles estimation
- Bottleneck analysis


## TroubleShooting 

1. "QnnCpu.dll not found"
Solution: Copy from your QNN SDK installation:
```powershell
Copy-Item "C:\Qualcomm\qairt\2.26.2.240911\lib\x86_64-windows-msvc\QnnCpu.dll" -Destination "build\Release\"
```

2. "OpenCV DLL missing"
Solution: Copy OpenCV binaries to Release folder:
```powershell
Copy-Item "C:\opencv\opencv\build\x64\vc16\bin\opencv_world*.dll" -Destination "build\Release\"
```

3. "Python: ModuleNotFoundError: torch"
Solution: Activate venv and reinstall dependencies:
```powershell
qnn_env\Scripts\activate.ps1
pip install torch torchvision
```

4. "CMake: OpenCV not found"
Solution: Specify OpenCV path explicitly:
```powershell
cmake .. -DOpenCV_DIR="C:\path\to\opencv\build"
```

5. "No images found in data\images"
Solution: Ensure Python extraction completed successfully:
```powershell
python extract_cifar10_assets.py
# Verify: ls data\images | measure-object
# Should show 1000 files
```

6. Model DLL failed to load"
Solution: Verify file exists and paths are correct:
```powershell
ls "data\libs_final\x64\"
# Should contain: cifar10_final_qnn.dll
```
