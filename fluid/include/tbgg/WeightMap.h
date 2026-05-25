#ifndef __WeightMap_h
#define __WeightMap_h

#include "core/BlockAllocable.h"
#include "rbf/RBF.h"
#include "rbf/StencilPoints.h"
#include "tbgg/CellToCellStencil.h"
#include "tbgg/CellToFaceStencil.h"
#include <functional>
#include <mutex>
#include <unordered_map>

namespace cg::tbgg
{ // begin namespace cg::tbgg

template <typename Stencil>
struct Weights: public BlockAllocable<Weights<Stencil>, 64>
{
  static constexpr int maxSize = Stencil::Points::capacity();

  double data[maxSize];
  int size;
  int hits{0};

}; // Weights


/////////////////////////////////////////////////////////////////////
//
// WeightMapBase: weight map base class
// =============
template <typename Stencil>
class WeightMapBase
{
public:
  using Weights = tbgg::Weights<Stencil>;
  using WeightFunc = std::function<int(Stencil&, double*)>;

  /// Returns the size of this object.
  auto size() const
  {
    return (int)_map.size();
  }

  // Returns the number of hits of this object.
  auto hitCount() const
  {
    return _hitCount;
  }

  /**
   * Computes the weights for a stencil using the weight
   * function of this object.
   * @param stencil a reference to the stencil.
   * @param weights a reference to the weights of the
   *        stencil (output).
   * @return the number of weights of the stencil.
   */
  auto computeWeights(Stencil& stencil, Weights& weights)
  {
    return weights.size = _weightFunc(stencil, weights.data);
  }

  /**
   * Searches by the weights of a stencil. If the weights
   * are not on the map, computes new weights using the
   * weight function of this object and inserts them into
   * the map.
   * @param stencil a reference to the stencil.
   * @param weights a reference to a pointer to the weigths
   *        of the stencil (output). This pointer is not
   *        returned by the method as it must be set while
   *        the mutex of this object is locked.
   */
  void weights(Stencil& stencil, Weights*& weights)
  {
    std::lock_guard<std::mutex> lock(_mutex);
    auto [it, success] = _map.insert({stencil.key(), {}});

    if (!success)
      ++it->second.weights->hits, ++_hitCount;
    else
    {
      auto newWeights = new Weights;

      computeWeights(stencil, *newWeights);
      assert(newWeights->size <= Weights::maxSize);
      it->second.weights = newWeights;
    }
    weights = it->second.weights;
  }

  void clear()
  {
    _map.clear();
    _hitCount = 0;
  }

  /// Removes last recently used weights.
  void removeLRU(int hits)
  {
    for (auto it = _map.begin(); it != _map.end();)
      if (auto h = it->second.weights->hits; h <= hits)
      {
        _hitCount -= h;
        it = _map.erase(it);
      }
      else
        ++it;
  }

protected:
  WeightMapBase(WeightFunc weightFunc):
    _weightFunc{weightFunc}
  {
    // do nothing
  }

private:
  struct WeightPtr
  {
    Weights* weights{};

    ~WeightPtr()
    {
      delete weights;
    }

  }; // WeightPtr

  using key_type = typename Stencil::key_type;
  using Map = std::unordered_map<key_type, WeightPtr>;

  Map _map;
  std::mutex _mutex;
  WeightFunc _weightFunc;
  int _hitCount{};

}; // WeightMapBase


/////////////////////////////////////////////////////////////////////
//
// LaplacianWeightMap: Laplacian weight map class
// ==================
template <int D, typename T>
class LaplacianWeightMap: public WeightMapBase<CellToCellStencil<D, T>>
{
public:
  using Stencil = CellToCellStencil<D, T>;
  using Base = WeightMapBase<Stencil>;
  using Weights = typename Base::Weights;

  LaplacianWeightMap():
    Base{[](auto& stencil, auto w)
      {
        return rbf::computeWeights(stencil,
          rbf::PHS5<D, double>{},
          rbf::Laplacian<D, double>{},
          rbf::PolyBasis<D, double, 2>{},
          w);
      }}
  {
    // do nothing
  }

}; // LaplacianWeightMap


/////////////////////////////////////////////////////////////////////
//
// PDWeightMap: parcial derivative weight map class
// ===========
template <int D, typename T>
class PDWeightMap: public WeightMapBase<CellToFaceStencil<D, T>>
{
public:
  using Stencil = CellToFaceStencil<D, T>;
  using Base = WeightMapBase<Stencil>;
  using Weights = typename Base::Weights;

  PDWeightMap():
    Base{[](auto& stencil, auto w)
      {
        return rbf::computeWeights(stencil,
          rbf::PHS3<D, double>{},
          rbf::Derivative<D, double>{stencil.targetFace()->axis()},
          rbf::PolyBasis<D, double, 1>{},
          w);
      }}
  {
    // do nothing
  }
}; // PDWeightMap

} // end namespace cg::tbgg

#endif // __WeightMap
