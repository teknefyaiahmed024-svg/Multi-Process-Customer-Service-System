#pragma once
#include <vector>
#include <string>
#include <algorithm>

struct Customer {
    int id;
    std::string name;
    int priority;       // 1=highest, 5=lowest
    int arrivalTime;
    int burstTime;      // service time
    int remainingTime;  // for Round Robin
    int waitingTime;
    int turnaroundTime;
    int completionTime;
    std::string status;
};

class Scheduler {
public:
    std::vector<Customer> customers;
    std::vector<Customer> results;
    int customerCounter = 0;

    void addCustomer(const std::string& name, int priority, int burstTime) {
        Customer c;
        c.id          = ++customerCounter;
        c.name        = name;
        c.priority    = priority;
        c.burstTime   = burstTime;
        c.remainingTime = burstTime;
        c.arrivalTime   = customerCounter - 1; // each arrives 1 unit apart
        c.waitingTime   = 0;
        c.turnaroundTime = 0;
        c.completionTime = 0;
        c.status      = "waiting";
        customers.push_back(c);
    }

    // ── FCFS ──────────────────────────────────────────────
    std::vector<Customer> runFCFS() {
        results = customers;
        std::stable_sort(results.begin(), results.end(),
            [](const Customer& a, const Customer& b){
                return a.arrivalTime < b.arrivalTime;
            });
        int time = 0;
        for (auto& c : results) {
            if (time < c.arrivalTime) time = c.arrivalTime;
            c.waitingTime    = time - c.arrivalTime;
            c.completionTime = time + c.burstTime;
            c.turnaroundTime = c.completionTime - c.arrivalTime;
            time = c.completionTime;
            c.status = "done";
        }
        return results;
    }

    // ── Priority Scheduling ────────────────────────────────
    std::vector<Customer> runPriority() {
        results = customers;
        std::stable_sort(results.begin(), results.end(),
            [](const Customer& a, const Customer& b){
                return a.priority < b.priority; // lower number = higher priority
            });
        int time = 0;
        for (auto& c : results) {
            if (time < c.arrivalTime) time = c.arrivalTime;
            c.waitingTime    = time - c.arrivalTime;
            c.completionTime = time + c.burstTime;
            c.turnaroundTime = c.completionTime - c.arrivalTime;
            time = c.completionTime;
            c.status = "done";
        }
        return results;
    }

    // ── Round Robin ────────────────────────────────────────
    std::vector<Customer> runRoundRobin(int quantum) {
        results = customers;
        for (auto& c : results) {
            c.remainingTime  = c.burstTime;
            c.waitingTime    = 0;
            c.completionTime = 0;
            c.status         = "waiting";
        }
        int time = 0;
        bool anyLeft = true;
        while (anyLeft) {
            anyLeft = false;
            for (auto& c : results) {
                if (c.remainingTime > 0) {
                    anyLeft = true;
                    int run = std::min(quantum, c.remainingTime);
                    time += run;
                    c.remainingTime -= run;
                    if (c.remainingTime == 0) {
                        c.completionTime = time;
                        c.turnaroundTime = c.completionTime - c.arrivalTime;
                        c.waitingTime    = c.turnaroundTime - c.burstTime;
                        if (c.waitingTime < 0) c.waitingTime = 0;
                        c.status = "done";
                    }
                }
            }
        }
        return results;
    }

    void clear() {
        customers.clear();
        results.clear();
        customerCounter = 0;
    }

    float avgWaiting(const std::vector<Customer>& r) {
        if (r.empty()) return 0;
        float t = 0; for (auto& c : r) t += c.waitingTime;
        return t / r.size();
    }
    float avgTurnaround(const std::vector<Customer>& r) {
        if (r.empty()) return 0;
        float t = 0; for (auto& c : r) t += c.turnaroundTime;
        return t / r.size();
    }
};
