#ifndef __DomainShape_h
#define __DomainShape_h

#include "core/SharedObject.h"
#include "geometry/Bounds3.h"

namespace cg::sim
{ // begin namespace cg::sim


/////////////////////////////////////////////////////////////////////
//
// DomainShape: generic domain shape class
// ===========
template <int D, typename real>
class DomainShape: public SharedObject
{
public:
  using vec_type = Vector<real, D>;
  using bounds_type = Bounds<real, D>;

  constexpr auto dim() const
  {
    return D;
  }

  const auto& bounds() const
  {
    return _bounds;
  }

  virtual bool inside(const vec_type& p) const = 0;

protected:
  DomainShape() = default;

  DomainShape(const bounds_type& bounds):
    _bounds{bounds}
  {
    // do nothing
  }

private:
  bounds_type _bounds;

}; // DomainShape

} // end namespace cg::sim

#endif // __DomainShape_h

