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
// OVERVIEW: MIG.h
// ========
// Class definition for MIG.
//
// Author: Paulo Pagliosa
// Last revision: 15/10/2022

#ifndef __MIG_h
#define __MIG_h

#include "graphics/GLRenderer.h"
#include "graphics/GLTextureFrameBuffer.h"
#include "Scene.h"

namespace cg::mig
{ // begin namespace cg::mig

class MIGWindow;


/////////////////////////////////////////////////////////////////////
//
// MIG: MIG class
// ===
class MIG
{
public:
  using ImageHandler = std::function<void(void*)>;

  enum class State
  {
    READY,
    RUNNING,
    TERMINATED
  };

  auto state() const
  {
    return _state;
  }

  auto meshFileIndex() const
  {
    return _mfIdx;
  }

  auto meshFilename() const
  {
    return _meshName;
  }

  auto viewPointIndex() const
  {
    return _vpIdx;
  }

  bool start(MIGWindow&);
  void cancel();

  void reset()
  {
    if (_state == State::TERMINATED)
      _state = State::READY;
  }

  void nextImage(ImageHandler);

private:
  using byte = unsigned char;

  State _state{State::READY};
  MIGWindow* _client;

  struct ClientData
  {
    std::string meshFilename;
    Reference<Camera> camera;
    int cvpIdx;

  } _clientData;

  Reference<GLTextureFramebuffer> _fbo;
  RefSetIterator<AssetFile> _fit;
  AssetFolderRef _meshFolder;
  std::string _imageFilePath;
  const char* _meshName;
  FILE* _featureFile;
  byte* _pixels;
  ViewBall* _vb;
  int _mfIdx;
  int _vpIdx;

  void run(MIGWindow&);
  void renderNext();
  void saveImage(int);
  void saveFeaturePoints(const char*);
  void terminate();

}; // MIG

} // end namespace cg::mig

#endif // __MIG_h
