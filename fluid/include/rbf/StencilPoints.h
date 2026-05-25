#ifndef __StencilPoints_h
#define __StencilPoints_h

#include "math/Vector3.h"
#include <vector>

namespace cg::rbf
{ // begin namespace cg::rbf


/////////////////////////////////////////////////////////////////////
//
// StencilValues: generic stencil values class
// =============
template <typename T, int N = -1>
class StencilValues
{
public:
  static_assert(N > 0, "StencilValues: capacity must be positive");

  using value_type = T;

  static constexpr int capacity()
  {
    return N;
  }

  auto size() const
  {
    return _size;
  }

  const auto& operator [](int i) const
  {
    assert(i >= 0 && i < _size);
    return _x[i];
  }

  auto data() const
  {
    return _x;
  }

  void clear()
  {
    _size = 0;
  }

  template <typename V>
  void add(const V& value)
  {
    assert(_size < N);
    _x[_size++] = T{value};
  }

private:
  int _size{};
  T _x[N];

}; // StencilValues

template <typename T>
class StencilValues<T, -1> // dynamic capacity version
{
public:
  StencilValues() = default;

  StencilValues(size_t n)
  {
    _x.reserve(n);
  }

  auto capacity() const
  {
    return int(_x.capacity());
  }

  auto size() const
  {
    return int(_x.size());
  }

  const auto& operator [](int i) const
  {
    return _x[i];
  }

  auto data() const
  {
    return _x.data();
  }

  void clear()
  {
    _x.clear();
  }

  template <typename V>
  void add(const V& point)
  {
    _x.push_back(T{point});
  }

private:
  std::vector<T> _x;

}; // StencilValues


/////////////////////////////////////////////////////////////////////
//
// StencilPoints: generic stencil points class
// =============
template <int D, int N = -1>
using StencilPoints = StencilValues<Vector<double, D>, N>;

/*
 * For RBF-FD, a D-dimensional stencil class is expected to
 * declare public members as in the example below.
 */
/*
template <int D, int N, typename...>
class Stencil
{
public:
  using vec_type = Vector<double, D>;
  using Points = StencilPoints<D, N>;

  static constexpr int dim()
  {
    return D;
  }

  vec_type targetPoint() const;
  Points points() const;

}; // Stencil
*/

} // end namespace cg::rbf

#endif // __StencilPoints_h
