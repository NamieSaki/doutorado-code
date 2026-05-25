#ifndef __SolverComponent_h
#define __SolverComponent_h

#include "core/NameableObject.h"

namespace cg::sim
{ // begin namespace cg::sim


/////////////////////////////////////////////////////////////////////
//
// SolverComponent: generic solver component class
// ===============
class SolverComponent: public NameableObject
{
public:
  auto active() const
  {
    return _active;
  }

  virtual void update(float dt) = 0;

protected:
  SolverComponent(const char* name):
    NameableObject{name}
  {
    // do nothing
  }

  void setActive(bool flag)
  {
    _active = flag;
  }

private:
  bool _active{true};

}; // SolverComponent

using SolverComponentRef = Reference<SolverComponent>;

} // end namespace cg::sim

#endif // __SolverComponent_h
