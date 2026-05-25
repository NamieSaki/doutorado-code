#ifndef __Transform2_h
#define __Transform2_h

#include "geometry/Bounds2.h"
#include "math/Matrix3x3.h"

namespace cg
{ // begin namespace cg

class Transform2
{
public:
  vec2f position{vec2f::null()};

  Transform2() = default;

  auto angle() const
  {
    return _angle;
  }

  void setAngle(float angle)
  {
    _angle = angle;
    _rotation.set(cos(angle), sin(angle));
  }

  vec2f transform(const vec2f& p) const
  {
    auto x = _rotation.x * p.x - _rotation.y * p.y + position.x;
    auto y = _rotation.y * p.x + _rotation.x * p.y + position.y;

    return vec2f{x, y};
  }

  Bounds2f transform(const Bounds2f& bounds) const
  {
    Bounds2f b;
    const auto& p1 = bounds.min();
    const auto& p2 = bounds.max();

    for (int i = 0; i < 4; i++)
    {
      auto p = p1;

      if (i & 1)
        p[0] = p2[0];
      if (i & 2)
        p[1] = p2[1];
      b.inflate(transform(p));
    }
    return b;
  }

  vec2f transformVector(const vec2f& v) const
  {
    auto x = _rotation.x * v.x - _rotation.y * v.y;
    auto y = _rotation.y * v.x + _rotation.x * v.y;

    return vec2f{x, y};
  }

private:
  float _angle{0};
  vec2f _rotation{1, 0};

}; // Transform2

} // end namespace cg

#endif // __Transform2_h