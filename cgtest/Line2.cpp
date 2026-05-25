#include "Line2.h"

namespace cg
{ // begin namespace cg

Line2::Line2(const vec2f& p1, const vec2f& p2):
  _p1{p1},
  _p2{p2}
{
  // do nothing
}

Bounds2f
Line2::bounds(const Transform2& t) const
{
  return Bounds2f{t.transform(_p1), t.transform(_p2)};
}

void
Line2::draw(GLGraphics2& g2, const Transform2& t) const
{
  g2.drawLine(t.transform(_p1), t.transform(_p2));
}

} // end namespace cg
