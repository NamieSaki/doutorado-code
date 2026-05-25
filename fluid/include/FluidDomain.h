#ifndef __FluidDomain_h
#define __FluidDomain_h

#include "ParticleArray.h"
#include "TBGG.h"

namespace cg::fluid
{ // begin namespace fluid

template <int D, typename real>
struct DomainDesc
{
  Bounds<real, D> bounds;
  uint32_t minDepth;
  uint32_t maxDepth;

}; // DomainDesc


/////////////////////////////////////////////////////////////////////
//
// Domain: fluid domain class
// ======
template <int D, typename real = float, typename index_t = int32_t>
class Domain
{
public:
  struct Traits
  {
    using PointId = index_t;
    using vec_type = Vector<real, D>;
    using bounds_type = Bounds<real, D>;
    using Points = ParticleArray<vec_type, PointId>;
    using CellContent = vec_type;
    using FaceContent = float;
  };

  using Tree = tbgg::TBGG<D, Traits>;
  using ParticleArray = typename Traits::Points;

  Domain(const DomainDesc<D, real>& desc, ParticleArray&& particles):
    _particles{std::move(particles)}
  {

  }

private:
  Reference<Tree> _tree;
  ParticleArray _particles;
 
}; // Domain

} // end namespace cg::fluid

#endif // __FluidDomain_h
