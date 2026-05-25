#ifndef __GridColliderTest_h
#define __GridColliderTest_h

#include "geometry/Grid2.h"
#include "geometry/IndexList.h"
#include "graphics/Application.h"
#include "graphics/GLRenderWindow2.h"
#include "Line2.h"
#include "RigidBody2.h"
#include "Utils.h"
#include <vector>

using namespace cg;

class GridColliderTest final: public GLRenderWindow2
{
public:
  GridColliderTest(int width, int height):
    GLRenderWindow2{"Grid Collider Test", width, height}
  {
    initializeScene();
  }

private:
  using Grid = RegionGrid2<float, IndexList>;

  Reference<Grid> _grid;
  std::vector<Reference<RigidBody2>> _bodies;
  bool _pause{true};
  float h;

  void initializeScene();
  void buildGrid();
  void drawGrid();

  void initialize() override;
  void renderScene() override;
  void update() override;
  bool keyInputEvent(int, int, int) override;

}; // GridColliderTest

inline auto
makeRigidBody(Shape2* shape)
{
  auto b = new RigidBody2{shape};

  b->v = vrand();
  b->w = frand();
  return b;
}

inline void
GridColliderTest::initializeScene()
{
  // TODO: populate _bodies
  _bodies.push_back(makeRigidBody(new Line2{{0, 0}, {1, 1}}));
  _bodies.push_back(makeRigidBody(new Line2{{8, 8}, {9, 9}}));
  _bodies.push_back(makeRigidBody(new Line2{{5, 5}, {5, 2}}));
}

inline void
GridColliderTest::buildGrid()
{
  Bounds2f bounds;
  vec2f size{vec2f::null()};

  for (size_t n = _bodies.size(), i = 0; i < n; ++i)
  {
    const auto& r = _bodies[i];
    auto b = r->shape()->bounds(r->pose);
    auto s = b.size();

    if (s.x > size.x)
      size.x = s.x;
    if (s.y > size.y)
      size.y = s.y;
    bounds.inflate(b);
  }
  _grid = new Grid{bounds, size.max() * Grid::fatFactor()};
  for (size_t n = _bodies.size(), i = 0; i < n; ++i)
  {
    const auto& r = _bodies[i];
    (*_grid)[r->shape()->bounds(r->pose).min()].add((int)i);
  }
  _grid->bounds().print("Bounds: ");
  _grid->size().print("Size: ");
}

inline void
GridColliderTest::drawGrid()
{
  auto g2 = this->g2();

  g2->setPolygonMode(GLGraphics2::LINE);
  for (auto e = _grid->cend(), cit = _grid->cbegin(); cit != e; ++cit)
  {
    g2->setLineColor(Color::red);
    g2->drawBounds(_grid->bounds(cit.id()));
    for (auto index : *cit)
    {
      const auto& r = _bodies[index];
      auto s = r->shape();
      auto b = s->bounds(r->pose);

      g2->setLineColor(Color::yellow);
      g2->drawBounds(b);
      g2->setLineColor(Color::blue);
      s->draw(*g2, r->pose);
    }
  }
}

void
GridColliderTest::initialize()
{
  GLRenderWindow2::initialize();
  glEnable(GL_DEPTH_TEST);
  glEnable(GL_POLYGON_OFFSET_FILL);
  glPolygonOffset(1.0f, 1.0f);
  buildGrid();
  g2()->setBounds(_grid->bounds());
}

void
GridColliderTest::renderScene()
{
  drawGrid();
}

template <typename Grid>
inline void
clearGrid(Grid& grid)
{
  for (auto e = grid.end(), cit = grid.begin(); cit != e; ++cit)
    cit->clear();
}

inline void
collide(const Bounds2f& b, RigidBody2& r)
{
  constexpr auto eps = 1e-3f;
  const auto rb = r.shape()->bounds(r.pose);
  auto p1 = rb.min();
  auto p2 = rb.max();

  if ((p1.x -= b.min().x + eps) <= 0)
  {
    r.pose.position.x -= p1.x;
    r.v.x *= -1.0f;
  }
  else if ((p2.x -= b.max().x - eps) >= 0)
  {
    r.pose.position.x -= p2.x;
    r.v.x *= -1.0f;
  }
  if ((p1.y -= b.min().y + eps) <= 0)
  {
    r.pose.position.y -= p1.y;
    r.v.y *= -1.0f;
  }
  else if ((p2.y -= b.max().y - eps) >= 0)
  {
    r.pose.position.y -= p2.y;
    r.v.y *= -1.0f;
  }
}

void
GridColliderTest::update()
{
  if (_pause)
    return;

  const auto& b = _grid->bounds();
  auto ts = 1.0f; // time scale (constant for now)
  auto dt = this->deltaTime() / 1000.f * ts; // seconds

  clearGrid(*_grid);
  for (size_t n = _bodies.size(), i = 0; i < n; ++i)
  {
    const auto& r = _bodies[i];

    r->pose.position += r->v * dt;
    r->pose.setAngle(r->pose.angle() + r->w * dt);
    collide(b, *r);
    (*_grid)[r->shape()->bounds(r->pose).min()].add((int)i);
  }
}

bool
GridColliderTest::keyInputEvent(int key, int action, int mods)
{
  if (action != GLFW_RELEASE && mods == GLFW_MOD_ALT)
    switch (key)
    {
      case GLFW_KEY_P:
        _pause ^= true;
        break;
      case GLFW_KEY_I:
        // TODO
        break;
      case GLFW_KEY_R:
        // TODO
        break;
      default:
        return GLRenderWindow2::keyInputEvent(key, action, mods);
    }
  return false;
}

inline auto
gridColliderTest(int argc, char** argv)
{
  return cg::Application{new GridColliderTest{1280, 720}}.run(argc, argv);
}

#endif // __GridColliderTest_h
