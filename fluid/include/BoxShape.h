#ifndef __BoxShape_h
#define __BoxShape_h

#include "DomainShape.h"

namespace cg::sim
{ // begin namespace cg::sim


/////////////////////////////////////////////////////////////////////
//
// BoxShape: box shape class
// ========
template <int D, typename real>
class BoxShape final: public DomainShape<D, real>
{
public:
  using type = BoxShape<D, real>;
  using Base = DomainShape < D, real>;
  using vec_type = typename Base::vec_type;
  using bounds_type = typename Base::bounds_type;

  static Reference<type> New(const bounds_type& bounds)
  {
    return new type{bounds};
  }
  
  bool inside(const vec_type& p) const override
  {
    return this->bounds().contains(p);
  }

private:
  BoxShape(const bounds_type& bounds):
    Base{bounds}
  {
    // do nothing
  }

}; // BoxShape

using BoxShape2f = BoxShape<2, float>;
using BoxShape2d = BoxShape<2, double>;
using BoxShape3f = BoxShape<3, float>;
using BoxShape3d = BoxShape<3, double>;

} // end namespace cg::sim

#endif // __BoxShape_h
