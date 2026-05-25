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
// OVERVIEW: Scene.h
// ========
// Class definition for MIG scene.
//
// Author: Paulo Pagliosa
// Last revision: 06/07/2023

#ifndef __MIG_Scene_h
#define __MIG_Scene_h

#include "graphics/AssetFolder.h"
#include "graphics/Renderer.h"
#include "ViewBall.h"
#include <functional>
#include <vector>

namespace cg::mig
{ // begin namespace cg::mig


/////////////////////////////////////////////////////////////////////
//
// FeatureClass: MIG feature class class
// ============
class FeatureClass final: public NameableObject
{
public:
  inline static FeatureClass* current;

  Color color;
  bool enabled;
  long meshVertexId;

  FeatureClass() = default;

  FeatureClass(const char* name, const Color& color):
    NameableObject{name},
    color{color},
    enabled{false},
    meshVertexId{-1}
  {
    // do nothing
  }

}; // FeatureClass

struct FeaturePoint
{
  using Handler = std::function<void(const FeaturePoint&)>;

  constexpr static auto minSize = 1;
  constexpr static auto maxSize = 16;

  inline static auto size = 5;

  const FeatureClass& fc;
  const vec3f position;
  const vec2f pixel;

}; // FeaturePoint


/////////////////////////////////////////////////////////////////////
//
// Scene: MIG scene class
// =====
class Scene: public SceneBase
{
public:
  static constexpr auto minImageHeight = 360;

  /// Constructs an empty scene.
  static auto New(const char* name = "")
  {
    assert(name != nullptr);
    FeatureClass::current = nullptr;
    return new Scene{name};
  }

  enum class ImageAspect
  {
    SQUARE = 0,
    FOUR_THREE = 1,
    SIXTEEN_NINE = 2
  };

  ImageAspect imageAspect{ImageAspect::SIXTEEN_NINE};

  Actor* actor() const
  {
    return _actor;
  }

  const char* meshName() const
  {
    return _meshName.c_str();
  }

  bool loadAndSetMesh(const char* filename);
  void addLight(Light* light, const char* name = "");

  const auto& shapeBounds() const
  {
    return _shapeBounds;
  }

  const auto& viewBall() const
  {
    return _viewBall;
  }

  auto& viewBall()
  {
    return _viewBall;
  }

  const auto& featureClasses() const
  {
    return _featureClasses;
  }

  auto& featureClasses()
  {
    return _featureClasses;
  }

  void addFeatureClass(const FeatureClass& fc)
  {
    _featureClasses.push_back(fc);
  }

  void deleteFeaturePoints();
  void handleFeaturePoints(const Renderer&, FeaturePoint::Handler) const;

  auto imageHeight() const
  {
    return _imageHeight;
  }

  void setImageHeight(int height)
  {
    _imageHeight = std::max(minImageHeight, height);
  }

private:
  std::string _meshName;
  Reference<ShapeMapper> _shapeMapper;
  Reference<Actor> _actor;
  Bounds3f _shapeBounds;
  ViewBall _viewBall;
  std::vector<FeatureClass> _featureClasses;
  int _imageHeight;

  Scene(const char*);

  bool setMesh(const TriangleMesh& mesh, const char* name);

}; // Scene

inline auto
imageWidth(int h, Scene::ImageAspect ia)
{
  constexpr float a[]{1, 4.0f / 3, 16.0f / 9};
  return int(h * a[(int)ia]);
}

} // end namespace cg::mig

#endif // __MIG_Scene_h
