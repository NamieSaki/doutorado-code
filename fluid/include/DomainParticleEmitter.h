#ifndef __DomainParticleEmitter_h
#define __DomainParticleEmitter_h

#include "core/Exception.h"
#include "DomainShape.h"
#include "GridPointGenerator2.h"
#include "GridPointGenerator3.h"
#include "ParticleEmitter.h"

namespace cg::sim
{ // begin namespace cg::sim


/////////////////////////////////////////////////////////////////////
//
// DomainParticleEmitter: domain particle emitter class
// =====================
template <int D, typename real>
class DomainParticleEmitter final: public ParticleEmitter<D, real>
{
public:
  using Emitter = DomainParticleEmitter<D, real>;
  using Base = ParticleEmitter<D, real>;
  using Particles = typename Base::Particles;
  using Shape = DomainShape<D, real>;
  using vec_type = Vector<real, D>;
  using bounds_type = Bounds<real, D>;
  using pg_type = PointGenerator<D, real>;

  class Builder;

  void setBounds(const bounds_type& bounds)
  {
    _bounds = bounds;
  }

  void setPointGenerator(const pg_type& pg)
  {
    _pointGenerator = &pg;
  }

  void restart()
  {
    this->setActive(true);
  }

private:
  Reference<pg_type> _pointGenerator;
  Reference<Shape> _shape;
  bounds_type _bounds;
  real _spacing;

  DomainParticleEmitter(const Shape* shape, real spacing):
    _pointGenerator{new GridPointGenerator<D, real>},
    _shape{shape},
    _spacing{spacing}
  {
    // do nothing
  }

  void emit() override;

  auto velocityAt(const vec_type& p) const
  {
    return vec_type{0};
  }

  friend Builder;

public:
  static Builder& builder();

}; // DomainParticleEmitter

template <int D, typename real>
void
DomainParticleEmitter<D, real>::emit()
{
  auto region = _shape->bounds();

  if (!_bounds.empty())
  {
    auto p1 = math::max(_bounds.min(), region.min());
    auto p2 = math::min(_bounds.max(), region.max());

    region.set(p1, p2);
  }
  _pointGenerator->execute(region,
    _spacing,
    [this](const vec_type& p)
    {
      return !_shape->inside(p) ? true :
        this->particles()->add(p, velocityAt(p)) != -1;
    });
}

template <int D, typename real>
class DomainParticleEmitter<D, real>::Builder
{
public:
  auto& shape(const Shape& s)
  {
    _shape = &s;
    return *this;
  }

  auto& spacing(real s)
  {
    _spacing = s;
    return *this;
  }

  Reference<Emitter> execute()
  {
    if (_shape == nullptr)
      error("Undefined shape");
    if (_spacing <= 0)
      error("Invalid particle spacing");
    return new Emitter{_shape, _spacing};
  }

private:
  Reference<Shape> _shape;
  real _spacing{};

  auto& setDefaults()
  {
    _shape = nullptr;
    _spacing = 0;
    return *this;
  }

  void error(const char* m)
  {
    runtimeError("DomainParticleEmitter: %s", m);
  }

  friend Emitter;

}; // Builder

template <int D, typename real>
inline typename DomainParticleEmitter<D, real>::Builder&
DomainParticleEmitter<D, real>::builder()
{
  static Builder builder;
  return builder.setDefaults();
}

using DomainParticleEmmiter2f = DomainParticleEmitter<2, float>;
using DomainParticleEmmiter2d = DomainParticleEmitter<2, double>;
using DomainParticleEmmiter3f = DomainParticleEmitter<3, float>;
using DomainParticleEmmiter3d = DomainParticleEmitter<3, double>;

} // end namespace cg::sim

#endif // __DomainParticleEmitter_h
