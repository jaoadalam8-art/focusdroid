/*
 * qrcode_lite.h — Compact zero-heap ISO/IEC 18004 QR Code encoder for ESP32 CYD
 * Supports Byte mode, Error Correction Level L, Versions 1..4 (21x21 to 33x33, up to 78 bytes).
 * Zero external libraries required. Designed for FocusDroid v12.0 StudyOS.
 */
#ifndef QRCODE_LITE_H
#define QRCODE_LITE_H

#include <Arduino.h>
#include <stdint.h>
#include <string.h>

namespace QrLite {

static const uint8_t MAX_SIZE = 33; // Version 4 = 33x33 modules

struct QrMatrix {
  uint8_t size;
  uint8_t modules[MAX_SIZE][5]; // 1 bit per module (up to 40 wide)
  void clear(uint8_t sz) { size = sz; memset(modules, 0, sizeof(modules)); }
  void set(int x, int y, bool dark) {
    if (x < 0 || y < 0 || x >= size || y >= size) return;
    if (dark) modules[y][x >> 3] |= (uint8_t)(1U << (x & 7));
    else      modules[y][x >> 3] &= (uint8_t)~(1U << (x & 7));
  }
  bool get(int x, int y) const {
    if (x < 0 || y < 0 || x >= size || y >= size) return false;
    return (modules[y][x >> 3] & (uint8_t)(1U << (x & 7))) != 0;
  }
};

struct VerInfo {
  uint8_t version;
  uint8_t size;
  uint8_t dataBytes;
  uint8_t ecBytes;
  uint8_t alignPos; // 0 if none (v1)
};

// ISO/IEC 18004 Table 7 & 9 — ECC Level L, single block for Versions 1..4
static const VerInfo VERS[4] = {
  { 1, 21, 19,  7,  0 }, // max 17 byte chars
  { 2, 25, 34, 10, 18 }, // max 32 byte chars
  { 3, 29, 55, 15, 22 }, // max 53 byte chars
  { 4, 33, 80, 20, 26 }, // max 78 byte chars
};

static inline uint8_t gfMul(uint8_t a, uint8_t b) {
  uint8_t p = 0;
  for (int i = 0; i < 8; i++) {
    if (b & 1) p ^= a;
    bool hi = (a & 0x80) != 0;
    a <<= 1;
    if (hi) a ^= 0x1D; // primitive poly x^8 + x^4 + x^3 + x^2 + 1 (0x11D)
    b >>= 1;
  }
  return p;
}

static void rsCompute(const uint8_t* data, uint8_t dataLen, uint8_t ecLen, uint8_t* outEc) {
  // Standard descending RS generator (g[0] = x^ecLen == 1 .. g[ecLen] = const)
  uint8_t g[21]; // max ecLen = 20
  g[0] = 1;
  uint8_t gLen = 1;
  uint8_t root = 1;
  for (uint8_t i = 0; i < ecLen; i++) {
    g[gLen] = 0;
    for (int j = gLen; j >= 1; j--) {
      g[j] = (uint8_t)(g[j] ^ gfMul(g[j - 1], root));
    }
    gLen++;
    root = gfMul(root, 2);
  }
  memset(outEc, 0, ecLen);
  for (uint8_t i = 0; i < dataLen; i++) {
    uint8_t factor = (uint8_t)(data[i] ^ outEc[0]);
    for (uint8_t j = 0; j + 1 < ecLen; j++) outEc[j] = outEc[j + 1];
    outEc[ecLen - 1] = 0;
    for (uint8_t j = 0; j < ecLen; j++) {
      outEc[j] = (uint8_t)(outEc[j] ^ gfMul(g[j + 1], factor));
    }
  }
}

static void drawFinder(QrMatrix& m, QrMatrix& isFn, int ox, int oy) {
  for (int dy = -1; dy <= 7; dy++) {
    for (int dx = -1; dx <= 7; dx++) {
      int x = ox + dx, y = oy + dy;
      if (x < 0 || y < 0 || x >= m.size || y >= m.size) continue;
      bool dark = false;
      if (dx >= 0 && dx <= 6 && dy >= 0 && dy <= 6) {
        if (dx == 0 || dx == 6 || dy == 0 || dy == 6) dark = true;
        else if (dx >= 2 && dx <= 4 && dy >= 2 && dy <= 4) dark = true;
      }
      m.set(x, y, dark);
      isFn.set(x, y, true);
    }
  }
}

static void drawAlignment(QrMatrix& m, QrMatrix& isFn, int cx, int cy) {
  for (int dy = -2; dy <= 2; dy++) {
    for (int dx = -2; dx <= 2; dx++) {
      bool dark = (dx == -2 || dx == 2 || dy == -2 || dy == 2 || (dx == 0 && dy == 0));
      m.set(cx + dx, cy + dy, dark);
      isFn.set(cx + dx, cy + dy, true);
    }
  }
}

// ISO/IEC 18004 Format Information (ECC-L = 01, Mask = 0..7), XOR 0x5412
static const uint16_t FORMAT_BITS_L[8] = {
  0x77C4, 0x72F3, 0x7DAA, 0x789D, 0x662F, 0x6318, 0x6C41, 0x6976
};

static void drawFormat(QrMatrix& m, QrMatrix& isFn, uint8_t mask) {
  uint16_t bits = FORMAT_BITS_L[mask & 7];
  int sz = m.size;
  for (int i = 0; i <= 5; i++) { bool d = (bits >> i) & 1; m.set(8, i, d); isFn.set(8, i, true); }
  m.set(8, 7, (bits >> 6) & 1); isFn.set(8, 7, true);
  m.set(8, 8, (bits >> 7) & 1); isFn.set(8, 8, true);
  m.set(7, 8, (bits >> 8) & 1); isFn.set(7, 8, true);
  for (int i = 9; i < 15; i++) { bool d = (bits >> i) & 1; m.set(14 - i, 8, d); isFn.set(14 - i, 8, true); }

  for (int i = 0; i < 8; i++) { bool d = (bits >> i) & 1; m.set(sz - 1 - i, 8, d); isFn.set(sz - 1 - i, 8, true); }
  for (int i = 8; i < 15; i++) { bool d = (bits >> i) & 1; m.set(8, sz - 15 + i, d); isFn.set(8, sz - 15 + i, true); }
  m.set(8, sz - 8, true); isFn.set(8, sz - 8, true); // dark module
}

static inline bool maskBit(uint8_t mask, int x, int y) {
  switch (mask) {
    case 0: return ((x + y) & 1) == 0;
    case 1: return (y & 1) == 0;
    case 2: return (x % 3) == 0;
    case 3: return ((x + y) % 3) == 0;
    case 4: return (((y / 2) + (x / 3)) & 1) == 0;
    case 5: return ((x * y) % 2 + (x * y) % 3) == 0;
    case 6: return ((((x * y) % 2) + ((x * y) % 3)) & 1) == 0;
    default:return ((((x + y) % 2) + ((x * y) % 3)) & 1) == 0;
  }
}

static uint32_t penaltyScore(const QrMatrix& m) {
  int sz = m.size;
  uint32_t score = 0;
  // Rule 1: horizontal & vertical runs >= 5
  for (int y = 0; y < sz; y++) {
    int run = 1;
    bool prev = m.get(0, y);
    for (int x = 1; x < sz; x++) {
      bool cur = m.get(x, y);
      if (cur == prev) run++;
      else { if (run >= 5) score += (uint32_t)(3 + (run - 5)); prev = cur; run = 1; }
    }
    if (run >= 5) score += (uint32_t)(3 + (run - 5));
  }
  for (int x = 0; x < sz; x++) {
    int run = 1;
    bool prev = m.get(x, 0);
    for (int y = 1; y < sz; y++) {
      bool cur = m.get(x, y);
      if (cur == prev) run++;
      else { if (run >= 5) score += (uint32_t)(3 + (run - 5)); prev = cur; run = 1; }
    }
    if (run >= 5) score += (uint32_t)(3 + (run - 5));
  }
  // Rule 2: 2x2 blocks
  for (int y = 0; y < sz - 1; y++) {
    for (int x = 0; x < sz - 1; x++) {
      bool c = m.get(x, y);
      if (c == m.get(x + 1, y) && c == m.get(x, y + 1) && c == m.get(x + 1, y + 1)) score += 3;
    }
  }
  return score;
}

static inline void putBits(uint8_t* buf, int& bitPos, uint32_t val, int len) {
  for (int i = len - 1; i >= 0; i--) {
    if ((val >> i) & 1U) buf[bitPos >> 3] |= (uint8_t)(0x80U >> (bitPos & 7));
    bitPos++;
  }
}

static bool encode(const char* text, QrMatrix& out) {
  if (!text) return false;
  size_t len = strlen(text);
  if (len == 0 || len > 78) return false;

  int vi = -1;
  for (int i = 0; i < 4; i++) {
    if (len + 2 <= VERS[i].dataBytes) { vi = i; break; }
  }
  if (vi < 0) return false;
  const VerInfo& v = VERS[vi];

  // Build data codewords (Byte mode = 0100, 8-bit char count for versions 1..9)
  uint8_t codewords[100]; // max 80 data + 20 ec = 100
  memset(codewords, 0, sizeof(codewords));
  int bitPos = 0;
  putBits(codewords, bitPos, 0x4, 4);
  putBits(codewords, bitPos, (uint32_t)len, 8);
  for (size_t i = 0; i < len; i++) putBits(codewords, bitPos, (uint8_t)text[i], 8);

  int totalBits = (int)v.dataBytes * 8;
  int term = totalBits - bitPos;
  if (term > 4) term = 4;
  if (term > 0) putBits(codewords, bitPos, 0, term);
  while (bitPos & 7) putBits(codewords, bitPos, 0, 1);

  int bytePos = bitPos >> 3;
  uint8_t pad = 0;
  while (bytePos < v.dataBytes) {
    codewords[bytePos++] = (pad & 1) ? 0x11 : 0xEC;
    pad++;
  }
  rsCompute(codewords, v.dataBytes, v.ecBytes, codewords + v.dataBytes);
  int totalCodewords = v.dataBytes + v.ecBytes;

  // Build base matrix with function patterns
  QrMatrix base, isFn;
  base.clear(v.size);
  isFn.clear(v.size);
  drawFinder(base, isFn, 0, 0);
  drawFinder(base, isFn, v.size - 7, 0);
  drawFinder(base, isFn, 0, v.size - 7);
  // Timing patterns
  for (int i = 8; i < v.size - 8; i++) {
    bool dark = (i & 1) == 0;
    base.set(i, 6, dark); isFn.set(i, 6, true);
    base.set(6, i, dark); isFn.set(6, i, true);
  }
  if (v.alignPos) drawAlignment(base, isFn, v.alignPos, v.alignPos);
  drawFormat(base, isFn, 0);

  // Zig-zag data placement
  int dataIdx = 0, bitMask = 0x80;
  bool upward = true;
  for (int right = v.size - 1; right >= 1; right -= 2) {
    if (right == 6) right = 5;
    for (int vert = 0; vert < v.size; vert++) {
      int y = upward ? (v.size - 1 - vert) : vert;
      for (int j = 0; j < 2; j++) {
        int x = right - j;
        if (isFn.get(x, y)) continue;
        bool dark = false;
        if (dataIdx < totalCodewords) {
          dark = (codewords[dataIdx] & bitMask) != 0;
          bitMask >>= 1;
          if (!bitMask) { bitMask = 0x80; dataIdx++; }
        }
        base.set(x, y, dark);
      }
    }
    upward = !upward;
  }

  // Pick lowest-penalty mask among 0..7
  uint32_t bestScore = 0xFFFFFFFFUL;
  uint8_t bestMask = 0;
  for (uint8_t m = 0; m < 8; m++) {
    QrMatrix cand = base;
    for (int y = 0; y < v.size; y++) {
      for (int x = 0; x < v.size; x++) {
        if (!isFn.get(x, y) && maskBit(m, x, y)) {
          cand.set(x, y, !cand.get(x, y));
        }
      }
    }
    drawFormat(cand, isFn, m);
    uint32_t sc = penaltyScore(cand);
    if (sc < bestScore) { bestScore = sc; bestMask = m; out = cand; }
  }
  return true;
}

} // namespace QrLite

#endif
