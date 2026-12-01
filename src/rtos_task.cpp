#include "rtos_task.h"
#include "esp_timer.h"

// TaskUI 上一次喂给 LVGL 的时间点（微秒），用于计算真实流逝的时间
static int64_t ui_last_tick_us = 0;

struct tm timeinfo;

String WeatherType = "晴天";
String Temperature = "26°C";

SemaphoreHandle_t TimeMutex;

void rtos_init(void)
{
    TimeMutex = xSemaphoreCreateMutex();

    xTaskCreate(TaskClock, "Clock", 1024, NULL, 4, NULL);
    xTaskCreate(TaskUI, "UI", 4096, NULL, 1, NULL);
}

void TaskUI(void *pvParameters)
{
    while (1)
    {
        // 用“真实流逝的时间”喂 LVGL：原来固定写 lv_tick_inc(16)，
        // 只要 lv_timer_handler() 本身耗时超过 16ms（刷屏 SPI 传输就是这么慢），
        // LVGL 的内部时间就会比真实时间走得慢，动画变卡、触摸采样周期被拉长 → 触控不灵敏
        int64_t now_us = esp_timer_get_time();
        uint32_t elapsed_ms = (uint32_t)((now_us - ui_last_tick_us) / 1000);
        ui_last_tick_us = now_us;

        if (elapsed_ms > 0)
        {
            lv_tick_inc(elapsed_ms);
        }

        lv_timer_handler(); // LVGL 处理刷新、动画和触摸输入

        vTaskDelay(pdMS_TO_TICKS(2)); // 只让出 CPU，刷新节奏交给 LVGL 自己的定时器
    }
}

void TaskClock(void *pvParameters)
{
    while (1)
    {
        // 不能用 getLocalTime(&timeinfo)：它默认超时是 5000ms，
        // 而时间又没有联网校准，于是它会一直等到超时；
        // 更糟的是原来是在“持锁”状态下等的，
        // clock_update() 里的 xSemaphoreTake 就会把 LVGL 线程卡住最多 5 秒
        // → 表现就是滑动之后动画停住、触摸要过一会儿才恢复
        time_t now = time(NULL);
        struct tm local;
        localtime_r(&now, &local);

        xSemaphoreTake(TimeMutex, portMAX_DELAY);
        timeinfo = local;
        xSemaphoreGive(TimeMutex);

        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}