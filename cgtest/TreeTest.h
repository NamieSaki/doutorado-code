#ifndef __TreeTest_h
#define __TreeTest_h

#define _COLORED_TREE

#include "graphics/Application.h"
#include "graphics/GLRenderWindow2.h"
#include "graphics/GLRenderWindow3.h"
#include "tbgg/CellToCellStencil.h"
#include "tbgg/CellToFaceStencil.h"
#include "tbgg/FaceToCellStencil.h"
#include "tbgg/FaceToParticleStencil.h"
#include "tbgg/ParticleToFaceStencil.h"
#include "PointArrayUtils.h"
//#include "RBF.h"
#include <bitset>

template <size_t D>
class TreeTestBase: public cg::GLRenderWindow<D>
{
public:
  enum class ST // stencil type
  {
    C2C,
    C2F,
    F2C,
    F2P,
    P2F
  };

  enum class DL // draw leaf mode
  {
    NONE,
    ALL,
    NOT_EMPTY
  };

  ST st = ST::C2C;
  DL dl = DL::ALL;

  TreeTestBase(int width, int height):
    Base{"TreeTest", width, height},
    _points{5000}
  {
    initParticles(_points, D == 2 ? 20 : 5);
    std::cout << "Points: " << _points.size() << '\n';
  }

protected:
  using Base = cg::GLRenderWindow<D>;

  struct Traits
  {
    using vec_type = cg::Vector<float, D>;
    using Points = PointArray<D>;
    using PointId = typename Points::PointId;
    using CellContent = float;
    using FaceContent = float;

  }; // Traits

  using Tree = cg::tbgg::TBGG<D, Traits>;
  using vec_type = typename Traits::vec_type;
  using IndexList = cg::IndexList<typename Traits::PointId>;
  using C2CStencil = cg::tbgg::CellToCellStencil<D, Traits>;
  using C2FStencil = cg::tbgg::CellToFaceStencil<D, Traits>;
  using F2CStencil = cg::tbgg::FaceToCellStencil<D, Traits>;
  using F2PStencil = cg::tbgg::FaceToParticleStencil<D, Traits>;
  using P2FStencil = cg::tbgg::ParticleToFaceStencil<D, Traits>;

  enum
  {
    POSITION,
    VELOCITY
  };

  typename Traits::Points _points;
  cg::Reference<Tree> _tree;
  cg::Reference<C2CStencil> _c2c;
  cg::Reference<C2FStencil> _c2f;
  cg::Reference<F2CStencil> _f2c;
  cg::Reference<F2PStencil> _f2p;
  cg::Reference<P2FStencil> _p2f;

  using CellIterator = typename Tree::CellIterator;

  CellIterator _tit;
  int _faceAxis{};
  vec_type _p{};
  bool _pause{true};
  float _h;

  virtual void buildTree();

  void printFaces() const;
  void infoWindow();

  void gui() override;
  void initialize() override;
  void update() override;
  bool keyInputEvent(int, int, int) override;

  void testStencil(CellIterator&);

}; // TreeTestBase

template <typename CellIterator>
inline void
printCell(const CellIterator& cit)
{
  if (cit.isNull())
    printf("<null>");
  else if constexpr (cit.dim() == 2)
    printf("<(%lld,%lld),%d>",
      cit.key().x,
      cit.key().y,
      cit.depth());
  else if constexpr (cit.dim() == 3)
    printf("<(%lld,%lld),%d>",
      cit.key().x,
      cit.key().y,
      cit.key().z,
      cit.depth());
}

template <size_t D>
inline void
TreeTestBase<D>::printFaces() const
{
  for (auto& face : _tree->faces())
  {
    printCell(face.cell(0));
    putchar(' ');
    printCell(face.cell(1));
    putchar('\n');
  }
}

