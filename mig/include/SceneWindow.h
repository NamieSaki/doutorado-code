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
// OVERVIEW: SceneWindow.h
// ========
// Class definition for MIG scene window.
//
// Author: Paulo Pagliosa
// Last revision: 02/07/2023

#ifndef __MIG_SceneWindow_h
#define __MIG_SceneWindow_h

#include "graph/SceneNode.h"
#include "graphics/SceneWindowBase.h"
#include "Scene.h"

namespace cg::mig
{ // begin namespace cg::mig


/////////////////////////////////////////////////////////////////////
//
// SceneWindow: MIG scene window
// ===========
class SceneWindow: public SceneWindowBase
{
public:
  Scene* scene() const
  {
    return static_cast<Scene*>(editor()->scene());
  }

  AssetFolder* currentMeshFolder() const
  {
    return _currentMeshFolder;
  }

protected:
  graph::SceneNode _currentNode;
  AssetFolderRef _rootMeshFolder;
  AssetFolderRef _currentMeshFolder;
  AssetFolderRef _sceneFolder;
  int _vbRoll{};
  int _nextFC{};
  bool _modifiable{true};
  bool _showAssets{true};
  bool _showHierarchy{true};
  bool _showInspector{true};

  using SceneWindowBase::SceneWindowBase;

  SceneBase* makeScene() override;
  void beginInitialize() override;
  void drawAttachments() override;
  void render() override;
  void gui() override;

  bool saveScene();
  void openScene(const AssetFile&);

  void loadMesh(const char*);
  long pickVertex(const ShapeMapper&, const Ray3f&) const;

  auto pickVertex(const ShapeMapper& mapper, int x, int y) const
  {
    return pickVertex(mapper, makeRay(x, y));
  }

  virtual void inspectFC(FeatureClass&) = 0;

  void openSceneCommand();
  void setShapeCommand();
  void addFeatureClassCommand();

  void addLightCommand()
  {
    scene()->addLight(new Light);
  }

  virtual void mainMenu() = 0;
  void viewMenu();

private:
  bool onKeyPress(int, int) override;
  void renderVB();

  void hierarchyWindow(const char* = "Scene Browser");
  void inspectorWindow(const char* = "Inspector");
  void assetsWindow();

  void inspectCurrentNode();
  void inspectScene();
  void inspectShape();
  void inspectLight(Light&);
  void inspectVB();

  bool treeNode(graph::SceneNode, ImGuiTreeNodeFlags);
  void treeFC(FeatureClass*, ImGuiTreeNodeFlags, float = 0);
  void treeMeshFolder(const AssetFolder&);

  void addLightButton();
  void addFeatureClassButton();
  bool deleteNodePopup();

}; // SceneWindow

} // end namespace cg::mig

#endif // __MIG_SceneWindow
