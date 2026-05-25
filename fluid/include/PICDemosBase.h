#ifndef __PICDemosBase_h
#define __PICDemosBase_h

#include "BallShape.h"
#include "BoxShape.h"
#include "PICSolver.h"

namespace cg::sim
{ // begin namespace cg::sim

template <int D, typename real> class PICDemos;


/////////////////////////////////////////////////////////////////////
//
// PICDemosBase: PIC demos base class
// ============
template <int D, typename real>
class PICDemosBase
{
protected:
  using Solver = PICSolver<D, real>;
  using SolverRef = Reference<Solver>;
  using SolverFunction = std::function<SolverRef()>;
  using Demos = std::vector<std::pair<std::string, SolverFunction>>;

  static SolverRef solver(const Demos& demos, const char* name)
  {
    for (const auto& [s, f] : demos)
      if (s == name)
        return f();
    printf("Demo '%s' not found\n", name);
    return nullptr;
  }

  using Ball = BallShape<D, real>;
  using Box = BoxShape<D, real>;
  using vec_type = Vector<real, D>;
  using bounds_type = Bounds<real, D>;

  static auto ball(const vec_type& center, real radius)
  {
    return Ball::New(center, radius);
  }

  static auto box(const bounds_type& bounds)
  {
    return Box::New(bounds);
  }

}; // PICDemosBase

} // end namespace cg::sim

#endif // __PICDemosBase_h
