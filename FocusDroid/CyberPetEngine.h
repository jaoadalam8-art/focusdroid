#pragma once
#include <Arduino.h>
#include <LovyanGFX.hpp>
#include <math.h>
#include <string.h>
#include "cyber_pet_sprites.h"

// ============================================================================
// THE BAT LIVING COMPANION ENGINE — FocusDroid V7
//
// One 48x48 RGB565 sprite canvas (~4.6 KB SRAM). No PSRAM required.
// The supplied sprite set has eight authored poses. This engine adds the
// companion behaviour around those poses: autonomous roaming, pauses, glances,
// blinking/hover motion, touch reactions, sleep/wake, study/thinking context,
// and one-shot celebrations. All updates are non-blocking (millis()).
// ============================================================================

class CyberPetEngine {
public:
  CyberPetEngine()
    : _gfx(nullptr), _state(ANIM_IDLE), _contextState(ANIM_IDLE),
      _frame(0), _scale(2), _screenW(320), _screenH(240),
      _minX(8), _maxX(216), _minY(60), _maxY(126),
      _x(0), _y(0), _targetX(0), _targetY(0),
      _posX(0), _posY(0), _drawnX(0), _drawnY(0),
      _lastFrameMs(0), _lastMoveMs(0), _nextWanderMs(0),
      _lastUserMs(0), _nextExpressionMs(0), _overrideUntil(0),
      _moving(false), _facingLeft(false), _hasDrawn(false),
      _ready(false), _targetActive(false), _manualTarget(false),
      _contextActive(false), _manualSleep(false), _overrideActive(false),
      _dirty(true), _speedScale(1.0f) {}

  bool begin(lgfx::LGFX_Device* gfx, int16_t centerX, int16_t centerY, uint8_t integerScale = 2) {
    _gfx = gfx;
    if (!_gfx) return false;
    _scale = integerScale < 1 ? 1 : integerScale;
    _screenW = _gfx->width();
    _screenH = _gfx->height();

    const int16_t w = drawW();
    const int16_t h = drawH();
    _minX = 12;
    _maxX = _screenW - w - 12;
    // Keep a small status strip above and the instruction line below the arena.
    _minY = 64;
    _maxY = _screenH - h - 28;
    if (_maxX < _minX) _maxX = _minX;
    if (_maxY < _minY) _maxY = _minY;

    _canvas.setColorDepth(16);
    if (!_canvas.createSprite(CYBER_PET_FRAME_W, CYBER_PET_FRAME_H)) {
      _gfx = nullptr;
      return false;
    }
    _canvas.setSwapBytes(false);
    _ready = true;

    uint32_t now = millis();
    _x = clampX((float)centerX - (float)w * 0.5f);
    _y = clampY((float)centerY - (float)h * 0.5f);
    _targetX = _x;
    _targetY = _y;
    _posX = (int16_t)_x;
    _posY = (int16_t)_y;
    _lastFrameMs = _lastMoveMs = _lastUserMs = now;
    _nextWanderMs = now + 900;
    _nextExpressionMs = now + 5500;
    _dirty = true;
    _hasDrawn = false;
    return true;
  }

  bool isReady() const { return _ready; }
  CyberPetState getState() const { return _state; }

  // Called after a screen repaint so the current frame is restored.
  void invalidate() { _hasDrawn = false; _dirty = true; }

  // General explicit state change. Used for manual sleep/wake/thinking controls.
  void setState(CyberPetState s, bool forceRestart = false) {
    if (!_ready || s >= ANIM_STATE_COUNT) return;
    if (s == ANIM_SLEEP) { sleep(); return; }
    if (s == ANIM_IDLE) { clearContext(); return; }
    if (_state == s && !forceRestart) return;
    _overrideActive = false;
    _manualSleep = false;
    setStateInternal(s, forceRestart);
    _lastUserMs = millis();
  }

