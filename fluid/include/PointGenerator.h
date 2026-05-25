#ifndef __PointGenerator_h
#define __PointGenerator_h

#include "core/SharedObject.h"
#include "geometry/Bounds3.h"
#include <functional>

namespace cg
{ // begin namespace cg


/////////////////////////////////////////////////////////////////////
//
// PointGenerator: generic point generator class
// ==============
template <int D, typename real>
class PointGenerator: public SharedObject
{
public:
  using vec_type = Vector<real, D>;
  using bounds_type = Bounds<real, D>;
  using PointHandler = std::function<bool(const vec_type&)>;

  virtual void execute(const bounds_type& bounds,
    real spacing,
    PointHandler handlePoint) const = 0;

}; // PointGenerator

} // end namespace cg

#endif // __PointGenerator_h
