#ifndef __TBGG_h
#define __TBGG_h

#include "core/ObjectList.h"
#include "geometry/PointOctree.h"
#include "geometry/PointQuadtree.h"
#include <array>

namespace cg::tbgg
{ // begin namespace cg::tbgg

template <int D, typename Traits> class TBGG;
template <int D, typename Traits> class Face;
template <int D, typename Traits> class CellData;

template <typename T, unsigned blockSize>
using Element = ObjectListNode<T, BlockAllocator<T, blockSize>>;


/////////////////////////////////////////////////////////////////////
//
// Face: TBGG face class
// ====
template <int D, typename Traits>
class Face: public Element<Face<D, Traits>, 128>,
  public ContentHolder<typename Traits::FT>
{
public:
  const auto& cell(int d) const
  {
    assert(d == 0 || d == 1);
    return _cells[d];
  }

  auto axis() const
  {
    return _axis;
  }

private:
  using Tree = TBGG<D, Traits>;
  using CellIterator = typename Tree::leaf_iterator;

  CellIterator _cells[2];
  int _axis;

  Face(int axis):
    _axis{axis}
  {
    // do nothing
  }

  friend Tree;

}; // Face


/////////////////////////////////////////////////////////////////////
//
// FaceUse: TBGG face use class
// =======
template <int D, typename Traits>
class FaceUse: public BlockAllocable<FaceUse<D, Traits>, 256>
{
private:
  Face<D, Traits>* _face;
  FaceUse<D, Traits>* _next;

  friend TBGG<D, Traits>;
  friend CellData<D, Traits>;

}; // FaceUse

template <int D, typename Traits>
using FaceArray = std::array<Face<D, Traits>*, TreeNeighborInfo<D>::S>;


/////////////////////////////////////////////////////////////////////
//
// CellData: TBGG cell data class
// ========
template <int D, class Traits>
class CellData: public IndexList<typename Traits::point_id>,
  public ContentHolder<typename Traits::CT>
{
public:
  CellData()
  {
    for (auto d = 0; d < D * 2; ++d)
      _faceUses[d] = nullptr;
  }

  ~CellData()
  {
    for (auto d = 0; d < D * 2; ++d)
      for (auto fu = _faceUses[d]; fu != nullptr;)
      {
        auto temp = fu;

        fu = fu->_next;
        delete temp;
      }
  }

  auto faces(int d) const
  {
    assert(d >= 0 && d < D * 2);

    FaceArray<D, Traits> fa;
    auto k = 0;

    for (auto fu = _faceUses[d]; fu != nullptr; fu = fu->_next)
      fa[k++] = fu->_face;
    while (k < TreeNeighborInfo<D>::S)
      fa[k++] = nullptr;
    return fa;
  }

  auto face0(int d) const
  {
    assert(d >= 0 && d < D * 2);
    return _faceUses[d] != nullptr ? _faceUses[d]->_face : nullptr;
  }

private:
  FaceUse<D, Traits>* _faceUses[D * 2];

  auto makeFaceUse(int d, Face<D, Traits>* face)
  {
    assert(d >= 0 && d < D * 2);

    auto fu = new FaceUse<D, Traits>;

    fu->_face = face;
    fu->_next = _faceUses[d];
    return _faceUses[d] = fu;
  }

  friend TBGG<D, Traits>;

}; // CellData

inline constexpr auto
faceCellNeighborIndex(int d)
{
  return d & 1;
}

inline constexpr auto
faceCellIndex(int d)
{
  return faceCellNeighborIndex(d) ^ 1;
}

inline constexpr auto
axis(int d)
{
  return d >> 1;
}

namespace internal
{ // begin namespace internal

template <int D, typename Traits>
using Tree = PointTree<D,
  typename Traits::real,
  typename Traits::Points,
  CellData<D, Traits>>;

} // end namespace internal


/////////////////////////////////////////////////////////////////////
//
// TBGG: TBGG class
// ====
template <int D, typename Traits>
class TBGG: public internal::Tree<D, Traits>
{
public:
  using type = TBGG<D, Traits>;
  using Base = internal::Tree<D, Traits>;
  using vec_type = typename Base::vec_type;
  using real = typename vec_type::value_type;
  using leaf_iterator = typename Base::leaf_iterator;
  using SplitTest = typename Base::SplitTest;
  using Points = typename Traits::Points;