  // Context events from FocusDroid's own workflow. These are remembered even
  // while the Cyber Pet app is closed, then shown when the app is opened again.
  void setContext(CyberPetState s) {
    if (s >= ANIM_STATE_COUNT) return;
    _contextState = s;
    _contextActive = (s != ANIM_IDLE && s != ANIM_SLEEP);
    if (_manualSleep) return;
    _overrideActive = false;
    if (_contextActive) setStateInternal(s, true);
    else setStateInternal(ANIM_IDLE, true);
  }

  void clearContext() {
    _contextActive = false;
    _contextState = ANIM_IDLE;
    if (_manualSleep) return;
    if (_overrideActive) return;
    setStateInternal(ANIM_IDLE, true);
  }

  void celebrate() { playTemporary(ANIM_HAPPY, 2100); }
  void startle()   { playTemporary(ANIM_SURPRISED, 950); }
  void think()     { playTemporary(ANIM_THINKING, 1900); }

  void sleep() {
    if (!_ready) return;
    _manualSleep = true;
    _overrideActive = false;
    _contextActive = false;
    _targetActive = false;
    _moving = false;
    setStateInternal(ANIM_SLEEP, true);
  }

  void wake() {
    if (!_ready) return;
    _manualSleep = false;
    _lastUserMs = millis();
    _targetActive = false;
    _nextWanderMs = _lastUserMs + 600;
    playTemporary(ANIM_SURPRISED, 900);
  }

  void onTouchTap(int16_t tx, int16_t ty) {
    if (!_ready) return;
    uint32_t now = millis();
    _lastUserMs = now;
    if (_manualSleep || _state == ANIM_SLEEP) {
      wake();
      return;
    }

    if (insidePet(tx, ty)) {
      _targetActive = false;
      _nextWanderMs = now + 1300;
      playTemporary(ANIM_INTERACTION, 850);
    } else {
      setTarget(tx, ty, true);
      playTemporary(ANIM_INTERACTION, 850);
    }
  }

  // Hold the creature to toggle nap mode. Hold empty space to send BAT there
  // and make it inspect the spot thoughtfully.
  void onLongPress(int16_t tx, int16_t ty) {
    if (!_ready) return;
    _lastUserMs = millis();
    if (insidePet(tx, ty)) {
      if (_manualSleep || _state == ANIM_SLEEP) wake();
      else sleep();
      return;
    }
    if (_manualSleep || _state == ANIM_SLEEP) wake();
    setTarget(tx, ty, true);
    playTemporary(ANIM_THINKING, 1700);
  }

  void setSpeedMultiplier(float mult) {
    _speedScale = constrain(mult, 0.25f, 4.0f);
  }

  // Call only while SC_CYBERPET is visible. All animation and movement is timed
  // without delay(), so the rest of FocusDroid's main loop remains responsive.
  void update() {
    if (!_gfx || !_ready) return;
    uint32_t now = millis();

    // Long unattended sessions become a real nap. Running study context keeps
    // BAT awake so it can continue to look busy beside the study session.
    if (!_manualSleep && !_contextActive && !_overrideActive &&
        _state != ANIM_SLEEP && (uint32_t)(now - _lastUserMs) >= 90000UL) {
      _manualSleep = true;
      _targetActive = false;
      _moving = false;
      setStateInternal(ANIM_SLEEP, true);
    }

    updateMovement(now);

    // Timed mood/event animations return to the remembered FocusDroid context.
    if (_overrideActive && (int32_t)(now - _overrideUntil) >= 0) {
      _overrideActive = false;
      resumeContextOrIdle();
    }

    const CyberPetAnimDef& anim = CYBER_PET_ANIMS[_state];
    uint32_t frameMs = (uint32_t)((float)anim.frameDurationMs / _speedScale);
    if (frameMs < 35) frameMs = 35;
    if ((uint32_t)(now - _lastFrameMs) >= frameMs) {
      _lastFrameMs = now;
      ++_frame;
      if (_frame >= anim.frameCount) {
        if (anim.loop) _frame = 0;
        else {
          _frame = 0;
          if (_overrideActive) {
            _overrideActive = false;
            resumeContextOrIdle();
          } else {
            _state = anim.nextState;
            if (_contextActive && _state == ANIM_IDLE) _state = _contextState;
          }
        }
      }
      _dirty = true;
    }

    // Autonomous personality: pause, glance, think, or briefly celebrate.
    // Context animations (study/thinking) take priority over random idle moods.
    if (!_manualSleep && !_contextActive && !_overrideActive && _state == ANIM_IDLE &&
        (int32_t)(now - _nextExpressionMs) >= 0) {
      _nextExpressionMs = now + (uint32_t)random(6500, 14500);
      uint8_t roll = (uint8_t)random(0, 100);
      if (roll < 43) playTemporary(ANIM_LOOKING_AROUND, 1350);
      else if (roll < 62) playTemporary(ANIM_THINKING, 1550);
      else if (roll < 77) playTemporary(ANIM_HAPPY, 1100);
    }

    if (_dirty) {
      renderFrame(now);
      _dirty = false;
    }
  }

