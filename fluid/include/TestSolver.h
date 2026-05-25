#ifndef __TestSolver_h
#define __TestSolver_h

#include "geometry/PointGrid2.h"
#include "geometry/PointGrid3.h"
#include "PBSolver.h"
#include "TestUtils.h"

namespace cg::sim
{ // begin namespace cg::sim


/////////////////////////////////////////////////////////////////////
//
// TestSolver: simple test solver class
// ==========
template <int D, typename real>
class TestSolver: public PBSolver<D, real, int32_t>
{
public:
  class Builder;

  using Solver = TestSolver<D, real>;
  using Base = PBSolver<D, real, int32_t>;
  using vec_type = typename Base::vec_type;
  using bounds_type = typename Base::bounds_type;
  using Particles = typename Base::Particles;
  using Emitter = typename Base::Emitter;
  using Grid = PointGrid<D, real, Particles>;

  const Grid* grid() const
  {
    return _grid;
  }

protected:
  static void boxPointCollide(const bounds_type&, vec_type&, vec_type&);

  static auto asEmitter(SolverComponent* component)
  {
    return dynamic_cast<Emitter*>(component);
  }

  TestSolver(int32_t maxParticles,
    const bounds_type& bounds,
    real resolution):
    Base{maxParticles, bounds},
    _resolution{resolution}
  {
    _grid = new Grid{bounds, this->particles(), resolution};
    this->gravity.y = -0.1f;
  }

  void clearGrid()
  {
    for (auto& cell : *_grid)
      cell.clear();
  }

  bool solveStep() override;

private:
  Reference<Grid> _grid;
  real _resolution;

  friend Builder;

public:
  static Builder& builder();

}; // TestSolver

template <int D, typename real>
bool
TestSolver<D, real>::solveStep()
{
  constexpr auto maxFrames = 600;
  static int frameCount;
  auto& particles = this->particles();

  if (particles.activeCount() == 0)
  {
    for (auto& c : this->components())
      if (auto e = asEmitter(c))
        e->restart();
    frameCount = 0;
    return true;
  }
  clearGrid();
  frameCount++;

  const auto& b = this->domainBounds();
  auto dt = this->timeStep();
  auto ts = 1.0f;

  for (auto i = 0; i < particles.size(); ++i)
  {
    if (!particles.active(i))
      continue;

    auto& v = particles.velocity(i);

    if (frameCount > maxFrames && v.isNull(1e-3f))
    {
      particles.remove(i);
      continue;
    }

    auto& p = particles.position(i);

    v += this->gravity * dt;
    p += v * dt * ts;
    boxPointCollide(b, p, v);
    _grid->addPoint(i);
  }
  return true;
}

template <int D, typename real>
inline void
reflectVelocity(Vector<real, D>& v, int axis, int sign)
{
  constexpr auto dumping = real(0.8);
  auto N = Vector<real, D>::null();

  N[axis] = real(sign);
  v = (v - (2 * v.dot(N)) * N) * dumping;
  
  auto s = math::abs(v[axis]) / 10;
  auto r = vrand<D, real>(-s, s);

  r[axis] = 0;
  v += r;
}

template <int D, typename real>
inline void
TestSolver<D, real>::boxPointCollide(const bounds_type& b,
  vec_type& p,
  vec_type& v)
{
  constexpr auto eps = real(1e-3);

  for (int i = 0; i < D; ++i)
    if (p[i] <= b.min()[i] + eps)
    {
      p[i] = b.min()[i] + eps;
      reflectVelocity(v, i, +1);
    }
    else if (p[i] >= b.max()[i] - eps)
    {
      p[i] = b.max()[i] - eps;
      reflectVelocity(v, i, -1);
    }
}

template <int D, typename real>
class TestSolver<D, real>::Builder
{
public:
  static constexpr auto dflMaxParticles = 8 * 1024;

  auto& maxParticles(int32_t n)
  {
    _maxParticles = n;
    return *this;
  }

  auto& domainBounds(const bounds_type& bounds)
  {
    _bounds = bounds;
    return *this;
  }

  auto& resolution(real h)
  {
    _resolution = h;
    return *this;
  }

  auto& setDefaults()
  {
    _maxParticles = dflMaxParticles;
    _bounds = {vec_type{0}, vec_type{1}};
    _resolution = 0.1f;
    return *this;
  }

  Reference<Solver> execute()
  {
    if (_maxParticles < 0)
      error("Invalid particle array size");
    if (_resolution <= 0)
      error("Invalid grid resolution");
    return new Solver{_maxParticles, _bounds, _resolution};
  }

private:
  int32_t _maxParticles;
  bounds_type _bounds;
  real _resolution;

  void error(const char* m)
  {
    runtimeError("TestSolver: %s", m);
  }

  friend Solver;

}; // Builder

template <int D, typename real>
inline typename TestSolver<D, real>::Builder&
TestSolver<D, real>::builder()
{
  static Builder builder;
  return builder.setDefaults();
}

} // end namespace cg::sim

#endif // __TestSolver_h
