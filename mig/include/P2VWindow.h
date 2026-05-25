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
// OVERVIEW: P2VWindow.h
// ========
// Class definition for MIG P2V window.
//
// Author: Paulo Pagliosa
// Last revision: 21/10/2022

#ifndef __P2VWindow_h
#define __P2VWindow_h

#include "SceneWindow.h"
#include <map>
#include <vector>

namespace cg::mig
{ // begin namespace cg::mig

class FIdM: public SharedObject
{
public:
  struct Data
  {
    int x{-1}; // no feature
    int y;

    Data() = default;

    Data(int x, int y):
      x{x},
      y{y}
    {
      // do nothing
    }

  }; // Data

  static Reference<FIdM> New(const Scene& scene)
  {
    return New((int)scene.featureClasses().size(),
      scene.viewBall().viewPointCount());
  }

  static Reference<FIdM> New(int nfp, int nvp, int ncr = 4)
  {
    return new FIdM{nfp, nvp, ncr};
  }

  ~FIdM()
  {
    delete []_data;
  }

  auto operator ()(int vp, int cr)
  {
    return _data + (vp * _crCount + cr) * _fpCount;
  }

  auto fpCount() const
  {
    return _fpCount;
  }

  auto vpCount() const
  {
    return _vpCount;
  }

  auto crCount() const
  {
    return _crCount;
  }

private:
  int _fpCount;
  int _vpCount;
  int _crCount;
  Data* _data;

  FIdM(int nfp, int nvp, int ncr):
    _fpCount{nfp},
    _vpCount{nvp},
    _crCount{ncr},
    _data{new Data[nvp * ncr * nfp]}
  {
    // do nothing
  }

}; // FIdM

using FIdMPtr = Reference<FIdM>;
using FMap = std::map<std::string, FIdMPtr>;


/////////////////////////////////////////////////////////////////////
//
// P2VWindow: MIG P2V main window
// =========
class P2VWindow final: public SceneWindow
{
public:
  P2VWindow(int width, int height):
    SceneWindow{"MIG Pixel to Vertex Converter v1.0", width, height}
  {
    _modifiable = false;
  }

private:
  FMap _fMap; // feature pixel map
  std::vector<std::map<int, int>> _vList; // (possible) vertex id list

  void readScene(const char*);
  void readFeatures(const char*);
  void saveVertexList();

  void p2v();

  void initialize() override;
  void drawAttachments() override;
  void inspectFC(FeatureClass&) override;
  void mainMenu() override;

  void fileMenu();

}; // P2VWindow

} // end namespace cg::mig

#endif // __P2VWindow_h
