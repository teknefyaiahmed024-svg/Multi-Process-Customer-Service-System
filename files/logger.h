#pragma once
#include <string>
#include <vector>
#include <ctime>
#include <mutex>

struct LogEntry {
    std::string timestamp;
    std::string message;
    std::string type;   // "process" | "file" | "schedule" | "system"
};

class Logger {
public:
    std::vector<LogEntry> logs;
    std::mutex mtx;

    void log(const std::string& msg, const std::string& type = "system") {
        std::lock_guard<std::mutex> lock(mtx);
        LogEntry e;
        e.message = msg;
        e.type    = type;

        time_t now = time(nullptr);
        char buf[32];
        strftime(buf, sizeof(buf), "%H:%M:%S", localtime(&now));
        e.timestamp = buf;

        logs.push_back(e);
    }

    std::vector<LogEntry> snapshot() {
        std::lock_guard<std::mutex> lock(mtx);
        return logs;
    }

    void clear() {
        std::lock_guard<std::mutex> lock(mtx);
        logs.clear();
    }
};