  class SplitUniform
  {
  public:
    const uint32_t maxDepth;

    SplitUniform(uint32_t maxDepth):
      maxDepth{maxDepth}
    {
      // do nothing
    }

    auto operator ()(const Points&, CellData<D, Traits>&, uint32_t depth) const
    {
      return depth < maxDepth;
    }

  }; // SplitUniform


  TBGG(Points& points,
    uint32_t splitThreshold,
    uint32_t maxDepth):
    Base{points, splitThreshold, maxDepth}
  {
    buildTreeFaces();
  }

  TBGG(Points& points, SplitTest splitTest, uint32_t maxDepth):
    Base{points, splitTest, maxDepth}
  {
    buildTreeFaces();
  }

  TBGG(Points& points, SplitUniform splitTest):
    Base{points, splitTest, splitTest.maxDepth, true},
    _fullTree{true}
  {
    buildTreeFaces();
  }

  void clear()
  {
    _faces.clear();
    Base::clear();
  }

  void rebuild()
  {
    _faces.clear();
    Base::rebuild(_fullTree);
    buildTreeFaces();
  }

  const auto& faces() const
  {
    return _faces;
  }

  auto faceCenter(const leaf_iterator& lit, int d) const
  {
    auto p = vec_type{real(0.5)};

    p[axis(d)] = real(d & 1);
    return this->point(lit, p);
  }

private:
  using CellIterator = typename type::leaf_iterator;

  ObjectList<Face<D, Traits>> _faces;
  bool _fullTree{};

  auto makeFace(int d)
  {
    return _faces.insert(new Face<D, Traits>{axis(d)});
  }

  void buildTreeFaces();
  void buildFaces(CellIterator&, int);

}; // TBGG

template <int D, typename Traits>
inline void
TBGG<D, Traits>::buildFaces(CellIterator& cit, int d)
{
  // Find a neighbor of the given cell in the direction d
  auto nit = this->findNeighbor(cit, d);

  // If there is not any neighbor, then the face in the direction d
  // is a boundary face. In this case, create the boundary face and
  // its only face use (for the given cell)
  if (nit.isNull())
  {
    auto face = makeFace(d);
    auto cidx = faceCellIndex(d);

    face->_cells[cidx] = cit;
    cit.data().makeFaceUse(d, face);
    return;
  }
  // If the neighbor is a leaf, then there are two cases:
  // 1. if the depth of the given cell is greater than the depth of
  //    its neighbhor, then no faces are created (see the last case
  //    below). Otherwise,
  // 2. if there is no face between the cell and its neighbor, then
  //    one is created, as well as its two face uses (for the given
  //    cell and its neighbor)
  if (nit.isLeaf())
  {
    if (cit.depth() > nit.depth() || cit.data()._faceUses[d] != nullptr)
      return;

    auto cidx = faceCellIndex(d);
    auto nidx = faceCellNeighborIndex(d);
    auto m = nidx == 0 ? d + 1 : d - 1;
    CellIterator tit{nit};
    auto face = makeFace(d);

    face->_cells[cidx] = cit;
    face->_cells[nidx] = tit;
    cit.data().makeFaceUse(d, face);
    tit.data().makeFaceUse(m, face);
  }
  // Otherwise, create two (2D) or four (3D) faces in the direction
  // d, as well as the respective face uses (for the given cell and
  // its neighbors)
  else
  {
    auto cidx = faceCellIndex(d);
    auto nidx = faceCellNeighborIndex(d);
    auto m = nidx == 0 ? d + 1 : d - 1;
    auto c = TreeNeighborInfo<D>::neighborChildCode(d);

    for (auto k = TreeNeighborInfo<D>::S; k > 0;)
    {
      CellIterator tit{child(nit, c[--k])};
      auto face = makeFace(d);

      face->_cells[cidx] = cit;
      face->_cells[nidx] = tit;
      cit.data().makeFaceUse(d, face);
      tit.data().makeFaceUse(m, face);
    }
  }
}

template <int D, typename Traits>
void
TBGG<D, Traits>::buildTreeFaces()
{
  this->balanceTree();
  for (auto cit = this->leafBegin(); !cit.isNull(); ++cit)
    for (auto d = 0; d < D * 2; ++d)
      buildFaces(cit, d);
}

} // end namespace cg::tbgg

#endif // __TBGG_h
