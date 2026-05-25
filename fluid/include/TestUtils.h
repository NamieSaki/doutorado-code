#ifndef __TestUtils_h
#define __TestUtils_h

#include "math/Vector4.h"

template <typename real = float>
inline auto
frand()
{
  return (real)((double)rand() / RAND_MAX);
}

template <typename real = float>
inline auto
frand(real min, real max)
{
  return min + frand<real>() * (max - min);
}

template <int D, typename real = float>
inline auto
vrand()
{
  cg::Vector<real, D> p;

  for (int i = 0; i < D; ++i)
    p[i] = frand<real>();
  return p;
}

template <int D, typename real = float>
inline auto
vrand(real min, real max)
{
  cg::Vector<real, D> p;

  for (int i = 0; i < D; ++i)
    p[i] = frand<real>(min, max);
  return p;
}

template <int D, typename real = float>
inline auto
f2vec(real f)
{
  return cg::Vector<real, D>{f};
}

template <int D, typename real = float>
inline auto
vnull()
{
  return f2vec<D, real>(real{});
}

inline void
printv(const char* label, const cg::vec2f& v)
{
  printf("%s<%g,%g>", label, v.x, v.y);
}

inline void
printv(const char* label, const cg::vec3f& v)
{
  printf("%s<%g,%g,%g>", label, v.x, v.y, v.z);
}

#endif // __TestUtils_h
