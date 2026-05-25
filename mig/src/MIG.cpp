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
// OVERVIEW: MIG.cpp
// ========
// Source file for MIG.
//
// Author: Paulo Pagliosa
// Last revision: 17/10/2022

#include "graphics/Application.h"
#include "MIGWindow.h"
#include <FreeImage.h>

namespace cg::mig
{ // begin namespace cg::mig


/////////////////////////////////////////////////////////////////////
//
// MIG implementation
// ===
inline void
MIG::saveFeaturePoints(const char* filename)
{
  _client->scene()->handleFeaturePoints(*_client->renderer(),
    [this, filename](auto fp)
    {
      fprintf(_featureFile, "%s,%d,%d,%d,%d,%s,%d,%d\n",
        fp.fc.name(), // label_name
        int(fp.pixel.x), // bbox.x
        _fbo->height() - int(fp.pixel.y), // bbox_y
        FeaturePoint::size, // bbox_width
        FeaturePoint::size, // bbox_height
        filename, // image_name
        _fbo->width(), // image_width
        _fbo->height()); // image_height
    });
}

inline void
MIG::saveImage(int roll)
{
  // Read data from FOB texture
  glGetTexImage(GL_TEXTURE_2D,
    0,
    GL_BGR,
    GL_UNSIGNED_BYTE,
    _pixels);

  const auto w = _fbo->width();
  auto image = FreeImage_ConvertFromRawBits(_pixels,
    w, _fbo->height(),
    3 * w,
    24,
    FI_RGBA_RED_MASK,
    FI_RGBA_GREEN_MASK,
    FI_RGBA_BLUE_MASK);

  constexpr int maxLen = 1024;
  char filename[maxLen];

  snprintf(filename,
    maxLen,
    "%s%s-%d-%d.jpg",
    _imageFilePath.c_str(),
    _meshName,
    _vpIdx,
    roll);
  if (FreeImage_Save(FIF_JPEG, image, filename))
  {
    printf("**Saving image file '%s...'\n", filename);
    saveFeaturePoints(fs::path{filename}.filename().string().c_str());
  }
  else
    printf("**Error: unable to save image file '%s'\n", filename);
  FreeImage_Unload(image);
}

void
MIG::renderNext()
{
  _vb->setCurrentViewPoint(_vpIdx++);
  _fbo->use();

  constexpr auto rolls = 4;
  constexpr auto rollAngle = 360.0f / rolls;

  for (auto roll = 0; roll < rolls;)
  {
    _vb->camera()->roll(rollAngle);
    _client->renderer()->render();
    saveImage(++roll);
  }
  _fbo->disuse();
  if (_vpIdx == _vb->viewPointCount())
    if (++_fit == _meshFolder->files().end())
      terminate();
    else
    {
      _meshName = (*_fit)->name();
      _client->scene()->loadAndSetMesh(_meshName);
      _mfIdx++;
      _vpIdx = 0;
    }
}

inline auto
openFeatureFile(const std::string& filename)
{
  auto file = fopen(filename.c_str(), "w");

  fprintf(file,
    "label_name,"
    "bbox_x,"
    "bbox_y,"
    "bbox_width,"
    "bbox_height,"
    "image_name,"
    "image_width,"
    "image_height\n");
  return file;
}

inline void
MIG::run(MIGWindow& client)
{
  auto scene = (_client = &client)->scene();
  auto vb = (_vb = &scene->viewBall());

  _clientData.meshFilename = scene->meshName();
  _clientData.cvpIdx = vb->currentViewPointIndex();

  auto camera = vb->camera();
  auto renderer = client.renderer();

  _clientData.camera = renderer->camera();
  renderer->setCamera(*camera);

  const auto h = scene->imageHeight();
  const auto w = imageWidth(h, scene->imageAspect);

  renderer->setImageSize(w, h);
  _fbo = new GLTextureFramebuffer{w, h};
  // Bind FBO texture to read data
  glActiveTexture(GL_TEXTURE0);
  glBindTexture(GL_TEXTURE_2D, _fbo->texture());
  _pixels = new byte[w * h * 3];
  _meshFolder = client.currentMeshFolder();
  _imageFilePath = Application::assetFilePath("images/");

  auto imagePath = fs::path{_imageFilePath} / _meshFolder->name();

  fs::create_directories(imagePath);
  _featureFile = openFeatureFile((imagePath / "features.csv").string());
  _fit = _meshFolder->files().begin();
  _meshName = (*_fit)->name();
  scene->loadAndSetMesh(_meshName);
  _mfIdx = 1;
  _vpIdx = 0;
  _state = State::RUNNING;
  renderNext();
}

void
MIG::terminate()
{
  fclose(_featureFile);
  delete []_pixels;
  _client->scene()->loadAndSetMesh(_clientData.meshFilename.c_str());

  auto renderer = _client->renderer();

  renderer->setCamera(*_clientData.camera);
  renderer->setImageSize(_client->width(), _client->height());
  _vb->setCurrentViewPoint(_clientData.cvpIdx);
  _state = State::TERMINATED;
}

bool
MIG::start(MIGWindow& client)
{
  return _state == State::READY ? run(client), true : false;
}

void
MIG::cancel()
{
  if (_state == State::RUNNING)
  {
    terminate();
    reset();
  }
}

void
MIG::nextImage(ImageHandler handler)
{
  if (_fbo != nullptr)
  {
    handler((void*)(intptr_t)_fbo->texture());
    if (_state == State::RUNNING && _vpIdx < _vb->viewPointCount())
      renderNext();
  }
}

} // end namespace cg::mig
