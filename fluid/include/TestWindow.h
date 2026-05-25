#ifndef __TestWindow_h
#define __TestWindow_h

#include "graphics/GLRenderWindow2.h"
#include "graphics/GLRenderWindow3.h"
#include "BallShape.h"
#include "TestSolver.h"

namespace cg::sim
{ // begin namespace cg::sim

template <int D, typename real = float> class TestWindow;


/////////////////////////////////////////////////////////////////////
//
// TestWindowBase: simple test window base class
// ==============
template <int D, typename real>
class TestWindowBase: public GLRenderWindow<D>
{
public:
  using Base = GLRenderWindow<D>;
  using Solver = TestSolver<D, real>;
  using vec_type = typename Solver::vec_type;
  using bounds_type = typename Solver::bounds_type;

  Solver* solver() const
  {
    return _solver;
  }

protected:
  TestWindowBase(const char* title, int width, int height):
    Base{title, width, height},
    _solver{buildSolver()}
  {
    // do nothing
  }

  void initialize() override;
  void update() override;
  bool keyInputEvent(int, int, int) override;

private:
  Reference<Solver> _solver;

  static auto buildSolver()
  {
    using Emitter = DomainParticleEmitter<D, real>;
    using Ball = cg::sim::BallShape<D, real>;

    auto solver = Solver::builder().setDefaults().execute();

    solver->addEmitter(Emitter::builder()
      .shape(*Ball::New(vec_type{0.5f}, 0.2f))
      .spacing(.01f)
      .execute());
    return solver;
  }

}; // TestWindowBase

template <int D, typename real>
void
TestWindowBase<D, real>::initialize()
{
  Base::initialize();
  glEnable(GL_DEPTH_TEST);
  glEnable(GL_POLYGON_OFFSET_FILL);
  glPolygonOffset(1.0f, 1.0f);
}

template <int D, typename real>
void
TestWindowBase<D, real>::update()
{
  _solver->advanceStep();
}

template <int D, typename real>
bool
TestWindowBase<D, real>::keyInputEvent(int key, int action, int mods)
{
  if (action != GLFW_RELEASE && mods == GLFW_MOD_ALT)
    switch (key)
    {
      case GLFW_KEY_P:
        _solver->pause(_solver->paused() ^ true);
        return true;
    }
  return Base::keyInputEvent(key, action, mods);
}


/////////////////////////////////////////////////////////////////////
//
// TestWindow2: simple 2D test window class
// ===========
template <typename real>
class TestWindow<2, real> final: public TestWindowBase<2, real>
{
public:
  using Base = TestWindowBase<2, real>;

  TestWindow(int width, int height):
    Base{"Simple 2D Test", width, height}
  {
    // do nothing
  }

private:
  void initialize() override
  {
    Base::initialize();
    this->g2()->setBounds(this->solver()->domainBounds());
  }

  void renderScene() override
  {
    drawGrid();
  }

  void drawGrid();

}; // TestWindow2

template <typename real>
inline void
TestWindow<2, real>::drawGrid()
{
  const auto& particles = this->solver()->particles();
  auto grid = this->solver()->grid();
  auto g2 = this->g2();

  g2->setPointColor(Color::blue);
  g2->setLineColor(Color::red);
  g2->setPolygonMode(GLGraphics2::LINE);
  g2->drawBounds(this->solver()->domainBounds());
  for (auto e = grid->cend(), cit = grid->cbegin(); cit != e; ++cit)
  {
    if (cit->size() == 0)
      continue;
    g2->drawBounds(grid->bounds(cit.id()));
    for (auto index : *cit)
      g2->drawPoint(particles[index]);
  }
}

/////////////////////////////////////////////////////////////////////
//
// TestWindow3: simple 3D test window class
// ===========
template <typename real>
class TestWindow<3, real> final: public TestWindowBase<3, real>
{
public:
  using Base = TestWindowBase<3, real>;

  TestWindow(int width, int height):
    Base{"Simple 3D Test", width, height}
  {
    // do nothing
  }

private:
  void initialize() override
  {
    Base::initialize();

    const auto& b = this->solver()->domainBounds();
    auto s = b.size();
    auto h = math::max(s.x, s.y);
    auto camera = this->camera();
    auto d = h * tan(math::toRadians(camera->viewAngle() / 2));
    auto c = b.center();

    c.z += d + s.z / 2;
    camera->setPosition(c);
  }

  void renderScene() override
  {
    drawGrid();
  }

  void drawGrid();

}; // TestWindow3

template <typename real>
inline void
TestWindow<3, real>::drawGrid()
{
  const auto& particles = this->solver()->particles();
  auto grid = this->solver()->grid();
  auto g3 = this->g3();

  g3->setPointColor(Color::blue);
  g3->setLineColor(Color::red);
  g3->setPolygonMode(GLGraphics2::LINE);
  g3->drawBounds(this->solver()->domainBounds());
  for (auto e = grid->cend(), cit = grid->cbegin(); cit != e; ++cit)
  {
    if (cit->size() == 0)
      continue;
    g3->drawBounds(grid->bounds(cit.id()));
    for (auto index : *cit)
      g3->drawPoint(particles[index]);
  }
}

} // end namespace cg::sim

#endif // __TestWindow_h
