#ifndef __BCCLatticePointGenerator_h
#define __BCCLatticePointGenerator_h

#include "PointGenerator.h"

namespace cg
{ // begin namespace cg


/////////////////////////////////////////////////////////////////////
//
// BCCLatticePointGenerator: BCC lattice point generator class
// ========================
template <typename real>
class BCCLatticePointGenerator final: public PointGenerator<3, real>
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
    const auto halfSpacing = spacing / 2;
    const auto& min = bounds.min();
    const auto& max = bounds.max();
    auto offsetFlag = false;
    vec_type p;

    for (p.z = min.z; p.z <= max.z; p.z += halfSpacing)
    {
      auto s = spacing * offsetFlag;

      for (p.y = min.y + s; p.y <= max.y; p.y += spacing)
        for (p.x = min.x + s; p.x <= max.x; p.x += spacing)
          if (!handlePoint(p))
            return;
    }
    offsetFlag ^= true;
  }

}; // BCCLatticePointGenerator

} // end namespace cg

#endif // __BCCLatticePointGenerator_h