template <size_t D>
inline void
TreeTestBase<D>::buildTree()
{
  _tree = Tree::New(Tree::computeBounds(_points), _points, 3, 7, 20);
  _tree->bounds().print("Bounds:");
  _tree->resolution().print("Resolution:");
  std::cout << "#Branches:" << _tree->branchCount() << '\n';
  std::cout << "#Leaves:" << _tree->leafCount() << '\n';
  /*
  if (auto lit = _tree->leafBegin(); !lit.isNull())
  {
    printf("#points:%zd\n", lit.data().size());
    printf("cell value:%g\n", lit.data().data());
    if (auto face = lit.data().face0(0))
    {
      face->data().print("face0(0) value");
      if (auto cit = face->cell(0); !cit.isNull())
        cit.key().print("face0(0)->cell(0) key");
    }
  }
  */
  //printFaces();
}

template <size_t D>
void
TreeTestBase<D>::initialize()
{
  Base::initialize();
  glEnable(GL_DEPTH_TEST);
  glEnable(GL_POLYGON_OFFSET_FILL);
  glPolygonOffset(1.0f, 1.0f);
  buildTree();
}

template <size_t D>
void
TreeTestBase<D>::gui()
{
  infoWindow();
}

template <size_t D>
inline void
TreeTestBase<D>::infoWindow()
{
  static auto axis = "XYZ";

  ImGui::Begin("Info");
  ImGui::Text("Stencil Type: %s",
    st == ST::C2C ? "Laplacian" :
    st == ST::C2F ? "Gradient" :
    st == ST::F2C ? "Divergence" :
    st == ST::F2P ? "Grid-Particle" : "Particle-Grid");
  ImGui::Text("Face Axis: %c", axis[_faceAxis]);
  ImGui::Separator();
  ImGui::Text("Draw Leaf Mode: %s",
    dl == DL::ALL ? "All" :
    dl == DL::NOT_EMPTY ? "Not Empty" : "None");
  ImGui::Separator();
  ImGui::Text("Alt+P: Start/Pause");
  ImGui::Text("Alt+I: Insert Particles");
  ImGui::Text("Alt+R: Remove Particles");
  ImGui::Text("Alt+T: Switch Stencil Type");
  ImGui::Text("Alt+X: Switch Face Axis");
  ImGui::Text("Alt+L: Switch Draw Leaf Mode");
  ImGui::End();
}

template <size_t D>
bool
TreeTestBase<D>::keyInputEvent(int key, int action, int mods)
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
      case GLFW_KEY_N:
        if (_tit.isNull() == false)
        {
          _tit.color() = 0;
          _tit++;
        }
        if (_tit.isNull())
          _tit = _tree->leafBegin();
        _tit.color() = 1;
        _tit.key().print("\n**Current leaf key: ");
        printf("**Current leaf depth: %d\n", _tit.depth());
        if constexpr (D == 3)
          testStencil(_tit);
        return true;
      case GLFW_KEY_T:
        if (st == ST::C2C)
          st = ST::C2F;
        else if (st == ST::C2F)
          st = ST::F2C;
        else if (st == ST::F2C)
          st = ST::F2P;
        else if (st == ST::F2P)
          st = ST::P2F;
        else
          st = ST::C2C;
        _c2c = nullptr;
        _c2f = nullptr;
        _f2c = nullptr;
        _f2p = nullptr;
        _p2f = nullptr;
        break;
      case GLFW_KEY_X:
        _faceAxis = (_faceAxis + 1) % D;
        _c2f = nullptr;
        _f2c = nullptr;
        _f2p = nullptr;
        _p2f = nullptr;
        break;
      case GLFW_KEY_L:
        if (dl == DL::NONE)
          dl = DL::ALL;
        else if (dl == DL::ALL)
          dl = DL::NOT_EMPTY;
        else
          dl = DL::NONE;
        break;
    }
  return Base::keyInputEvent(key, action, mods);
}

