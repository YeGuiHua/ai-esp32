#pragma once
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <functional>
#include <mutex>
#include <list>
#include <condition_variable>
#include <atomic>

class BackgroundTask
{
public:
    BackgroundTask(uint32_t stack_size);
    ~BackgroundTask();

    bool AddTask(std::function<void()> callback);
    void WaitForCompletion();
private:
    void work_task_loop();

    std::mutex mutex_;
    std::condition_variable condition_variable_;
    std::list<std::function<void()>> background_tasks_;
    TaskHandle_t background_task_handle_ = nullptr;
    int active_tasks_ = 0;
    int waiting_for_completion_ = 0;
};

