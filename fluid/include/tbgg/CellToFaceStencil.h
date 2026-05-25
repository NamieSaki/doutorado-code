#ifndef __CellToFaceStencil_h
#define __CellToFaceStencil_h

#include "tbgg/StencilBase.h"

namespace cg::tbgg
{ // begin namespace cg::tbgg

/*
 * A cell-to-face (C2F) stencil targets the center of a given
 * TBGG target face. Its neighboring points are the centers
 * of the cells adjacent to the target face and their neighbor
 * cells. A C2F stencil is employed to compute (a component of)
 * the gradiet of a scalar field at the target point.
 */

namespace c2f
{ // begin namespace c2f

template <int D> struct Key;

template <> struct Key<2> { using type = uint32_t; };
template <> struct Key<3> { using type = uint64_t; };

template <int D> using KeyType = typename Key<D>::type;

} // end namespace c2f


/////////////////////////////////////////////////////////////////////
//
// CellToFaceStencilBase: cell to face stencil base class
// =====================
template <int D, typename T>
class CellToFaceStencilBase: public StencilBase<D, T, c2f::KeyType<D>>
{
public:
  static constexpr int maxNeighborCellsPerFace()
  {
    return TreeNeighborInfo<D>::S;
  }

  static constexpr int maxFacesPerCell()
  {
    return (D * 2) - 1;
  }

  static constexpr int maxNeighborCellsPerCell()
  {
    return maxFacesPerCell() * maxNeighborCellsPerFace() + 1;
  }

  static constexpr int maxNeighborCells()
  {
    return maxNeighborCellsPerCell() * 2;
  }

  using Base = StencilBase<D, T, c2f::KeyType<D>>;
  using Tree = typename Base::Tree;
  using key_type = typename Base::key_type;
  using vec_type = typename Base::vec_type;
  using CellIterator = typename Base::CellIterator;
  using Face = tbgg::Face<D, T>;

  CellToFaceStencilBase(Tree& tree):
    Base{tree}
  {
    // do nothing
  }

  void setTarget(const Face& face);

  auto targetFace() const
  {
    return _targetFace;
  }

  auto& neighborCell(int i)
  {
    assert(i >= 0 && i < maxNeighborCells());
    return _neighbors[i];
  }

protected:
  const Face* _targetFace{};
  CellIterator _neighbors[maxNeighborCells()];

  void setTargetPoint(const CellIterator& lit, int d)
  {
    this->_targetPoint = vec_type{this->_tree.faceCenter(lit, d)};
  }

  static constexpr auto bitsPerCell()
  {
    return 3 * (D * 2) + 4;
  }

