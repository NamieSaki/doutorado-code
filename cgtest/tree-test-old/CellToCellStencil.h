#ifndef __CellToCellStencil_h
#define __CellToCellStencil_h

#include "CellStencilBase.h"

namespace cg::rbf
{ // begin namespace cg::rbf

template <int D> struct DiagonalInfo;

template <>
struct DiagonalInfo<2>
{
  static auto mateDirection(int d)
  {
    static const int md[4]{2, 3, 1, 0};
    return md[d];
  }

  static auto mateChild(int d)
  {
    static const int mc[4]{3, 0, 1, 2};
    return mc[d];
  }

}; // DiagonalInfo

template <>
struct DiagonalInfo<3>
{
  static auto mateDirection(int d)
  {
    static const int md[6]{2, 3, 1, 0};
    return md[d];
  }

  static auto mateChild(int d)
  {
    static const int mc[6]{3, 0, 1, 2};
    return mc[d];
  }

}; // DiagonalInfo


/////////////////////////////////////////////////////////////////////
//
// CellToCellStencil: laplacian stencil class
// =================
template <int D, typename T>
class CellToCellStencil: public CellStencilBase<D, T>
{
public:
  static constexpr int cellEdges()
  {
    if constexpr (D == 2)
      return 4;
    if constexpr (D == 3)
      return 12;
  }

  static constexpr int maxNeighbors()
  {
    return Base::maxNeighbors() + cellEdges();
  }

  using Base = CellStencilBase<D, T>;
  using Tree = typename Base::Tree;
  using key_type = typename Base::key_type;
  using vec_type = typename Base::vec_type;
  using CellIterator = typename Base::CellIterator;
  using Points = StencilPoints<D, maxNeighbors() + 1>;
  using Stencil = CellToCellStencil<D, T>;

  CellToCellStencil(Tree& tree):
    Base{tree}
  {
    // do nothing
  }

  void setTarget(const CellIterator& cell);
  void setTargetByFaces(const CellIterator& cell);

  auto& neighbor(int i)
  {
    assert(i >= 0 && i < maxNeighbors());
    return _neighbors[i];
  }

  auto points() const
  {
    assert(!this->_target.isNull());

    Points points;

    points.add(this->_targetPoint);
    /*
    for (auto d = 0; d < D * 2; ++d)
    {
      constexpr auto n = Base::maxNeighborsPerFace();
      auto i = d * n;
      auto k = 0;

      // If there is no neighbor cell in the direction d, then
      // we are on a boundary face. So, for each neighbor cell
      // in the opposite direction of d, if any, add a "ghost"
      // point to the stencil points. Such a point is the cell
      // center "reflected" on the boundary face
      if (_neighbors[i].isNull())
      {
        const auto c = this->_targetPoint * 2;

        for (i = (d ^ 1) * n; k < n; ++k, ++i)
          if (auto& neighbor = _neighbors[i]; !neighbor.isNull())
            points.add(c - vec_type{this->_tree.center(neighbor)});
        continue;
      }
      // Otherwise, for each neighbor cell in the direction d,
      // add the center of cell to the stencil points
      do
        points.add(this->_tree.center(_neighbors[i++]));
      while (++k < n && !_neighbors[i].isNull());
    }
    */
    for (auto i = 0; i < maxNeighbors(); ++i)
      if (auto& neighbor = _neighbors[i]; !neighbor.isNull())
        points.add(this->_tree.center(neighbor));
    return points;
  }

