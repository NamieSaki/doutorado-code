#ifndef __PolyBasis_h
#define __PolyBasis_h

#include "math/Vector3.h"

namespace cg::rbf
{ // begin namespace cg::rbf

template <int D, typename real, int N> struct PolyBasis;


/////////////////////////////////////////////////////////////////////
//
// PolyBasis0: 0-degree multivariate polynomial basis class
// ==========
template <int D, typename real>
struct PolyBasis<D, real, 0>
{
  static constexpr int size()
  {
    return 1;
  }

  using vec_type = Vector<real, D>;

  void operator ()(const vec_type&, real r[]) const
  {
    r[0] = 1;
  }

  void derivative(const vec_type&, int, real r[]) const
  {
    r[0] = 0;
  }

  void divergence(const vec_type&, real r[]) const
  {
    r[0] = 0;
  }

  void laplacian(const vec_type&, real r[]) const
  {
    r[0] = 0;
  }

}; // PolyBasis<D, 0>

template <int D, typename real> using PolyBasis0 = PolyBasis<D, real, 0>;


/////////////////////////////////////////////////////////////////////
//
// PolyBasis1: 1-degree multivariate polynomial basis class
// ==========
template <typename real>
struct PolyBasis<2, real, 1>
{
  static constexpr int size()
  {
    return 3;
  }

  using vec_type = Vector2<real>;

  void operator ()(const vec_type& p, real r[]) const
  {
    r[0] = 1;
    r[1] = p.x; // x
    r[2] = p.y; // y
  }

  void derivative(const vec_type&, int d, real r[]) const
  {
    r[0] = r[1] = r[2] = 0;
    r[d + 1] = 1;
  }

  void divergence(const vec_type& p, real r[]) const
  {
    r[0] = 0;
    r[1] = r[2] = 1;
  }

  void laplacian(const vec_type&, real r[]) const
  {
    r[0] = r[1] = r[2] = 0;
  }

}; // PolyBasis<2, 1>

template <int D, typename real> using PolyBasis1 = PolyBasis<D, real, 1>;

template <typename real>
struct PolyBasis<3, real, 1>
{
  static constexpr int size()
  {
    return 4;
  }

  using vec_type = Vector3<real>;

  void operator ()(const Vector<real, 2>& p, real r[]) const
  {
    r[0] = 1;
    r[1] = p.x; // x
    r[2] = p.y; // y
    r[3] = p.z; // z
  }

  void derivative(const vec_type&, int d, real r[]) const
  {
    r[0] = r[1] = r[2] = r[3] = 0;
    r[d + 1] = 1;
  }

  void divergence(const vec_type&, real r[]) const
  {
    r[0] = 0;
    r[1] = r[2] = r[3] = 1;
  }

  void laplacian(const vec_type&, real r[]) const
  {
    r[0] = r[1] = r[2] = r[3] = 0;
  }

}; // PolyBasis<3, 1>


/////////////////////////////////////////////////////////////////////
//
// PolyBasis2: 2-degree multivariate polynomial basis class
// ==========
template <typename real>
struct PolyBasis<2, real, 2>
{
  static constexpr int size()
  {
    return 6;
  }

  using vec_type = Vector2<real>;

  void operator ()(const Vector<real, 2>& p, real r[]) const
  {
    r[0] = 1;
    r[1] = p.x;       // x
    r[2] = p.y;       // y
    r[3] = p.x * p.y; // xy
    r[4] = p.x * p.x; // x^2
    r[5] = p.y * p.y; // y^2
  }

  void derivative(const vec_type& p, int d, real r[]) const
  {
    r[0] = 0;
    if (d == 0)
    {
      r[1] = 1;
      r[2] = r[5] = 0;
      r[3] = p.y;
      r[4] = 2 * p.x;
    }
    else
    {
      r[1] = r[4] = 0;
      r[2] = 1;
      r[3] = p.x;
      r[5] = 2 * p.y;
    }
  }

  void divergence(const vec_type& p, real r[]) const
  {
    r[0] = 0;
    r[1] = r[2] = 1;
    r[3] = p.x + p.y; // xy
    r[4] = 2 * p.x;   // x^2
    r[5] = 2 * p.y;   // y^2
  }

  void laplacian(const vec_type&, real r[]) const
  {
    r[0] = r[1] = r[2] = r[3] = 0;
    r[4] = r[5] = 2;
  }

}; // PolyBasis<2, 2>

template <typename real>
struct PolyBasis<3, real, 2>
{
  static constexpr int size()
  {
    return 10;
  }

  using vec_type = Vector3<real>;

  void operator ()(const Vector<real, 3>& p, real r[]) const
  {
    r[0] = 1;
    r[1] = p.x;       // x
    r[2] = p.y;       // y
    r[3] = p.z;       // z
    r[4] = p.x * p.y; // xy
    r[5] = p.x * p.z; // xz
    r[6] = p.y * p.z; // yz
    r[7] = p.x * p.x; // x^2
    r[8] = p.y * p.y; // y^2
    r[9] = p.z * p.z; // z^2
  }

  void derivative(const vec_type& p, int d, real r[]) const
  {
    r[0] = 0;
    if (d == 0)
    {
      r[1] = 1;
      r[2] = r[3] = r[6] = r[8] = r[9] = 0;
      r[4] = p.y;
      r[5] = p.z;
      r[7] = 2 * p.x;
    }
    else if (d == 1)
    {
      r[1] = r[3] = r[5] = r[7] = r[9] = 0;
      r[2] = 1;
      r[4] = p.x;
      r[6] = p.z;
      r[8] = 2 * p.y;
    }
    else
    {
      r[1] = r[2] = r[4] = r[7] = r[8] = 0;
      r[3] = 1;
      r[5] = p.x;
      r[6] = p.y;
      r[9] = 2 * p.z;
    }
  }

  void divergence(const vec_type& p, real r[]) const
  {
    r[0] = 0;
    r[1] = r[2] = r[3] = 1;
    r[4] = p.x + p.y; // xy
    r[5] = p.x + p.z; // xz
    r[6] = p.y + p.z; // yz
    r[7] = 2 * p.x;   // x^2
    r[8] = 2 * p.y;   // y^2
    r[9] = 2 * p.z;   // z^2
  }

  void laplacian(const vec_type&, real r[]) const
  {
    r[0] = r[1] = r[2] = r[3] = r[4] = r[5] = r[6] = 0;
    r[7] = r[8] = r[9] = 2;
  }

}; // PolyBasis<3, 2>

template <int D, typename real> using PolyBasis2 = PolyBasis<D, real, 2>;

} // end namespace cg::rbf

#endif // __PolyBasis_h
