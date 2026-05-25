#ifndef __PICWindowBase_h
#define __PICWindowBase_h

#include "graphics/GLFramebuffer.h"
#include "PICSolver.h"

namespace ImGui
{ // begin namespace ImGui

void
tooltip(const char* msg)
{
  TextDisabled("(?)");
  if (IsItemHovered())
  {
    BeginTooltip();
    PushTextWrapPos(ImGui::GetFontSize() * 35.0f);
    TextUnformatted(msg);
    PopTextWrapPos();
    EndTooltip();
  }
}

inline void
sectionLabel(const char* label)
{
  TextColored({1, 153.0f / 255, 51.0f / 255, 1}, "%s", label);
}

template <typename real>
inline void
vectorText(const char* label, const cg::Vector<real, 2>& v)
{
  Text("%s<%g,%g>", label, v.x, v.y);
}

template <typename real>
inline void
vectorText(const char* label, const cg::Vector<real, 3>& v)
{
  Text("%s<%g,%g,%g>", label, v.x, v.y, v.z);
}

inline bool
DragFloat(const char* label,
  double* value,
  double speed,
  double min,
  double max)
{
  auto temp = (float)*value;
  auto changed = DragFloat(label, &temp, (float)speed, (float)min, (float)max);

  *value = temp;
  return changed;
}

} // end namespace ImGui

namespace cg
{ // begin namespace cg

template <size_t D> class GLRenderWindow;

namespace sim
{ // begin namespace sim


/////////////////////////////////////////////////////////////////////
//
// PICWindowBase: PIC window base class
// =============
template <int D, typename real, typename index_t = int32_t>
class PICWindowBase: public cg::GLRenderWindow<D>
{
public:
  using Base = cg::GLRenderWindow<D>;
  using Solver = PICSolver<D, real, index_t>;

  using Base::width;
  using Base::height;

  Solver* solver() const
  {
    return _solver;
  }

protected:
  enum ShowGridMode
  {
    SHOW_NON_EMPTY_CELLS,
    SHOW_ALL_CELLS
  };

  bool showParticles{true};
  bool showGrid{true};
  ShowGridMode showGridMode{SHOW_NON_EMPTY_CELLS};

  PICWindowBase(const char* title, int width, int height):
    Base{title, width, height}
  {
    // TODO
  }

  void setSolver(const Solver* solver)
  {
    if (_solver != solver)
    {
      _solver = solver;
      _logFilename = std::string{this->argv(0)} + ".log";
    }
  }

  void initialize() override;
  void update() override;
  void render() override;
  bool keyInputEvent(int, int, int) override;
  void gui() override;

  void viewMenu();

  auto showAllCells() const
  {
    return showGridMode == SHOW_ALL_CELLS;
  }

  void invalidate()
  {
    _invalidFlag = true;
  }

  virtual void drawAttachments();

private:
  Reference<GLFramebuffer> _framebuffer;
  Reference<Solver> _solver;
  std::string _logFilename;
  int _useLog{1}; // 0:None 1:Terminal 2:File
  int _maxStepCount{1};
  bool _invalidFlag{true};
  bool _useLogFile{};

