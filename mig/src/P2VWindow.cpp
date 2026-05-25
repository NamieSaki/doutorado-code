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
// OVERVIEW: P2VWindow.cpp
// ========
// Source file for MIG P2V window.
//
// Author: Paulo Pagliosa
// Last revision: 30/07/2023

#include "CommandLine.h"
#include "P2VWindow.h"

namespace cg::mig
{ // begin namespace cg::mig


/////////////////////////////////////////////////////////////////////
//
// P2VWindow implementation
// =========
inline void
P2VWindow::readScene(const char* arg)
{
  if (auto file = _sceneFolder->findFile(arg))
    openScene(*file);
  else
    cmd::error("Scene file '%s' not found", arg);
}

inline void
P2VWindow::readFeatures(const char* arg)
{
  auto imageFolder = AssetFolder::New("images/");
  auto filePath = imageFolder->path() / _currentMeshFolder->name() / arg;
  auto filename = filePath.string();
  auto is = fopen(filename.c_str(), "r");

  if (nullptr == is)
    cmd::error("Feature file '%s' not found", arg);
#ifdef _DEBUG
  printf("**Reading feature file '%s'...\n", filename.c_str());
#endif // _DEBUG

  constexpr auto maxLen = 1024;
  char line[maxLen];
  auto lineCount = 0;
  std::string meshFilename;
  FIdMPtr fidm;

  while (!feof(is))
  {
    fgets(line, maxLen, is);
    // Skip the first line (the *ONLY ONE* with column labels)
    if (lineCount++ == 0)
      continue;

    constexpr auto maxNameLen = 256;
    char name[maxNameLen];
    long nameLen;

    (void)sscanf(line, "%[^,]%ln", name, &nameLen); // mesh filename
    if (meshFilename != name)
    {
      auto mfp = fs::path{_currentMeshFolder->name()} / (meshFilename = name);
      _fMap[mfp.string()] = fidm = FIdM::New(*scene());
    }

    int vid, rid, fid, x, y, w, h;

    (void)sscanf(line + nameLen + 1,
      "%d,%d,%d,%d,%d,%d,%d",
      &vid, // view point id
      &rid, // roll id
      &fid, // feature id
      &x, &y, &w, &h); // bbox
    (*fidm)(vid - 1, rid - 1)[fid] = {x, y};
  }
  fclose(is);
  /*
  for (auto [mfn, fidm] : _fMap)
  {
    printf("**Mesh file: %s\n", mfn.c_str());
    for (auto nvp = fidm->vpCount(), vp = 0; vp < nvp; ++vp)
      for (auto ncr = fidm->crCount(), cr = 0; cr < ncr; ++cr)
      {
        auto fd = (*fidm)(vp, cr);

        printf("View point %03d (%d/%d):", vp + 1, cr + 1, ncr);
        for (auto nfp = fidm->fpCount(), fid = 0; fid < nfp; ++fid)
        {
          auto x = fd[fid].x;
          printf(" %02d", x == -1 ? x : fid);
        }
        putchar('\n');
      }
  }
  */
}

namespace
{ // begin namespace

inline auto
imageToWindow(const Camera* c, int m , int n, const vec2f& p)
{
  auto h = c->windowHeight();
  auto x = c->aspectRatio() * h * (p.x / m - 0.5f);
  auto y = h * (0.5f - p.y / n);

  return vec3f{x, y, -c->nearPlane()};
}

inline auto
makePixelRay(const Renderer& r, const vec2f& pixel)
{
  auto camera = r.camera();
  auto [m, n] = r.imageSize();
  auto p = camera->cameraToWorld(imageToWindow(camera, m, n, pixel));
  auto ray = Ray3f{camera->position(), camera->directionOfProjection()};

  if (camera->projectionType() == Camera::Perspective)
    ray.direction = (p - ray.origin).versor();
  else
    ray.origin = p - ray.direction * camera->nearPlane();
  return ray;
}

} // end namespace

inline void
P2VWindow::saveVertexList()
{
  auto scene = this->scene();
  auto imageFolder = AssetFolder::New("images/");
  auto outPath = imageFolder->path() / _currentMeshFolder->name();
  auto filename = (outPath / scene->name()).string() + ".vlist";
  auto os = fopen(filename.c_str(), "w");

  if (nullptr == os)
    return;
#ifdef _DEBUG
  printf("**Saving vertex list file '%s'...\n", filename.c_str());
#endif // _DEBUG
  fprintf(os, "# Scene filename\n");
  fprintf(os, "%s\n", _currentMeshFolder->name());

  auto nf = int(_vList.size());

  fprintf(os, "# Number of feature classes\n");
  fprintf(os, "%d\n", nf);
  fprintf(os, "# For each FC:\n# List size\n"
    "# Vertex id 0/count\n"
    "# Vertex id 1/count\n# ...\n");
  for (int i = 0; i < nf; ++i)
  {
    fprintf(os, "# FC %d\n", i);
    fprintf(os, "%d\n", int(_vList[i].size()));
    for (auto [id, count] : _vList[i])
      fprintf(os, "%d %d\n", id, count);
  }
  fclose(os);
}

inline void
P2VWindow::p2v()
{
  // Initialize
  struct ClientData
  {
    std::string meshFilename;
    Reference<Camera> camera;
    int cvpIdx;

  } clientData;
  auto scene = this->scene();
  auto vb = &scene->viewBall();

  clientData.meshFilename = scene->meshName();
  clientData.cvpIdx = vb->currentViewPointIndex();

  auto camera = vb->camera();
  auto renderer = this->renderer();

  clientData.camera = renderer->camera();
  renderer->setCamera(*camera);

  const auto h = scene->imageHeight();
  const auto w = imageWidth(h, scene->imageAspect);

  // Run
  renderer->setImageSize(w, h);
  _vList.resize(scene->featureClasses().size());

  auto testPixel = [&, this](const ShapeMapper& m, int fid, const vec2f& p)
  {
    const auto ray = makePixelRay(*renderer, p);
    const auto vid = pickVertex(m, ray);

    if (vid == -1)
      return false;
    if (auto [vit, one] = _vList[fid].insert({vid, 1}); !one)
      ++vit->second;
    return true;
  };

  for (auto [mfn, fidm] : _fMap)
  {
#ifdef _DEBUG
    printf("**Processing mesh file '%s'\n", mfn.c_str());
#endif // _DEBUG
    scene->loadAndSetMesh(mfn.c_str());

    auto mapper = (ShapeMapper*)scene->actor()->mapper();
    auto ncr = fidm->crCount();
    auto rollAngle = 360.0f / ncr;

    for (auto nvp = fidm->vpCount(), vp = 0; vp < nvp; ++vp)
    {
      vb->setCurrentViewPoint(vp);
      for (auto cr = 0; cr < ncr; ++cr)
      {
        auto fd = (*fidm)(vp, cr);

        camera->roll(rollAngle);
        for (auto nfp = fidm->fpCount(), fid = 0; fid < nfp; ++fid)
          if (auto [x, y] = fd[fid]; x != -1)
          {
            auto p = vec2f{(float)x, (float)y};

            if (testPixel(*mapper, fid, p))
              continue;

            auto found = false;

            for (int d = 1; !found && d < FeaturePoint::size; ++d)
            {
              found |= testPixel(*mapper, fid, {p.x - d, p.y - d});
              found |= testPixel(*mapper, fid, {p.x + d, p.y - d});
              found |= testPixel(*mapper, fid, {p.x + d, p.y + d});
              found |= testPixel(*mapper, fid, {p.x - d, p.y + d});
            }
            if (!found)
              printf("**WARNING: vertex not found "
                "(mesh: %s vp:%d cr:%d fid:%d)\n",
                mfn.c_str(),
                vp,
                cr,
                fid);
          }
      }
    }
  }
  // Terminate
  renderer->setCamera(*clientData.camera);
  renderer->setImageSize(width(), height());
  vb->setCurrentViewPoint(clientData.cvpIdx);
  scene->loadAndSetMesh(clientData.meshFilename.c_str());
  // Save (possible) vertex id list
  saveVertexList();
}

void
P2VWindow::initialize()
{
  assert(argc() == 2);
  SceneWindow::initialize();
  try
  {
    readScene(argv(0));
    readFeatures(argv(1));
    p2v();
  }
  catch (const std::exception& e)
  {
    puts(e.what());
  }
}

void
P2VWindow::drawAttachments()
{
  if (auto fc = _currentNode.as<FeatureClass>())
  {
    auto editor = this->editor();

    editor->setPointSize(4);
    editor->setPointColor(fc->color);

    const auto scene = this->scene();
    const auto mapper = (ShapeMapper*)scene->actor()->mapper();
    const auto& m = mapper->transform;
    const auto& mesh = mapper->mesh()->data();
    const auto i = fc - scene->featureClasses().data();

    for (auto [vid, count] : _vList[i])
      editor->drawPoint(m.transform(mesh.vertices[vid]));
  }
  else
    SceneWindow::drawAttachments();
}

void
P2VWindow::inspectFC(FeatureClass& fc)
{
  ImGui::sectionLabel("Feature Class");
  ImGui::Separator();
  ImGui::inputText("Name", fc.name());

  const auto i = &fc - this->scene()->featureClasses().data();
  const auto n = int(_vList[i].size());

  ImGui::Text("# Possible Vertices: %d", n);
}

inline void
P2VWindow::fileMenu()
{
  if (ImGui::BeginMenu("File"))
  {
    if (ImGui::MenuItem("Exit", "Alt+F4"))
      shutdown();
    ImGui::EndMenu();
  }
}

void
P2VWindow::mainMenu()
{
  if (ImGui::BeginMainMenuBar())
  {
    fileMenu();
    viewMenu();
    ImGui::EndMainMenuBar();
  }
}

} // end namespace cg::mig
