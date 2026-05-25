#ifndef __ExTexture_h
#define __ExTexture_h

#include "graphics/GLWindow.h"

class ExTexture final: public cg::GLWindow
{
public:
  ExTexture(int width, int height);

private:
  cg::GLSL::Program _program;
  GLuint _vao;
  GLuint _texture;
  struct
  {
    int x;
    int y;
    int size;
  } _viewport;

  void initialize() override;
  void render() override;
  void terminate() override;
  bool windowResizeEvent(int, int) override;

  void setViewport(int, int);

}; // ExTexture

#endif // __ExTexture_h
