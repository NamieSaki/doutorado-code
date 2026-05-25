#ifndef __PICWindow2_h
#define __PICWindow2_h

#define _COLORED_TREE

#include "geometry/PointQuadtree.h"
#include "graphics/GLRenderWindow2.h"
#include "ColorTable.h"
#include "PICDemos2.h"
#include "PICWindowBase.h"

namespace ImGui
{ // begin namespace ImGui

inline ImU32
toImU32(const cg::Color& c)
{
  return IM_COL32((int)(c.r * 255), (int)(c.g * 255), (int)(c.b * 255), 255);
}

} // end namespace ImGui

namespace cg::sim
{ // begin namespace cg::sim

template <int D, typename real> class PICWindow;


/////////////////////////////////////////////////////////////////////
//
// PICWindow2: 2D PIC window class
// ==========
template <typename real>
class PICWindow<2, real> final: public PICWindowBase<2, real>
{
public:
  using Base = PICWindowBase<2, real>;

  PICWindow(int width, int height):
    Base{"TBGG Fluid (2D) v1.0", width, height}
  {
    // do nothing
  }

private:
  using Solver = typename Base::Solver;
  using Tree = typename Solver::Tree;
  using Face = typename Solver::Face;
  using ColorTable = cg::ColorTable<256>;
  using Traits = typename Solver::Traits;
  using C2CStencil = tbgg::CellToCellStencil<2, Traits>;
  using F2CStencil = tbgg::FaceToCellStencil<2, Traits>;
  using C2FStencil = tbgg::CellToFaceStencil<2, Traits>;
  using F2PStencil = tbgg::FaceToParticleStencil<2, Traits>;
  using P2FStencil = tbgg::ParticleToFaceStencil<2, Traits>;

  enum class ColorMode: int
  {
    CLASS, // liquid, air, etc.
    PRESSURE
  };

  enum class StencilType: int // stencil type
  {
    C2C,
    F2C,
    C2F,
    F2P,
    P2F
  };

  cg::Reference<ColorTable> _colorTable;
  ColorMode _colorMode{ColorMode::CLASS};
  bool _coloredCells{true};
  bool _coloredParticles{};
  bool _showFluidCells{};
  bool _showFluidFaces{};
  StencilType _stencilType{StencilType::C2C};
  Reference<C2CStencil> _c2c;
  Reference<F2CStencil> _f2c;
  Reference<C2FStencil> _c2f;
  Reference<F2PStencil> _f2p;
  Reference<P2FStencil> _p2f;
  int _pid;
  size_t _debugStep{};

  template <typename S>
  static void printTargetCellInfo(const S* stencil)
  {
    if (!stencil)
    {
      ImGui::Text("Target:");
      ImGui::SameLine();
      ImGui::tooltip("Select Target Fluid Cell");
      return;
    }

    auto& data = stencil->targetCell().data();

    ImGui::Text("Target Id: %d", data.data().id);
    ImGui::Text("Target Pressure: %g", data.data().pressure);
    ImGui::Text("Target Points: %d", (int)data.size());
  }

  template <typename S>
  static void printTargetFaceInfo(const S* stencil)
  {
    if (!stencil)
    {
      ImGui::Text("Target:");
      ImGui::SameLine();
      ImGui::tooltip("Select Target Fluid Face");
      return;
    }

    auto face = stencil->targetFace();

    ImGui::Text("Target Velocity (%s): %g",
      face->axis() == 0 ? "X" : "Y",
      face->data());
  }

  static void setAxis(tbgg::FaceToCellStencilBase<2, Traits>* stencil)
  {
    if (stencil)
    {
      auto d = stencil->axis();

      ImGui::Text("Axis: ");
      ImGui::SameLine();
      ImGui::RadioButton("X", &d, 0);
      ImGui::SameLine();
      ImGui::RadioButton("Y", &d, 1);
      stencil->setAxis(d);
    }
  }

  void printTargetParticleInfo()
  {
    if (!_f2p)
    {
      ImGui::Text("Target:");
      ImGui::SameLine();
      ImGui::tooltip("Select Target Particle");
      return;
    }

    const auto& particles = this->solver()->particles();
    const auto& p = particles.position(_pid);

    ImGui::vectorText("Target Position: ", particles.position(_pid));
    ImGui::vectorText("Target Velocity: ", particles.velocity(_pid));
  }

