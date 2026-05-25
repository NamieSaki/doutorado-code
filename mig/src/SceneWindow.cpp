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
// OVERVIEW: SceneWindow.cpp
// ========
// Source file for MIG scene window.
//
// Author: Paulo Pagliosa
// Last revision: 30/07/2023

#include "graphics/Application.h"
#include "SceneWindow.h"

namespace cg::mig
{ // begin namespace cg::mig


/////////////////////////////////////////////////////////////////////
//
// SceneWindow implementation
// ===========
void
SceneWindow::beginInitialize()
{
  constexpr auto ffn = "assets/fonts/Roboto-Regular.ttf";
  auto fonts = ImGui::GetIO().Fonts;

  fonts->AddFontFromFileTTF((Application::baseDirectory() + ffn).c_str(), 16);
  _rootMeshFolder = AssetFolder::New("meshes/", ".obj");
  _sceneFolder = AssetFolder::New("scenes/");
  Assets::initialize();
}

SceneBase*
SceneWindow::makeScene()
{
  auto scene = Scene::New();

  scene->backgroundColor = Color::black;
  _nextFC = int(scene->featureClasses().size());
  _currentMeshFolder = nullptr;
  _currentNode = scene;
  return scene;
}

bool
SceneWindow::saveScene()
{
  auto scene = this->scene();

  if (*scene->name() == 0 || _currentMeshFolder == nullptr)
    return false;

  auto& scenePath = _sceneFolder->path();

  fs::create_directories(scenePath);

  auto filename = (scenePath / scene->name()).string();
  auto os = fopen(filename.c_str(), "w");

  if (nullptr == os)
    return false;
#ifdef _DEBUG
  printf("**Saving scene '%s'...\n", filename.c_str());
#endif // _DEBUG
  fprintf(os, "# Mesh folder\n");
  fprintf(os, "%s\n", _currentMeshFolder->name());
  fprintf(os, "# Mesh file\n");
  fprintf(os, "%s\n", scene->meshName());
  {
    const auto& vb = scene->viewBall();

    fprintf(os, "# VB subdivision/scale/angle/view point\n");
    fprintf(os,
      "%d %g %g %d\n",
      vb.subdivision(),
      vb.scale(),
      vb.camera()->viewAngle(),
      vb.currentViewPointIndex());
  }
  {
    const auto& fcs = scene->featureClasses();

    fprintf(os, "# Number of FCs/Feature point size\n");
    fprintf(os, "%d %d\n", int(fcs.size()), FeaturePoint::size);
    fprintf(os, "# For each FC:\n# Name\n# Color\n# Enabled\n# Vertex ID\n");
    for (auto& fc : fcs)
      fprintf(os,
        "%s\n%g %g %g\n%d\n%ld\n",
        fc.name(),
        fc.color.r, fc.color.g, fc.color.b,
        fc.enabled,
        fc.meshVertexId);
  }
  fprintf(os, "# Image height/aspect\n");
  fprintf(os, "%d %d\n", scene->imageHeight(), (int)scene->imageAspect);
  fclose(os);
  _sceneFolder->addFile(scene->name());
  return true;
}

void
SceneWindow::openScene(const AssetFile& file)
{
  auto filename = (_sceneFolder->path() / file.name()).string();
  auto is = fopen(filename.c_str(), "r");

  if (nullptr == is)
    return;
#ifdef _DEBUG
  printf("**Opening scene '%s'...\n", filename.c_str());
#endif // _DEBUG

  Reference<Scene> scene{Scene::New(file.filename().c_str())};
  constexpr auto maxLen = 1024;
  char line[maxLen];
  auto skipComments = [&]()
  {
    do
      (void)fscanf(is, "%[^\n]", line), fgetc(is);
    while (*line == '#');
  };
  auto meshFolder = _rootMeshFolder;

  skipComments();
  {
    fs::path path{line};
    auto p = path.begin();

    assert(*p == meshFolder->filename());
    while (path.end() != ++p)
      if (auto s = p->string(); !s.empty())
      {
        meshFolder = meshFolder->findFolder(s.c_str());
        assert(meshFolder != nullptr);
      }
  }
  skipComments();

  std::string meshName{line};

  skipComments();
  {
    int subdivision, vpIdx;
    float scale, angle;

    (void)sscanf(line,
      "%d %g %g %d\n",
      &subdivision,
      &scale,
      &angle,
      &vpIdx);

    auto& vb = scene->viewBall();

    vb.setSubdivision(subdivision);
    vb.setScale(scale);
    vb.camera()->setViewAngle(angle);
    vb.setCurrentViewPoint(vpIdx);
  }
  scene->featureClasses().clear();
  skipComments();

  int n;

  (void)sscanf(line, "%d %d\n", &n, &FeaturePoint::size);
  skipComments();
  for (int i = 0; i < n; ++i)
  {
    Color c;

    (void)fscanf(is, "%g %g %g\n", &c.r, &c.g, &c.b);
    c.a = 1;

    FeatureClass fc{line, c};
    int enabled;

    (void)fscanf(is, "%d\n", &enabled);
    fc.enabled = enabled;
    (void)fscanf(is, "%ld\n", &fc.meshVertexId);
    scene->addFeatureClass(fc);
    skipComments();
  }
  skipComments();
  {
    int height, aspect;

    (void)sscanf(line, "%d %d\n", &height, &aspect);
    scene->setImageHeight(height);
    scene->imageAspect = Scene::ImageAspect(aspect);
  }
  fclose(is);
  scene->backgroundColor = Color::black;
  _nextFC = int(scene->featureClasses().size());
  _currentMeshFolder = meshFolder;
  _currentNode = scene;
  editor()->setScene(*scene);
  loadMesh(meshName.c_str());
}

inline void
SceneWindow::renderVB()
{
  if (auto& vb = scene()->viewBall(); vb.visible)
    vb.mapper()->render(*editor());
}

void
SceneWindow::render()
{
  auto editor = this->editor();

  SceneWindowBase::render();
  if (auto actor = scene()->actor())
  {
    renderVB();
    if (actor == _currentNode)
    {
      auto& t = ((ShapeMapper*)actor->mapper())->transform;
      editor->drawTransform(t.position(), t.rotation());
      return;
    }
  }
  if (auto light = _currentNode.as<Light>())
  {
    editor->drawLight(*light);
    editor->drawTransform(light->position(), light->rotation());
  }
  else if (auto vb = &scene()->viewBall(); _showPreview && _currentNode == vb)
  {
    auto& camera = *vb->camera();

    // preview() first to set the aspect raio
    preview(camera);
    if (vb->visible)
      editor->drawCamera(camera);
  }
}

void
SceneWindow::drawAttachments()
{
  auto editor = this->editor();

  glDisable(GL_DEPTH_TEST);
  editor->setPointSize(float(FeaturePoint::size));
  scene()->handleFeaturePoints(*editor, [editor](auto fp)
    {
      editor->setPointColor(fp.fc.color);
      editor->drawPoint(fp.position);
    });
  glEnable(GL_DEPTH_TEST);
}

bool
SceneWindow::onKeyPress(int key, int)
{
  if (key != GLFW_KEY_F || _currentNode.as<Scene>())
    return false;

  vec3f p;

  if (auto actor = _currentNode.as<Actor>())
    p = actor->mapper()->bounds().center();
  else
    p = _currentNode.as<Light>()->position();

  auto editor = this->editor();
  auto camera = editor->camera();
  auto d = camera->viewPlaneNormal();

  // TODO: set view angle/height and distance
  camera->setPosition(p + d * editor->orbitDistance());
  return true;
}

void
SceneWindow::loadMesh(const char* filename)
{
  auto scene = this->scene();

  if (scene->loadAndSetMesh(filename))
  {
    auto camera = editor()->camera();

    camera->setDefaultView(width() / float(height()));

    const auto& b = scene->shapeBounds();
    auto p = b.center();
    auto s = b.size();
    auto d = math::max(s.x, s.y);

    p.z += d * std::numbers::sqrt3_v<float> + s.z / 2;
    camera->setPosition(p);
  }
}

inline auto
minarg(float x, float y, float z)
{
  if (x < y)
  {
    if (x < z)
      return 0;
  }
  else if (y < z)
    return 1;
  return 2;
}

long
SceneWindow::pickVertex(const ShapeMapper& mapper, const Ray3f& ray) const
{
  Intersection hit;

  if (!mapper.primitive()->intersect(ray, hit))
    return -1;

  auto p = ray(hit.distance);
  const auto& t = mapper.transform;
  const auto& m = mapper.mesh()->data();
  auto vidx = m.triangles[hit.triangleIndex].v;
  auto t0 = (p - t.transform(m.vertices[vidx[0]])).squaredNorm();
  auto t1 = (p - t.transform(m.vertices[vidx[1]])).squaredNorm();
  auto t2 = (p - t.transform(m.vertices[vidx[2]])).squaredNorm();

  return vidx[minarg(t0, t1, t2)];
}

void
SceneWindow::openSceneCommand()
{
  if (ImGui::BeginListBox("##SceneList",
    ImVec2{180, 8 * ImGui::GetTextLineHeightWithSpacing()}))
  {
    for (auto& file : _sceneFolder->files())
      if (ImGui::Selectable(file->filename().c_str()))
      {
        openScene(*file);
        ImGui::CloseCurrentPopup();
      }
    ImGui::EndListBox();
  }
}

void
SceneWindow::setShapeCommand()
{
  if (ImGui::BeginListBox("##MeshList",
    ImVec2{180, 8 * ImGui::GetTextLineHeightWithSpacing()}))
  {
    for (auto& file : _currentMeshFolder->files())
      if (ImGui::Selectable(file->filename().c_str()))
      {
        loadMesh(file->name());
        ImGui::CloseCurrentPopup();
      }
    ImGui::EndListBox();
  }
}

void
SceneWindow::addFeatureClassCommand()
{
  auto fc = FeatureClass{"", Color::black};

  fc.setName("FC %d", ++_nextFC);
  scene()->addFeatureClass(fc);
}

void
SceneWindow::viewMenu()
{
  if (ImGui::BeginMenu("View"))
  {
    ImGui::MenuItem("Scene Window", nullptr, &_showHierarchy);
    ImGui::MenuItem("Inspector Window", nullptr, &_showInspector);
    ImGui::MenuItem("Editor View Settings", nullptr, &_showEditorView);
    ImGui::MenuItem("Assets Window", nullptr, &_showAssets);
    ImGui::EndMenu();
  }
}

bool
SceneWindow::treeNode(graph::SceneNode node, ImGuiTreeNodeFlags flags)
{
  if (node == _currentNode)
    flags |= ImGuiTreeNodeFlags_Selected;

  auto open = ImGui::TreeNodeEx(node, flags, "%s", node->name());

  if (ImGui::IsItemClicked())
    _currentNode = node;
  return open;
}

inline void
SceneWindow::treeFC(FeatureClass* fc, ImGuiTreeNodeFlags flags, float s)
{
  if (s > 0)
  {
    auto p = ImGui::GetCursorScreenPos();

    p.x += 4;
    ImGui::GetWindowDrawList()->AddRectFilled(p,
      {p.x + s, p.y + s},
      ImGui::GetColorU32((ImVec4&)fc->color));
    ImGui::Dummy({s, s});
    ImGui::SameLine();
  }
  if (!fc->enabled)
    ImGui::PushStyleColor(ImGuiCol_Text, (ImVec4&)Color::darkGray);
  treeNode(fc, flags);
  if (!fc->enabled)
    ImGui::PopStyleColor();
}

bool
SceneWindow::deleteNodePopup()
{
  auto deleted = false;

  if (_modifiable && ImGui::BeginPopupContextItem())
  {
    if (ImGui::MenuItem("Delete###DeleteNode"))
    {
      _currentNode = scene();
      deleted = true;
    }
    ImGui::EndPopup();
  }
  return deleted;
}

inline void
SceneWindow::addLightButton()
{
  if (ImGui::Button("Add Light"))
    addLightCommand();
}

inline void
SceneWindow::addFeatureClassButton()
{
  if (ImGui::Button("Add Feature Class"))
    addFeatureClassCommand();
}

inline void
SceneWindow::hierarchyWindow(const char* title)
{
  if (!_showHierarchy)
    return;
  assert(title != nullptr);
  ImGui::Begin(title);
  if (_modifiable)
  {
    addLightButton();
    ImGui::SameLine();
    addFeatureClassButton();
    ImGui::Separator();
  }

  auto scene = this->scene();
  ImGuiTreeNodeFlags flags{ImGuiTreeNodeFlags_OpenOnArrow};

  if (treeNode(scene, flags))
  {
    flags |= ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_NoTreePushOnOpen;
    if (auto actor = scene->actor())
    {
      treeNode(actor, flags);
      treeNode(&scene->viewBall(), flags);
    }
    if (_modifiable && ImGui::TreeNode("Lights"))
    {
      Light* light{};

      for (auto node : scene->lights())
      {
        treeNode(node, flags);
        if (deleteNodePopup())
          light = node;
      }
      ImGui::TreePop();
      scene->removeLight(light);
    }
    if (ImGui::TreeNode("Feature Classes"))
    {
      auto& fc = scene->featureClasses();
      int label{-1};

      if (auto n = (int)fc.size())
      {
        auto s = ImGui::GetTextLineHeight();

        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2{-4, s});
        for (int i = 0; i < n; ++i)
        {
          treeFC(&fc[i], flags, s);
          if (deleteNodePopup())
            if (&fc[label = i] == FeatureClass::current)
              FeatureClass::current = nullptr;
        }
        ImGui::PopStyleVar();
      }
      ImGui::TreePop();
      if (label >= 0)
        fc.erase(fc.begin() + label);
    }
    ImGui::TreePop();
  }
  ImGui::End();
}

