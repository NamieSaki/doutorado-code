#ifndef __PBSolver_h
#define __PBSolver_h

#include "Collider.h"
#include "DomainParticleEmitter.h"
#include "Solver.h"

namespace cg::sim
{ // begin namespace cg::sim


/////////////////////////////////////////////////////////////////////
//
// PBSolver: generic particle-based solver class
// ========
template <int D, typename real, typename index_t>
class PBSolver: public Solver<D, real>
{
public:
  class Builder;

  using Base = Solver<D, real>;
  using vec_type = typename Base::vec_type;
  using bounds_type = typename Base::bounds_type;
  using Particles = ParticleArray<D, real, index_t>;
  using Emitter = DomainParticleEmitter<D, real>;
  using Shape = DomainShape<D, real>;

  const auto& particles() const
  {
    return _particles;
  }

  auto& particles()
  {
    return _particles;
  }

  auto addEmitter(Emitter* emitter)
  {
    if (this->addComponent(emitter) != nullptr)
    {
      emitter->setParticles(_particles);
      emitter->setBounds(this->domainBounds());
    }
    return emitter;
  }

  auto addEmitter(const Shape& shape, real spacing)
  {
    return addEmitter(Emitter::builder()
      .shape(shape)
      .spacing(spacing)
      .execute());
  }

  using collider_type = Collider<D, real>;

  auto addCollider(collider_type* collider)
  {
    if (collider != nullptr)
      _colliders.add(collider);
    return collider;
  }

  auto addCollider(const Shape& shape)
  {
    return addCollider(collider_type::builder()
      .shape(shape)
      .execute());
  }

  auto& collider()
  {
    return _colliders;
  }

  const auto& colliders() const
  {
    return _colliders;
  }

protected:
  PBSolver(index_t maxParticles, const bounds_type& bounds):
    Base{bounds},
    _particles{maxParticles}
  {
    // do nothing
  }

private:
  List<Reference<collider_type>> _colliders;
  Particles _particles;

}; // PBSolver

} // end namespace cg::sim

#endif // __PBSolver_h
