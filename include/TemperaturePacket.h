//
// Created by Soren on 12/8/2026.
//

#ifndef TEMP_SENSORS_TEMPERATUREPACKET_H
#define TEMP_SENSORS_TEMPERATUREPACKET_H
#include <cstdint>

#endif //TEMP_SENSORS_TEMPERATUREPACKET_H

/*
 * Sender IDs
 * ------------------
 * Front Left = 1
 * Front Right = 2
 * Rear Right = 3
 * Rear Left = 4
 *
 * Temperatures
 * ------------------
 * 0th index = inner
 * 1st index = middle
 * 2nd index = outer
 *
 */
typedef struct __attribute__((packed)) {
    uint8_t nodeId;
    float temperatures[3];
    uint32_t sequence;
} TemperaturePacket;