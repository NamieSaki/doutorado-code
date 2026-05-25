#ifndef __FaceToParticleStencil_h
#define __FaceToParticleStencil_h

#include "tbgg/FaceToCellStencil.h"

namespace cg::tbgg
{ // begin namespace cg::tbgg

/*
 * A face-to-particle (F2P) stencil is a specialization of the
 * F2C stencil. Like F2C, its neighboring points are the centers
 * of the faces of the adjacent cells to the target cell faces.
 * However, it targets the position of a given particle within
 * the target cell. An F2P stencil is employed to transfer a
 * quantity (typically a velocity component) from the faces to
 * the particles.
 */


/////////////////////////////////////////////////////////////////////
//
// FaceToParticleStencil: face to particle stencil
// =====================
template <int D, typename T>
class FaceToParticleStencil: public FaceToCellStencilBase<D, T>
{
public:
  using Base = FaceToCellStencilBase<D, T>;
  using Tree = typename Base::Tree;
  using vec_type = typename Base::vec_type;
  using CellIterator = typename Base::CellIterator;
  using Face = typename Base::Face;
  using FaceFilter = typename Base::FaceFilter;
  using CellFilter = typename Base::CellFilter;
  using Points = typename Base::Points;
  using FaceData = typename Base::FaceData;
  using Values = typename Base::Values;
  using Neighbor = typename Base::Neighbor;
  using Stencil = FaceToParticleStencil<D, T>;

  using Base::FaceToCellStencilBase;

  void setTargetCell(const CellIterator& cell, FaceFilter faceFilter = nullptr, CellFilter cellFilter = nullptr)
  {
    Base::setTargetCell(cell, faceFilter, cellFilter);
  }

  template <typename V>
  void setTargetPoint(const V& point)
  {
    assert(this->_targetCell == this->_tree.pickLeaf(point));
    this->_targetPoint = vec_type{point};
  }

}; // FaceToParticleStencil

} // end namespace cg::tbgg

#endif // __FaceToParticleStencil_h
