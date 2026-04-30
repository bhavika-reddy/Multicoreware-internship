#include <iostream>
#include <iomanip>
#include <string>
#include <vector>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <windows.h>

// OpenCV
#include <opencv2/opencv.hpp>

#include "AppConfig.hpp"
#include "Logger.hpp"
#include "QnnInference.hpp"

// CIFAR-10 class labels
const std::vector<std::string> CIFAR10_CLASSES = {
    "airplane", "automobile", "bird", "cat", "deer",
    "dog", "frog", "horse", "ship", "truck"
};

// Loading ground truth labels from file
std::vector<int> loadLabels(const std::string& path) {
    std::vector<int> labels;
    std::ifstream f(path);
    int label;
    while (f >> label) labels.push_back(label);
    return labels;
}

// Parse command line arguments
AppConfig parseArgs(int argc, char* argv[]) {
    AppConfig config;
    for (int i = 1; i < argc; i++) {
        std::string arg = argv[i];
        if (arg == "--model" && i + 1 < argc)
            config.modelPath = argv[++i];
        else if (arg == "--backend" && i + 1 < argc)
            config.backendPath = argv[++i];
        else if (arg == "--input" && i + 1 < argc)
            config.inputDir = argv[++i];
        else if (arg == "--output" && i + 1 < argc)
            config.outputDir = argv[++i];
        else if (arg == "--num" && i + 1 < argc)
            config.numInputs = std::stoi(argv[++i]);
        else if (arg == "--eval")
            config.evalMode = true;
        else if (arg == "--labels" && i + 1 < argc)
            config.labelsPath = argv[++i];
    }
    return config;
}

// Preprocess image using OpenCV
std::vector<float> preprocessImage(const std::string& imagePath) {
    cv::Mat img = cv::imread(imagePath);
    if (img.empty()) {
        std::cerr << "Failed to read image: " << imagePath << std::endl;
        return {};
    }

    cv::Mat resized;
    cv::resize(img, resized, cv::Size(32, 32));

    cv::Mat rgb;
    cv::cvtColor(resized, rgb, cv::COLOR_BGR2RGB);

    cv::Mat floatImg;
    rgb.convertTo(floatImg, CV_32F, 1.0 / 255.0);

    // CIFAR-10 normalization
    cv::Scalar mean(0.4914f, 0.4822f, 0.4465f);
    cv::Scalar std(0.2023f, 0.1994f, 0.2010f);
    cv::subtract(floatImg, mean, floatImg);
    cv::divide(floatImg, std, floatImg);

    // Format: NHWC (HWC with batch=1)
    // Each pixel: [R, G, B] interleaved
    std::vector<float> inputData;
    inputData.reserve(3 * 32 * 32);
    
    // floatImg is 3-channel, so each pixel is accessed as Vec3f
    for (int h = 0; h < 32; h++) {
        for (int w = 0; w < 32; w++) {
            cv::Vec3f pixel = floatImg.at<cv::Vec3f>(h, w);
            inputData.push_back(pixel[0]);  // R
            inputData.push_back(pixel[1]);  // G
            inputData.push_back(pixel[2]);  // B
        }
    }

    return inputData;
}

// Postprocess: argmax with debug output
int postprocess(const std::vector<float>& output) {
    // Debug: print output scores
    std::cout << "[DEBUG] Output scores: ";
    for (size_t i = 0; i < output.size(); i++) {
        std::cout << std::fixed << std::setprecision(4) << output[i];
        if (i < output.size() - 1) std::cout << ", ";
    }
    std::cout << std::endl;
    
    // Find argmax
    int maxIdx = 0;
    float maxVal = output[0];
    for (size_t i = 1; i < output.size(); i++) {
        if (output[i] > maxVal) {
            maxVal = output[i];
            maxIdx = i;
        }
    }
    
    std::cout << "[DEBUG] Max class: " << maxIdx << " (score: " << std::fixed << std::setprecision(4) << maxVal << ")" << std::endl;
    return maxIdx;
}

