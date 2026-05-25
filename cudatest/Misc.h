#ifndef __Misc_h
#define __Misc_h

#include "math/Vector4.h"
#include "utils/Stopwatch.h"
#include "CUDAHelper.h"

struct Stats
{
  cg::Stopwatch::ms_time h2d;
  cg::Stopwatch::ms_time kernel;
  cg::Stopwatch::ms_time d2h;
  cg::Stopwatch::ms_time cpu;

  void print() const;

};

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

inline void
vrand(float& v)
{
  v = frand();
}

inline void
vrand(float& v, float min, float max)
{
  v = frand(min, max);
}

inline void
vrand(cg::vec2f& v)
{
  v.set(frand(), frand());
}

inline void
vrand(cg::vec2f& v, float min, float max)
{
  v.set(frand(min, max), frand(min, max));
}

inline void
vrand(cg::vec3f& v)
{
  v.set(frand(), frand(), frand());
}

inline void
vrand(cg::vec3f& v, float min, float max)
{
  v.set(frand(min, max), frand(min, max), frand(min, max));
}

inline void
vrand(cg::vec4f& v)
{
  v.set(frand(), frand(), frand(), frand());
}

inline void
vrand(cg::vec4f& v, float min, float max)
{
  v.set(frand(min, max), frand(min, max), frand(min, max), frand(min, max));
}

template <typename T>
HOST DEVICE
inline bool
isNull(const T& x, const T& y, float eps)
{
  if constexpr (std::is_floating_point_v<T>)
    return cg::math::isEqual(x, y, eps);
  else
    return (x - y).isNull(eps);
}

template <typename T>
HOST DEVICE
inline void
setNull(T& x)
{
  if constexpr (std::is_floating_point_v<T>)
    x = 0;
  else
    x = T::null();
}

template <typename T>
HOST DEVICE
inline float
squaredNorm(const T& x)
{
  if constexpr (std::is_floating_point_v<T>)
    return (float)cg::math::sqr(x);
  else
    return (float)x.squaredNorm();
}

template <typename T>
float
dif(const T* gold, const T* data, int count)
{
  float err{};
  float ref{};

  for (int i = 0; i < count; ++i)
  {
    const auto& g = gold[i];

    err += squaredNorm(g - data[i]);
    ref += squaredNorm(g);
  }
  return sqrtf(err / ref);
}

#endif // __Misc_h