void
SceneWindow::treeMeshFolder(const AssetFolder& folder)
{
  for (auto& child : folder.folders())
  {
    ImGuiTreeNodeFlags flags{ImGuiTreeNodeFlags_OpenOnArrow};
    auto name = child->filename().c_str();
    auto isEmpty = child->empty();
    auto noFiles = child->files().empty();

    if (isEmpty)
      flags |= ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_NoTreePushOnOpen;
    if (noFiles)
      ImGui::PushStyleColor(ImGuiCol_Text, (ImVec4&)Color::darkGray);

    auto open = ImGui::TreeNodeEx(&child, flags, "%s", name);

    if (noFiles)
      ImGui::PopStyleColor();
    else if (ImGui::BeginDragDropSource())
    {
      auto data = child.get();

      ImGui::Text("%s", name);
      ImGui::SetDragDropPayload("MeshFolder", &data, sizeof(data));
      ImGui::EndDragDropSource();
    }
    if (!open)
      continue;
    treeMeshFolder(*child);
    if (!noFiles)
    {
      auto canDrag = child == _currentMeshFolder;

      if (!canDrag)
        ImGui::PushStyleColor(ImGuiCol_Text, (ImVec4&)Color::darkGray);
      flags |= ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_NoTreePushOnOpen;
      for (auto& file : child->files())
      {
        auto filename = file->filename().c_str();

        ImGui::TreeNodeEx(&file, flags, "%s", filename);
        if (canDrag && ImGui::BeginDragDropSource())
        {
          auto data = file.get();

          ImGui::Text("%s", filename);
          ImGui::SetDragDropPayload("TriangleMesh", &data, sizeof(data));
          ImGui::EndDragDropSource();
        }
      }
      if (!canDrag)
        ImGui::PopStyleColor();
    }
    if (!isEmpty)
      ImGui::TreePop();
  }
}

