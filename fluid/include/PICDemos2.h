#ifndef __PICDemos2_h
#define __PICDemos2_h

#include "PICDemosBase.h"

namespace cg::sim
{ // begin namespace cg::sim


/////////////////////////////////////////////////////////////////////
//
// PICDemos2: 2D PIC demos class
// =========
template <typename real>
class PICDemos<2, real> final: public PICDemosBase<2, real>
{
public:
  using Base = PICDemosBase<2, real>;
  using Solver = typename Base::Solver;
  using SolverRef = typename Base::SolverRef;
  using Demos = typename Base::Demos;

  static SolverRef solver(const char* name)
  {
    return Base::solver(_demos, name);
  }

private:
  static Demos _demos;

  static SolverRef damBreak();
  static SolverRef doubleDamBreak();
  static SolverRef waterDrop();

}; // PICDemos2

template <typename real>
typename PICDemos<2, real>::Demos PICDemos<2, real>::_demos
{
  {"dam_break", damBreak},
  {"double_dam_break", doubleDamBreak},
  {"water_drop", waterDrop},
};

template <typename real>
typename PICDemos<2, real>::SolverRef
PICDemos<2, real>::damBreak()
{
  using Emitter = DomainParticleEmitter<2, real>;
  using collider_type = Collider<2, real>;
  using bounds_type = Bounds<real, 2>;

  auto bounds = bounds_type{{0, 0}, {1, 1}};
  auto solver = Solver::builder()
    .domainBounds(bounds)
    .minDepth(4)
    .maxDepth(7)
    .execute();
  auto r = solver->resolution();
  auto spacing = r.x / 2;

  solver->addEmitter(Emitter::builder()
    .shape(*Base::box({r, {real(0.25 + 0.5 * r.x), real(0.75 - 0.5 * r.y)}}))
    .spacing(spacing)
    .execute());
  return solver;
}

template <typename real>
typename PICDemos<2, real>::SolverRef
PICDemos<2, real>::doubleDamBreak()
{
  using Emitter = DomainParticleEmitter<2, real>;
  using PG = GridPointGenerator<2, real>;
  using bounds_type = Bounds<real, 2>;

  auto bounds = bounds_type{{0, 0}, {1, 1}};
  auto solver = Solver::builder()
    .domainBounds(bounds)
    .minDepth(4)
    .maxDepth(7)
    .execute();
  auto r = solver->resolution();
  auto spacing = r.x / 2;

  solver->addEmitter(Emitter::builder()
    .shape(*Base::box({r, {real(0.25 + 0.5 * r.x), real(0.75 - 0.5 * r.y)}}))
    .spacing(spacing)
    .execute());
  solver->addEmitter(Emitter::builder()
    .shape(*Base::box({{real(0.75 - 0.5 * r.x), r.y}, {real(1 - r.x), real(0.75 - 0.5 * r.y)}}))
    .spacing(spacing)
    .execute());
  return solver;
}

template <typename real>
typename PICDemos<2, real>::SolverRef
PICDemos<2, real>::waterDrop()
{
  using Emitter = DomainParticleEmitter<2, real>;
  using bounds_type = Bounds<real, 2>;

  auto bounds = bounds_type{{0, 0}, {1, 1}};
  auto solver = Solver::builder()
    .domainBounds(bounds)
    .minDepth(4)
    .maxDepth(7)
    .execute();
  auto r = solver->resolution();
  auto spacing = r.x / 2;

  solver->addEmitter(Emitter::builder()
    .shape(*Base::ball(bounds.center(), real(0.065 - r.x)))
    .spacing(spacing)
    .execute());
  solver->addEmitter(Emitter::builder()
    .shape(*Base::box({r, {real(1 - r.x), real(0.25 + 0.5 * r.y)}}))
    .spacing(spacing)
    .execute());
  return solver;
}

} // end namespace cg::sim

#endif // __PICDemos2_h
