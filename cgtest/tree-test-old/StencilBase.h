#ifndef __StencilBase_h
#define __StencilBase_h

#include "TBGG.h"

namespace cg::rbf
{ // begin namespace cg::rbf

template <int D, int N>
class StencilPoints
{
public:
  static constexpr auto maxSize = N;

  auto size() const
  {
    return _size;
  }

  const auto& operator [](int i) const
  {
    assert(i >= 0 && i < _size);
    return _x[i];
  }

  template <typename T>
  void add(const T& point)
  {
    assert(_size < N);
    _x[_size++] = Vector<double, D>{point};
  }

private:
  int _size{};
  Vector<double, D> _x[maxSize];

}; // StencilPoints

namespace internal
{

template <int D, typename T>
class BasicStencil: public SharedObject
{
public:
  using Tree = tbgg::TBGG<D, T>;
  using vec_type = Vector<double, D>;

  static constexpr int dim = D;

  const auto& tree() const
  {
    return _tree;
  }

  auto size() const
  {
    return _neighborCount;
  }

  auto targetPoint() const
  {
    return _targetPoint;
  }

protected:
  Tree& _tree;
  vec_type _targetPoint;
  int _neighborCount{};

  /// Constructs a stencil for the given *balanced* tree.
  BasicStencil(Tree& tree):
    _tree{tree}
  {
    // do nothing
  }

}; // BasicStencil

}

template <int D, typename T, typename K>
class StencilBase: public internal::BasicStencil<D, T>
{
public:
  using key_type = K;

  auto key() const
  {
    return _key;
  }

  auto depth() const
  {
    return _key & 0b1111;
  }

protected:
  K _key{};

  internal::BasicStencil<D, T>::BasicStencil;

  auto neighborBits() const
  {
    return _key >> 4;
  }

}; // StencilBase

template <int D, typename T>
class StencilBase<D, T, void>: public internal::BasicStencil<D, T>
{
protected:
  internal::BasicStencil<D, T>::BasicStencil;

}; // StencilBase

} // end namespace cg::rbf

#endif // __StencilBase_h