inline void
SceneWindow::inspectScene()
{
  const auto scene = this->scene();

  ImGui::sectionLabel("Scene");
  ImGui::Separator();
  if (!_modifiable)
    ImGui::inputText("Name", scene->name());
  else
  {
    ImGui::objectNameInput(*scene);
    if (ImGui::BeginDragDropTarget())
    {
      if (auto* payload = ImGui::AcceptDragDropPayload("Scene"))
        openScene(**(const AssetFile**)payload->Data);
      ImGui::EndDragDropTarget();
    }
    ImGui::SameLine();
    ImGui::tooltip("Drag and drop a scene file here");
    ImGui::SameLine();
    if (ImGui::Button("...##OpenScene"))
      ImGui::OpenPopup("OpenScenePopup");
    if (ImGui::BeginPopup("OpenScenePopup"))
    {
      openSceneCommand();
      ImGui::EndPopup();
    }
    ImGui::Separator();
    if (ImGui::CollapsingHeader("Environment"))
    {
      ImGui::colorEdit3("Background", scene->backgroundColor);
      ImGui::colorEdit3("Ambient Light", scene->ambientLight);
    }
    ImGui::Separator();
  }
  ImGui::inputText("Mesh Folder",
    _currentMeshFolder ? _currentMeshFolder->name() : "");
  if (!_modifiable)
    return;
  if (ImGui::BeginDragDropTarget())
  {
    if (auto* payload = ImGui::AcceptDragDropPayload("MeshFolder"))
    {
      auto folder = (*(const AssetFolder**)payload->Data);

      if (_currentMeshFolder != folder)
      {
        loadMesh((*folder->files().begin())->name());
        scene->deleteFeaturePoints();
        scene->viewBall().setScale(2);
        _currentMeshFolder = folder;
      }
    }
    ImGui::EndDragDropTarget();
  }
  ImGui::SameLine();
  ImGui::tooltip("Drag and drop a mesh folder here");
  ImGui::Separator();
  ImGui::SliderInt("Feature Point Size",
    &FeaturePoint::size,
    1,
    FeaturePoint::maxSize);
  {
    auto temp = scene->imageHeight();

    ImGui::SliderInt("Image Height", &temp, Scene::minImageHeight, 1024);
    if (temp != scene->imageHeight())
      scene->setImageHeight(temp);
  }
  {
    const char* iaNames[]{"1:1", "4:3", "16:9"};
    auto ia = (int)scene->imageAspect;

    ImGui::Combo("Image Aspect", &ia, iaNames, IM_ARRAYSIZE(iaNames));
    if (ia != (int)scene->imageAspect)
      scene->imageAspect = Scene::ImageAspect(ia);
  }
}

