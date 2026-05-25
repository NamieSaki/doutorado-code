#include <algorithm>
#include "graphics/GLImage.h"
#include "ExFramebuffer.h"

#define STRINGIFY(A) "#version 400\n"#A

static const char* vs = STRINGIFY(
out vec2 uv;

void main()
{
  const vec4 positions[] = vec4[](
    vec4(-1.0, -1.0, 0.0, 1.0),
    vec4(+1.0, -1.0, 0.0, 1.0),
    vec4(+1.0, +1.0, 0.0, 1.0),
    vec4(-1.0, +1.0, 0.0, 1.0));
  const vec2 textureCoordinates[] = vec2[](
    vec2(0.0, 0.0),
    vec2(1.0, 0.0),
    vec2(1.0, 1.0),
    vec2(0.0, 1.0));

  gl_Position = positions[gl_VertexID];
  uv = textureCoordinates[gl_VertexID];
}
);

static const char* fs = STRINGIFY(
in vec2 uv;
uniform sampler2D tex;
uniform vec2 viewportSize;
layout(location = 0) out vec4 fragmentColor;
layout(location = 1) out vec2 fragmentUV;

void main()
{
  vec2 p = gl_FragCoord.xy / viewportSize;

  fragmentColor = texture(tex, uv);
  fragmentUV = p;
}
);

inline GLuint
makeTexture(int width, int height, void* data)
{
  GLuint texture;

  glGenTextures(1, &texture);
  glBindTexture(GL_TEXTURE_2D, texture);
  glTexStorage2D(GL_TEXTURE_2D, 1, GL_RGB8, width, height);
  glTexSubImage2D(GL_TEXTURE_2D,
    0, // level
    0, // xoffset
    0, // yoffset
    width,
    height,
    GL_RGB, // format
    GL_UNSIGNED_BYTE, // type
    data);
  return texture;
}

inline GLuint
checkerboard(const cg::Color& b, const cg::Color w, int cellSize)
{
  const auto boardSize = cellSize * 16;
  cg::ImageBuffer buffer{boardSize, boardSize};
  const cg::Pixel pattern[]{b, w};

  for (int p = 0, iy = 0, y = 0; y < 16; ++y, iy ^= 1)
    for (int i = 0; i < cellSize; ++i)
      for (int ix = iy, x = 0; x < 16; ++x, ix ^= 1)
        for (int j = 0; j < cellSize; ++j)
          buffer[p++] = pattern[ix];
  return makeTexture(boardSize, boardSize, (void*)buffer.data());
}

ExFramebuffer::ExFramebuffer(int width, int height):
  cg::GLWindow("Exercise: Framebuffer", width, height),
  _program{"ExFramebuffer"}
{
  // do nothing
}

inline void
ExFramebuffer::setViewport(int w, int h)
{
  _viewport.size = std::min(w, h);
  _viewport.x = (w - _viewport.size) >> 1;
  _viewport.y = (h - _viewport.size) >> 1;
  glViewport(_viewport.x, _viewport.y, _viewport.size, _viewport.size);
}

void
ExFramebuffer::initialize()
{
  _program.setShaders(vs, fs).use();
  _texture = checkerboard(cg::Color::red, cg::Color::blue, 32);
  glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, GL_TEXTURE_WIDTH, &_bufferSize);
  glGenFramebuffers(1, &_fbo);
  glBindFramebuffer(GL_DRAW_FRAMEBUFFER, _fbo);
  glGenRenderbuffers(2, _buffers);
  glBindRenderbuffer(GL_RENDERBUFFER, _buffers[0]);
  glRenderbufferStorage(GL_RENDERBUFFER, GL_RGB8, _bufferSize, _bufferSize);
  glFramebufferRenderbuffer(GL_DRAW_FRAMEBUFFER,
    GL_COLOR_ATTACHMENT0,
    GL_RENDERBUFFER,
    _buffers[0]);
  glBindRenderbuffer(GL_RENDERBUFFER, _buffers[1]);
  glRenderbufferStorage(GL_RENDERBUFFER, GL_RG32F, _bufferSize, _bufferSize);
  glFramebufferRenderbuffer(GL_DRAW_FRAMEBUFFER,
    GL_COLOR_ATTACHMENT1,
    GL_RENDERBUFFER,
    _buffers[1]);

  const GLenum drawBuffers[] = {GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1};

  glDrawBuffers(2, drawBuffers);
  glGenVertexArrays(1, &_vao);
  glBindVertexArray(_vao);
  setViewport(_bufferSize, _bufferSize);
  _program.setUniformVec2("viewportSize", cg::vec2f{(float)_bufferSize});
  glDrawArrays(GL_TRIANGLE_FAN, 0, 4);
  glBindFramebuffer(GL_READ_FRAMEBUFFER, _fbo);
  glReadBuffer(GL_COLOR_ATTACHMENT1);
  _fragmentUV = new cg::vec2f[_bufferSize * _bufferSize];
  glReadPixels(0,
    0,
    _bufferSize,
    _bufferSize,
    GL_RG,
    GL_FLOAT,
    _fragmentUV);
  if (0)
  {
    auto file = fopen("fragUV.txt", "w");
    auto uv = _fragmentUV;

    for (auto i = 0; i < _bufferSize; ++i)
    {
      fprintf(file, "[%3d] ", i);
      for (auto j = 0; j < _bufferSize; ++j, ++uv)
        fprintf(file, "[%3d]<%7.5f,%7.5f> ", j, uv->x, uv->y);
      putc('\n', file);
    }
    fclose(file);
  }
  glReadBuffer(GL_COLOR_ATTACHMENT0);
  glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
}

void
ExFramebuffer::render()
{
  clear(cg::Color::darkGray);
  glBlitFramebuffer(0,
    0,
    _bufferSize - 1,
    _bufferSize - 1,
    _viewport.x,
    _viewport.y,
    _viewport.size - 1,
    _viewport.size - 1,
    GL_COLOR_BUFFER_BIT,
    GL_NEAREST);
}

void
ExFramebuffer::terminate()
{
  glDeleteVertexArrays(1, &_vao);
  glDeleteTextures(1, &_texture);
  glDeleteFramebuffers(1, &_fbo);
  glDeleteRenderbuffers(2, _buffers);
  delete[] _fragmentUV;
}
