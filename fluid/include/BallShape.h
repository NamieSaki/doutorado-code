#ifndef __BallShape_h
#define __BallShape_h

#include "DomainShape.h"

namespace cg::sim
{ // begin namespace cg::sim


/////////////////////////////////////////////////////////////////////
//
// BallShape: ball shape class
// =========
template <int D, typename real>
class BallShape final: public DomainShape<D, real>
{
public:
  using type = BallShape<D, real>;
  using Base = DomainShape < D, real>;
  using vec_type = typename Base::vec_type;
  using bounds_type = typename Base::bounds_type;

  static Reference<type> New(const vec_type& center, real radius)
  {
    return new type{center, math::max(radius, real(0))};
  }

  bool inside(const vec_type& p) const override
  {
    return (p - _center).squaredNorm() <= _r2;
  }

private:
  vec_type _center;
  real _r2;

  BallShape(const vec_type& center, real radius):
    Base{ballBounds(center, radius)},
    _center{center},
    _r2{radius * radius}
  {
    // do nothing
  }

  static auto ballBounds(const vec_type& center, real radius)
  {
    auto r = vec_type{radius};
    return bounds_type{center - r, center + r};
  }

}; // BallShape

using BallShape2f = BallShape<2, float>;
using BallShape2d = BallShape<2, double>;
using BallShape3f = BallShape<3, float>;
using BaloShape3d = BallShape<3, double>;

} // end namespace cg::sim

#endif // __BallShape_h