inline void
inspectTransform(SimpleTransform& transform)
{
  {
    auto temp = transform.position();

    if (ImGui::dragVec3("Position", temp))
      transform.setPosition(temp);
    temp = transform.eulerAngles();
    if (ImGui::dragVec3("Rotation", temp))
      transform.setEulerAngles(temp);
  }
  {
    auto temp = transform.scale().x;

    if (ImGui::DragFloat("Scale", &temp, 0.01f, 0.1f, 1000, "%.2g"))
      transform.setScale(temp);
  }
}

inline void
SceneWindow::inspectShape()
{
  auto scene = this->scene();

  ImGui::sectionLabel("Shape");
  ImGui::Separator();
  ImGui::inputText("Mesh", scene->meshName());
  if (ImGui::BeginDragDropTarget())
  {
    if (auto* payload = ImGui::AcceptDragDropPayload("TriangleMesh"))
      loadMesh((*(const AssetFile**)payload->Data)->name());
    ImGui::EndDragDropTarget();
  }
  ImGui::SameLine();
  ImGui::tooltip("Drag and drop a mesh file here");
  ImGui::SameLine();
  if (ImGui::Button("...##ShapeMesh"))
    ImGui::OpenPopup("ShapeMeshPopup");
  if (ImGui::BeginPopup("ShapeMeshPopup"))
  {
    setShapeCommand();
    ImGui::EndPopup();
  }
  ImGui::Separator();

  auto mapper = (ShapeMapper*)scene->actor()->mapper();

  inspectTransform(mapper->transform);
  if (!_modifiable)
    return;
  ImGui::Separator();

  auto primitive = mapper->primitive();
  auto material = primitive->material();

  ImGui::inputText("Material", material->name());
  if (ImGui::BeginDragDropTarget())
  {
    if (auto* payload = ImGui::AcceptDragDropPayload("Material"))
    {
      auto mit = *(MaterialMapIterator*)payload->Data;

      assert(mit->second != nullptr);
      primitive->setMaterial(material = mit->second);
    }
    ImGui::EndDragDropTarget();
  }
  inspectMaterial(*material);
}

