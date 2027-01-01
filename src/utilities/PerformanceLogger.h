// This implementation is inspired by these references:
// - The Cherno - VISUAL BENCHMARKING in C++ - https://www.youtube.com/watch?v=xlAH4dbMVnU&t=197s
// - TheCherno/Instrumentor.h - https://gist.github.com/TheCherno/31f135eea6ee729ab5f26a6908eb3a5e
// - David Churchill - https://pastebin.com/qw5Neq4U
// - Mattias Aronsson - https://gist.github.com/maronsson/073840bf94e4d6df94c5f294a6e96e03
//
// Use Chrome browser to view the results of the JSON file using the following URI: chrome://tracing
#pragma once

#include <algorithm>
#include <chrono>
#include <fstream>
#include <limits>
#include <mutex>
#include <string>
#include <thread>

#ifdef LOG_PERFORMANCE
#define LOG_PERFORMANCE_BEGIN(name) PerformanceLogger::getInstance().beginSession(name)
#define LOG_PERFORMANCE_END() PerformanceLogger::getInstance().endSession()
#define LOG_PERFORMANCE_OF_SCOPE(name) PerformanceLogTimer timer##__LINE__(name)
#else
#define LOG_PERFORMANCE_BEGIN(name)
#define LOG_PERFORMANCE_END()
#define LOG_PERFORMANCE_OF_SCOPE(name)
#endif

struct PerformanceLogEntry {
    std::string name;
    long long start;
    long long end;
    std::size_t threadID;
};

class PerformanceLogger {
private:
    std::string sessionName = "None";
    std::ofstream outputStream;
    int profileCount = 0;
    std::mutex mutex;
    int sessionCount = 0;// All plug-in instances share one session and one file.

    PerformanceLogger() = default;
    PerformanceLogger(const PerformanceLogger &) = delete;           // No copy constructor
    PerformanceLogger(PerformanceLogger &&) = delete;                // No move constructor
    PerformanceLogger &operator=(const PerformanceLogger &) = delete;// No copy assignment
    PerformanceLogger &operator=(PerformanceLogger &&) = delete;     // No move assignment

public:
    ~PerformanceLogger() {
        if (sessionCount > 0) {
            closeFile();
        }
    }

    void beginSession(const std::string &name, const std::string &filepath = "performancelog.json") {
        // Every plug-in instance begins and ends sessions, while the threads of other instances write profiles.
        // Only the first one opens the file, further ones join the running session.
        std::scoped_lock<std::mutex> lock(mutex);
        if (sessionCount++ > 0) {
            return;
        }
        outputStream.open(filepath);
        writeHeader();
        sessionName = name;
    }

    void endSession() {
        std::scoped_lock<std::mutex> lock(mutex);
        if (sessionCount == 0 || --sessionCount > 0) {
            return;
        }
        closeFile();
    }

private:
    void closeFile() {
        writeFooter();
        outputStream.close();
        profileCount = 0;
    }

public:
    void writeProfile(const PerformanceLogEntry &entry) {
        std::scoped_lock<std::mutex> lock(mutex);

        if (sessionCount == 0) {
            return;
        }
        if (profileCount++ > 0) {
            outputStream << ",";
        }
        std::string name = entry.name;
        std::replace(name.begin(), name.end(), '"', '\'');

        outputStream << "{";
        outputStream << "\"cat\":\"function\",";
        outputStream << "\"dur\":" << (entry.end - entry.start) << ',';
        outputStream << "\"name\":\"" << name << "\",";
        outputStream << "\"ph\":\"X\",";
        outputStream << "\"pid\":0,";
        outputStream << "\"tid\":" << entry.threadID << ",";
        outputStream << "\"ts\":" << entry.start;
        outputStream << "}";
    }

    void writeHeader() {
        outputStream << "{\"otherData\": {},\"traceEvents\":[";
    }

    void writeFooter() {
        outputStream << "]}";
    }

    static PerformanceLogger &getInstance() {
        static PerformanceLogger instance;
        return instance;
    }
};

class PerformanceLogTimer {
private:
    const char *name;
    std::chrono::time_point<std::chrono::high_resolution_clock> startTimestamp;
    bool stopped = false;

    PerformanceLogTimer() = default;
    PerformanceLogTimer(const PerformanceLogTimer &) = delete;           // No copy constructor
    PerformanceLogTimer(PerformanceLogTimer &&) = delete;                // No move constructor
    PerformanceLogTimer &operator=(const PerformanceLogTimer &) = delete;// No copy assignment
    PerformanceLogTimer &operator=(PerformanceLogTimer &&) = delete;     // No move assignment

public:
    explicit PerformanceLogTimer(const char *newName)
        : name(newName) {
        startTimestamp = std::chrono::high_resolution_clock::now();
    }

    ~PerformanceLogTimer() {
        if (!stopped) {
            stop();
        }
    }

    void stop() {
        auto endTimestamp = std::chrono::high_resolution_clock::now();

        auto start = std::chrono::time_point_cast<std::chrono::microseconds>(startTimestamp).time_since_epoch().count();
        auto end = std::chrono::time_point_cast<std::chrono::microseconds>(endTimestamp).time_since_epoch().count();
        auto threadID = std::hash<std::thread::id>{}(std::this_thread::get_id());

        PerformanceLogger::getInstance().writeProfile({name, start, end, threadID});

        stopped = true;
    }
};