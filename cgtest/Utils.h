#ifndef __Utils_h
#define __Utils_h

#include "math/Vector2.h"

inline float
frand()
{
  return (float)((double)rand() / RAND_MAX);
}

inline float
frand(float min, float max)
{
  return min + frand() * (max - min);
}

template <int D>
inline cg::Vector<float, D>
vrand()
{
  cg::Vector<float, D> p;

  for (int i = 0; i < D; ++i)
    p[i] = frand();
  return p;
}

template <int D>
inline cg::Vector<float, D>
vrand(float min, float max)
{
  cg::Vector<float, D> p;

  for (int i = 0; i < D; ++i)
    p[i] = frand(min, max);
  return p;
}

#endif // __Utils_h
