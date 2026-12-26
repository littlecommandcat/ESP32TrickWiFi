#include "Monitor.h"
#include <Arduino.h>

unsigned long Monitor::_lastPrintTime = 0;

void Monitor::printStats()
{
    Serial.println("\n================ ESP32 Monitor ================");

    uint32_t freeHeap = ESP.getFreeHeap();
    uint32_t totalHeap = ESP.getHeapSize();
    float usedRamPercent = (totalHeap > 0)
                               ? (100.0 * (totalHeap - freeHeap) / totalHeap)
                               : 0.0;

    Serial.printf("[RAM]   Free: %u / %u Bytes (Used %.1f%%)\n",
                  freeHeap, totalHeap, usedRamPercent);

    Serial.printf("[RAM]   Minimum Free Since Boot: %u Bytes\n",
                  ESP.getMinFreeHeap());

    Serial.printf("[RAM]   Largest Free Block: %u Bytes\n",
                  ESP.getMaxAllocHeap());

    UBaseType_t freeStackBytes = uxTaskGetStackHighWaterMark(NULL) * 4;

    Serial.printf("[Stack] Current Task (Core %d) Minimum Free: %u Bytes\n",
                  xPortGetCoreID(), freeStackBytes);

    uint32_t sketchSize = ESP.getSketchSize();
    uint32_t freeSketch = ESP.getFreeSketchSpace();

    Serial.printf("[Flash] Sketch Size: %u Bytes | Free OTA Space: %u Bytes\n",
                  sketchSize, freeSketch);

    unsigned long sec = millis() / 1000;

    Serial.printf("[Sys]   CPU Frequency: %u MHz | Chip Temperature: %.1f °C | Uptime: %lu Seconds\n",
                  ESP.getCpuFreqMHz(), temperatureRead(), sec);

    Serial.println("====================================================\n");
}

void Monitor::printEvery(unsigned long intervalMs)
{
    if (millis() - _lastPrintTime >= intervalMs)
    {
        _lastPrintTime = millis();
        printStats();
    }
}