#ifndef __BroadPhase_h
#define __BroadPhase_h

#include "DynamicTree.h"
#include <algorithm>
#include <vector>

namespace cg
{ // begin namespace cg

struct IndexPair
{
  int index1;
  int index2;

  bool operator <(const IndexPair& other) const
  {
    return index1 < other.index1 ? true :
      index1 == other.index1 ? index2 < other.index2 :
      false;
  }

};

template <int D, typename real>
class BroadPhase
{
public:
  using bounds_type = Bounds<real, D>;

  int addProxy(const bounds_type& bounds, void* data)
  {
    return _tree.add(bounds, data);
  }

  void removeProxy(int index)
  {
    _tree.remove(index);
  }

  auto proxyCount() const
  {
    return _tree.nodeCount();
  }

  auto proxyIterator(int index) const
  {
    return _tree.get(index);
  }

  auto bounds() const
  {
    return _tree.bounds();
  }

  template <typename T>
  void execute(T* handler);

private:
  using Tree = DynamicTree<D, real>;

  Tree _tree;
  std::vector<IndexPair> _pairs;
  int _queryIndex;

  bool queryCallback(int);

  void addPair(int index1, int index2)
  {
    if (index1 > index2)
      std::swap(index1, index2);
    _pairs.push_back({index1, index2});
  }

  friend Tree;

}; // BroadPhase

template <int D, typename real>
template <typename T>
void
BroadPhase<D, real>::execute(T* handler)
{
  _pairs.clear();
  for (auto e = _tree.end(), nit = _tree.begin(); nit != e; ++nit)
    if (nit.isLeaf())
    {
      _queryIndex = nit.index();
      _tree.query(this, nit.bounds());
    }
  std::sort(_pairs.begin(), _pairs.end());
  for (int n = (int)_pairs.size(), i = 0; i < n;)
  {
    const auto& pair = _pairs[i];
    auto it1 = _tree.get(pair.index1);
    auto it2 = _tree.get(pair.index2);

    handler->testPair(it1.userData(), it2.userData());
    while (++i < n)
    {
      const auto& nextPair = _pairs[i];

      if (nextPair.index1 != pair.index1 || nextPair.index2 != pair.index2)
        break;
    }
  }
}

template <int D, typename real>
inline bool
BroadPhase<D, real>::queryCallback(int index)
{
  if (index != _queryIndex)
    addPair(index, _queryIndex);
  return true;
}

template <typename real>
using BroadPhase2 = BroadPhase<2, real>;

template <typename real>
using BroadPhase3 = BroadPhase<3, real>;

} // end namespace cg

#endif // __BroadPhase_h