inline void
SceneWindow::inspectLight(Light& light)
{
  ImGui::sectionLabel("Light");
  ImGui::Separator();
  ImGui::objectNameInput(light);
  ImGui::Separator();

  auto temp = light.position();

  if (ImGui::dragVec3("Position", temp))
    light.setPosition(temp);
  temp = light.eulerAngles();
  if (ImGui::dragVec3("Rotation", temp))
    light.setEulerAngles(temp);
  ImGui::Separator();
  SceneWindowBase::inspectLight(light);
}

inline void
SceneWindow::inspectVB()
{
  auto& vb = scene()->viewBall();

  ImGui::sectionLabel("View Ball");
  ImGui::Separator();
  ImGui::inputText("Mesh", "Geosphere");
  ImGui::SameLine();
  ImGui::Checkbox("##VB", &vb.visible);
  if (_modifiable)
  {
    {
      auto temp = vb.subdivision();

      if (ImGui::SliderInt("Subdivision", &temp, 1, 4))
        vb.setSubdivision(temp);
    }
    ImGui::Separator();
    {
      auto temp = vb.scale();

      if (ImGui::DragFloat("Scale", &temp, 0.01f, 1, 2.2f, "%.2g"))
        vb.setScale(temp);
      temp = vb.camera()->viewAngle();
      if (ImGui::SliderFloat("View Angle",
        &temp,
        Camera::minAngle,
        Camera::maxAngle,
        "%.0f deg"))
        vb.camera()->setViewAngle(temp);
    }
  }
  {
    auto temp = _vbRoll;

    if (ImGui::SliderInt("Roll", &temp, 0, 3))
    {
      vb.camera()->roll((temp - _vbRoll) * 90.0f);
      _vbRoll = temp;
    }
  }
  ImGui::Separator();

  auto nvp = vb.viewPointCount();

  ImGui::Text("# View Points: %d", nvp);
  ImGui::Separator();
  ImGui::Checkbox("Image Preview", &_showPreview);
  if (_showPreview)
  {
    auto temp = vb.currentViewPointIndex() + 1;

    if (ImGui::DragInt("View Point", &temp, 1, 1, nvp))
      vb.setCurrentViewPoint(temp - 1);
    if (ImGui::Button("Move to Editor View"))
    {
      editor()->camera()->set(*vb.camera());
      // Update to continue drawing in the same frame
      editor()->update();
    }
  }
}

