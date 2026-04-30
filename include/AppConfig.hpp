#pragma once
#include <string>

struct AppConfig {
    std::string modelPath;
    std::string backendPath;
    std::string inputDir;
    std::string outputDir;
    std::string labelsPath;
    int numInputs = 1;
    bool evalMode = false;
};