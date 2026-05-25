#ifndef __ExFramebuffer_h
#define __ExFramebuffer_h

#include "graphics/GLWindow.h"

class ExFramebuffer final: public cg::GLWindow
{
public:
  ExFramebuffer(int width, int height);

private:
  cg::GLSL::Program _program;
  GLuint _vao;
  GLuint _texture;
  GLuint _fbo;
  GLuint _buffers[2];
  int _bufferSize;
  struct
  {
    int x;
    int y;
    int size;
  } _viewport;
  cg::vec2f* _fragmentUV{};

  void initialize() override;
  void render() override;
  void terminate() override;

  void setViewport(int, int);

}; // ExFramebuffer

#endif // __ExFramebuffer_h
