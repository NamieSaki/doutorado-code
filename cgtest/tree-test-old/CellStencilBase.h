#ifndef __CellStencilBase_h
#define __CellStencilBase_h

#include "StencilBase.h"

namespace cg::rbf
{ // begin namespace cg::rbf


/////////////////////////////////////////////////////////////////////
//
// CellStencilBase: cell stencil base class
// ===============
template <int D, typename T>
class CellStencilBase: public StencilBase<D, T, uint16_t>
{
public:
  using Base = StencilBase<D, T, uint16_t>;
  using Tree = typename Base::Tree;
  using key_type = typename Base::key_type;
  using vec_type = typename Base::vec_type;
  using CellIterator = typename Tree::leaf_iterator;

  static constexpr int maxNeighborsPerFace()
  {
    return TreeNeighborInfo<D>::S;
  }

  static constexpr int maxNeighbors()
  {
    return (D * 2) * maxNeighborsPerFace();
  }

  const auto& target() const
  {
    return _target;
  }

protected:
  using Base::StencilBase;

  CellIterator _target;

  void setTargetPoint(const CellIterator& lit)
  {
    this->_targetPoint = vec_type{this->_tree.center(lit)};
  }

}; // CellStencilBase

} // end namespace cg::rbf

#endif // __CellStencilBase_h
