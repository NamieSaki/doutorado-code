#ifndef __GridPointGenerator3_h
#define __GridPointGenerator3_h

#include "PointGenerator.h"

namespace cg
{ // begin namespace cg

template <int D, typename real> class GridPointGenerator;


/////////////////////////////////////////////////////////////////////
//
// GridPointGenerator3: 3D grid point generator class
// ===================
template <typename real>
class GridPointGenerator<3, real> final: public PointGenerator<3, real>
{
public:
  using Base = PointGenerator<3, real>;
  using vec_type = typename Base::vec_type;
  using bounds_type = typename Base::bounds_type;
  using PointHandler = typename Base::PointHandler;

  void execute(const bounds_type& bounds,
    real spacing,
    PointHandler handlePoint) const override
  {
    const auto& min = bounds.min();
    const auto& max = bounds.max();
    vec_type p;

    for (p.z = min.z; p.z <= max.z; p.z += spacing)
      for (p.y = min.y; p.y <= max.y; p.y += spacing)
        for (p.x = min.x; p.x <= max.x; p.x += spacing)
          if (!handlePoint(p))
          return;
  }

}; // GridPointGenerator3

} // end namespace cg

#endif // __GridPointGenerator3_h
