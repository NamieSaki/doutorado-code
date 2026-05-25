#ifndef __ParticleEmitter_h
#define __ParticleEmitter_h

#include "ParticleArray.h"
#include "SolverComponent.h"

namespace cg::sim
{ // begin namespace cg::sim

inline const char*
newEmitterName(int dim)
{
  constexpr auto maxLen = 16;
  static char name[maxLen];
  static int32_t id;

  snprintf(name, maxLen, "Emitter%d %d", dim, ++id);
  return name;
}


/////////////////////////////////////////////////////////////////////
//
// ParticleEmitter: generic particle emitter class
// ===============
template <int D, typename real>
class ParticleEmitter: public SolverComponent
{
public:
  using Particles = ParticleArray<D, real>;

  void setParticles(Particles& particles)
  {
    _particles = &particles;
  }

  void update(float dt) override;

protected:
  using Base = SolverComponent;

  ParticleEmitter():
    Base{newEmitterName(D)}
  {
    // do nothing
  }

  Particles* particles() const
  {
    return _particles;
  }

  virtual void emit() = 0;

private:
  Particles* _particles{};

}; // ParticleEmitter

template <int D, typename real>
void
ParticleEmitter<D, real>::update(float)
{
  if (_particles != nullptr && active())
  {
    emit();
    setActive(false); // "one-shot" emitter for now
  }
}

} // end namespace cg::sim

#endif // __ParticleEmitter_h

