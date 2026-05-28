#pragma once
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include <string>
#include <functional>

class FileHandler {
public:
    std::string filename = "customer_records.txt";
    std::function<void(const std::string&, const std::string&)> logCallback;

    // Write a record using OS system calls
    bool writeRecord(const std::string& record) {
        // open() system call — create or append
        int fd = open(filename.c_str(), O_WRONLY | O_CREAT | O_APPEND, 0644);
        if (fd < 0) {
            log("open() FAILED: " + filename, "file");
            return false;
        }
        log("open() → fd=" + std::to_string(fd) + "  file: " + filename, "file");

        std::string data = record + "\n";

        // write() system call
        ssize_t written = write(fd, data.c_str(), data.size());
        log("write() → " + std::to_string(written) + " bytes written", "file");

        // close() system call
        close(fd);
        log("close() → fd=" + std::to_string(fd) + " closed", "file");

        return written > 0;
    }

    // Read all records using OS system calls
    std::string readAll() {
        // open() system call — read only
        int fd = open(filename.c_str(), O_RDONLY);
        if (fd < 0) {
            log("open() FAILED — no records file yet", "file");
            return "";
        }
        log("open() → fd=" + std::to_string(fd) + "  (read mode)", "file");

        std::string content;
        char buffer[512];
        ssize_t bytesRead;

        // read() system call — read in chunks
        while ((bytesRead = read(fd, buffer, sizeof(buffer) - 1)) > 0) {
            buffer[bytesRead] = '\0';
            content += buffer;
        }
        log("read() → " + std::to_string(content.size()) + " bytes read", "file");

        // close() system call
        close(fd);
        log("close() → fd=" + std::to_string(fd) + " closed", "file");

        return content;
    }

    // Clear the records file
    bool clearFile() {
        int fd = open(filename.c_str(), O_WRONLY | O_TRUNC | O_CREAT, 0644);
        if (fd < 0) return false;
        log("open() + O_TRUNC → file cleared: " + filename, "file");
        close(fd);
        return true;
    }

private:
    void log(const std::string& msg, const std::string& type) {
        if (logCallback) logCallback(msg, type);
    }
};
