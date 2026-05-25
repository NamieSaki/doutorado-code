#ifndef __TFGTest_h
#define __TFGTest_h

#define _COLORED_TREE

#include "geometry/PointQuadtree.h"
#include "graphics/Application.h"
#include "graphics/GLRenderWindow2.h"
#include "tbgg/ControlGrid.h"
#include "PointArrayUtils.h"

template <typename PA>
class MyTree: public cg::PointQuadtree<float, PA>
{
public:
  using Base = cg::PointQuadtree<float, PA>;
  using CellIterator = typename Base::leaf_iterator;

  MyTree(const cg::Bounds2f& bounds, PA& points, uint32_t maxDepth):
    Base{bounds,
      points,
      [&](const auto&, auto& pids, uint32_t depth)
        {
          return pids.size() > 0 && depth < this->maxDepth();
        },
      maxDepth}
  {
    // do nothing
  }

  auto addGhostPoint(const cg::vec2f& point)
  {
    if (!this->bounds().contains(point))
      return false;

    auto& points = this->points();
    auto id = points.add(point, {});

    if (id == -1)
      return false;

    auto leaf = this->makeLeaf(this->key(point));

    if (leaf->depth() < this->maxDepth())
    {
      leaf->data().add(id);
      this->split(leaf, false);

      auto cell = this->pickLeaf(point);

      assert(!cell.isNull());
      cell.data().removeFront();
    }
    points.remove(id);
    return true;
  }

}; // MyTree

class TFGTest: public cg::GLRenderWindow2
{
public:
  TFGTest(int width, int height):
    Base{"Tree from Grid Test", width, height},
    _points{40000}
  {
    // do nothing
  }

protected:
  using Base = cg::GLRenderWindow2;
  using Grid = cg::tbgg::ControlGrid2f;
  using Points = PointArray<2>;
  using Tree = MyTree<Points>;
  using IndexList = cg::IndexList<int>;
  using CellIndex = typename Grid::CellIndex;
  using CellIterator = typename Tree::leaf_iterator;

  Points _points;
  cg::Reference<Tree> _tree;
  cg::Reference<Grid> _grid;
  cg::vec2f _p{};
  bool _showTree{true};
  bool _showGrid{};
  bool _pause{true};

  void buildTree();
  void setupGrid();

  void gui() override;
  void initialize() override;
  bool keyInputEvent(int, int, int) override;
  bool onMouseLeftPress(int, int) override;
  void renderScene() override;

  void drawTree();
  void drawGrid();

}; // TFGTest

inline void
TFGTest::setupGrid()
{
  using namespace cg::tbgg;

  _grid->clear();

  const auto gridSize = _grid->size();

  for (decltype(gridSize.y) y = 0; y < gridSize.y; ++y)
  {
    (*_grid)[CellIndex{0, y}] = CellType::SOLID;
    (*_grid)[CellIndex{gridSize.x - 1, y}] = CellType::SOLID;
  }
  for (decltype(gridSize.x) x = 0; x < gridSize.x; ++x)
  {
    (*_grid)[CellIndex{x, 0}] = CellType::SOLID;
    (*_grid)[CellIndex{x, gridSize.y - 1}] = CellType::SOLID;
  }
  for (decltype(gridSize.y) y = 1, h = (gridSize.y >> 2) * 3; y < h; ++y)
    for (decltype(gridSize.x) x = 1, w = (gridSize.x >> 2 * 1); x < w; ++x)
      (*_grid)[CellIndex{x, y}] = CellType::FLUID;
}

inline void
TFGTest::buildTree()
{
  const auto maxDepth = 7;
  const auto maxIndex = 1LL << maxDepth;
  const auto gridSize = CellIndex{maxIndex};
  const cg::Bounds2f bounds{{0, 0}, {2, 1}};

  _grid = new Grid{bounds, gridSize};
  _grid->bounds().print("Grid bounds:");
  _grid->size().print("Grid size:");
  setupGrid();
  _tree = new Tree{bounds, _points, maxDepth};
  _grid->handleInterface([&](const auto& cidx, auto)
    {
      _tree->addGhostPoint(_grid->bounds(cidx).center());
    });
  _tree->bounds().print("Tree bounds:");
  _tree->resolution().print("Tree resolution:");
  std::cout << "#Branches:" << _tree->branchCount() << '\n';
  std::cout << "#Leaves:" << _tree->leafCount() << '\n';
  g2()->setBounds(_tree->bounds());
}

