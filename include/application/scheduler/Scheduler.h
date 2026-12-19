#ifndef SCHEDULER_H
    #define SCHEDULER_H

    #include <functional>
    #include <Arduino.h>

    class Scheduler {
        private:
            struct Task {
                String taskId;
                unsigned long interval;
                unsigned long lastRun;
                std::function<void()> callback;
                bool repeat;
                bool cancelled;
            };

            Task* tasks;
            int taskCount;
            int capacity;

        public:
            Scheduler(int capacity);
            ~Scheduler();
            void addTask(String taskId, unsigned long interval, std::function<void()> callback, bool repeat = true);
            void run();
            // Marks the task cancelled; run() drops it. Safe to call from async web callbacks
            // while run() is iterating, because it does not shift the task array.
            void removeTask(const String& taskId);
            // False if no active task has this id; otherwise the time until its next run.
            bool getRemainingMs(const String& taskId, uint32_t& remainingMs) const;
    };

#endif // SCHEDULER_H