template <int D>
inline void
boxPointCollide(const cg::Bounds<float, D>& b,
  cg::Vector<float, D>& p,
  cg::Vector<float, D>& v)
{
  constexpr auto eps = 1e-3f;

  for (int i = 0; i < D; ++i)
    if (p[i] <= b.min()[i] + eps)
    {
      p[i] = b.min()[i] + eps;
      v[i] *= -1.0f;
    }
    else if (p[i] >= b.max()[i] - eps)
    {
      p[i] = b.max()[i] - eps;
      v[i] *= -1.0f;
    }
}

template <size_t D>
void
TreeTestBase<D>::update()
{
  if (_pause)
    return;

  const auto& b = _tree->bounds();
  auto dt = this->deltaTime() / 1000.f; // seconds
  auto ts = 3.0f; // time scale (constant for now)
  auto g = -0.05f; // gravity

  for (auto e = _points.end(), pit = _points.begin(); pit != e; ++pit)
  {
    auto& p = pit.template get<POSITION>();
    auto& v = pit.template get<VELOCITY>();

    v.y += g * dt;
    p += v * dt * ts;
    boxPointCollide(b, p, v);
  }
  _tree->rebuild();
  _tit = _tree->leafEnd();
}

void
printC2CKey(uint32_t key, int D)
{
  static const char* dn[]{"left", "right", "down", "up", "front", "back"};

  printf("key: %d\n", key);
  printf("depth: %d\n", key & 0b1111);
  for (int d = 0; d < D * 2; ++d)
  {
    auto db = (key >> (2 * d + 4)) & 0b11;
    printf("%s: %d (%s)\n", dn[d], db,
      db == 0b00 ? "no neighbors" :
      db == 0b01 ? "one neighbor at the same level" :
      db == 0b11 ? "one neighbor one level up" :
      D == 2 ? "two neighbors" : "four neighbors");
  }
}

template <int D>
void
printC2FKey(uint64_t key)
{
  constexpr auto bitsPerCell = 3 * (D * 2) + 4;
  const auto ones = std::bitset<bitsPerCell>().set();
  const auto k0 = uint32_t(key >> bitsPerCell);
  const auto k1 = uint32_t(key & ones.to_ulong());

  printf("key: %zd\n", key);
  printf("**Cell 0\n");
  printC2CKey(k0, D);
  printf("**Cell 1\n");
  printC2CKey(k1, D);
}

/*
template <typename Stencil>
inline void
laplacianWeights(Stencil* stencil)
{
  constexpr auto D = Stencil::dim;
  double weights[Stencil::Points::capacity()];

  auto n = cg::rbf::computeWeights(*stencil,
    cg::rbf::Cubic<D, double>(),
    cg::rbf::LaplacianOp<D, double>(),
    weights);

  printf("**Weigths (%d)\n", n);
  for (auto i = 0; i < n; ++i)
    printf("w[%d]: %g\n", i, weights[i]);
}
*/

