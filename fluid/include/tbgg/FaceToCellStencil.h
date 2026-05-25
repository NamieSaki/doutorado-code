#ifndef __FaceToCellStencil_h
#define __FaceToCellStencil_h

#include "tbgg/StencilBase.h"
#include <functional>

namespace cg::tbgg
{ // begin namespace cg::tbgg

/*
 * A face-to-cell (F2C) stencil targets the center of a given
 * TBGG target cell. Its neighboring points are the centers
 * of the faces of the cells adjacent to the target cell faces.
 * An F2C stencil is used to compute the divergence of a vector
 * field at the target point.
 */


/////////////////////////////////////////////////////////////////////
//
// FaceToCellStencilBase: face to cell stencil base class
// =====================
template <int D, typename T>
class FaceToCellStencilBase: public StencilBase<D, T>
{
public:
  static constexpr int maxNeighborsPerFace()
  {
    return TreeNeighborInfo<D>::S;
  }

  static constexpr int maxNeighborsPerAxis()
  {
    if constexpr (D == 2)
      return 22;
    if constexpr (D == 3)
      return 112;
  }

  using Base = StencilBase<D, T>;
  using Tree = typename Base::Tree;
  using vec_type = typename Base::vec_type;
  using CellIterator = typename Tree::CellIterator;
  using Face = tbgg::Face<D, T>;
  using FaceFilter = std::function<bool(const Face&)>;
  using CellFilter = std::function<bool(const CellIterator&)>;
  using Points = cg::rbf::StencilPoints<D, maxNeighborsPerAxis()>;
  using FaceData = typename T::FaceContent;
  using Values = cg::rbf::StencilValues<FaceData, maxNeighborsPerAxis()>;

  struct Neighbor
  {
    Face* face;
    vec_type point;

    bool operator <(const Neighbor& other) const
    {
      return face < other.face;
    }

  }; // Neighbor

  FaceToCellStencilBase(Tree& tree):
    Base{tree}
  {
    // do nothing
  }

  void setAxis(int axis)
  {
    assert(axis >= 0 && axis < D);
    _axis = axis;
  }

  auto axis() const
  {
    return _axis;
  }

  const auto& targetCell() const
  {
    return _targetCell;
  }

  auto neighborCount() const
  {
    return _neighborCountPerAxis[_axis];
  }

  const auto& neighbor(int i) const
  {
    assert(i >= 0 && i < maxNeighborsPerAxis());
    return _neighbors[_axis][i];
  }

  auto points() const
  {
    assert(!_targetCell.isNull());

    Points points;

    for (int n = neighborCount(), i = 0; i < n; ++i)
      points.add(_neighbors[_axis][i].point);
    return points;
  }

  auto pointsAndValues(Points& points, Values& values) const
  {
    assert(!_targetCell.isNull());
    points.clear();
    values.clear();

    auto neighbors = _neighbors[_axis];
    auto n = neighborCount();

    for (int i = 0; i < n; ++i)
    {
      points.add(neighbors[i].point);
      values.add(neighbors[i].face->data());
    }
    return n;
  }

protected:
  CellIterator _targetCell;
  Neighbor _neighbors[D][maxNeighborsPerAxis()];
  int _neighborCountPerAxis[D]{};
  int _axis{};

  void setTargetCell(const CellIterator&, FaceFilter, CellFilter);

  auto faceCenter(const CellIterator& cell, int d) const
  {
    return vec_type{this->_tree.faceCenter(cell, d)};
  }

}; // FaceToCellStencilBase

template <int D, typename T>
void
FaceToCellStencilBase<D, T>::setTargetCell(const CellIterator& cell,
  FaceFilter faceFilter,
  CellFilter cellFilter)
{
  assert(!cell.isNull());

  auto depth = cell.depth();

  assert(depth <= 0b1111);
  _targetCell = cell;
  this->_neighborCount = 0;

  constexpr auto n = maxNeighborsPerFace();
  std::set<Neighbor> neighborSets[D];
  auto addFace = [&](Face* face, const vec_type& point)
  {
    if (faceFilter == nullptr || faceFilter(*face))
      neighborSets[face->axis()].insert({face, point});
  };
  auto handleCellFaces = [&](const CellIterator& cell)
  {
#ifdef _TEMP_CODE
    if (cellFilter != nullptr && !cellFilter(cell))
      return;
#endif // _TEMP_CODE
    for (int d = 0; d < D * 2; ++d)
    {
      auto faces = cell.data().faces(d);

      assert(faces[0] != nullptr);
      if (faces[1] == nullptr)
      {
        addFace(faces[0], faceCenter(cell, d));
        continue;
      }

      const auto nidx = tbgg::faceCellNeighborIndex(d);

      for (auto f = d ^ 1, k = 0; k < n; ++k)
      {
        auto cell = faces[k]->cell(nidx);
        addFace(faces[k], faceCenter(cell, f));
      }
    }
  };

#ifdef _TEMP_CODE
  // prevents empty stencil when only cellFilter(cell) evaluates to true,
  // usually when target cell is a fluid cell and its direct neighbors are not
  handleCellFaces(cell);
#endif // _TEMP_CODE
  for (int d = 0; d < D * 2; ++d)
  {
    auto faces = cell.data().faces(d);

    assert(faces[0] != nullptr);

    const auto nidx = tbgg::faceCellNeighborIndex(d);
    auto nit = faces[0]->cell(nidx);
    const auto axis = tbgg::axis(d);

    if (nit.isNull())
      // faces[0] is a bounday face
      addFace(faces[0], faceCenter(cell, d));
    else
    {
      handleCellFaces(nit);
      if (faces[1] != nullptr)
        for (int k = 1; k < n; ++k)
          handleCellFaces(faces[k]->cell(nidx));
    }
  }
  for (int i = 0; i < D; ++i)
  {
    auto k = 0;

    for (const auto& neighbor : neighborSets[i])
      _neighbors[i][k++] = neighbor;
    this->_neighborCount += _neighborCountPerAxis[i] = k;
    while (k < maxNeighborsPerAxis())
      _neighbors[i][k++].face = nullptr;
  }
}


/////////////////////////////////////////////////////////////////////
//
// FaceToCellStencil: face to cell stencil class
// =================
template <int D, typename T>
class FaceToCellStencil: public FaceToCellStencilBase<D, T>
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
  using Neighbor = typename Base::Neighbor;
  using Stencil = FaceToCellStencil<D, T>;

  using Base::FaceToCellStencilBase;

  void setTarget(const CellIterator& cell, FaceFilter faceFilter = nullptr, CellFilter cellFilter = nullptr)
  {
    this->setTargetCell(cell, faceFilter, cellFilter);
    this->_targetPoint = vec_type{this->_tree.center(cell)};
  }

}; // FaceToCellStencil

} // end namespace cg::tbgg

#endif // __FaceToCellStencil_h
