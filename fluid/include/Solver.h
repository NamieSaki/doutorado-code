#ifndef __SimSolver_h
#define __SimSolver_h

#include "core/List.h"
#include "geometry/Bounds3.h"
#include "SolverComponent.h"

namespace cg::sim
{ // begin namespace cg::sim

enum class SolverState
{
  CREATED,
  RUNNING,
  PAUSED,
  TERMINATED
};


/////////////////////////////////////////////////////////////////////
//
// SolverBase: generic solver base class
// ==========
class SolverBase: public SharedObject
{
public:
  static constexpr auto dflTimeStep = 1 / 60.0f;

  auto& components()
  {
    return _components;
  }

  const auto& components() const
  {
    return _components;
  }

  auto totalTime() const
  {
    return _totalTime;
  }

  auto currentStep() const
  {
    return _currentStep;
  }

  auto state() const
  {
    return _state;
  }

  auto timeStep() const
  {
    return _timeStep;
  }

  auto paused() const
  {
    return _state == SolverState::PAUSED;
  }

  bool advanceStep();

  void pause(bool flag)
  {
    if (flag)
    {
      if (_state == SolverState::RUNNING)
        _state = SolverState::PAUSED;
    }
    else if (_state == SolverState::PAUSED)
      _state = SolverState::RUNNING;
  }

  void resume()
  {
    pause(false);
  }

protected:
  void setTimeStep(float timeStep)
  {
    if (timeStep > 0)
      _timeStep = timeStep;
  }

  SolverComponent* addComponent(SolverComponent*);

  virtual void beginSolver();
  virtual void endSolver();
  virtual void update();

  virtual bool solveStep() = 0;

private:
  List<SolverComponentRef> _components;
  size_t _currentStep{};
  size_t _maxSteps{size_t(-1)};
  float _timeStep{dflTimeStep};
  float _totalTime{};
  SolverState _state{SolverState::CREATED};

}; // SolverBase


/////////////////////////////////////////////////////////////////////
//
// Solver: generic 2D/3D solver class
// ======
template <int D, typename real>
class Solver: public SolverBase
{
public:
  using vec_type = Vector<real, D>;
  using bounds_type = Bounds<real, D>;

  vec_type gravity{0};

  const auto& domainBounds() const
  {
    return _domainBounds;
  }

protected:
  Solver() = default;

  Solver(const bounds_type& bounds):
    _domainBounds{bounds}
  {
    gravity.y = real(-9.8);
  }

  void setDomainBounds(const bounds_type& bounds)
  {
    _domainBounds = bounds;
  }

private:
  bounds_type _domainBounds;

}; // Solver

} // end namespace cg::sim

#endif // __SimSolver_h