  auto regular() const
  {
    return _regular;
  }

private:
   CellIterator _neighbors[maxNeighbors()];
   bool _regular{};

}; // CellToCellStencil

template <int D, typename T>
void
CellToCellStencil<D, T>::setTarget(const CellIterator& cell)
{
  assert(!cell.isNull());

  auto depth = cell.depth();

  assert(depth <= 0b1111);
  this->_target = cell;
  this->_neighborCount = 0;
  this->_key = key_type(depth);
  _regular = true;

  decltype(this->_tree.findNeighbor(cell, 0)) eit[D * 2];

  for (int d = 0; d < D * 2; ++d)
  {
    auto nit = this->_tree.findNeighbor(cell, d);
    auto i = d * Base::maxNeighborsPerFace();
    auto k = 0;
    /*
     * dirBits of cell for the direction d:
     * 00: no neighbors
     * 01: one neighbor at the same level
     * 11: one neighbor one level up
     * 10: two (2D) or four (3D) neighbors (one level down)
     */
    key_type dirBits{0b00};

    if (nit.isNull())
      _neighbors[i] = CellIterator{};
    else if (nit.isLeaf())
    {
      _neighbors[i] = nit;
      this->_neighborCount++;
      dirBits = depth > nit.depth() ? 0b11 : 0b01;
    }
    else
    {
      auto ncc = TreeNeighborInfo<D>::neighborChildCode(d);

      while (k < Base::maxNeighborsPerFace())
        _neighbors[i++] = child(nit, ncc[k++]);
      this->_neighborCount += Base::maxNeighborsPerFace();
      dirBits = 0b10;
    }
    while (++k < Base::maxNeighborsPerFace())
      _neighbors[++i] = CellIterator{};
    /*
     * _key: |xxxxxxxxxx|bb|ff|uu|dd|rr|ll|DDDD|
     *
     * xxxxxxxxxx: unused bits (10)
     * bb: back bits (2)
     * ff: front bits (2)
     * uu: up bits (2)
     * dd: down bits (2)
     * rr: right bits (2)
     * ll: left bits (2)
     * DDDD: depth bits (4)
     *
     */
    this->_key |= dirBits << (2 * d + 4);
    eit[d] = nit;
    // no noighbors or one neighbor at the same level
    _regular &= dirBits <= 0b01;
  }
  this->setTargetPoint(cell);

  auto i = Base::maxNeighbors();

  if (_regular)
  {
    while (i < maxNeighbors())
      _neighbors[i++] = CellIterator{};
    return;
  }
  for (int d = 0; d < D * 2; ++d, ++i)
  {
    _neighbors[i] = CellIterator{};

    auto md = DiagonalInfo<D>::mateDirection(d);

    if (!eit[d].isNull() && !eit[md].isNull())
      if (auto mit = this->_tree.findNeighbor(eit[d], md); !mit.isNull())
        if (auto tit = this->_tree.findNeighbor(eit[md], d); !tit.isNull())
        {
          auto m = DiagonalInfo<D>::mateChild(d);

          for (; !mit.isLeaf() && mit.depth() < tit.depth();)
            mit = child(mit, m);
          for (; !tit.isLeaf() && tit.depth() < mit.depth();)
            tit = child(tit, m);
          if (tit == mit)
          {
            for (; !mit.isLeaf();)
              mit = child(mit, m);
            _neighbors[i] = mit;
            this->_neighborCount++;
          }
          // TODO: update key
        }
  }
  printf("%d\n", this->_neighborCount);
}

template <int D, typename T>
void
CellToCellStencil<D, T>::setTargetByFaces(const CellIterator& cell)
{
  assert(!cell.isNull());

  auto depth = cell.depth();

  assert(depth <= 0b1111);
  this->_target = cell;
  this->_neighborCount = 0;
  this->_key = key_type(depth);
  _regular = true;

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
    key_type dirBits{0b00};
    auto nit = _neighbors[i++] = faces[0]->cell(nidx);

    if (!nit.isNull())
      if (faces[1] == nullptr)
      {
        this->_neighborCount++;
        dirBits = depth > nit.depth() ? 0b11 : 0b01;
      }
      else
      {
        while (++k < n)
          _neighbors[i++] = faces[k]->cell(nidx);
        this->_neighborCount += n;
        dirBits = 0b10;
      }
    while (++k < n)
      _neighbors[i++] = CellIterator{};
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
    this->_key |= dirBits << (2 * d + 4);
    // no noighbors or one neighbor at the same level
    _regular &= dirBits <= 0b01;
  }
  this->setTargetPoint(cell);
}

} // end namespace cg::rbf

#endif // __CellToCellStencil_h
