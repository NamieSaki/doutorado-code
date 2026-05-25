#ifndef __HaltonPointGenerator_h
#define __HaltonPointGenerator_h

#include "math/Vector3.h"
#include <array>

namespace cg
{ // begin namespace cg

template<typename real>
void
haltonSequence(int base, int size, real h[])
{
  int n{0};
  int d{1};

  for (int i = 0; i < size; ++i)
  {
    if (auto x = d - n; x == 1)
      n = 1, d *= base;
    else
    {
      auto y = d / base;

      while (x <= y)
        y /= base;
      n = (base + 1) * y - x;
    }
    h[i] = n / real(d);
  }
}

template <int D, typename real> class HaltonPointGenerator;


/////////////////////////////////////////////////////////////////////
//
// HaltonPointGenerator2: 2D halton point generator class
// =====================
template <typename real>
class HaltonPointGenerator<2, real> final
{
public:
  using vec_type = Vector2<real>;

  HaltonPointGenerator():
    HaltonPointGenerator{2, 3}
  {
    // do nothing
  }

  HaltonPointGenerator(int b1, int b2):
    _b1{b1},
    _b2{b2}
  {
    // do nothing
  }

  template <size_t N>
  void execute(std::array<vec_type, N>& points) const
  {
    real x[N];
    real y[N];

    haltonSequence(_b1, int(N), x);
    haltonSequence(_b2, int(N), y);
    for (size_t i = 0; i < N; ++i)
      points[i] = {x[i], y[i]};
  }

private:
  int _b1;
  int _b2;

}; // HaltonPointsGenerator2


/////////////////////////////////////////////////////////////////////
//
// HaltonPointGenerator3: 3D halton point generator class
// =====================
template <typename real>
class HaltonPointGenerator<3, real> final
{
public:
  using vec_type = Vector3<real>;

  HaltonPointGenerator():
    HaltonPointGenerator{2, 3, 5}
  {
    // do nothing
  }

  HaltonPointGenerator(int b1, int b2, int b3):
    _b1{b1},
    _b2{b2},
    _b3{b3}
  {
    // do nothing
  }

  template <int N>
  void execute(std::array<vec_type, N>& points) const
  {
    real x[N];
    real y[N];
    real z[N];

    haltonSequence(_b1, N, x);
    haltonSequence(_b2, N, y);
    haltonSequence(_b3, N, z);
    for (int i = 0; i < N; ++i)
      points[i] = {x[i], y[i], z[i]};
  }

private:
  int _b1;
  int _b2;
  int _b3;

}; // HaltonPointGenerator3

} // end namespace cg

#endif // __HaltonPointGenerator_h
