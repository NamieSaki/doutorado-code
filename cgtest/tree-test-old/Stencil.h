#ifndef __Stencil_h
#define __Stencil_h

#include "TBGG.h"

namespace cg
{ // begin namespace cg

namespace rbf
{ // begin namespace rbf

template <int D>
inline constexpr auto
maxStencilNeighbors()
{
  return (D * 2) * TreeNeighborInfo<D>::S;
}

template <int D, typename Tree>
class Stencil
{
public:
  using CellIterator = typename Tree::leaf_iterator;

  /// Constructs a stencil for the given *balanced* tree.
  Stencil(Tree& tree):
    _tree{tree}
  {
    // do nothing
  }

  /// Sets the (Laplacian) stencil for the cell iterator.
  void setTarget(const CellIterator& lit)
  {
    assert(!lit.isNull());

    auto depth = lit.depth();

    assert(depth <= 0b1111);
    _target = lit;
    _key = depth;
    _neighborCount = 0;
    for (int d = 0; d < D * 2; ++d)
    {
      auto nit = _tree.findNeighbor(lit, d);
      auto i = d * TreeNeighborInfo<D>::S;
      auto k = 0;
      /*
       * dirBits of lit for the direction d:
       * 000: no neighbors
       * 001: one neighbor at the same level
       * 101: one neighbor one level up
       * 011: two (2D) or four (3D) neighbors (one level down)
       */
      unsigned dirBits{0b000};

      if (nit.isNull())
        _neighbors[i] = CellIterator{};
      else if (nit.isLeaf())
      {
        _neighbors[i] = nit;
        _neighborCount++;
        dirBits = depth > nit.depth() ? 0b101 : 0b001;
      }
      else
      {
        auto ncc = TreeNeighborInfo<D>::neighborChildCode(d);

        while (k < TreeNeighborInfo<D>::S)
          _neighbors[i++] = child(nit, ncc[k++]);
        _neighborCount += TreeNeighborInfo<D>::S;
        dirBits = 0b011;
      }
      while (++k < TreeNeighborInfo<D>::S)
        _neighbors[++i] = CellIterator{};
      /*
       * _key: |xxxxxxxxxx|bbb|fff|uuu|ddd|rrr|lll|DDDD|
       *
       * xxxxxxxxxx: unused bits (10)
       * bbb: back bits (3)
       * fff: front bits (3)
       * uuu: up bits (3)
       * ddd: down bits (3)
       * rrr: right bits (3)
       * lll: left bits (3)
       * DDDD: depth bits (4)
       *
       */
      _key |= dirBits << (3 * d + 4);
    }
  }

  void setTargetByFaces(const CellIterator& lit)
  {
    assert(!lit.isNull());

    auto depth = lit.depth();

    assert(depth <= 0b1111);
    _target = lit;
    _key = depth;
    _neighborCount = 0;
    for (int d = 0; d < D * 2; ++d)
    {
      auto faces = lit.data().faces(d);

      assert(faces[0] != nullptr);

      auto nidx = tbgg::faceCellNeighborIndex(d);
      auto i = d * TreeNeighborInfo<D>::S;
      auto k = 0;
      /*
       * dirBits of lit for the direction d:
       * 000: no neighbors
       * 001: one neighbor at the same level
       * 101: one neighbor one level up
       * 011: two (2D) or four (3D) neighbors (one level down)
       */
      unsigned dirBits{0b000};
      auto nit = _neighbors[i++] = faces[0]->cell(nidx);

      if (!nit.isNull())
        if (faces[1] == nullptr)
        {
          _neighborCount++;
          dirBits = depth > nit.depth() ? 0b101 : 0b001;
        }
        else
        {
          while (++k < TreeNeighborInfo<D>::S)
            _neighbors[i++] = faces[k]->cell(nidx);
          _neighborCount += TreeNeighborInfo<D>::S;
          dirBits = 0b011;
        }
      while (++k < TreeNeighborInfo<D>::S)
        _neighbors[i++] = CellIterator{};
      /*
       * _key: |xxxxxxxxxx|bbb|fff|uuu|ddd|rrr|lll|DDDD|
       *
       * xxxxxxxxxx: unused bits (10)
       * bbb: back bits (3)
       * fff: front bits (3)
       * uuu: up bits (3)
       * ddd: down bits (3)
       * rrr: right bits (3)
       * lll: left bits (3)
       * DDDD: depth bits (4)
       *
       */
      _key |= dirBits << (3 * d + 4);
    }
  }

  const auto& tree() const
  {
    return _tree;
  }

  auto size() const
  {
    return _neighborCount;
  }

  auto& target()
  {
    return _target;
  }

  auto& neighbor(int d, int k)
  {
    return _neighbors[d * TreeNeighborInfo<D>::S + k];
  }

  auto& neighbor(int i)
  {
    return _neighbors[i];
  }

  auto key() const
  {
    return _key;
  }

private:
  Tree& _tree;
  CellIterator _target;
  CellIterator _neighbors[maxStencilNeighbors<D>()];
  int _neighborCount{};
  uint32_t _key{};

}; // Stencil

template <int D, typename real, template <int, typename> typename DOp>
struct StencilInfo
{
  size_t count;
  real weights[maxStencilNeighbors<D>() + DOp<D, real>::includeTarget()];

}; // StencilInfo

} // end namespace rbf

} // end namespace cg

#endif // __Stencil_h
