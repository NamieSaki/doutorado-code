#ifndef __RadialKernels_h
#define __RadialKernels_h

#include "math/Vector3.h"

namespace cg::rbf
{ // begin namespace cg::rbf


template <int D, typename real>
class Cubic
{
public:
  using vec_type = Vector<real, D>;

  auto value(const vec_type& r) const
  {
    auto r2 = r.squaredNorm();
    return r2 * real(sqrt(r2));
  }

  auto gradient(const vec_type& r) const
  {
    auto r2 = r.squaredNorm();
    return 3 * real(sqrt(r2)) * r;
  }

  auto laplacian(const vec_type& r) const
  {
    auto r2 = r.squaredNorm();
    return (3 * D + 3) * real(sqrt(r2));
  }

}; // Cubic

template <int D, typename real>
class Quintic
{
public:
  using vec_type = Vector<real, D>;

  auto value(const vec_type& r) const
  {
    auto r2 = r.squaredNorm();
    return r2 * r2 * real(sqrt(r2));
  }

  auto gradient(const vec_type& r) const
  {
    auto r2 = r.squaredNorm();
    return 5 * r2 * real(sqrt(r2)) * r;
  }

  auto laplacian(const vec_type& r) const
  {
    auto r2 = r.squaredNorm();
    return (5 * D + 15) * r2 * real(sqrt(r2));
  }

}; // Quintic

} // end namespace cg::rbf

#endif // __RadialKernels_h