template <size_t D>
void
TreeTestBase<D>::testStencil(CellIterator& lit)
{
  for (auto lit = _tree->leafBegin(); !lit.isNull(); ++lit)
    lit.color() = 0;
  if (!lit.isNull())
  {
    //lit.key().print("\n**Target leaf key: ");
    //printf("**Target leaf depth: %d\n", lit.depth());
    lit.color() = 1;
    switch (st)
    {
      case ST::C2C:
        if (_c2c == nullptr)
          _c2c = new C2CStencil{*_tree};
        _c2c->setTarget(lit);
        for (auto i = 0; i < C2CStencil::maxNeighbors(); ++i)
          if (auto& nit = _c2c->neighbor(i); !nit.isNull())
            nit.color() = 2;
        //laplacianWeights<C2CStencil>(_c2c);
        break;
      case ST::F2C:
        if (_f2c == nullptr)
        {
          _f2c = new F2CStencil{*_tree};
          _f2c->setAxis(_faceAxis);
        }
        _f2c->setTarget(lit);
        break;
      case ST::F2P:
        if (_f2p == nullptr)
        {
          _f2p = new F2PStencil{*_tree};
          _f2p->setAxis(_faceAxis);
        }
        _f2p->setTargetCell(lit);
        _f2p->setTargetPoint(_p);
        break;
      case ST::C2F:
      {
        if (_c2f == nullptr)
          _c2f = new C2FStencil{*_tree};

        auto d = (_faceAxis << 1) | 1;
        auto face = lit.data().face0(d);

        _c2f->setTarget(*face);
        for (auto i = 0; i < C2FStencil::maxNeighborCells(); ++i)
          if (auto& nit = _c2f->neighborCell(i); !nit.isNull())
            nit.color() = 2;
        printC2FKey<D>(_c2f->key());
        /*
        auto x = _c2f->points();

        for (auto n = x.size(), i = 0; i < n; ++i)
        {
          printf("x(%d):", i);
          x[i].print("");
        }
        */
        break;
      }
      case ST::P2F:
      {
        if (_p2f == nullptr)
          _p2f = new P2FStencil{*_tree};

        auto d = (_faceAxis << 1) | 1;
        auto face = lit.data().face0(d);

        _p2f->setTarget(*face);
        for (auto i = 0; i < P2FStencil::maxNeighborCells(); ++i)
          if (auto& nit = _p2f->neighborCell(i); !nit.isNull())
            nit.color() = 2;
        break;
      }
    }
  }
  else
  {
    _c2c = nullptr;
    _c2f = nullptr;
    _f2c = nullptr;
    _f2p = nullptr;
    _p2f = nullptr;
  }
}

template <typename Stencil, typename G>
inline void
draw(Stencil& stencil, G& g)
{
  using namespace cg;
  using vec_type = cg::Vector<float, Stencil::dim()>;

  auto t = vec_type{stencil.targetPoint()};
  auto x = stencil.points();

  glDisable(GL_DEPTH_TEST);
  g.setPointColor(Color::green);
  g.drawPoint(t);
  g.setPointColor(Color::blue);
  g.setLineColor(Color::black);
  for (auto n = x.size(), i = 0; i < n; ++i)
  {
    auto p = vec_type{x[i]};

    g.drawPoint(p);
    g.drawLine(t, p);
  }
  glEnable(GL_DEPTH_TEST);
}

template <size_t D> class TreeTest;

template <>
class TreeTest<2>: public TreeTestBase<2>
{
public:
  using Base = TreeTestBase<2>;
  using Base::TreeTestBase;

private:
  void buildTree() override;
  void renderScene() override;
  bool onMouseLeftPress(int, int) override;

  void drawTree();
  void drawStencil();

}; // TreeTest

using TreeTest2 = TreeTest<2>;

void
TreeTest2::buildTree()
{
  Base::buildTree();
  g2()->setBounds(_tree->bounds());
}

inline void
TreeTest2::drawTree()
{
  using namespace cg;

  auto g2 = this->g2();

  g2->setPolygonMode(GLGraphics2::LINE);
  g2->setLineColor(Color::black);
  g2->setPointColor(Color::red);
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
    if (dl == DL::ALL || dl == DL::NOT_EMPTY && lit.data().size() > 0)
      g2->drawBounds(_tree->bounds(lit));
    for (auto index : lit.data())
      g2->drawPoint(_points[index]);
  }
  /*
  const auto& p = _points[_points.size() - 1];
  IndexList nids;

  _tree->findNeighbors(p, 8, nids);
  glDisable(GL_DEPTH_TEST);
  g2->setLineColor(Color::black);
  g2->drawCircumference(p, 8);
  g2->setPointColor(Color::green);
  for (auto index : nids)
    g2->drawPoint(_points[index]);
  g2->setPointColor(Color::red);
  g2->drawPoint(p);
  glEnable(GL_DEPTH_TEST);
  */
  drawStencil();
}

