#include "Solver.h"

namespace cg::sim
{ // begin namespace cg::sim


/////////////////////////////////////////////////////////////////////
//
// SolverBase implementation
// ==========
void
SolverBase::beginSolver()
{
  // do nothing
}

void
SolverBase::endSolver()
{
  // do nothing
}

bool
SolverBase::advanceStep()
{
  switch (_state)
  {
    case SolverState::PAUSED:
    case SolverState::TERMINATED:
      return false;
    case SolverState::CREATED:
      beginSolver();
      _currentStep = size_t(-1);
      _state = SolverState::RUNNING;
  }
  if (++_currentStep == _maxSteps)
  {
    _state = SolverState::TERMINATED;
    return false;
  }
  update();
  return solveStep() ? (_totalTime += _timeStep), true : false;
}

SolverComponent*
SolverBase::addComponent(SolverComponent* component)
{
  if (component != nullptr)
    _components.add(component);
  return component;
}

void
SolverBase::update()
{
  for (auto component : _components)
    component->update(_timeStep);
}

} // end namespace cg::sim
