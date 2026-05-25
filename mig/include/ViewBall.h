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
// OVERVIEW: ViewBall.h
// ========
// Class definition for MIG view ball.
//
// Author: Paulo Pagliosa
// Last revision: 20/07/2022

#ifndef __MIG_ViewBall_h
#define __MIG_viewBall_h

#include "graphics/Camera.h"
#include "Geosphere.h"
#include "ShapeMapper.h"

namespace cg::mig
{ // begin namespace cg::mig


/////////////////////////////////////////////////////////////////////
//
// ViewBall: MIG view ball class
// ========
class ViewBall: public NameableObject, public Geosphere
{
public:
  bool visible{true};

  ViewBall();

  void setSize(const Bounds3f&);
  void setRadiusScale(float);
  void setScale(float);
  void setSubdivision(int);
  void setTransform(const vec3f&, const quatf&, float);
  void setCurrentViewPoint(int);

  const ShapeMapper* mapper() const
  {
    return &_mapper;
  }

  auto radius() const
  {
    return _radius * _radiusScale;
  }

  auto scale() const
  {
    return _scale;
  }

  auto viewPointCount() const
  {
    return mesh()->data().vertexCount;
  }

  auto currentViewPointIndex() const
  {
    return _viewPoint.index;
  }

  const Camera* camera() const
  {
    return &_camera;
  }

  Camera* camera()
  {
    return &_camera;
  }

private:
  float _radius;
  float _radiusScale;
  float _scale;
  float _viewAngle;

  struct ViewPoint
  {
    int index;
    vec3f position;
    quatf rotation;

    bool set(int, vec3f);

  } _viewPoint;

  Camera _camera;

  class Mapper: public ShapeMapper
  {
  public:
    using ShapeMapper::ShapeMapper;
    bool render(GLRenderer&) const override;

  } _mapper;

  void updateSize();
  void updateCamera(const SimpleTransform&);

}; // ViewBall

inline void
ViewBall::setSize(const Bounds3f& bounds)
{
  if (auto d = bounds.diagonalLength(); d > 0)
  {
    _radius = d * 0.5f;
    setTransform(bounds.center(), quatf::identity(), 1);
  }
}

inline void
ViewBall::setRadiusScale(float radiusScale)
{
  if (radiusScale > 0 && _radiusScale != radiusScale)
  {
    _radiusScale = radiusScale;
    updateSize();
  }
}

inline void
ViewBall::setScale(float scale)
{
  if (scale >= 1 && scale != _scale)
  {
    _scale = scale;
    updateSize();
  }
}

inline void
ViewBall::setSubdivision(int subdivision)
{
  if (Geosphere::setSubdivision(subdivision))
  {
    _mapper.setMesh(*mesh(), false);
    setCurrentViewPoint(0);
  }
}

inline void
ViewBall::setTransform(const vec3f& position,
  const quatf& rotation,
  float radiusScale)
{
  if (radiusScale > 0)
  {
    _radiusScale = radiusScale;
    _mapper.transform.set(position, rotation, radius() * _scale);
  }
}

} // end namespace cg::mig

#endif // __MIG_ViewBall_h