void
TreeTest2::drawStencil()
{
  switch (st)
  {
    case ST::C2C:
      if (_c2c != nullptr)
        draw(*_c2c, *this->g2());
      break;
    case ST::C2F:
      if (_c2f != nullptr)
        draw(*_c2f, *this->g2());
      break;
    case ST::F2C:
      if (_f2c != nullptr)
        draw(*_f2c, *this->g2());
      break;
    case ST::F2P:
      if (_f2p != nullptr)
        draw(*_f2p, *this->g2());
      break;
    case ST::P2F:
      if (_p2f != nullptr)
        draw(*_p2f, *this->g2());
      break;
  }
}

void
TreeTest2::renderScene()
{
  drawTree();

  auto g2 = this->g2();

  glDisable(GL_DEPTH_TEST);
  g2->setPointColor(cg::Color::black);
  g2->drawPoint(_p);
  glEnable(GL_DEPTH_TEST);
}

bool
TreeTest2::onMouseLeftPress(int mx, int my)
{
  my = this->height() - my;
  _p = this->g2()->screenToWorld({float(mx), float(my)});
  if (!_pause)
    return false;

  auto lit = _tree->pickLeaf(_p);

  testStencil(lit);
  return true;
}

template <>
class TreeTest<3>: public TreeTestBase<3>
{
public:
  using Base = TreeTestBase<3>;
  using Base::TreeTestBase;

private:
  void buildTree() override;
  void renderScene() override;
  //bool onMouseDown(int, int) override;

  void drawTree();
  void drawStencil();

}; // TreeTest

using TreeTest3 = TreeTest<3>;

void
TreeTest3::buildTree()
{
  using namespace cg;

  Base::buildTree();

  const auto& b = _tree->bounds();
  auto s = b.size();
  auto h = math::max(s.x, s.y);
  auto d = h * tan(math::toRadians(camera()->viewAngle()));
  auto c = b.center();

  c.z += d + s.z / 2;
  camera()->setPosition(c);
}

void
TreeTest3::drawStencil()
{
  switch (st)
  {
    case ST::C2C:
      if (_c2c != nullptr)
        draw(*_c2c, *this->g3());
      break;
    case ST::C2F:
      if (_c2f != nullptr)
        draw(*_c2f, *this->g3());
      break;
    case ST::F2C:
      if (_f2c != nullptr)
        draw(*_f2c, *this->g3());
      break;
  }
}

inline void
TreeTest3::drawTree()
{
  using namespace cg;

  auto g3 = this->g3();

  g3->setPolygonMode(GLGraphics3::LINE);
  g3->setPointColor(Color::red);
  for (auto e = _tree->leafEnd(), lit = _tree->leafBegin(); lit != e; ++lit)
  {
    if (auto c = lit.color())
    {
      static Color lc[]{{}, Color{0, 128, 255}, Color{230, 115, 0}};

      g3->setLineColor(lc[c]);
      g3->drawBounds(_tree->bounds(lit));
    }
    if (dl == DL::ALL || dl == DL::NOT_EMPTY && lit.data().size() > 0)
    {
      g3->setLineColor(Color::darkGray);
      g3->drawBounds(_tree->bounds(lit));
    }
    for (auto index : lit.data())
      g3->drawPoint(_points[index]);
  }
  /*
  const auto& p = _points[_points.size() - 1];
  IndexList nids;

  _tree->findNeighbors(p, 8, nids);
  glDisable(GL_DEPTH_TEST);
  g3->setLineColor(Color::black);
  //g3->drawSphere(p, 8);
  g3->setPointColor(Color::green);
  for (auto index : nids)
    g3->drawPoint(_points[index]);
  g3->setPointColor(Color::red);
  g3->drawPoint(p);
  glEnable(GL_DEPTH_TEST);
  */
  drawStencil();
}

void
TreeTest3::renderScene()
{
  drawTree();
}

template <int D>
inline auto
treeTest(int argc, char** argv)
{
  return cg::Application{new TreeTest<D>{1280, 720}}.run(argc, argv);
}

#endif // __TreeTest_h
