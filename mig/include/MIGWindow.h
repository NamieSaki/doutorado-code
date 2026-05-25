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
// OVERVIEW: MIGWindow.h
// ========
// Class definition for MIG main window.
//
// Author: Paulo Pagliosa
// Last revision: 01/07/2023

#ifndef __MIGWindow_h
#define __MIGWindow_h

#include "MIG.h"
#include "SceneWindow.h"

namespace cg::mig
{ // begin namespace cg::mig

inline auto
aspectRatio(const GLWindow& window)
{
  return float(window.width()) / window.height();
}


/////////////////////////////////////////////////////////////////////
//
// MIGWindow: MIG main window
// =========
class MIGWindow final: public SceneWindow
{
public:
  MIGWindow(int width, int height):
    SceneWindow{"Mesh Image Generator v1.0", width, height}
  {
    // do nothing
  }

private:
  bool _runFlag{};
  MIG _mig;

  void render() override;
  bool onMouseLeftPress(int, int) override;
  void inspectFC(FeatureClass&) override;
  void mainMenu() override;

  void showRunningDialog();
  void fileMenu();
  void sceneMenu();

}; // MIGWindow

} // end namespace cg::mig

#endif // __MIGWindow_h
