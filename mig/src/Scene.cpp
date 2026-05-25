//[]---------------------------------------------------------------[]
//|                                                                 |
//| Copyright (C) 2022 Paulo Pagliosa.                              |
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
// OVERVIEW: Scene.cpp
// ========
// Source file for MIG scene.
//
// Author: Paulo Pagliosa
// Last revision: 15/10/2022

#include "Scene.h"

namespace cg::mig
{ // begin namespace cg::mig


/////////////////////////////////////////////////////////////////////
//
// Scene implementation
// =====
inline auto
defaultFeatureClasses()
{
  std::vector<FeatureClass> dfc(10);

  dfc[0] = {"Nose", Color{254, 39, 18}};
  dfc[1] = {"Ear (L)", Color{252, 96, 10}};
  dfc[2] = {"Ear (R)", Color{52, 124, 152}};
  dfc[3] = {"Eye (L)", Color{252, 204, 26}};
  dfc[4] = {"Eye (R)", Color{68, 36, 214}};
  dfc[5] = {"Hand/Paw (L)", Color{254, 254, 51}};
  dfc[6] = {"Hand/Paw (R)", Color{134, 1, 175}};
  dfc[7] = {"Foot/Paw (L)", Color{178, 215, 50}};
  dfc[8] = {"Foot/Paw (R)", Color{194, 20, 96}};
  dfc[9] = {"Tail", Color{2, 71, 254}};
  return dfc;
}

Scene::Scene(const char* name):
  _featureClasses{defaultFeatureClasses()},
  _imageHeight{minImageHeight}
{
  if (*name)
    setName(name);
  else
  {
    static int nextSceneId;
    setName("Scene %d", ++nextSceneId);
  }
}

void
Scene::deleteFeaturePoints()
{
  for (auto& fc : _featureClasses)
    fc.meshVertexId = -1;
}

bool
Scene::loadAndSetMesh(const char* filename)
{
  auto [mit, unmapped] = Assets::meshes().insert({filename, nullptr});

#ifdef _DEBUG
  if (unmapped)
    printf("**Mapping mesh '%s'\n", filename);
#endif // _DEBUG

  TriangleMesh* mesh{mit->second};

  if (mesh == nullptr)
    if ((mesh = Assets::loadMesh(mit)) != nullptr)
      mesh->normalize();
  else
    return false;
  return setMesh(*mesh, mit->first.c_str());
}

bool
Scene::setMesh(const TriangleMesh& mesh, const char* name)
{
  if (_shapeMapper == nullptr)
  {
    _shapeMapper = new ShapeMapper{mesh};
    _shapeMapper->transform.setCallback([this](auto t)
      {
        this->viewBall().setTransform(t.position(),
          t.rotation(),
          t.scale().x);
      });
    _actor = new Actor{*_shapeMapper};
    _actor->setName("Shape");
    addActor(_actor);
  }
  else if (_shapeMapper->mesh() != &mesh)
    _shapeMapper->setMesh(mesh);
  else
    return false;
  _meshName = name;
  _shapeBounds = mesh.bounds();
  _viewBall.setSize(_shapeBounds);
  return true;
}

void
Scene::addLight(Light* light, const char* name)
{
  assert(name != nullptr);
  if (SceneBase::addLight(light) != nullptr)
    if (*name)
      light->setName(name);
    else
    {
      static int nextLightId;
      light->setName("Light %d", ++nextLightId);
    }
}

namespace
{ // begin namespace

using namespace math;

inline auto
isInNDC(const vec3f& p)
{
  return abs(p.x) <= 1 && abs(p.y) <= 1 && abs(p.z) <= 1;
}

inline auto
project(const vec4f& q, int w, int h)
{
  auto p = normalize(q);
  auto visible = isInNDC(p);
  vec2f pixel;

  if (visible)
  {
    pixel.x = round((p.x * 0.5f + 0.5f) * w);
    pixel.y = round((p.y * 0.5f + 0.5f) * h);
  }
  return std::pair{visible, pixel};
}

} // end namespace

void
Scene::handleFeaturePoints(const Renderer& renderer,
  FeaturePoint::Handler handler) const
{
  if (!handler || _actor == nullptr)
    return;

  auto [w, h] = renderer.imageSize();
  const auto camera = renderer.camera();
  const auto vp = vpMatrix(camera);
  const auto mapper = (ShapeMapper*)_actor->mapper();
  const auto& m = mapper->transform;
  const auto& mesh = mapper->mesh()->data();
  Ray3f ray;

  ray.tMin = 0;
  ray.tMax = math::Limits<float>::inf();
  for (auto& fc : _featureClasses)
    if (fc.enabled && fc.meshVertexId > -1)
    {
      auto p = m.transform(mesh.vertices[fc.meshVertexId]);
      auto [visible, pixel] = project(vp.transform(vec4f{p, 1}), w, h);

      if (visible)
      {
        constexpr auto eps = 1e-3f;
        const auto d = camera->position() - p;
        const auto t = d.length();

        ray.direction = d * math::inverse(t);
        ray.origin = p + ray.direction * eps;
        if (Intersection hit; !mapper->primitive()->intersect(ray, hit))
          handler({fc, p, pixel});
      }
    }
}

} // end namespace cg::mig