int main(int argc, char* argv[]) {
    Logger::log("=== QNN CIFAR10 Inference App ===");

    AppConfig config = parseArgs(argc, argv);

    if (config.modelPath.empty() || config.inputDir.empty()) {
        std::cerr << "Usage: qnn_cifar10 "
                  << "--model <dll> --backend <QnnCpu.dll> "
                  << "--input <dir> --output <dir> "
                  << "--num <N> [--eval] [--labels <file>]" << std::endl;
        return -1;
    }

    Logger::log("Model:   " + config.modelPath);
    Logger::log("Backend: " + config.backendPath);
    Logger::log("Input:   " + config.inputDir);
    Logger::log("N:       " + std::to_string(config.numInputs));
    Logger::log("Eval:    " + std::string(config.evalMode ? "ON" : "OFF"));

    // Load ground truth labels
    std::vector<int> groundTruth;
    if (config.evalMode && !config.labelsPath.empty()) {
        groundTruth = loadLabels(config.labelsPath);
        Logger::log("Loaded " + std::to_string(groundTruth.size()) + " labels");
    }

    // Initialize QNN Engine
    Logger::log("Initializing QNN Engine...");
    QnnInference qnn;
    if (!qnn.initialize(config.backendPath, config.modelPath)) {
        std::cerr << "[ERROR] Failed to initialize QNN!" << std::endl;
        return -1;
    }
    Logger::log("QNN Engine ready!");

    // Collect images
    std::vector<std::string> imagePaths;
    for (const auto& entry : std::filesystem::directory_iterator(config.inputDir)) {
        std::string ext = entry.path().extension().string();
        if (ext == ".jpg" || ext == ".jpeg" || ext == ".png") {
            imagePaths.push_back(entry.path().string());
            if ((int)imagePaths.size() >= config.numInputs) break;
        }
    }
    std::sort(imagePaths.begin(), imagePaths.end());
    Logger::log("Found " + std::to_string(imagePaths.size()) + " images");


    // Use report folder relative to input directory
    std::filesystem::path inputPath(config.inputDir);
    std::filesystem::path projectRoot = inputPath.parent_path().parent_path();
    std::filesystem::path reportDir = projectRoot / "report";
    std::filesystem::path outputDir(config.outputDir);

    std::filesystem::create_directories(reportDir);
    std::filesystem::create_directories(outputDir);

    std::string logPath  = (reportDir / "execution_log.txt").string();
    std::string profPath = (reportDir / "profiling_report.txt").string();

    // Append mode so multiple runs accumulate
    std::ofstream logFile(logPath, std::ios::app);
    logFile << "\n=== Run: " << config.numInputs << " images requested ===\n";

    // Start profiling
    Logger::startProfilingSession(profPath);

    // Inference loop
    int correct  = 0;
    int total    = 0;
    double totalMs = 0.0;

    Logger::log("Starting inference loop...");

    for (size_t i = 0; i < imagePaths.size(); i++) {
        auto start = Logger::now();

        // Step 1: Preprocess
        auto t1 = Logger::now();
        std::vector<float> inputData = preprocessImage(imagePaths[i]);
        auto t2 = Logger::now();
        double preMs = Logger::elapsedMs(t1, t2);
        Logger::recordMetric("Preprocess", preMs, Logger::estimateCycles(preMs));

        if (inputData.empty()) continue;

        // Step 2: Real QNN Inference
        auto t3 = Logger::now();
        std::vector<float> output = qnn.infer(inputData);
        auto t4 = Logger::now();
        double inferMs = Logger::elapsedMs(t3, t4);
        Logger::recordMetric("Inference", inferMs, Logger::estimateCycles(inferMs));

        if (output.empty()) {
            Logger::log("Inference failed for: " + imagePaths[i]);
            continue;
        }

        // Step 3: Postprocess
        auto t5 = Logger::now();
        int predicted = postprocess(output);
        auto t6 = Logger::now();
        double postMs = Logger::elapsedMs(t5, t6);
        Logger::recordMetric("Postprocess", postMs, Logger::estimateCycles(postMs));

        std::string predictedLabel = CIFAR10_CLASSES[predicted];

        auto end = Logger::now();
        double ms = Logger::elapsedMs(start, end);
        totalMs += ms;

        // Accuracy check
        bool pass = false;
        if (config.evalMode && i < groundTruth.size()) {
            pass = (predicted == groundTruth[i]);
            if (pass) correct++;
        }

        // Log result
        std::string logLine = "Image_" + std::to_string(i) +
            " -> " + predictedLabel +
            " -> " + std::to_string(ms) + "ms" +
            (config.evalMode ? (pass ? " -> PASS" : " -> FAIL") : "");

        Logger::log(logLine);
        if (logFile.is_open()) logFile << logLine << "\n";
        total++;
    }

    // Summary
    Logger::log("=== SUMMARY ===");
    Logger::log("Total images: " + std::to_string(total));
    if (total > 0)
        Logger::log("Avg latency:  " + std::to_string(totalMs / total) + "ms");

    if (config.evalMode && total > 0) {
        float accuracy = (float)correct / total * 100.0f;
        Logger::log("Correct:      " + std::to_string(correct) + "/" + std::to_string(total));
        Logger::log("Accuracy:     " + std::to_string(accuracy) + "%");
        if (logFile.is_open())
            logFile << "Accuracy: " << accuracy << "%\n";
    }

    logFile.close();

    // Generate profiling report
    Logger::endProfilingSession();
    Logger::generateProfilingReport(profPath);
    Logger::log("Reports saved to: " + reportDir.string() + "/");

    // Cleanup
    qnn.cleanup();
    Logger::log("Done!");

    return 0;
}