  static void printWeights(C2CStencil& c2c)
  {
    constexpr auto size = C2CStencil::Points::capacity();
    double weights[size];
    auto& cell = c2c.targetCell();
    auto cid = cell.data().data().id;
    double s{};

    if (c2c.regular())
    {
      auto& tree = c2c.tree();
      auto cellSize = tree.bounds(cell).size();

      rbf::computeFDLaplacianWeights(cellSize, weights);
      printf("**C2C Stencil (cell:%d, regular)\n", cid);
      for (int k = 0; k < 5; s += weights[k++])
        printf("  w[%d]:%g\n", k, weights[k]);
    }
    else
    {
      auto n = rbf::computeWeights(c2c,
        rbf::PHS5<2, double>{},
        rbf::Laplacian<2, double>{},
        rbf::PolyBasis<2, double, 2>{},
        weights);

      printf("**C2C Stencil (cell:%d, size:%d)\n", cid, n);
      for (int k = 0; k < n; s += weights[k++])
        printf("  w[%d]:%g\n", k, weights[k]);
    }
    printf("  Sum:%g\n", s);
  }

  static void printWeights(F2CStencil& f2c)
  {
    constexpr auto size = F2CStencil::Points::capacity();
    double weights[size];
    auto& cell = f2c.targetCell();
    auto cid = cell.data().data().id;
    auto axis = f2c.axis();
    double div{};

    for (int d = 0; d < 2; ++d)
    {
      f2c.setAxis(d);

      double s{};
      auto n = rbf::computeWeights(f2c,
        rbf::PHS3<2, double>{},
        rbf::Derivative<2, double>{d},
        rbf::PolyBasis1<2, double>{},
        weights);

      printf("**F2C Stencil (cell:%d, axis:%d size:%d)\n", cid, d, n);
      for (int k = 0; k < n; s += weights[k++])
      {
        auto v = f2c.neighbor(k).face->data();

        div += weights[k] * v;
        printf("  w[%d]:%g v[%d]:%g\n", k, weights[k], k, v);
      }
      printf("  Sum:%g\n", s);
    }
    f2c.setAxis(axis);
    printf("  Div:%g\n", div);
  }

  void initialize() override
  {
    Base::initialize();
    if (this->argc() > 0)
      if (auto solver = PICDemos<2, real>::solver(this->argv(0)))
        setSolver(solver);
    _colorTable = ColorTable::jet();
  }

  void update() override
  {
    Base::update();
    if (auto solver = this->solver())
      if (auto s = solver->currentStep(); s > _debugStep)
    {
        _c2c = nullptr;
        _f2c = nullptr;
        _c2f = nullptr;
        _f2p = nullptr;
        _p2f = nullptr;
        _debugStep = s;
    }
  }

  void renderScene() override
  {
    drawTree();
  }

  void drawAttachments() override
  {
    drawStencil();
  }

#ifdef _RUN_GRANULAR
  void granularGui()
  {
    auto solver = this->solver();

    ImGui::SetNextWindowSize({300, 200});
    ImGui::Begin("Granular Settings");
    ImGui::sectionLabel("Particles");
    if (ImGui::Checkbox("Colored Particles (Y)", &_coloredParticles))
    {
      if (_coloredParticles)
      {
        const auto& b = solver->tree()->bounds();
        _colorTable->setScalarRange(b.min().y, b.max().y);
      }
      this->invalidate();
    }

    auto m = solver->particleMass();

    if (ImGui::DragFloat("Mass", &m, 0.01f, 0.01f, 1))
      solver->setParticleMass(m);
    ImGui::Separator();
    ImGui::sectionLabel("Parameters");
    ImGui::DragFloat("Spring", &solver->spring, 0.01f, 0.01f, 1);
    ImGui::DragFloat("Damping", &solver->damping, 0.01f, 0.01f, 1);
    ImGui::DragFloat("Shear", &solver->shear, 0.01f, 0.01f, 1);
    ImGui::End();
  }
#endif // _RUN_GRANULAR

