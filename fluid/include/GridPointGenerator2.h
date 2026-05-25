#ifndef __GridPointGenerator2_h
#define __GridPointGenerator2_h

#include "PointGenerator.h"

namespace cg
{ // begin namespace cg

template <int D, typename real> class GridPointGenerator;


/////////////////////////////////////////////////////////////////////
//
// GridPointGenerator2: 2D grid point generator class
// ===================
template <typename real>
class GridPointGenerator<2, real> final: public PointGenerator<2, real>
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
    constexpr auto eps = real(0.001);
    const auto d = vec_type{spacing * eps};
    const auto min = bounds.min() + d;
    const auto max = bounds.max() - d;
    vec_type p;

    spacing *= 1 - eps;
    for (p.y = min.y; p.y <= max.y; p.y += spacing)
      for (p.x = min.x; p.x <= max.x; p.x += spacing)
        if (!handlePoint(p))
          return;
  }

}; // GridPointGenerator2

} // end namespace cg

#endif // __GridPointGenerator2_h
