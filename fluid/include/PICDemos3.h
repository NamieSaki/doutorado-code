#ifndef __PICDemos3_h
#define __PICDemos3_h

#include "PICDemosBase.h"

namespace cg::sim
{ // begin namespace cg::sim


/////////////////////////////////////////////////////////////////////
//
// PICDemos3: 3D PIC demos class
// =========
template <typename real>
class PICDemos<3, real> final: public PICDemosBase<3, real>
{
public:
  using Base = PICDemosBase<3, real>;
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
  static SolverRef quadDamBreak();
  static SolverRef waterDrop();

}; // PICDemos3

template <typename real>
typename PICDemos<3, real>::Demos PICDemos<3, real>::_demos
{
  {"dam_break", damBreak},
  {"double_dam_break", doubleDamBreak},
  {"quad_dam_break", quadDamBreak},
  {"water_drop", waterDrop},
};

template <typename real>
typename PICDemos<3, real>::SolverRef
PICDemos<3, real>::damBreak()
{
  using Emitter = DomainParticleEmitter<3, real>;
  using bounds_type = Bounds<real, 3>;

  auto bounds = bounds_type{{0, 0, 0}, {2, 1, 1}};
  auto solver = Solver::builder()
    .domainBounds(bounds)
    .minDepth(4)
    .maxDepth(5) // 8
    .execute();
  auto r = solver->resolution();
  auto spacing = r.z / 2;

  solver->addEmitter(Emitter::builder()
    .shape(*Base::box({r, {real(0.5 + 0.5 * r.x), real(0.75 - 0.5 * r.y), real(1 - r.z)}}))
    .spacing(spacing)
    .execute());
  return solver;
}

template <typename real>
typename PICDemos<3, real>::SolverRef
PICDemos<3, real>::doubleDamBreak()
{
  using Emitter = DomainParticleEmitter<3, real>;
  using bounds_type = Bounds<real, 3>;

  auto bounds = bounds_type{{0, 0, 0}, {2, 1, 1}};
  auto solver = Solver::builder()
    .domainBounds(bounds)
    .minDepth(4)
    .maxDepth(8)
    .execute();
  auto r = solver.resolution();
  auto spacing = r.z / 2;

  solver->addEmitter(Emitter::builder()
    .shape(*Base::box({r, {real(0.5 + 0.5 * r.x), real(0.75 - 0.5 * r.y), real(1 - r.z)}}))
    .spacing(spacing)
    .execute());
  solver->addEmitter(Emitter::builder()
    .shape(*Base::box({{real(3.5 - 2.5 * r.x), r.y, r.z}, {real(2 - r.x), real(0.75 - 0.5 * r.y), real(1 - r.z)}}))
    .spacing(spacing)
    .execute());
  return solver;
}

template <typename real>
typename PICDemos<3, real>::SolverRef
PICDemos<3, real>::quadDamBreak()
{
  using Emitter = DomainParticleEmitter<3, real>;
  using bounds_type = Bounds<real, 3>;

  auto bounds = bounds_type{{0, 0, 0}, {2, 1, 1}};
  auto solver = Solver::builder()
    .domainBounds(bounds)
    .minDepth(4)
    .maxDepth(5) // 8
    .execute();
  auto r = solver->resolution();
  auto spacing = r.z / 2;

  solver->addEmitter(Emitter::builder()
    .shape(*Base::box({r, {real(0.5 + 0.5 * r.x), real(0.75 - 0.5 * r.y), real(0.25 + 0.5 * r.z)}}))
    .spacing(spacing)
    .execute());
  solver->addEmitter(Emitter::builder()
    .shape(*Base::box({{real(3.5 - 2.5 * r.x), r.y, r.z}, {real(2 - r.x), real(0.75 - 0.5 * r.y), real(0.25 + 0.5 * r.z)}}))
    .spacing(spacing)
    .execute());
  solver->addEmitter(Emitter::builder()
    .shape(*Base::box({{r.x, r.y, real(0.75 - 0.5 * r.z)}, {real(0.5 + 0.5 * r.x), real(0.75 - 0.5 * r.y), real(1 - r.z)}}))
    .spacing(spacing)
    .execute());
  solver->addEmitter(Emitter::builder()
    .shape(*Base::box({{real(3.5 - 2.5 * r.x), r.y, real(0.75 - 0.5 * r.z)}, {real(2 - r.x), real(0.75 - 0.5 * r.y), real(1 - r.z)}}))
    .spacing(spacing)
    .execute());
  return solver;
}

template <typename real>
typename PICDemos<3, real>::SolverRef
PICDemos<3, real>::waterDrop()
{
  using Emitter = DomainParticleEmitter<3, real>;
  using bounds_type = Bounds<real, 3>;

  auto bounds = bounds_type{{0, 0, 0}, {2, 1, 1}};
  auto solver = Solver::builder()
    .domainBounds(bounds)
    .minDepth(4)
    .maxDepth(8)
    .execute();
  auto r = solver->resolution();
  auto spacing = r.z / 2;

  solver->addEmitter(Emitter::builder()
    .shape(*Base::ball(bounds.center(), real(0.095 - r.x)))
    .spacing(spacing)
    .execute());
  solver->addEmitter(Emitter::builder()
    .shape(*Base::box({r, {real(2 - r.x), real(0.25 + 0.5 * r.y), real(1 - r.z)}}))
    .spacing(spacing)
    .execute());
  return solver;
}

} // end namespace cg::sim

#endif // __PICDemos2_h
