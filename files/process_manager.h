#pragma once
#include <unistd.h>
#include <sys/wait.h>
#include <sys/types.h>
#include <string>
#include <vector>
#include <functional>

struct ProcessInfo {
    pid_t pid;
    pid_t ppid;
    std::string customerName;
    std::string status;   // "running" | "done"
    int exitCode;
};

class ProcessManager {
public:
    std::vector<ProcessInfo> processes;
    std::function<void(const std::string&, const std::string&)> logCallback;

    // Creates a real OS child process using fork()
    pid_t createProcess(const std::string& name, int serviceTime) {
        log("fork() called for customer: " + name, "process");

        pid_t pid = fork();

        if (pid < 0) {
            // fork() failed
            log("fork() FAILED for: " + name, "process");
            return -1;
        }

        if (pid == 0) {
            // ── Child Process ──
            // Child does the "service work" then exits
            int secs = (serviceTime > 3) ? 3 : serviceTime;
            sleep(secs);
            exit(0);            // exit() system call
        }

        // ── Parent Process ──
        ProcessInfo info;
        info.pid          = pid;
        info.ppid         = getpid();   // getpid() system call
        info.customerName = name;
        info.status       = "running";
        info.exitCode     = -1;
        processes.push_back(info);

        log("fork() success → Child PID=" + std::to_string(pid) +
            "  PPID=" + std::to_string(getpid()) +
            "  getppid()=" + std::to_string(getppid()), "process");

        return pid;
    }

    // Waits for a specific child process using waitpid()
    void waitForProcess(pid_t pid) {
        log("wait() called for PID=" + std::to_string(pid), "process");
        int status;
        waitpid(pid, &status, 0);   // wait() system call

        for (auto& p : processes) {
            if (p.pid == pid) {
                p.status   = "done";
                p.exitCode = WIFEXITED(status) ? WEXITSTATUS(status) : -1;
                log("Process PID=" + std::to_string(pid) +
                    " exited with code=" + std::to_string(p.exitCode), "process");
            }
        }
    }

    // Wait for all child processes
    void waitAll() {
        for (auto& p : processes) {
            if (p.status == "running") {
                waitForProcess(p.pid);
            }
        }
        log("exit() → All processes finished", "process");
    }

    void clear() { processes.clear(); }

private:
    void log(const std::string& msg, const std::string& type) {
        if (logCallback) logCallback(msg, type);
    }
};
