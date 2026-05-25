#ifndef __ParticleToFaceStencil_h
#define __ParticleToFaceStencil_h

#include "tbgg/CellToFaceStencil.h"

namespace cg::tbgg
{ // begin namespace cg::tbgg

/*
 * A particle-to-face (P2F) stencil is a specialization of the
 * C2F stencil. Like C2F, it targets the center of a given
 * TBGG target face. However, the neighboring points are the
 * positions of the particles within the cells adjacent to the
 * target face and their neighbor cells. A P2F stencil is employed
 * to transfer a quantity (typically a velocity component) from
 * the particles to the faces.
 */


/////////////////////////////////////////////////////////////////////
//
// ParticleToFaceStencil: particle to face stencil class
// =====================
template <int D, typename T>
class ParticleToFaceStencil: public CellToFaceStencilBase<D, T>
{
public:
  using Base = CellToFaceStencilBase<D, T>;
  using Tree = typename Base::Tree;
  using vec_type = typename Base::vec_type;
  using CellIterator = typename Base::CellIterator;
  using Points = cg::rbf::StencilPoints<D>;
  using FaceContent = typename T::FaceContent;
  using Values = cg::rbf::StencilValues<FaceContent>;
  using ValueFunc = std::function<FaceContent(int, int)>;
  using Stencil = ParticleToFaceStencil<D, T>;

  using Base::CellToFaceStencilBase;

  auto points() const
  {
    assert(this->_targetFace != nullptr);

    auto& treePoints = this->_tree.points();
    Points points;

    for (auto i = 0; i < Base::maxNeighborCells(); ++i)
      if (auto& neighbor = this->_neighbors[i]; !neighbor.isNull())
        for (auto index : neighbor.data())
          points.add(treePoints[index]);
    return points;
  }

  auto pointsAndValues(Points& points, Values& values, ValueFunc f) const
  {
    assert(this->_targetFace != nullptr);
    points.clear();
    values.clear();

    const auto& treePoints = this->_tree.points();
    const auto d = this->_targetFace->axis();

    for (auto i = 0; i < Base::maxNeighborCells(); ++i)
      if (auto& neighbor = this->_neighbors[i]; !neighbor.isNull())
        for (auto index : neighbor.data())
        {
          points.add(treePoints[index]);
          values.add(f(index, d));
        }
    return points.size();
  }

}; // ParticleToFaceStencil

} // end namespace cg::tbgg

#endif // __ParticleToFaceStencil_h