inline void
SceneWindow::inspectCurrentNode()
{
  if (_currentNode == nullptr)
    return;
  if (_currentNode.as<Scene>())
    inspectScene();
  else if (_currentNode.as<Actor>())
    inspectShape();
  else if (auto light = _currentNode.as<Light>())
    inspectLight(*light);
  else if (_currentNode.as<ViewBall>())
    inspectVB();
  else if (auto fc = _currentNode.as<FeatureClass>())
    inspectFC(*fc);
}

inline void
SceneWindow::inspectorWindow(const char* title)
{
  if (!_showInspector)
    return;
  assert(title != nullptr);
  ImGui::Begin(title);
  inspectCurrentNode();
  ImGui::End();
}

inline void
SceneWindow::assetsWindow()
{
  if (!_showAssets)
    return;
  ImGui::Begin("Assets");
  if (ImGui::CollapsingHeader("Meshes"))
    treeMeshFolder(*_rootMeshFolder);
  ImGui::Separator();
  if (ImGui::CollapsingHeader("Materials"))
  {
    auto& materials = Assets::materials();

    for (auto mit = materials.begin(); mit != materials.end(); ++mit)
    {
      auto name = mit->first.c_str();
      auto selected = false;

      ImGui::Selectable(name, &selected);
      if (ImGui::BeginDragDropSource())
      {
        ImGui::Text("%s", name);
        ImGui::SetDragDropPayload("Material", &mit, sizeof(mit));
        ImGui::EndDragDropSource();
      }
    }
  }
  ImGui::Separator();
  if (ImGui::CollapsingHeader("Scenes"))
    for (auto& file : _sceneFolder->files())
    {
      auto name = file->filename().c_str();
      auto selected = false;

      ImGui::Selectable(name, &selected);
      if (ImGui::BeginDragDropSource())
      {
        auto data = file.get();

        ImGui::Text("%s", name);
        ImGui::SetDragDropPayload("Scene", &data, sizeof(data));
        ImGui::EndDragDropSource();
      }
    }
  ImGui::End();
}

void
SceneWindow::gui()
{
  mainMenu();

  constexpr auto evw = (float)360;
  constexpr auto evh = (float)308;
  constexpr auto lft = (float)0;
  constexpr auto top = (float)23;
  auto w = (float)width();
  auto h = (float)height();
  auto evy = h - evh;

  // Hierarchy Window
  ImGui::SetNextWindowPos({lft, top});
  ImGui::SetNextWindowSize({evw, evy - top});
  hierarchyWindow();
  // Editor View
  ImGui::SetNextWindowPos({lft, evy});
  ImGui::SetNextWindowSize({evw, evh});
  editorView();

  constexpr auto iww = (float)420;
  constexpr auto iwh = (float)400;
  auto rgt = w - iww;
  auto awy = iwh + top;

  // Inspector Window
  ImGui::SetNextWindowPos({rgt, top});
  ImGui::SetNextWindowSize({iww, iwh});
  inspectorWindow();
  // Assets Window
  ImGui::SetNextWindowPos({rgt, awy});
  ImGui::SetNextWindowSize({iww, h - awy});
  assetsWindow();
}

} // end namespace cg::mig