  void gui() override
  {
    auto solver = this->solver();

    if (!solver)
      return;

    auto changed = false;

    Base::gui();
    ImGui::SetNextWindowSize({420, 380});
    ImGui::Begin("Debug");
    ImGui::sectionLabel("Grid Cells");
    changed |= ImGui::Checkbox("Colored Cells", &_coloredCells);

    const auto& di = solver->debugInfo;

    if (_coloredCells)
    {
      _showFluidCells = _showFluidFaces = false;
      changed |= ImGui::RadioButton("Class", (int*)&_colorMode, 0);
      changed |= ImGui::RadioButton("Pressure", (int*)&_colorMode, 1);
      if (_colorMode == ColorMode::PRESSURE)
        _colorTable->setScalarRange(di.minPressure, di.maxPressure);

      const auto drawList = ImGui::GetWindowDrawList();
      const auto cp = ImGui::GetCursorScreenPos();
      const auto sx = ImGui::CalcItemWidth();
      constexpr auto sy = 32.0f;
      constexpr auto ctSamples = 8;
      const auto dx = sx / ctSamples;
      const auto dk = _colorTable->size() / ctSamples;
      const auto y2 = cp.y + sy;
      auto x1 = cp.x;

      for (int i = 0, k = 0; i < ctSamples; ++i, k += dk)
      {
        auto c1 = ImGui::toImU32((*_colorTable)[k]);
        auto c2 = ImGui::toImU32((*_colorTable)[k + dk - 1]);
        auto x2 = x1 + dx;

        drawList->AddRectFilledMultiColor({x1, cp.y},
          {x2, y2},
          c1,
          c2,
          c2,
          c1);
        x1 = x2;
      }
      ImGui::SetCursorScreenPos({x1 + 4,
        cp.y + (sy - ImGui::GetTextLineHeight()) / 2});
      ImGui::TextUnformatted("Color Table");
      ImGui::SetCursorScreenPos({cp.x, y2 + 4});
    }
    ImGui::Text("Min Pressure: %g", di.minPressure);
    ImGui::Text("Max Pressure: %g", di.maxPressure);
    changed |= ImGui::Checkbox("Show Fluid Cells", &_showFluidCells);
    ImGui::Separator();
    ImGui::sectionLabel("Grid Faces");
    changed |= ImGui::Checkbox("Show Fluid Faces", &_showFluidFaces);
    if (_showFluidCells || _showFluidFaces)
      _coloredCells = false;
    ImGui::Separator();
    ImGui::sectionLabel("Stencils");

    static const char* stencilNames[]
    {
      "Cell To Cell",
      "Face To Cell",
      "Cell To Face",
      "Face To Particle",
      "Particle To Face"
    };
    auto st = (int)_stencilType;

    if (ImGui::BeginCombo("Stencil Type", stencilNames[st]))
    {
      for (auto i = 0; i < 5; ++i)
      {
        auto selected = st == i;

        if (ImGui::Selectable(stencilNames[i], selected))
          setStencilType((StencilType)i);
        if (selected)
          ImGui::SetItemDefaultFocus();
      }
      ImGui::EndCombo();
    }
    switch (_stencilType)
    {
      case StencilType::C2C:
        printTargetCellInfo<C2CStencil>(_c2c);
        break;
      case StencilType::F2C:
        printTargetCellInfo<F2CStencil>(_f2c);
        setAxis(_f2c);
        break;
      case StencilType::C2F:
        printTargetFaceInfo<C2FStencil>(_c2f);
        break;
      case StencilType::P2F:
        printTargetFaceInfo<P2FStencil>(_p2f);
        break;
      case StencilType::F2P:
        printTargetParticleInfo();
        setAxis(_f2p);
    }
    ImGui::End();
    if (changed)
      this->invalidate();
#ifdef _RUN_GRANULAR
    granularGui();
#endif // _RUN_GRANULAR
  }

  bool onMouseLeftPress(int mx, int my) override
  {
    auto solver = this->solver();

    if (!solver || !solver->paused())
      return false;
    my = this->height() - my;

    using vec_type = typename Solver::vec_type;

    auto p = vec_type{this->g2()->screenToWorld({float(mx), float(my)})};
    auto cell = solver->tree()->pickLeaf(p);

    auto pickFluidFace = [](const auto& tree,
      const auto& cell,
      const auto& p,
      float eps = 1e-5f) -> Face*
    {
      for (int d = 0; d < 4; ++d)
      {
        auto faces = cell.data().faces(d);

        for (size_t k = 0; k < faces.size(); ++k)
          if (auto face = faces[k]; face && Solver::fluidFace(*face))
            if ((tree.faceCenter(*face) - p).squaredNorm() < eps)
              return face;
      }
      return nullptr;
    };

    auto pickNearestPoint = [](const auto& solver,
      const auto& cell,
      const auto& p)
    {
      const auto& particles = solver.particles();
      auto min = math::Limits<real>::inf();
      auto nid = -1;

      for (auto pid : cell.data())
        if (auto d = (particles[pid] - p).squaredNorm(); d < min)
        {
          min = d;
          nid = pid;
        }
      return nid;
    };

    if (!cell.isNull() && Solver::fluidCell(cell))
    {
      auto& tree = *solver->tree();

      switch (_stencilType)
      {
        case StencilType::C2C:
          if (_c2c == nullptr)
            _c2c = new C2CStencil{tree};
          _c2c->setTarget(cell);
          printWeights(*_c2c);
          break;
        case StencilType::F2C:
          if (_f2c == nullptr)
            _f2c = new F2CStencil{tree};
#ifdef _TEMP_CODE
          _f2c->setTarget(cell, Solver::fluidFace, Solver::fluidCell);
#else
          _f2c->setTarget(cell);/*, [](auto& face)
            {
              return Solver::fluidFace(face);
            });*/
#endif // _TEMP_CODE
          printWeights(*_f2c);
          break;
        case StencilType::C2F:
          if (auto face = pickFluidFace(tree, cell, p))
          {
            if (_c2f == nullptr)
              _c2f = new C2FStencil{tree};
            _c2f->setTarget(*face);
          }
          break;
        case StencilType::P2F:
          if (auto face = pickFluidFace(tree, cell, p))
          {
            if (_p2f == nullptr)
              _p2f = new P2FStencil{tree};
            _p2f->setTarget(*face);
          }
          break;
        case StencilType::F2P:
          if (auto nid = pickNearestPoint(*solver, cell, p); nid != -1)
          {
            if (_f2p == nullptr)
              _f2p = new F2PStencil{tree};
#ifdef _TEMP_CODE
            _f2p->setTargetCell(cell, Solver::fluidFace, Solver::fluidCell);
#else
            _f2p->setTargetCell(cell);
#endif // _TEMP_CODE
            _f2p->setTargetPoint(solver->particles()[_pid = nid]);
          }
      }
    }
    return true;
  }

