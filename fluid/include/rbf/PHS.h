#ifndef __PHS_h
#define __PHS_h

#include "math/Vector3.h"

namespace cg::rbf
{ // begin namespace cg::rbf


/////////////////////////////////////////////////////////////////////
//
// PHS3: degree 3 polyharmonic spline basis class
// ====
template <int D, typename real>
class PHS3 final
{
public:
  using vec_type = Vector<real, D>;

  auto operator ()(const vec_type& r) const
  {
    auto r2 = r.squaredNorm();
    return r2 * real(sqrt(r2));
  }

  auto gradient(const vec_type& r) const
  {
    auto r2 = r.squaredNorm();
    return 3 * real(sqrt(r2)) * r;
  }

  auto derivative(const vec_type& r, int d) const
  {
    auto r2 = r.squaredNorm();
    return 3 * real(sqrt(r2)) * r[d];
  }

  auto laplacian(const vec_type& r) const
  {
    auto r2 = r.squaredNorm();
    return (3 * D + 3) * real(sqrt(r2));
  }

}; // PHS3


/////////////////////////////////////////////////////////////////////
//
// PHS5: degree 5 polyharmonic spline basis class
// ====
template <int D, typename real>
class PHS5 final
{
public:
  using vec_type = Vector<real, D>;

  auto operator ()(const vec_type& r) const
  {
    auto r2 = r.squaredNorm();
    return r2 * r2 * real(sqrt(r2));
  }

  auto gradient(const vec_type& r) const
  {
    auto r2 = r.squaredNorm();
    return 5 * r2 * real(sqrt(r2)) * r;
  }

  auto derivative(const vec_type& r, int d) const
  {
    auto r2 = r.squaredNorm();
    return 5 * r2 * real(sqrt(r2)) * r[d];
  }

  auto laplacian(const vec_type& r) const
  {
    auto r2 = r.squaredNorm();
    return (5 * D + 15) * r2 * real(sqrt(r2));
  }

}; // PHS5

} // end namespace cg::rbf

#endif // __PHS_h
