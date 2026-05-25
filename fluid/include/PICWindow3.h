#ifndef __PICWindow3_h
#define __PICWindow3_h

#define _COLORED_TREE

#include "geometry/PointOctree.h"
#include "graphics/GLRenderWindow3.h"
#include "PICDemos3.h"
#include "PICWindowBase.h"

namespace cg::sim
{ // begin namespace cg::sim

template <int D, typename real> class PICWindow;


/////////////////////////////////////////////////////////////////////
//
// PICWindow3: 3D PIC window class
// ==========
template <typename real>
class PICWindow<3, real>: public PICWindowBase<3, real>
{
public:
  using Base = PICWindowBase<3, real>;

  PICWindow(int width, int height):
    Base{"TBGG Fluid (3D) v1.0", width, height}
  {
    // TODO
  }

private:
  using Solver = typename Base::Solver;
  using Tree = typename Solver::Tree;

  void initialize() override
  {
    Base::initialize();
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(1.0f, 1.0f);
    if (this->argc() > 0)
      if (auto solver = PICDemos<3, real>::solver(this->argv(0)))
        setSolver(solver);
  }

  void renderScene() override
  {
    drawTree();
  }

  void setSolver(Solver* solver)
  {
    Base::setSolver(solver);
    if (solver != nullptr)
    {
      const auto& b = solver->tree()->bounds();
      auto s = b.size();
      auto h = math::max(s.x, s.y);
      auto camera = this->camera();
      auto d = h * tan(math::toRadians(camera->viewAngle() / 2));
      auto c = b.center();

      c.z += d + s.z / 2;
      camera->setPosition(c);
    }
  }

  void drawTree();

}; // PICWindow3

template <typename real>
inline void
PICWindow<3, real>::drawTree()
{
  auto solver = this->solver();

  if (solver == nullptr)
    return;

  const auto& particles = solver->particles();
  auto tree = solver->tree();
  auto g3 = this->g3();

  g3->setPointColor(Color::red);
  g3->setLineColor(Color::black);
  g3->setPolygonMode(GLGraphics2::LINE);
  g3->drawBounds(tree->bounds());
  for (auto e = tree->leafEnd(), lit = tree->leafBegin(); lit != e; ++lit)
  {
    if (this->showGrid && (this->showAllCells() || !Tree::emptyCell(lit)))
      g3->drawBounds(tree->bounds(lit));
    if (this->showParticles)
      for (auto index : lit.data())
        g3->drawPoint(particles[index]);
  }
}

} // end namespace cg::sim

#endif // __PICWindow3_h
