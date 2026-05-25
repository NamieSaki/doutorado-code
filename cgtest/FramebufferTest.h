#ifndef __FramebufferTest_h
#define __FramebufferTest_h

#include "graphics/GLMeshRenderer.h"
#include "graphics/GLTextureFramebuffer.h"
#include "MultiTextureTest.h"

class FramebufferTest final: public MultiTextureTest
{
public:
  FramebufferTest();

private:
  using Base = MultiTextureTest;

  cg::Reference<cg::TriangleMesh> _mesh;
  cg::Reference<cg::GLTextureFramebuffer> _fb;
  cg::Reference<cg::GLMeshRenderer> _meshRenderer;
  cg::Reference<cg::Camera> _camera;
  cg::Material _material;

  void setCurrent() override;
  void initialize() override;
  void run() override;

  bool onWindowResize(int, int) override;
  bool onScroll(double, double) override;
  bool onMouseDrag(int, int) override;

}; // FramebufferTest

#endif // __FramebufferTest_h
