#ifndef __CellToCellStencil_h
#define __CellToCellStencil_h

#include "tbgg/StencilBase.h"

namespace cg::tbgg
{ // begin namespace cg::tbgg

/*
 * A cell-to-cell (C2C) stencil targets the center of a given
 * TBGG target cell. Its neighboring points are the centers
 * of the 1-ring neighborhood cells of the target cell. A C2C
 * stencil is employed to compute the Laplacian of a scalar
 * field at the target point.
 */

namespace c2c
{ // begin namespace c2c

template <int D> struct Key;

template <> struct Key<2> { using type = uint32_t; };
template <> struct Key<3> { using type = uint64_t; };

template <int D> using KeyType = typename Key<D>::type;

template <int D>
inline constexpr int cellEdgeCount()
{
  if constexpr (D == 2)
    return 4;
  if constexpr (D == 3)
    return 12;
}

template <int D, typename T> struct DiagonalHandler;

struct DiagonalInfo2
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

}; // DiagonalInfo2


/////////////////////////////////////////////////////////////////////
//
// DiagonalHandler2: 2D C2C diagonal handler class
// ================
template <typename T>
class DiagonalHandler<2, T>
{
public:
  using Tree = TBGG<2, T>;
  using CellIterator = typename Tree::CellIterator;

  template <typename TreeIterator>
  auto operator ()(const Tree& tree,
    int targetDepth,
    const TreeIterator* eit,
    CellIterator* neighbors,
    int& neighborCount)
  {
    KeyType<2> diagKey{};

    for (int d = 0; d < 4; ++d)
    {
      neighbors[d] = CellIterator{};

      auto md = DiagonalInfo2::mateDirection(d);

      if (!eit[d].isNull() && !eit[md].isNull())
        if (auto mit = tree.findNeighbor(eit[d], md); !mit.isNull())
          if (auto tit = tree.findNeighbor(eit[md], d); !tit.isNull())
          {
            auto m = DiagonalInfo2::mateChild(d);

            for (; !mit.isLeaf() && mit.depth() < tit.depth();)
              mit = child(mit, m);
            for (; !tit.isLeaf() && tit.depth() < mit.depth();)
              tit = child(tit, m);
            if (tit == mit)
            {
              for (; !mit.isLeaf();)
                mit = child(mit, m);
              neighbors[d] = mit;
              neighborCount++;

              KeyType<2> diagBits{};

              if (auto dd = int(mit.depth()) - targetDepth; dd == 0)
                diagBits = 0b001;
              else if (dd == +1)
                diagBits = 0b010;
              else if (dd == -1)
                diagBits = 0b011;
              else if (dd == +2)
                diagBits = 0b100;
              else if (dd == -2)
                diagBits = 0b101;
              diagKey |= diagBits << (16 + d * 3);
            }
          }
    }
    return diagKey;
  }

}; // DiagonalHandler2


/////////////////////////////////////////////////////////////////////
//
// DiagonalHandler3: 3D C2C diagonal handler class
// ================
template <typename T>
class DiagonalHandler<3, T>
{
public:
  using Tree = TBGG<3, T>;
  using CellIterator = typename Tree::CellIterator;

  template <typename TreeIterator>
  auto operator ()(const Tree& tree,
    int targetDepth,
    const TreeIterator* eit,
    CellIterator* neighbors,
    int& neighborCount)
  {
    // TODO
    return 0;
  }

}; // DiagonalHandler3

} // end namespace c2c


/////////////////////////////////////////////////////////////////////
//
// CellToCellStencil: cell to cell stencil class
// =================
template <int D, typename T>
class CellToCellStencil: public StencilBase<D, T, c2c::KeyType<D>>
{
public:
  static constexpr int maxNeighborsPerFace()
  {
    return TreeNeighborInfo<D>::S;
  }

  static constexpr int maxFaceNeighbors()
  {
    return (D * 2) * maxNeighborsPerFace();
  }

  static constexpr int maxNeighbors()
  {
    return maxFaceNeighbors() + c2c::cellEdgeCount<D>();
  }

  using key_type = c2c::KeyType<D>;
  using Base = StencilBase<D, T, key_type>;
  using Tree = typename Base::Tree;
  using vec_type = typename Base::vec_type;
  using CellIterator = typename Base::CellIterator;
  using Points = cg::rbf::StencilPoints<D, maxNeighbors() + 1>;
  using Stencil = CellToCellStencil<D, T>;

  CellToCellStencil(Tree& tree):
    Base{tree}
  {
    // do nothing
  }

  void setTarget(const CellIterator& cell, bool diag = true);

  const auto& targetCell() const
  {
    return _targetCell;
  }

  auto& neighbor(int i)
  {
    assert(i >= 0 && i < maxNeighbors());
    return _neighbors[i];
  }

  auto points() const
  {
    assert(!_targetCell.isNull());

    Points points;

    points.add(this->_targetPoint);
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
  using DiagonalHandler = c2c::DiagonalHandler<D, T>;

  CellIterator _targetCell;
  CellIterator _neighbors[maxNeighbors()];
  bool _regular{};

  void setTargetPoint(const CellIterator& cell)
  {
    this->_targetPoint = vec_type{this->_tree.center(cell)};
  }

  friend DiagonalHandler;

}; // CellToCellStencil

template <int D, typename T>
void
CellToCellStencil<D, T>::setTarget(const CellIterator& cell, bool diag)
{
  assert(!cell.isNull());

  auto depth = cell.depth();

  assert(depth <= 0b1111);
  this->_neighborCount = 0;
  this->_key = key_type(depth);
  setTargetPoint(_targetCell = cell);
  _regular = true;

  decltype(this->_tree.findNeighbor(cell, 0)) eit[D * 2];

  for (int d = 0; d < D * 2; ++d)
  {
    auto nit = this->_tree.findNeighbor(cell, d);
    auto i = d * maxNeighborsPerFace();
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

      while (k < maxNeighborsPerFace())
        _neighbors[i++] = child(nit, ncc[k++]);
      this->_neighborCount += maxNeighborsPerFace();
      dirBits = 0b10;
    }
    while (++k < maxNeighborsPerFace())
      _neighbors[++i] = CellIterator{};
    /*
     * 2D _key: |xxxx|d4|d3|d2|d1|bb|ff|uu|dd|rr|ll|DDDD|
     *
     * xxxx: unused bits (4)
     * di: i-th diagonal bits (3)
     * bb: back bits (2)
     * ff: front bits (2)
     * uu: up bits (2)
     * dd: down bits (2)
     * rr: right bits (2)
     * ll: left bits (2)
     * DDDD: depth bits (4)
     *
     * 3D _key: |xxxxxxxxxxxx|d12|...|d1|bb|ff|uu|dd|rr|ll|DDDD|
     * xxxxxxxxxxxx: unused bits (12)
     * di: i-th diagonal bits (3)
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

  auto i = maxFaceNeighbors();

  if (_regular)
    while (i < maxNeighbors())
      _neighbors[i++] = CellIterator{};
  else if (diag)
    this->_key |= DiagonalHandler{}(this->_tree,
      int(depth),
      eit,
      _neighbors + i,
      this->_neighborCount);
}

} // end namespace cg::tbgg

#endif // __CellToCellStencil_h