  static key_type cellKey(const CellIterator&, // cell
    const CellIterator&, // mate cell
    int, // target direction
    CellIterator*, // neighbor array
    int&); // neighbor count

}; // CellToFaceStencilBase

namespace c2f
{ // begin namespace c2f

template <int D> int rotate(int axes, int d);

template <>
inline int
rotate<2>(int axes, int d)
{
  static int rt[2][4]
  {
    {0, 1, 2, 3},
    {2, 3, 1, 0}
  };

  return rt[axes][d];
}

template <>
inline int
rotate<3>(int axes, int d)
{
  static int rt[3][6]
  {
    {0, 1, 2, 3, 4, 5},
    {2, 3, 1, 0, 4, 5},
    {4, 5, 2, 3, 1, 0}
  };

  return rt[axes][d];
}

} // end namespace c2f

template <int D, typename T>
typename CellToFaceStencilBase<D, T>::key_type
CellToFaceStencilBase<D, T>::cellKey(const CellIterator& cell,
  const CellIterator& mate,
  int targetDirection,
  CellIterator* neighbors,
  int& neighborCount)
{
  if (cell.isNull())
  {
    for (int i = 0; i < maxNeighborCellsPerCell(); ++i)
      neighbors[i] = CellIterator{};
    return 0;
  }

  auto depth = cell.depth();

  assert(depth <= 0b1111);
  neighbors[0] = cell;
  neighborCount++;

  constexpr auto n = maxNeighborCellsPerFace();
  const auto targetAxis = tbgg::axis(targetDirection);
  auto key = key_type(depth);

  for (int i = 1, d = 0; d < D * 2; ++d)
  {
    auto rd = c2f::rotate<D>(targetAxis, d);
    auto faces = cell.data().faces(rd);

    assert(faces[0] != nullptr);

    const auto nidx = tbgg::faceCellNeighborIndex(rd);
    auto nit = faces[0]->cell(nidx);
    /*
     * dirBits of the cell for the direction rd:
     * 000: no neighbors
     * 001: one neighbor at the same level
     * x11: one neighbor one level up (bit x == 1: shared neighbor)
     * 010: two (2D) or four (3D) neighbors (one level down)
     */
    key_type dirBits{0b000};

    if (rd != targetDirection)
    {
      auto k = 0;

      neighbors[i++] = nit;
      if (!nit.isNull())
        if (faces[1] == nullptr)
        {
          neighborCount++;
          if (depth == nit.depth())
            dirBits = 0b001;
          else
          {
            dirBits = 0b011; // bit x == 0
            // If nit is also a neighbor of mate, ignore it
            if (!mate.isNull())
            {
              auto fm0 = mate.data().face0(rd);

              assert(fm0 != nullptr);
              if (fm0->cell(nidx) == nit)
              {
                dirBits = 0b111; // bit x == 1
                // Asserts the neighbor is ignored only once
                if (!(targetDirection & 1))
                  --k, --i, --neighborCount;
              }
            }
          }
        }
        else
        {
          while (++k < n)
            neighbors[i++] = faces[k]->cell(nidx);
          neighborCount += n;
          dirBits = 0b010;
        }
      while (++k < n)
        neighbors[i++] = CellIterator{};
    }
    else if (!nit.isNull())
    {
      // assert(nit == mate);
      dirBits = faces[1] == nullptr ?
        depth == nit.depth() ? 0b001 : 0b011 : 0b010;
    }
    /*
     * key: |bbb|fff|uuu|ddd|rrr|lll|DDDD|
     *
     * bbb: back bits (3)
     * fff: front bits (3)
     * uuu: up bits (3)
     * ddd: down bits (3)
     * rrr: right bits (3)
     * lll: left bits (3)
     * DDDD: depth bits (4)
     */
    key |= dirBits << (3 * d + 4);
  }
  return key;
}

template <int D, typename T>
void
CellToFaceStencilBase<D, T>::setTarget(const Face& face)
{
  constexpr auto m = maxNeighborCellsPerCell();
  const auto& c1 = face.cell(1);
  const auto& c0 = face.cell(0);
  const auto td1 = face.axis() << 1;
  const auto td0 = td1 | 1;
  auto nc = 0;
  auto k1 = cellKey(c1, c0, td1, _neighbors + m, nc);
  auto k0 = cellKey(c0, c1, td0, _neighbors + 0, nc);

  _targetFace = &face;
  this->_neighborCount = nc;
  this->_key = (k0 << bitsPerCell()) | k1;

  auto d1 = k1 != 0 ? c1.depth() : 0;
  auto d0 = k0 != 0 ? c0.depth() : 0;

  if (d0 > d1)
    setTargetPoint(c0, td0);
  else
    setTargetPoint(c1, td1);
}


/////////////////////////////////////////////////////////////////////
//
// CellToFaceStencil: cell to face stencil class
// =================
template <int D, typename T>
class CellToFaceStencil: public CellToFaceStencilBase<D, T>
{
public:
  using Base = CellToFaceStencilBase<D, T>;
  using Tree = typename Base::Tree;
  using key_type = typename Base::key_type;
  using vec_type = typename Base::vec_type;
  using CellIterator = typename Base::CellIterator;
  using Points = cg::rbf::StencilPoints<D, Base::maxNeighborCells()>;
  using Stencil = CellToFaceStencil<D, T>;

  using Base::CellToFaceStencilBase;

  auto points() const
  {
    assert(this->_targetFace != nullptr);

    Points points;

    for (auto i = 0; i < Base::maxNeighborCells(); ++i)
      if (auto& neighbor = this->_neighbors[i]; !neighbor.isNull())
        points.add(this->_tree.center(neighbor));
    return points;
  }

}; // CellToFaceStencil

} // end namespace cg::tbgg

#endif // __CellToFaceStencil_h
