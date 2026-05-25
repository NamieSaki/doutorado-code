#ifndef __DiffOp_h
#define __DiffOp_h

#include "rbf/PHS.h"
#include "rbf/PolyBasis.h"

namespace cg
{ // begin namespace cg

template <typename real>
inline auto
sum(const Vector<real, 2>& v)
{
  return v.x + v.y;
}

template <typename real>
inline auto
sum(const Vector<real, 3>& v)
{
  return v.x + v.y + v.z;
}

namespace rbf
{ // begin namespace rbf


/////////////////////////////////////////////////////////////////////
//
// Unity: unity operator class
// =====
template <int D, typename real>
class Unity
{
public:
  using vec_type = Vector<real, D>;

  template <template <int, typename> typename RBF>
  auto operator ()(const RBF<D, real>& rbf, const vec_type& r) const
  {
    return rbf(r);
  }

  template <template <int, typename, int> typename PolyBasis, int N>
  void operator ()(const PolyBasis<D, real, N>& polyBasis,
    const vec_type& p,
    real r[]) const
  {
    polyBasis(p, r);
  }

}; // Unity


/////////////////////////////////////////////////////////////////////
//
// Derivative: partial derivative operator class
// ==========
template <int D, typename real>
class Derivative
{
public:
  using vec_type = Vector<real, D>;

  const int axis;

  Derivative(int axis):
    axis{axis}
  {
    // do nothing
  }

  template <template <int, typename> typename RBF>
  auto operator ()(const RBF<D, real>& rbf, const Vector<real, D>& r) const
  {
    return rbf.derivative(r, axis);
  }

  template <template <int, typename, int> typename PolyBasis, int N>
  void operator ()(const PolyBasis<D, real, N>& polyBasis,
    const vec_type& p,
    real r[]) const
  {
    polyBasis.derivative(p, axis, r);
  }

}; // Derivative


/////////////////////////////////////////////////////////////////////
//
// Divergence: divergence operator class
// ==========
template <int D, typename real>
class Divergence
{
public:
  using vec_type = Vector<real, D>;

  template <template <int, typename> typename RBF>
  auto operator ()(const RBF<D, real>& rbf, const Vector<real, D>& r) const
  {
    return sum(rbf.gradient(r));
  }

  template <template <int, typename, int> typename PolyBasis, int N>
  void operator ()(const PolyBasis<D, real, N>& polyBasis,
    const vec_type& p,
    real r[]) const
  {
    polyBasis.divergence(p, r);
  }

}; // Divergence


/////////////////////////////////////////////////////////////////////
//
// Laplacian: Laplacian operator class
// =========
template <int D, typename real>
class Laplacian
{
public:
  using vec_type = Vector<real, D>;

  template <template <int, typename> typename RBF>
  auto operator ()(const RBF<D, real>& rbf, const Vector<real, D>& r) const
  {
    return rbf.laplacian(r);
  }

  template <template <int, typename, int> typename PolyBasis, int N>
  void operator ()(const PolyBasis<D, real, N>& polyBasis,
    const vec_type& p,
    real r[]) const
  {
    polyBasis.laplacian(p, r);
  }

}; // Laplacian

} // end namespace rbf

} // end namespace cg

#endif // __DiffOp_h
