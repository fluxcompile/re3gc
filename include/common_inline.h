#ifndef COMMON_INLINE_H
#define COMMON_INLINE_H

double __frsqrte(double);

extern inline float sqrtf(float x) {
  volatile float y;
  if (x > 0.0f) {
    double guess = __frsqrte((double)x);
    guess = 0.5 * guess * (3.0 - guess * guess * x);
    guess = 0.5 * guess * (3.0 - guess * guess * x);
    guess = 0.5 * guess * (3.0 - guess * guess * x);
    y = (float)(x * guess);
    return y;
  }
  return x;
}

inline long Common_inline(long i) {
  static long Tbl[2] = { 0, 1 };
  return Tbl[i];
}

#endif