  const char* getStatusText() const {
    if (_manualSleep || _state == ANIM_SLEEP) return "SLEEPING  zZ";
    if (_overrideActive) {
      if (_state == ANIM_HAPPY) return "CELEBRATING!";
      if (_state == ANIM_INTERACTION) return "PLAYING WITH YOU";
      if (_state == ANIM_SURPRISED) return "OH! HELLO!";
      if (_state == ANIM_THINKING) return "THINKING...";
    }
    if (_contextActive) {
      if (_contextState == ANIM_READING) return "STUDY MODE / READING";
      if (_contextState == ANIM_THINKING) return "PROCESSING / THINKING";
      return "FOCUSDROID ACTIVE";
    }
    if (_moving) return "EXPLORING";
    if (_state == ANIM_LOOKING_AROUND) return "LOOKING AROUND";
    if (_state == ANIM_THINKING) return "CURIOUS...";
    if (_state == ANIM_HAPPY) return "IN A GOOD MOOD";
    return "IDLE / HANGING OUT";
  }

private:
  lgfx::LGFX_Device* _gfx;
  LGFX_Sprite _canvas;
  CyberPetState _state, _contextState;
  uint8_t _frame, _scale;
  int16_t _screenW, _screenH, _minX, _maxX, _minY, _maxY;
  float _x, _y, _targetX, _targetY;
  int16_t _posX, _posY, _drawnX, _drawnY;
  uint32_t _lastFrameMs, _lastMoveMs, _nextWanderMs;
  uint32_t _lastUserMs, _nextExpressionMs, _overrideUntil;
  bool _moving, _facingLeft, _hasDrawn, _ready, _targetActive;
  bool _manualTarget, _contextActive, _manualSleep, _overrideActive, _dirty;
  float _speedScale;

  int16_t drawW() const { return (int16_t)(CYBER_PET_FRAME_W * _scale); }
  int16_t drawH() const { return (int16_t)(CYBER_PET_FRAME_H * _scale); }
  float clampX(float v) const { return constrain(v, (float)_minX, (float)_maxX); }
  float clampY(float v) const { return constrain(v, (float)_minY, (float)_maxY); }

  bool insidePet(int16_t x, int16_t y) const {
    return x >= _posX - 8 && x <= _posX + drawW() + 8 &&
           y >= _posY - 8 && y <= _posY + drawH() + 8;
  }

  void setStateInternal(CyberPetState s, bool restart) {
    if (s >= ANIM_STATE_COUNT) return;
    if (!restart && _state == s) return;
    _state = s;
    _frame = 0;
    _lastFrameMs = millis();
    _dirty = true;
  }

