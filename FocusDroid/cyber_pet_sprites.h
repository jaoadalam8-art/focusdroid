#pragma once
#include <Arduino.h>
constexpr uint16_t CYBER_PET_FRAME_W = 48;
constexpr uint16_t CYBER_PET_FRAME_H = 48;
constexpr uint16_t CYBER_PET_TRANSPARENT_COLOR = 0xF81F;
constexpr uint16_t CYBER_PET_BG_COLOR = 0x1082; // #05051B

enum CyberPetState : uint8_t {
    ANIM_IDLE = 0,
    ANIM_HAPPY = 1,
    ANIM_SLEEP = 2,
    ANIM_THINKING = 3,
    ANIM_LOOKING_AROUND = 4,
    ANIM_READING = 5,
    ANIM_SURPRISED = 6,
    ANIM_INTERACTION = 7,
    ANIM_STATE_COUNT = 8
};

struct CyberPetAnimDef {
    const char* name;
    const uint16_t* const* frames;
    uint8_t frameCount;
    uint16_t frameDurationMs;
    bool loop;
    CyberPetState nextState;
};

const CyberPetAnimDef CYBER_PET_ANIMS[ANIM_STATE_COUNT] = {
    { "idle", nullptr, 6, 166, true, ANIM_IDLE },
    { "happy", nullptr, 6, 100, true, ANIM_HAPPY },
    { "sleep", nullptr, 4, 333, true, ANIM_SLEEP },
    { "thinking", nullptr, 5, 200, true, ANIM_THINKING },
    { "looking_around", nullptr, 6, 200, true, ANIM_LOOKING_AROUND },
    { "reading", nullptr, 4, 250, true, ANIM_READING },
    { "surprised", nullptr, 5, 100, false, ANIM_IDLE },
    { "interaction", nullptr, 6, 100, false, ANIM_IDLE },
};