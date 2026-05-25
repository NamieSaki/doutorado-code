//[]---------------------------------------------------------------[]
//|                                                                 |
//| Copyright (C) 2022, 2023 Paulo Pagliosa.                        |
//|                                                                 |
//| This software is provided 'as-is', without any express or       |
//| implied warranty. In no event will the authors be held liable   |
//| for any damages arising from the use of this software.          |
//|                                                                 |
//| Permission is granted to anyone to use this software for any    |
//| purpose, including commercial applications, and to alter it and |
//| redistribute it freely, subject to the following restrictions:  |
//|                                                                 |
//| 1. The origin of this software must not be misrepresented; you  |
//| must not claim that you wrote the original software. If you use |
//| this software in a product, an acknowledgment in the product    |
//| documentation would be appreciated but is not required.         |
//|                                                                 |
//| 2. Altered source versions must be plainly marked as such, and  |
//| must not be misrepresented as being the original software.      |
//|                                                                 |
//| 3. This notice may not be removed or altered from any source    |
//| distribution.                                                   |
//|                                                                 |
//[]---------------------------------------------------------------[]
//
// OVERVIEW: MIGWindow.cpp
// ========
// Source file for MIG main window.
//
// Author: Paulo Pagliosa
// Last revision: 30/07/2023

#include "MIGWindow.h"