  bool scrollEvent(double, double) override;
  bool mouseMoveEvent(double, double) override;
  bool windowResizeEvent(int, int) override;

}; // PICWindowBase

inline auto
makeFramebuffer(int width, int height)
{
  fbo::Description d{(uint32_t)width, (uint32_t)height};

  d.attachDepthBuffer().attachColorBuffer(fbo::ColorAttachment::Color0);
  return GLFramebuffer::New(d);
}

template <int D, typename real, typename index_t>
void
PICWindowBase<D, real, index_t>::initialize()
{
  Base::initialize();
  _framebuffer = makeFramebuffer(width(), height());
}

template <int D, typename real, typename index_t>
void
PICWindowBase<D, real, index_t>::update() try
{
  static int stepCount;

  if (_solver != nullptr)
    if (_solver->advanceStep())
      if (_maxStepCount == 0)
        _invalidFlag = true;
      else if (++stepCount >= _maxStepCount)
      {
        _solver->pause(true); // TODO
        stepCount = 0;
        _invalidFlag = true;
      }
}
catch (const std::exception& e)
{
  _solver->pause(true);
  printf("\n**Error: %s\n", e.what());
}

template <int D, typename real, typename index_t>
void
PICWindowBase<D, real, index_t>::render()
{
  if (_invalidFlag)
  {
    _framebuffer->beginDraw();
    Base::render();
    _framebuffer->endDraw();
    _invalidFlag = false;
  }
  _framebuffer->copyToFramebuffer(0, 0, 0, width() - 1, height() - 1);
  drawAttachments();
}

template <int D, typename real, typename index_t>
bool
PICWindowBase<D, real, index_t>::keyInputEvent(int key, int action, int mods)
{
  if (_solver == nullptr || action == GLFW_RELEASE)
    return false;
  if (mods == GLFW_MOD_ALT)
    switch (key)
    {
      case GLFW_KEY_P:
      {
        auto paused = _solver->paused();

        _solver->pause(paused ^ true);
        if (!paused)
          _invalidFlag = true;
        return true;
      }
    }
  return _invalidFlag = Base::keyInputEvent(key, action, mods);
}

template <int D, typename real, typename index_t>
bool
PICWindowBase<D, real, index_t>::mouseMoveEvent(double xPos, double yPos)
{
  return _invalidFlag = Base::mouseMoveEvent(xPos, yPos);
}

template <int D, typename real, typename index_t>
bool
PICWindowBase<D, real, index_t>::scrollEvent(double xOffset, double yOffset)
{
  return _invalidFlag = Base::scrollEvent(xOffset, yOffset);
}

template <int D, typename real, typename index_t>
bool
PICWindowBase<D, real, index_t>::windowResizeEvent(int width, int height)
{
  _framebuffer->resize((uint32_t)width, (uint32_t)height);
  Base::windowResizeEvent(width, height);
  return _invalidFlag = true;
}

template <int D, typename real, typename index_t>
void
PICWindowBase<D, real, index_t>::drawAttachments()
{
  // do nothing
}

template <int D, typename real, typename index_t>
inline void
PICWindowBase<D, real, index_t>::viewMenu()
{
  auto changed = false;

  if (ImGui::BeginMenu("Options"))
  {
    changed |= ImGui::MenuItem("Show Particles", nullptr, &showParticles);
    changed |= ImGui::MenuItem("Show Grid", nullptr, &showGrid);
    if (showGrid)
    {
      ImGui::Separator();
      ImGui::sectionLabel("Grid");
      changed |= ImGui::RadioButton("Non-Empty Cells", (int*)&showGridMode, 0);
      changed |= ImGui::RadioButton("All Cells", (int*)&showGridMode, 1);
    }
    ImGui::EndMenu();
  }
  if (changed)
    invalidate();
}

template <int D, typename real, typename index_t>
void
PICWindowBase<D, real, index_t>::gui()
{
  if (ImGui::BeginMainMenuBar())
  {
    viewMenu();
    ImGui::EndMainMenuBar();
  }
  if (_solver == nullptr)
    return;
  ImGui::SetNextWindowSize({420, 300});
  ImGui::Begin("Simulation Control");
  ImGui::sectionLabel("Simulation State");
  ImGui::Text("Scene Name: %s", this->argv(0));
  ImGui::vectorText("Gravity: ", _solver->gravity);
  ImGui::Text("#Active Particles: %d", _solver->particles().activeCount());

  const auto tree = _solver->tree();

  ImGui::vectorText("Grid Resolution: ", tree->resolution());
  ImGui::Text("#Leaf Cells: %d", (int)tree->leafCount());
  ImGui::Text("Step: %d", (int)_solver->currentStep());
  ImGui::Text("Total Time: %.3g s", _solver->totalTime());
  ImGui::Separator();

  auto paused = _solver->paused();

  if (paused)
  {
    ImGui::DragInt("Steps to pause", &_maxStepCount, 10, 0, 1000);
    ImGui::SameLine();
    ImGui::tooltip("0: no pause");
  }
  ImGui::Checkbox("Paused (Alt+P)", &paused);
  _solver->pause(paused);
  /*
  if (paused)
    if (_solver->currentStep() > 0)
    {
      ImGui::SameLine();
      if (ImGui::Button("Restart"))
        restart();
    }
  */
  ImGui::Separator();
  ImGui::sectionLabel("Simulation Log");

  auto ul = _useLog;

  ImGui::RadioButton("None", &ul, 0);
  ImGui::SameLine();
  ImGui::RadioButton("Terminal", &ul, 1);
  ImGui::SameLine();
  ImGui::RadioButton("File", &ul, 2);
  ImGui::Text("Log Filename: %s", _logFilename.c_str());
  if (ul != _useLog)
    if (ul == 0)
      _solver->log.close();
    else if (ul == 1)
      _solver->log.open();
    else
      _solver->log.open(_logFilename.c_str());
  _useLog = ul;
  ImGui::End();
}

} // end namespace sim

template <typename Stencil, typename G>
inline void
draw(Stencil& stencil, G& g)
{
  using namespace cg;
  using vec_type = cg::Vector<float, Stencil::dim()>;

  auto t = vec_type{stencil.targetPoint()};
  auto x = stencil.points();

  //glDisable(GL_DEPTH_TEST);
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
  //glEnable(GL_DEPTH_TEST);
}

} // end namespace cg

#endif // __PICWindowBase_h
