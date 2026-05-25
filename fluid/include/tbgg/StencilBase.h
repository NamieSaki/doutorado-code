#ifndef __StencilBase_h
#define __StencilBase_h

#include "rbf/StencilPoints.h"
#include "tbgg/TBGG.h"

namespace cg::tbgg
{ // begin namespace cg::tbgg

namespace internal
{ // begin namespace internal

template <int D, typename T>
class BasicStencil: public SharedObject
{
public:
  using Tree = tbgg::TBGG<D, T>;
  using CellIterator = typename Tree::CellIterator;
  using vec_type = Vector<double, D>;

  static constexpr int dim()
  {
    return D;
  }

  const auto& tree() const
  {
    return _tree;
  }

  const auto& targetPoint() const
  {
    return _targetPoint;
  }

  auto neighborCount() const
  {
    return _neighborCount;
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

} // end namespace internal


/////////////////////////////////////////////////////////////////////
//
// StencilBase: generic stencil base class
// ===========
template <int D, typename T, typename K = void>
class StencilBase: public internal::BasicStencil<D, T>
{
public:
  using key_type = K;

  auto& key() const
  {
    return _key;
  }

protected:
  K _key{};

  using internal::BasicStencil<D, T>::BasicStencil;

}; // StencilBase


/////////////////////////////////////////////////////////////////////
//
// StencilBase: generic keyless stencil base class
// ===========
template <int D, typename T>
class StencilBase<D, T, void>: public internal::BasicStencil<D, T>
{
protected:
  using internal::BasicStencil<D, T>::BasicStencil;

}; // StencilBase

} // end namespace cg::tbgg

#endif // __StencilBase_h
