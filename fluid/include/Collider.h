#ifndef __Collider_h
#define __Collider_h

#include "core/Exception.h"
#include "DomainShape.h"
#include "SolverComponent.h"

namespace cg::sim
{ // begin namespace cg::sim

inline const char*
newColliderName(int dim)
{
  constexpr auto maxLen = 16;
  static char name[maxLen];
  static int32_t id;

  snprintf(name, maxLen, "Collider%d %d", dim, ++id);
  return name;
}


/////////////////////////////////////////////////////////////////////
//
// Collider: collider class
// ========
template <int D, typename real>
class Collider: public SolverComponent
{
public:
  using Base = SolverComponent;
  using vec_type = Vector<real, D>;
  using bounds_type = Bounds<real, D>;
  using Shape = DomainShape<D, real>;

  class Builder;

  const auto& bounds() const
  {
    return _bounds;
  }

  void update(float dt) override;

protected:
  Reference<Shape> _shape;
  bounds_type _bounds;

  Collider(const Shape* shape):
    Base{newColliderName(D)},
    _shape{shape}
  {
    _bounds = shape->bounds();
  }

  friend Builder;

public:
  static Builder& builder();

}; // Collider

template <int D, typename real>
void
Collider<D, real>::update(float)
{
  setActive(false); // static collider for now
}

template <int D, typename real>
class Collider<D, real>::Builder
{
public:
  using collider_type = Collider<D, real>;

  auto& shape(const Shape& s)
  {
    _shape = &s;
    return *this;
  }

  Reference<collider_type> execute()
  {
    if (_shape == nullptr)
      error("Undefined shape");
    return new collider_type{_shape};
  }

private:
  Reference<Shape> _shape;

  auto& setDefaults()
  {
    _shape = nullptr;
    return *this;
  }

  void error(const char* m)
  {
    runtimeError("Collider: %s", m);
  }

  friend collider_type;

}; // Builder

template <int D, typename real>
inline typename Collider<D, real>::Builder&
Collider<D, real>::builder()
{
  static Builder builder;
  return builder.setDefaults();
}

using Collider2f = Collider<2, float>;
using Collider2d = Collider<2, double>;
using Collider3f = Collider<3, float>;
using Collider3d = Collider<3, double>;

} // end namespace cg::sim

#endif // __Collider_h
