#ifndef __TBGG_h
#define __TBGG_h

#define _COLORED_TREE

#include "core/List.h"
#include "core/ObjectList.h"
#include "geometry/PointOctree.h"
#include "geometry/PointQuadtree.h"
#include "tbgg/ControlGrid.h"
#include <array>

#define CG_ENABLE_IF_NOT_VOID(T) \
template <typename T, std::enable_if_t<!std::is_void_v<T>>* = nullptr>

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
  public ContentHolder<typename Traits::FaceContent>
{
public:
  const auto& cell(int d) const
  {
    assert(d == 0 || d == 1);
    return _cells[d];
  }

  auto isBoundary() const
  {
    return _cells[0].isNull() || _cells[1].isNull();
  }

  auto axis() const
  {
    return _axis;
  }

private:
  using Tree = TBGG<D, Traits>;
  using CellIterator = typename Tree::CellIterator;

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
template <int D, typename Traits>
class CellData: public IndexList<typename Traits::PointId>,
  public ContentHolder<typename Traits::CellContent>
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

template <int D, typename Traits>
using TBGGBase = PointTree<D,
  typename Traits::vec_type::value_type,
  typename Traits::Points,
  CellData<D, Traits>>;


/////////////////////////////////////////////////////////////////////
//
// TBGG: TBGG class
// ====
template <int D, typename Traits>
class TBGG: public TBGGBase<D, Traits>
{
public:
  using Base = TBGGBase<D, Traits>;
  using CellIterator = typename Base::leaf_iterator;
  using vec_type = typename Base::vec_type;
  using real = typename vec_type::value_type;
  using bounds_type = typename Base::bounds_type;
  using SplitTest = typename Base::SplitTest;
  using Points = typename Traits::Points;
  using tree_type = TBGG<D, Traits>;
  using face_type = Face<D, Traits>;
  using Grid = ControlGrid<D, real>;

  static Reference<tree_type> New(const bounds_type& bounds,
    Points& points,
    SplitTest splitTest,
    uint32_t maxDepth)
  {
    return new tree_type{bounds, points, splitTest, maxDepth};
  }

  static Reference<tree_type> New(const bounds_type& bounds,
    Points& points,
    uint32_t minDepth,
    uint32_t maxDepth,
    uint32_t maxPointsPerCell)
  {
    assert(minDepth <= maxDepth);
    return new tree_type{bounds,
      points,
      [=](const auto&, auto& pids, auto depth)
        {
          auto n = pids.size();
          return n == 0 ? false : depth < minDepth || n > maxPointsPerCell;
        //return n == 0 ? false : depth < maxDepth;
        },
      maxDepth,
      minDepth == maxDepth};
  }

  enum class CellColor: int
  {
    EMPTY = 0,
    NON_EMPTY = 1,
    INTERFACE_EMPTY = 2,
    INTERFACE_NON_EMPTY = 3,
    BORDER_NON_EMPTY = 4
  };

  static bool emptyCell(const CellIterator& cit)
  {
    return cit.data().empty();
  }

  void clear(bool force = false)
  {
    _interfaceCells.clear();
    force || !_uniform ? Base::clear(), _faces.clear() : emptyLeafs();
  }

  void rebuild()
  {
    _faces.clear();
    Base::rebuild(true);
    refineAndBuildFaces();
  }

  void rebuild(const Grid& grid);

  auto& faces()
  {
    return _faces;
  }

  const auto& faces() const
  {
    return _faces;
  }

  auto faceCenter(const CellIterator& lit, int d) const
  {
    auto p = vec_type{real(0.5)};

    p[axis(d)] = real(d & 1);
    return this->point(lit, p);
  }

  auto faceCenter(const face_type& face) const
  {
    const auto& c1 = face.cell(1);
    const auto& c0 = face.cell(0);
    auto d1 = c1.isNull() ? 0 : c1.depth();
    auto d0 = c0.isNull() ? 0 : c0.depth();
    const auto d = face.axis() << 1;

    return d0 > d1 ? faceCenter(c0, d | 1) : faceCenter(c1, d);
  }

private:
  using LeafNode = typename Base::LeafNode;
  using CellList = List<CellIterator, 128>;

  ObjectList<Face<D, Traits>> _faces;
  CellList _interfaceCells;
  bool _uniform{};

  TBGG(const bounds_type& bounds,
    Points& points,
    SplitTest splitTest,
    uint32_t maxDepth,
    bool uniform = false):
    Base{bounds, points, splitTest, maxDepth, true},
    _uniform{uniform}
  {
    refineAndBuildFaces();
  }

  auto makeFace(int d)
  {
    return _faces.insert(new Face<D, Traits>{axis(d)});
  }

  void refineInterfaceCells();
  void buildTreeFaces();
  void buildFaces(CellIterator&, int);
  void emptyLeafs();

  void refineAndBuildFaces()
  {
    this->balanceTree();
    buildTreeFaces();
    /*
    for (;;)
    {
      this->balanceTree();

      auto leafCount = this->leafCount();

      refineInterfaceCells();
      if (leafCount == this->leafCount())
        break;
    }
    buildTreeFaces();
    */
  }

  void refine(const CellIterator& cell, CellList& cellsToTest)
  {
    assert(!emptyCell(cell));

    const auto& key = cell.key();
    auto leaf = Base::leafNode(cell);
    auto branch = this->createBranchInPlaceOf(leaf);
    {
      uint64_t mask{this->_depthMask >> branch->depth()};
      const auto& points = this->points();

      for (auto index : leaf->data())
        this->movePoint(points[index], index, mask, branch);
    }
    this->deleteLeaf(leaf);

    constexpr auto N = (int)ipow2<D>();

    for (int i = 0; i < N; i++)
    {
      auto child = (LeafNode*)branch->child(i);

      if (child == nullptr)
        child = this->createLeafChild(branch, i);
      cellsToTest.add(Base::leafIterator(child, key.childKey(i)));
    }
  }

  template <typename TreeIterator>
  auto anyEmptyNeighbor(const TreeIterator& nit, int d)
  {
    if (nit.isLeaf())
      return emptyCell(CellIterator{nit});
    /*
    constexpr auto n = TreeNeighborInfo<D>::S;
    auto ncc = TreeNeighborInfo<D>::neighborChildCode(d);

    for (int k = 0; k < n; ++k)
      if (anyEmptyNeighbor<TreeIterator>(child(nit, ncc[k]), d))
        return true;
    */
    return false;
  };

  auto addGhostPoint(const vec_type& point)
  {
    CellIterator cell{};

    if (this->bounds().contains(point))
    {
      auto& points = this->points();

      if (auto id = points.add(point, {}); id != -1) // TODO
      {
        auto k = this->key(point);
        auto leaf = this->makeLeaf(k);

        if (leaf->depth() < this->maxDepth())
        {
          leaf->data().add(id);
          this->split(leaf, false);

          auto node = this->findLeaf(k);

          assert(node != nullptr && node->isLeaf());
          leaf = (LeafNode*)node;
          leaf->data().removeFront();
        }
        points.remove(id);
        cell = Base::leafIterator(leaf, k);
      }
    }
    return cell;
  }

}; // TBGG

template <int D, typename Traits>
void
TBGG<D, Traits>::refineInterfaceCells()
{
  // An interface cell is a non-empty leaf at the boundary of the
  // tree or with at least an empty neighbor cell. The refinement
  // subdivides interface cells to the maximum depth of the tree.
  // Empty leafs adjacent to at least one non-empty leaf are also
  // fully refined
  _interfaceCells.clear();

  auto shouldRefineNonEmpty = [this](CellIterator& cell)
  {
    auto nonEmpty = !emptyCell(cell);

    cell.setColor(nonEmpty);
    if (nonEmpty)
      for (auto d = 0; d < D * 2; ++d)
      {
        auto nit = this->findNeighbor(cell, d);
        auto border = nit.isNull();

        if (border || anyEmptyNeighbor(nit, d))
        {
          if (cell.depth() < this->maxDepth())
            return true;
          cell.setColor(border ? CellColor::BORDER_NON_EMPTY :
            CellColor::INTERFACE_NON_EMPTY);
          _interfaceCells.add(cell);
          break;
        }
      }
    return false;
  };

  CellList cellsToRefine;
  
  for (auto cit = this->leafBegin(); !cit.isNull(); ++cit)
    if (shouldRefineNonEmpty(cit))
      cellsToRefine.add(cit);
  for (CellList cellsToTest;; cellsToTest.clear())
  {
    while (!cellsToRefine.empty())
    {
      auto cit = cellsToRefine.begin();

      refine(*cit, cellsToTest);
      cellsToRefine.remove(cit);
    }
    if (cellsToTest.empty())
      break;
    for (auto& cit : cellsToTest)
      if (shouldRefineNonEmpty(cit))
        cellsToRefine.add(cit);
  }

  auto refineEmptyNeighbors = [this](const CellIterator& cell)
  {
    for (auto d = 0; d < D * 2;)
    {
      auto nit = this->findNeighbor(cell, d);

      if (!nit.isNull() && nit.isLeaf() && emptyCell(CellIterator{nit}))
        if (this->splitEmptyLeaf(Base::leafNode(nit)) == nullptr)
          nit.setColor(CellColor::INTERFACE_EMPTY);
        else
          continue;
      ++d;
    }
  };
  for (const auto& cit : _interfaceCells)
    refineEmptyNeighbors(cit);
}

template <int D, typename Traits>
inline void
TBGG<D, Traits>::buildFaces(CellIterator& cit, int d)
{
  // Find a neighbor of the given leaf cell in the direction d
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
  for (auto cit = this->leafBegin(); !cit.isNull(); ++cit)
    for (auto d = 0; d < D * 2; ++d)
      buildFaces(cit, d);
}

template <int D, typename Traits>
void
TBGG<D, Traits>::emptyLeafs()
{
  for (auto cit = this->leafBegin(); !cit.isNull(); ++cit)
    cit.clear();
}

template <int D, typename Traits>
void
TBGG<D, Traits>::rebuild(const Grid& grid)
{
  _faces.clear();

  auto st = this->_splitTest;

  this->_splitTest = [&](const auto&, auto& pids, auto depth)
  {
    return pids.size() > 0 && depth < this->maxDepth();
  };
  Base::clear();
  grid.handleInterface([&](const auto& cidx, auto ct)
    {
      auto cell = addGhostPoint(grid.bounds(cidx).center());

      assert(!cell.isNull());
      cell.setColor(ct == CellType::EMPTY ? CellColor::INTERFACE_EMPTY :
        ct == CellType::FLUID ? CellColor::INTERFACE_NON_EMPTY :
        CellColor::BORDER_NON_EMPTY);
    });
  this->_splitTest = st;
  Base::rebuild(false, true);
  this->balanceTree();
  buildTreeFaces();
}

} // end namespace cg::tbgg

#endif // __TBGG_h
