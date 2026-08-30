// Функции операций с битами

#pragma once

#include <Arduino.h>

// Запаковать 8бит в байт
byte PackBits(bool bool7, bool bool6, bool bool5, bool bool4, bool bool3, bool bool2, bool bool1, bool bool0) {
  return (bool0 | (bool1 << 1) | (bool2 << 2) | (bool3 << 3) | (bool4 << 4) | (bool5 << 5) | (bool6 << 6) | (bool7 << 7));
  }

// Получить в виде bool значение бита в байте
// bool GetBitFromByte(byte sourceByte, int bitNo) {
  // return bitRead(sourceByte,bitNo);
// }