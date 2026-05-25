#ifndef __CellToFaceStencil_h
#define __CellToFaceStencil_h

#include "CellStencilBase.h"
#include <set>

namespace cg::rbf
{ // begin namespace cg::rbf


/////////////////////////////////////////////////////////////////////
//
// CellToFaceStencil: divergence stencil class
// =================
template <int D, typename T>
class CellToFaceStencil: public CellStencilBase<D, T>
{
public:
  static constexpr int maxNeighborsPerAxis()
  {
    if constexpr (D == 2)
      return 22;
    if constexpr (D == 3)
      return 112;
  }

  using Base = CellStencilBase<D, T>;
  using Tree = typename Base::Tree;
  using key_type = typename Base::key_type;
  using vec_type = typename Base::vec_type;
  using CellIterator = typename Base::CellIterator;
  using Points = StencilPoints<D, maxNeighborsPerAxis()>;
  using Stencil = CellToFaceStencil<D, T>;
  using Face = tbgg::Face<D, T>;

  struct Neighbor
  {
    Face* face;
    vec_type point;

    bool operator <(const Neighbor& other) const
    {
      return face < other.face;
    }

  }; // Neighbor

  CellToFaceStencil(Tree& tree):
    Base{tree}
  {
    // do nothing
  }

  void setTarget(const CellIterator& cell);

  void setAxis(int axis)
  {
    assert(axis >= 0 && axis < D);
    _axis = axis;
  }

  auto size()
  {
    return _neighborCountPerAxis[_axis];
  }

  auto neighbor( int i)
  {
    assert(i >= 0 && i < maxNeighborsPerAxis());
    return _neighbors[_axis][i].face;
  }

  /*
  auto points() const
  {
    assert(!this->_target.isNull());

    constexpr auto n = Base::maxNeighborsPerFace();
    Points points;

    for (auto d = 0; d < D * 2; ++d)
      if (auto faces = _neighbors + n * d)
      {
        if (nullptr == faces[1]) // just one face
        {
          const auto cidx = tbgg::faceCellIndex(d);
          auto cell = faces[0]->cell(cidx);

          points.add(this->_tree.faceCenter(cell, d));
          continue;
        }

        const auto nidx = tbgg::faceCellNeighborIndex(d);

        for (auto f = d ^ 1, k = 0; k < n; ++k)
        {
          auto cell = faces[k]->cell(nidx);
          points.add(this->_tree.faceCenter(cell, f));
        }
      }
    return points;
  }
  */

  auto points()
  {
    Points points;

    for (int n = size(), i = 0; i < n; ++i)
      points.add(_neighbors[_axis][i].point);
    return points;
  }

private:
  Neighbor _neighbors[D][maxNeighborsPerAxis()];
  int _neighborCountPerAxis[D];
  int _axis{};

}; // CellToFaceStencil

template <int D, typename T>
void
CellToFaceStencil<D, T>::setTarget(const CellIterator& cell)
{
  assert(!cell.isNull());

  auto depth = cell.depth();

  assert(depth <= 0b1111);
  this->_target = cell;
  this->_neighborCount = 0;

  constexpr auto n = Base::maxNeighborsPerFace();
  std::set<Neighbor> neighborSets[D];
  auto addFace = [&](Face* face, const vec_type& point)
  {
    neighborSets[face->axis()].insert({face, point});
  };
  auto handleCellFaces = [&](const CellIterator& cell)
  {
    for (int d = 0; d < D * 2; ++d)
    {
      auto faces = cell.data().faces(d);

      assert(faces[0] != nullptr);
      if (faces[1] == nullptr)
      {
        addFace(faces[0], vec_type{this->_tree.faceCenter(cell, d)});
        continue;
      }

      const auto nidx = tbgg::faceCellNeighborIndex(d);
      
      for (auto f = d ^ 1, k = 0; k < n; ++k)
      {
        auto cell = faces[k]->cell(nidx);
        addFace(faces[k], vec_type{this->_tree.faceCenter(cell, f)});
      }
    }
  };

  for (int d = 0; d < D * 2; ++d)
  {
    auto faces = cell.data().faces(d);

    assert(faces[0] != nullptr);

    const auto nidx = tbgg::faceCellNeighborIndex(d);
    auto nit = faces[0]->cell(nidx);
    const auto axis = tbgg::axis(d);

    if (!nit.isNull())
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
  this->setTargetPoint(cell);
}

/*
template <int D, typename T>
void
CellToFaceStencil<D, T>::setTarget(const CellIterator& cell)
{
  assert(!cell.isNull());

  auto depth = cell.depth();

  assert(depth <= 0b1111);
  this->_target = cell;
  this->_neighborCount = 0;
  this->_key = key_type(depth);

  constexpr auto n = Base::maxNeighborsPerFace();

  for (int d = 0; d < D * 2; ++d)
  {
    auto faces = cell.data().faces(d);

    assert(faces[0] != nullptr);

    const auto nidx = tbgg::faceCellNeighborIndex(d);
    auto i = d * n;
    auto k = 0;
    /*
     * dirBits of the cell for the direction d:
     * 00: no neighbors
     * 01: one neighbor at the same level
     * 11: one neighbor one level up
     * 10: two (2D) or four (3D) neighbors (one level down)
     */
/*
    key_type dirBits{0b00};
    auto nit = (_neighbors[i++] = faces[0])->cell(nidx);

    if (!nit.isNull())
      if (faces[1] == nullptr)
      {
        this->_neighborCount++;
        dirBits = depth > nit.depth() ? 0b11 : 0b01;
      }
      else
      {
        while (++k < n)
          _neighbors[i++] = faces[k];
        this->_neighborCount += n;
        dirBits = 0b10;
      }
    while (++k < n)
      _neighbors[i++] = nullptr;
    /*
     * _key: |bb|ff|uu|dd|rr|ll|DDDD|
     *
     * bb: back bits (2)
     * ff: front bits (2)
     * uu: up bits (2)
     * dd: down bits (2)
     * rr: right bits (2)
     * ll: left bits (2)
     * DDDD: depth bits (4)
     */
/*
    this->_key |= dirBits << (2 * d + 4);
  }
  this->setTargetPoint(cell);
}
*/

} // end namespace cg::rbf

#endif // __CellToFaceStencil_h
