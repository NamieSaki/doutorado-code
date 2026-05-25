#ifndef __PointArrayUtils_h
#define __PointArrayUtils_h

#include "geometry/PointArray.h"
#include "Utils.h"

template <int D, typename real = float>
using PointArray = cg::PointArray<cg::ArrayAllocator,
  int32_t,
  cg::Vector<real, D>,
  cg::Vector<real, D>>; // velocity

template <int D>
inline auto
addPoint(PointArray<D>& points, const cg::Vector<float, D>& p)
{
  return points.add(p, vrand<D>()) != -1;
}

inline auto
insertParticles(PointArray<2>& points, const int n)
{
  for (int i = 0; i < n; ++i)
    for (int j = 0; j < n; ++j)
      if (!addPoint(points, {float(i), float(j)}))
        return false;
  return true;
}

inline auto
insertParticles(PointArray<3>& points, const int n)
{
  for (int i = 0; i < n; ++i)
    for (int j = 0; j < n; ++j)
      for (int k = 0; k < n; ++k)
        if (!addPoint(points, {float(i), float(j), float(k)}))
          return false;
  return true;
}

template <int D>
inline void
initParticles(PointArray<D>& points, const int n)
{
  if (insertParticles(points, n))
    addPoint(points, cg::Vector<float, D>{float(n * 4)});
}

template <int D>
inline void
removeParticles(PointArray<D>& points, int n)
{
  n = cg::math::min(n, (int)points.size());
  for (int i = 0; i < n;)
    if (points.remove(rand() % points.size()))
      ++i;
}

#endif // __PointArrayUtils_h