namespace cg::mig
{ // begin namespace cg::mig


/////////////////////////////////////////////////////////////////////
//
// MIGWindow implementation
// =========
void
MIGWindow::render()
{
  if (_mig.state() != MIG::State::RUNNING)
    SceneWindow::render();
}

bool
MIGWindow::onMouseLeftPress(int x, int y)
{
  auto scene = this->scene();

  if (auto actor = scene->actor())
  {
    auto mapper = (ShapeMapper*)actor->mapper();

    if (auto vid = pickVertex(*mapper, x, y); vid > -1)
    {
      if (auto fc = FeatureClass::current)
        fc->meshVertexId = vid;
      _currentNode = actor;
      return true;
    }
  }
  return false;
}

void
MIGWindow::inspectFC(FeatureClass& fc)
{
  auto isCurrent = FeatureClass::current == &fc;
  auto isEnabled = fc.enabled;

  ImGui::sectionLabel("Feature Class");
  ImGui::Separator();
  ImGui::objectNameInput(fc);
  ImGui::SameLine();
  ImGui::Checkbox("##FC", &isEnabled);
  ImGui::Separator();
  ImGui::ColorPicker3("Color",
    (float*)&fc.color,
    ImGuiColorEditFlags_PickerHueWheel | ImGuiColorEditFlags_DisplayRGB);
  if (!isEnabled)
  {
    fc.meshVertexId = -1;
    isCurrent = false;
  }
  else
  {
    if (!fc.enabled)
      isCurrent = true;
    ImGui::Separator();
    ImGui::Checkbox("Current", &isCurrent);
  }
  if (isCurrent)
    FeatureClass::current = &fc;
  else if (FeatureClass::current == &fc)
    FeatureClass::current = nullptr;
  fc.enabled = isEnabled;
}

inline void
MIGWindow::fileMenu()
{
  static auto saved = true;

  if (ImGui::BeginMenu("File"))
  {
    if (ImGui::MenuItem("New Scene"))
      SceneWindowBase::newScene();
    if (ImGui::BeginMenu("Open"))
    {
      openSceneCommand();
      ImGui::EndMenu();
    }
    ImGui::Separator();
    if (ImGui::MenuItem("Save"))
      saved = saveScene();
    ImGui::Separator();
    if (ImGui::MenuItem("Exit", "Alt+F4"))
      shutdown();
    ImGui::EndMenu();
  }
  if (!saved)
    saved = !showErrorMessage("Unable to save unnamed or empty scene.");

}

inline void
MIGWindow::sceneMenu()
{
  if (ImGui::BeginMenu("Scene"))
  {
    auto scene = this->scene();

    if (ImGui::BeginMenu("Set Shape", _currentMeshFolder != nullptr))
    {
      setShapeCommand();
      ImGui::EndMenu();
    }
    ImGui::Separator();
    if (ImGui::MenuItem("Add Light"))
      addLightCommand();
    if (ImGui::MenuItem("Delete All Lights"))
      scene->removeLights();
    ImGui::Separator();
    if (ImGui::MenuItem("Add Feature Class"))
      addFeatureClassCommand();
    ImGui::Separator();
    if (ImGui::MenuItem("Delete Feature Points",
      nullptr,
      nullptr,
      scene->actor() && scene->featureClasses().size()))
      scene->deleteFeaturePoints();
    ImGui::EndMenu();
  }
}

void
MIGWindow::mainMenu()
{
  auto runMIG = false;

  if (ImGui::BeginMainMenuBar())
  {
    fileMenu();
    viewMenu();
    sceneMenu();
    ImGui::Separator();

    auto runFlag = scene()->actor() && _mig.state() == MIG::State::READY;

    if (ImGui::MenuItem("Run", nullptr, nullptr, runFlag))
      runMIG = true;
    if (auto fc = FeatureClass::current)
    {
      ImGui::Separator();
      ImGui::Text("Current Feature:");
      ImGui::SameLine();

      auto s = ImGui::GetTextLineHeight();
      auto p = ImGui::GetCursorScreenPos();

      p.y += 2;
      ImGui::GetWindowDrawList()->AddRectFilled(p,
        {p.x + s, p.y + s},
        ImGui::GetColorU32((ImVec4&)fc->color));
      ImGui::Dummy({s, s});
      ImGui::SameLine();
      ImGui::Text("%s", fc->name());
      if (auto vidx = fc->meshVertexId; vidx >= 0)
      {
        ImGui::SameLine();
        ImGui::Text("Vertex: %ld", vidx);
      }
    }
    ImGui::EndMainMenuBar();
  }
  if (runMIG)
    _mig.start(*this);
  if (_mig.state() != MIG::State::READY)
    showRunningDialog();
}

inline void
barInt(const char* label, int value, int max)
{
  ImGui::SliderInt(label, &value, 1, max, "%d", ImGuiSliderFlags_NoInput);
}

void
MIGWindow::showRunningDialog()
{
  ImGui::OpenPopup("Running MIG");

  auto wc = ImGui::GetMainViewport()->GetCenter();

  ImGui::SetNextWindowPos(wc, ImGuiCond_Appearing, {0.5f, 0.5f});
  if (ImGui::BeginPopupModal("Running MIG",
    nullptr,
    ImGuiWindowFlags_AlwaysAutoResize))
  {
    ImGui::inputText("Mesh", _mig.meshFilename());
    barInt("Total Meshes",
      _mig.meshFileIndex(),
      _currentMeshFolder->fileCount());
    barInt("View Point",
      _mig.viewPointIndex(),
      scene()->viewBall().viewPointCount());
    _mig.nextImage([this](auto image)
      {
        if (!_showPreview)
          return;

        constexpr auto x = 16;
        const auto w = ImGui::GetWindowWidth() - x;

        ImGui::SetCursorPosX(x >> 1);
        ImGui::Image(image, {w, w / aspectRatio(*this)}, {0, 1}, {1, 0});
      });
    ImGui::Separator();
    switch (_mig.state())
    {
      case MIG::State::RUNNING:
        if (ImGui::Button("Cancel"))
        {
          _mig.cancel();
          ImGui::CloseCurrentPopup();
        }
        break;
      case MIG::State::TERMINATED:
        if (ImGui::Button("Close"))
        {
          _mig.reset();
          ImGui::CloseCurrentPopup();
        }
        break;
    }
    ImGui::EndPopup();
  }
}

} // end namespace cg::mig
