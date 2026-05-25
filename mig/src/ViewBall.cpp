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
// OVERVIEW: ViewBall.cpp
// ========
// Source file for MIG view ball.
//
// Author: Paulo Pagliosa
// Last revision: 20/07/2022

#include "graphics/GLRenderer.h"
#include "ViewBall.h"

namespace cg::mig
{ // begin namespace cg::mig


/////////////////////////////////////////////////////////////////////
//
// ViewBall implementation
// ========
ViewBall::ViewBall():
  NameableObject{"View Ball"},
  Geosphere{2},
  _radius{1},
  _radiusScale{1},
  _scale{1},
  _viewPoint{-1},
  _mapper{*mesh()}
{
  static Material m{Color::gray};

  Mapper::makeUse(&_mapper);
  Camera::makeUse(&_camera);
  setCurrentViewPoint(0);
  m.spot = Color::black;
  m.ambient.a = m.diffuse.a = 0.9f;
  _mapper.primitive()->setMaterial(makeUse(&m));
  _mapper.transform.setCallback([this](auto t)
    {
      this->updateCamera(t);
    });
}

inline bool
ViewBall::ViewPoint::set(int index, vec3f p)
{
  if (this->index == index)
    return false;
  position = p;
  if (math::isNull(p.x, p.z, 1e-6f))
    p = {0, 0, 1};
  else
    p.y += 1;
  rotation = quatf::lookAt(position, p);
  this->index = index;
  return true;
}

void
ViewBall::updateSize()
{
  _mapper.transform.setScale(radius() * _scale);
}

void
ViewBall::setCurrentViewPoint(int index)
{
  if (index >= 0 && index < viewPointCount())
    if (_viewPoint.set(index, mesh()->data().vertices[index]))
      updateCamera(_mapper.transform);
}

void
ViewBall::updateCamera(const SimpleTransform& t)
{
  _camera.setTransform(t.transform(_viewPoint.position),
    t.rotation() * _viewPoint.rotation);
}

bool
ViewBall::Mapper::render(GLRenderer& r) const
{
  glEnable(GL_CULL_FACE);
  glEnable(GL_BLEND);
  glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
  r.setPolygonMode(GLRenderer::LINE);

  auto p = primitive();

  r.setMeshColor(p->material()->diffuse);
  r.setFlatMode(true);
  r.drawMesh(*mesh(), p->localToWorldMatrix(), p->normalMatrix());
  r.setFlatMode(false);
  r.setPolygonMode(GLRenderer::FILL);
  glDisable(GL_BLEND);
  glDisable(GL_CULL_FACE);
  return true;
}

} // end namespace cg::mig
