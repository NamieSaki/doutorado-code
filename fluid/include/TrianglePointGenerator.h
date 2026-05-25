#ifndef __TrainglePointGenerator_h
#define __TrianglePointGenerator_h

#include "PointGenerator.h"

namespace cg
{ // begin namespace cg


/////////////////////////////////////////////////////////////////////
//
// TrianglePointGenerator: triangle point generator class
// ======================
template <typename real>
class TrianglePointGenerator final: public PointGenerator<2, real>
{
public:
  using Base = PointGenerator<2, real>;
  using vec_type = typename Base::vec_type;
  using bounds_type = typename Base::bounds_type;
  using PointHandler = typename Base::PointHandler;

  void execute(const bounds_type& bounds,
    real spacing,
    PointHandler handlePoint) const override
  {
    const auto halfSpacing = spacing / 2;
    const auto ySpacing = spacing * real(sqrt(3)) / 2;
    const auto& min = bounds.min();
    const auto& max = bounds.max();
    auto offsetFlag = false;
    vec_type p;

    for (p.y = min.y; p.y <= max.y; p.y += ySpacing)
    {
      p.x = min.x + halfSpacing * offsetFlag;
      for (; p.x <= max.x; p.x += spacing)
        if (!handlePoint(p))
          return;
      offsetFlag ^= true;
    }
  }

}; // TrianglePointGenerator

} // end namespace cg

#endif // __TrianglePointGenerator_h
