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
// OVERVIEW: Geosphere.h
// ========
// Class definition for geospehere.
//
// Author: Paulo Pagliosa
// Last revision: 22/09/2022

#ifndef __Geosphere_h
#define __Geosphere_h

#include "geometry/TriangleMesh.h"

namespace cg
{ // begin namespace cg


/////////////////////////////////////////////////////////////////////
//
// Geosphere: gesphere source class
// =========
class Geosphere
{
public:
  Geosphere(int = 1);

  const TriangleMesh* mesh() const
  {
    return _mesh;
  }

  auto subdivision() const
  {
    return _subdivision;
  }

  bool setSubdivision(int subdivision);

private:
  int _subdivision;
  Reference<TriangleMesh> _mesh;

}; // Geosphere

} // end namespace cg

#endif // __Geosphere_h
