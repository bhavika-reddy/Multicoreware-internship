#pragma once
#include <string>
#include <chrono>
#include <iostream>
#include <fstream>
#include <vector>
#include <map>
#include <windows.h>

// Profiling metrics structure
struct ProfileMetrics {
    std::string name;
    double timeMs = 0.0;
    double cycles = 0.0;
    size_t memoryBytes = 0;
    int count = 0;
};

class Logger {
private:
    inline static std::vector<ProfileMetrics> s_metrics;
    inline static std::ofstream s_profilerFile;

public:
    static void log(const std::string& msg) {
        std::cout << "[LOG] " << msg << std::endl;
    }

    static void logLayerTime(const std::string& layerName, double ms, bool pass) {
        std::string status = pass ? "PASS" : "FAIL";
        std::cout << layerName << " -> " << ms << "ms -> " << status << std::endl;
    }

    static auto now() {
        return std::chrono::high_resolution_clock::now();
    }

    static double elapsedMs(
        std::chrono::high_resolution_clock::time_point start,
        std::chrono::high_resolution_clock::time_point end) {
        return std::chrono::duration<double, std::milli>(end - start).count();
    }

    // Profiling functions
    static void recordMetric(const std::string& name, double timeMs, double cycles = 0.0, size_t memBytes = 0) {
        for (auto& m : s_metrics) {
            if (m.name == name) {
                m.timeMs += timeMs;
                m.cycles += cycles;
                m.memoryBytes = std::max(m.memoryBytes, memBytes);
                m.count++;
                return;
            }
        }
        // New metric
        ProfileMetrics metric;
        metric.name = name;
        metric.timeMs = timeMs;
        metric.cycles = cycles;
        metric.memoryBytes = memBytes;
        metric.count = 1;
        s_metrics.push_back(metric);
    }

    static void startProfilingSession(const std::string& filename) {
        s_profilerFile.open(filename, std::ios::app);
        if (s_profilerFile.is_open()) {
            s_profilerFile << "=== Profiling Session ===\n";
            s_profilerFile << "Timestamp: " << std::chrono::system_clock::now().time_since_epoch().count() << "\n\n";
        }
    }

    static void endProfilingSession() {
        if (s_profilerFile.is_open()) {
            s_profilerFile << "\n=== End Session ===\n\n";
            s_profilerFile.flush();
        }
    }

    static void generateProfilingReport(const std::string& filename) {
        std::ofstream file(filename);
        if (!file.is_open()) {
            std::cerr << "Failed to open profiling report file: " << filename << std::endl;
            return;
        }

        file << "=== QNN CIFAR10 Performance Report ===\n\n";
        file << "Layer/Component Timing Analysis\n";
        file << "================================\n\n";

        file << "Component         | Count | Avg Time(ms) | Total Time(ms) | Cycles | Avg Memory(B)\n";
        file << "---|---|---|---|---|---\n";

        double totalTime = 0.0;
        double totalCycles = 0.0;

        for (const auto& m : s_metrics) {
            double avgTime = m.count > 0 ? m.timeMs / m.count : 0.0;
            file << m.name << " | " << m.count << " | " 
                 << avgTime << " | " << m.timeMs << " | " 
                 << m.cycles << " | " << m.memoryBytes << "\n";
            totalTime += m.timeMs;
            totalCycles += m.cycles;
        }

        file << "\n=== Summary ===\n";
        file << "Total Time: " << totalTime << " ms\n";
        file << "Total Cycles: " << totalCycles << "\n";
        file << "Metric Count: " << s_metrics.size() << "\n";

        file.close();
        std::cout << "[PROFILE] Report saved to " << filename << std::endl;
    }

    static void clearMetrics() {
        s_metrics.clear();
    }

    // Get CPU cycles using Windows performance counter
    static double getCPUCycles() {
        LARGE_INTEGER counter;
        QueryPerformanceCounter(&counter);
        return static_cast<double>(counter.QuadPart);
    }

    static double estimateCycles(double timeMs) {
        return timeMs * 1000000.0; 
    }
};