  void setSolver(Solver* solver)
  {
    Base::setSolver(solver);
    if (solver != nullptr)
    {
      const auto& tb = solver->tree()->bounds();
      this->g2()->setBounds({vec2f{tb.min()}, vec2f{tb.max()}});
    }
  }

  void drawTree();
  void drawStencil();

  void setStencilType(StencilType);

}; // PICWindow2

template <typename real>
inline void
PICWindow<2, real>::drawTree()
{
  auto solver = this->solver();

  if (!solver)
    return;

  const auto& particles = solver->particles();
  auto tree = solver->tree();
  auto g2 = this->g2();

  g2->setLineColor(Color::black);
  g2->setPolygonMode(GLGraphics2::LINE);
  g2->drawBounds(tree->bounds());
  for (auto e = tree->leafEnd(), lit = tree->leafBegin(); lit != e; ++lit)
  {
    if (this->showGrid && (this->showAllCells() || !Tree::emptyCell(lit)))
    {
      auto bounds = tree->bounds(lit);

      if (int pFlag, c; _coloredCells &&
        ((pFlag = _colorMode == ColorMode::PRESSURE)
          || (c = lit.color()) != 0))
      {
        static Color lc[]{
          {},
          Color{0, 128, 255}, // blue
          Color{230, 115, 0}, // orange
          Color{51, 131, 51}, // green
          Color{134, 89, 45}  // brown
        };

        g2->setPolygonMode(GLGraphics2::FILL);
        g2->setTriangleColor(!pFlag ? lc[c] : 
          _colorTable->map(lit.data().data().pressure));
        g2->drawBounds(bounds);
        g2->setPolygonMode(GLGraphics2::LINE);
      }
      else
      {
        if (_showFluidCells && Solver::fluidCell(lit))
        {
          g2->setPointColor(Color::blue);
          g2->drawPoint(bounds.center());
        }
      }
      g2->drawBounds(bounds);
    }
    if (this->showParticles)
    {
      g2->setPointColor(Color::red);
      for (auto index : lit.data())
      {
        const auto& p = particles[index];

        if (_coloredParticles)
          g2->setPointColor(_colorTable->map(p.y));
        g2->drawPoint(p);
      }
    }
  }
  if (!_showFluidFaces)
    return;
  g2->setPointColor(Color::green);
  for (auto& face : tree->faces())
    if (Solver::fluidFace(face))
      g2->drawPoint(tree->faceCenter(face));
}

template <typename real>
inline void
PICWindow<2, real>::drawStencil()
{
  switch (_stencilType)
  {
    case StencilType::C2C:
      if (_c2c != nullptr)
        draw(*_c2c, *this->g2());
      break;
    case StencilType::C2F:
      if (_c2f != nullptr)
        draw(*_c2f, *this->g2());
      break;
    case StencilType::F2C:
      if (_f2c != nullptr)
        draw(*_f2c, *this->g2());
      break;
    case StencilType::F2P:
      if (_f2p != nullptr)
        draw(*_f2p, *this->g2());
      break;
    case StencilType::P2F:
      if (_p2f != nullptr)
        draw(*_p2f, *this->g2());
      break;
  }
}

template <typename real>
inline void
PICWindow<2, real>::setStencilType(StencilType st)
{
  if (_stencilType != st)
  {
    _c2c = nullptr;
    _f2c = nullptr;
    _c2f = nullptr;
    _f2p = nullptr;
    _p2f = nullptr;
    _stencilType = st;
  }
}

} // end namespace cg::sim

#endif // __PICWindow2_h