  void playTemporary(CyberPetState s, uint32_t durationMs) {
    if (s >= ANIM_STATE_COUNT) return;
    _manualSleep = false;
    _overrideActive = true;
    _overrideUntil = millis() + durationMs;
    setStateInternal(s, true);
  }

  void resumeContextOrIdle() {
    if (_manualSleep) setStateInternal(ANIM_SLEEP, true);
    else if (_contextActive) setStateInternal(_contextState, true);
    else setStateInternal(ANIM_IDLE, true);
  }

  void setTarget(int16_t tx, int16_t ty, bool manual) {
    _targetX = clampX((float)tx - (float)drawW() * 0.5f);
    _targetY = clampY((float)ty - (float)drawH() * 0.5f);
    _targetActive = true;
    _manualTarget = manual;
    _nextWanderMs = millis() + 1800UL;
  }

  void chooseWanderTarget(uint32_t now) {
    float nx = (float)random(_minX, _maxX + 1);
    float ny = (float)random(_minY, _maxY + 1);
    // Avoid tiny one-step wander paths; the creature should visibly explore.
    for (uint8_t i = 0; i < 4; ++i) {
      float dx = nx - _x, dy = ny - _y;
      if (dx * dx + dy * dy > 3600.0f) break;
      nx = (float)random(_minX, _maxX + 1);
      ny = (float)random(_minY, _maxY + 1);
    }
    _targetX = nx;
    _targetY = ny;
    _targetActive = true;
    _manualTarget = false;
    _nextWanderMs = now + (uint32_t)random(1500, 3600);
  }

  void updateMovement(uint32_t now) {
    if (_manualSleep || _state == ANIM_SLEEP) {
      _moving = false;
      _lastMoveMs = now;
      return;
    }
    uint32_t elapsed = now - _lastMoveMs;
    if (elapsed < 28UL) return;
    _lastMoveMs = now;
    if (elapsed > 100UL) elapsed = 100UL;

    if (!_targetActive && (int32_t)(now - _nextWanderMs) >= 0) chooseWanderTarget(now);
    if (!_targetActive) {
      _moving = false;
      return;
    }

    float dx = _targetX - _x;
    float dy = _targetY - _y;
    float dist2 = dx * dx + dy * dy;
    if (dist2 < 8.0f) {
      _x = _targetX;
      _y = _targetY;
      _targetActive = false;
      _moving = false;
      _nextWanderMs = now + (uint32_t)random(900, 2600);
      if (!_contextActive && !_overrideActive && random(0, 100) < 38) {
        playTemporary(ANIM_LOOKING_AROUND, 1150);
      }
    } else {
      float dist = sqrtf(dist2);
      float speed = _manualTarget ? 68.0f : (_contextActive ? 16.0f : 25.0f);
      float step = speed * ((float)elapsed / 1000.0f);
      if (step > dist) step = dist;
      _x += (dx / dist) * step;
      _y += (dy / dist) * step;
      _moving = true;
      _facingLeft = (dx < 0.0f);
    }

    int16_t nx = (int16_t)lroundf(clampX(_x));
    int16_t ny = (int16_t)lroundf(clampY(_y));
    if (nx != _posX || ny != _posY) {
      _posX = nx;
      _posY = ny;
      _dirty = true;
    }
  }

  void drawMoodPixels(uint32_t now) {
    // Tiny pixel emotes give the same "doing something" readability as a
    // desktop coding mascot without loading extra images or consuming PSRAM.
    if (_state == ANIM_THINKING) {
      int8_t lift = (int8_t)((now / 180UL) % 3UL);
      _canvas.fillRect(34, 4 - lift, 3, 3, 0x07BF);
      _canvas.fillRect(39, 1 + lift, 2, 2, 0x897F);
      _canvas.drawPixel(31, 8, 0x07BF);
    } else if (_state == ANIM_HAPPY || _state == ANIM_INTERACTION) {
      _canvas.fillRect(4, 7, 2, 2, 0xF972);
      _canvas.fillRect(41, 6, 2, 2, 0x07BF);
      _canvas.drawPixel(7, 4, 0xEFDF);
    } else if (_state == ANIM_SLEEP) {
      _canvas.fillRect(38, 5, 3, 1, 0x22DF);
      _canvas.fillRect(40, 3, 1, 3, 0x22DF);
    } else if (_state == ANIM_READING) {
      // A tiny cyan "page" accent, like a little book the bat is studying.
      _canvas.fillRect(5, 37, 6, 5, 0x07BF);
      _canvas.drawPixel(8, 38, 0xEFDF);
      _canvas.drawPixel(8, 40, 0xEFDF);
    }
  }

