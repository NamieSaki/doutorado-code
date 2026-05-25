#ifndef __GridTest_h
#define __GridTest_h

#include "geometry/PointGrid2.h"
#include "geometry/PointGrid3.h"
#include "graphics/Application.h"
#include "graphics/GLRenderWindow2.h"
#include "PointArrayUtils.h"

template <size_t D>
class GridTest final: public cg::GLRenderWindow<D>
{
public:
  GridTest(int width, int height):
    cg::GLRenderWindow<D>{"GridTest", width, height},
    _points{500}
  {
    initParticles(_points, 10);
    std::cout << "Points: " << _points.size() << '\n';
  }

private:
  using vec_type = cg::Vector<float, D>;
  using PA = PointArray<D>;
  using IL = cg::IndexList<typename PA::PointId>;
  using Grid = cg::PointGrid<D, float, PA, IL>;

  enum
  {
    POSITION,
    VELOCITY
  };

  PA _points;
  cg::Reference<Grid> _grid;
  bool _pause{true};
  float _h;

  void buildGrid();
  void drawGrid();

  void initialize() override;
  void renderScene() override;
  void update() override;
  bool keyInputEvent(int, int, int) override;

}; // GridTest

template <size_t D>
inline void
GridTest<D>::buildGrid()
{
  _grid = new Grid{_points, _h = 6};
  if (D == 2)
    this->g2()->setBounds(_grid->bounds());
  else if (D == 3)
  {
    // TODO
  }
  _grid->bounds().print("Bounds: ");
  _grid->size().print("Size: ");
}

template <size_t D>
inline void
GridTest<D>::drawGrid()
{
  using namespace cg;

  if (D == 2)
  {
    auto g2 = this->g2();

    g2->setPointColor(Color::blue);
    for (auto e = _grid->cend(), cit = _grid->cbegin(); cit != e; ++cit)
    {
      auto b = _grid->bounds(cit.id());

      g2->setPolygonMode(GLGraphics2::LINE);
      g2->setLineColor(Color::red);
      g2->drawBounds(b);
      if (cit->size() > 0)
      {
        g2->setPolygonMode(GLGraphics2::FILL);
        g2->setLineColor(Color::white);
        g2->drawBounds(b);
      }
      for (auto index : *cit)
        g2->drawPoint(_points[index]);
    }

    const auto& p = _points[_points.size() - 1];
    IndexList<> nids;

    _grid->findNeighbors(p, nids);
    glDisable(GL_DEPTH_TEST);
    g2->setLineColor(Color::black);
    g2->drawCircumference(p, _h);
    g2->setPointColor(Color::red);
    g2->drawPoint(p);
    g2->setPointColor(Color::green);
    for (auto index : nids)
      g2->drawPoint(_points[index]);
    glEnable(GL_DEPTH_TEST);
  }
  else if (D == 3)
  {
    // TODO
  }
}

template <size_t D>
void
GridTest<D>::initialize()
{
  cg::GLRenderWindow<D>::initialize();
  glEnable(GL_DEPTH_TEST);
  glEnable(GL_POLYGON_OFFSET_FILL);
  glPolygonOffset(1.0f, 1.0f);
  buildGrid();
}

template <size_t D>
void
GridTest<D>::renderScene()
{
  drawGrid();
}

template <typename Grid>
inline void
clearCells(Grid& grid)
{
  for (auto e = grid.end(), cit = grid.begin(); cit != e; ++cit)
    cit->clear();
}

inline void
collide(const cg::Bounds2f& b, cg::vec2f& p, cg::vec2f& v)
{
  constexpr auto eps = 1e-3f;

  if (p.x <= b.min().x + eps)
  {
    p.x = b.min().x + eps;
    v.x *= -1.0f;
  }
  else if (p.x >= b.max().x - eps)
  {
    p.x = b.max().x - eps;
    v.x *= -1.0f;
  }
  if (p.y <= b.min().y + eps)
  {
    p.y = b.min().y + eps;
    v.y *= -1.0f;
  }
  else if (p.y >= b.max().y - eps)
  {
    p.y = b.max().y - eps;
    v.y *= -1.0f;
  }
}

template <size_t D>
void
GridTest<D>::update()
{
  if (_pause)
    return;

  const auto& b = _grid->bounds();
  auto dt = this->deltaTime() / 1000.f; // seconds
  auto ts = 3.0f; // time scale (constant for now)

  clearCells(*_grid);
  for (auto e = _points.end(), pit = _points.begin(); pit != e; ++pit)
  {
    auto& p = pit.template get<POSITION>();
    auto& v = pit.template get<VELOCITY>();

    p += v * dt * ts;
    collide(b, p, v);
    _grid->addPoint(pit.index());
  }
}

template <size_t D>
bool
GridTest<D>::keyInputEvent(int key, int action, int mods)
{
  if (action != GLFW_RELEASE && mods == GLFW_MOD_ALT)
    switch (key)
    {
      case GLFW_KEY_P:
        _pause ^= true;
        break;
      case GLFW_KEY_I:
        insertParticles(_points, 5);
        std::cout << "Points: " << _points.size() << '\n';
        break;
      case GLFW_KEY_R:
        removeParticles(_points, 5 * 5);
        std::cout << "Points: " << _points.size() << '\n';
        break;
      default:
        return cg::GLRenderWindow<D>::keyInputEvent(key, action, mods);
    }
  return false;
}

template <int D>
inline auto
gridTest(int argc, char** argv)
{
  return cg::Application{new GridTest<D>{1280, 720}}.run(argc, argv);
}

#endif // __GridTest_h