void
TFGTest::initialize()
{
  Base::initialize();
  glEnable(GL_DEPTH_TEST);
  glEnable(GL_POLYGON_OFFSET_FILL);
  glPolygonOffset(1.0f, 1.0f);
  buildTree();
}

void
TFGTest::gui()
{
  ImGui::Begin("Controls");
  ImGui::Checkbox("Show Tree", &_showTree);
  ImGui::Checkbox("Show Grid", &_showGrid);
  ImGui::Separator();
  if (ImGui::Button("Rebuild Tree"))
    _tree->clear();
  ImGui::SameLine();
  if (ImGui::Button("Balance Tree"))
    _tree->balanceTree();
  ImGui::End();
}

bool
TFGTest::keyInputEvent(int key, int action, int mods)
{
  if (action != GLFW_RELEASE && mods == GLFW_MOD_ALT)
    switch (key)
    {
      case GLFW_KEY_P:
        _pause ^= true;
        return true;
      case GLFW_KEY_I:
        insertParticles(_points, 5);
        std::cout << "Points: " << _points.size() << '\n';
        return true;
      case GLFW_KEY_R:
        removeParticles(_points, 5 * 5);
        std::cout << "Points: " << _points.size() << '\n';
        return true;
    }
  return Base::keyInputEvent(key, action, mods);
}

inline void
TFGTest::drawGrid()
{
  using namespace cg;

  auto g2 = this->g2();

  g2->setPolygonMode(GLGraphics2::LINE);
  g2->setLineColor(Color::darkGray);
  for (auto e = _grid->cend(), cit = _grid->cbegin(); cit != e; ++cit)
  {
    auto b = _grid->bounds(cit.id());

    if (auto ct = int(*cit))
    {
      static Color cc[]
      {
        {},
        Color{0, 128, 255}, // FLUID
        Color{230, 115, 0}, // INTERFACE FLUID
        Color{51, 131, 51}, // INTERFACE EMPTY
        Color{134, 89, 45}, // SOLID 
      };

      g2->setPolygonMode(GLGraphics2::FILL);
      g2->setTriangleColor(cc[ct]);
      g2->drawBounds(b);
      g2->setPolygonMode(GLGraphics2::LINE);
    }
    g2->drawBounds(b);
  }
}

inline void
TFGTest::drawTree()
{
  using namespace cg;

  auto g2 = this->g2();

  g2->setPolygonMode(GLGraphics2::LINE);
  g2->setLineColor(Color::black);
  g2->setPointColor(Color::red);
  g2->drawBounds(_tree->bounds());
  for (auto e = _tree->leafEnd(), lit = _tree->leafBegin(); lit != e; ++lit)
  {
    if (auto c = lit.color())
    {
      static Color lc[]{{}, Color{0, 128, 255}, Color{230, 115, 0}};

      g2->setPolygonMode(GLGraphics2::FILL);
      g2->setTriangleColor(lc[c]);
      g2->drawBounds(_tree->bounds(lit));
      g2->setPolygonMode(GLGraphics2::LINE);
    }
    g2->drawBounds(_tree->bounds(lit));
    for (auto index : lit.data())
      g2->drawPoint(_points[index]);
  }
}

void
TFGTest::renderScene()
{
  glDisable(GL_DEPTH_TEST);
  if (_showGrid)
    drawGrid();
  if (_showTree)
    drawTree();

  auto g2 = this->g2();

  g2->setPointColor(cg::Color::black);
  g2->drawPoint(_p);
  glEnable(GL_DEPTH_TEST);
}

bool
TFGTest::onMouseLeftPress(int mx, int my)
{
  my = this->height() - my;
  _p = this->g2()->screenToWorld({float(mx), float(my)});
  if (_tree->addGhostPoint(_p))
    _grid->index(_p).print("Grid index:");
  return true;
}

int
tfgTest(int argc, char** argv)
{
  return cg::Application{new TFGTest{1280, 720}}.run(argc, argv);
}

#endif // __TFGTest_h
