#ifndef __Line2_h
#define __Line2_h

#include "Shape2.h"

namespace cg
{ // begin namespace cg

class Line2: public Shape2
{
public:
  Line2(const vec2f& p1, const vec2f& p2);

  Bounds2f bounds(const Transform2& t) const override;
  void draw(GLGraphics2& g2, const Transform2& t) const override;

private:
  vec2f _p1;
  vec2f _p2;

}; // Line2

} // end namespace cg

#endif // __Line2_h