  void renderFrame(uint32_t now) {
    if (!_gfx || !_ready) return;
    const CyberPetAnimDef& anim = CYBER_PET_ANIMS[_state];
    if (_frame >= anim.frameCount) return;


    float t = (float)now * 0.006f;
    float bob = sinf(t * (_moving ? 1.8f : 0.65f));
    int16_t drawY = (int16_t)(_posY + (int16_t)(bob * (_moving ? 3.0f : 1.5f)));

    // Clear the previous sprite and its little hover shadow. The arena is a
    // plain midnight field, so a bounded fill is safe and avoids flicker.
    if (_hasDrawn) {
      _gfx->fillRect(_drawnX - 3, _drawnY - 3, drawW() + 6, drawH() + 12, CYBER_PET_BG_COLOR);
    }

    _canvas.fillScreen(CYBER_PET_BG_COLOR);

    int tip=_state==ANIM_SLEEP?32:12+int(7*sinf(t*2));
    for(int side:{-1,1}){
      int edge=24+side*23, joint=24+side*14;
      _canvas.fillTriangle(24,29,edge,tip,joint,tip+1,0xCE38);
      _canvas.fillTriangle(24,32,edge,tip+1,joint,tip+3,0x5290);
      _canvas.fillTriangle(24,32,joint,tip+2,24+side*19,31,0x39AC);
      _canvas.fillTriangle(24,32,joint,tip+3,24+side*11,35,0x2949);
      _canvas.fillTriangle(24,21,24+side*9,9,24+side*9,25,0x8432);
    }
    _canvas.fillTriangle(17,30,31,30,24,41,0xFF40);
    _canvas.fillCircle(24,24,10,0x8432);
    _canvas.fillCircle(24,24,9,0x0842);
    for(int side:{-1,1}){
      int y=_state==ANIM_SLEEP?25:22;
      _canvas.fillTriangle(24+side*7,y,24+side*2,25,24+side*5,26,0xFFE0);
    }
    _canvas.drawFastHLine(22,29,5,0xFFFF);
    drawMoodPixels(now);

    // Subtle breathing / squash-and-stretch. The original sprite canvas stays
    // 48x48; LovyanGFX scales it at draw time using the same API as V6.1.
    float pulse = sinf(t * 0.8f);
    float zoomX = (float)_scale * (1.0f + pulse * 0.012f);
    float zoomY = (float)_scale * (1.0f - pulse * 0.018f + (_moving ? 0.012f : 0.0f));
    int16_t cx = _posX + drawW() / 2;
    int16_t cy = drawY + drawH() / 2;
    _canvas.pushRotateZoom(_gfx, cx, cy, 0.0f, zoomX, zoomY);

    // Thin pixel shadow reinforces that BAT is hovering, not teleporting.
    int16_t shadowW = _moving ? 22 : 30;
    int16_t shadowX = cx - shadowW / 2;
    int16_t shadowY = drawY + drawH() + 4;
    _gfx->fillRect(shadowX, shadowY, shadowW, 2, 0x1087);
    _gfx->drawFastHLine(shadowX + 5, shadowY + 2, shadowW - 10, 0x29AE);

    _drawnX = _posX;
    _drawnY = drawY;
    _hasDrawn = true;
  }
};
