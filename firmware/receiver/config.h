// Settings for the receiver. The parts marked SAME must match every sensor's config.h.
#pragma once
#include <stddef.h>
#include <stdint.h>

// SAME: change these 16 numbers to your own before you use the units. The ones here are public,
// so anybody could pose as your sensor or your receiver with them.
constexpr uint8_t LINK_KEY[16] = {0x31, 0x9C, 0x47, 0xE0, 0x5B, 0x12, 0xAA, 0x6D,
                                  0x84, 0x3F, 0xC1, 0x70, 0x2E, 0xD9, 0x56, 0x0B};
// SAME: radio settings, inside India's licence-exempt 865-868 MHz band.
constexpr uint32_t LORA_HZ = 865402500;
constexpr uint32_t LORA_BANDWIDTH_HZ = 125000;
constexpr uint8_t LORA_SPREADING = 9;
constexpr uint8_t LORA_CODING = 7;
constexpr uint8_t LORA_SYNC = 0x12;
constexpr uint16_t LORA_PREAMBLE = 12;

constexpr size_t MAX_SENSORS = 32;   // sensors that one receiver keeps
constexpr int8_t ANSWER_POWER_DBM = 14;

constexpr bool DISPLAY_TURNED = false;  // true turns the picture round, if it stands on its head in your case
constexpr bool BEEP_ON_WARNING = true;  // only with the receiver board, which has a buzzer
