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
// OVERVIEW: ColorTable.cpp
// ========
// Source file for simple color table.
//
// Author: Paulo Pagliosa
// Last revision: 30/07/2023

#include "ColorTable.h"

namespace cg
{ // begin namespace cg


/////////////////////////////////////////////////////////////////////
//
// ColorTable implementation
// ==========
void
setHSVColorTable(Color* colors, int size, float minHue, float maxHue)
{
  const auto hinc = (maxHue - minHue) / (size - 1);

  for (int i = 0; i < size; i++)
  {
    auto hue = i * hinc + minHue;
    auto hueCase = (int)(hue * 6);
    auto ly = 1 - 6 * hue - hueCase;
    auto lz = 1 - ly;
    float rgb[3];

    switch (hueCase)
    {
      // 0 < hue < 1/6
      case 0:
      case 6:
        rgb[0] = 1;
        rgb[1] = lz;
        rgb[2] = 0;
        break;

        // 1/6 < hue < 2/6
      case 1:
        rgb[0] = ly;
        rgb[1] = 1;
        rgb[2] = 0;
        break;

        // 2/6 < hue < 3/6
      case 2:
        rgb[0] = 0;
        rgb[1] = 1;
        rgb[2] = lz;
        break;

        // 3/6 < hue < 4/6
      case 3:
        rgb[0] = 0;
        rgb[1] = ly;
        rgb[2] = 1;
        break;

        // 4/6 < hue < 5/6
      case 4:
        rgb[0] = lz;
        rgb[1] = 0;
        rgb[2] = 1;
        break;

        // 5/6 < hue < 1
      case 5:
        rgb[0] = 1;
        rgb[1] = 0;
        rgb[2] = ly;
        break;
    }
    for (int k = 0; k < 3; ++k)
      colors[i][k] = (1 + cos((1 - rgb[k]) * math::pi<float>)) * 0.5f;
  }
}

void
setMonochromaticColorTable(Color* colors, int size, const Color& color)
{
  const auto d = 1 / (float)math::max(size - 1, 1);

  for (int i = 0; i < size; ++i)
  {
    auto c = color * (i * d);

    if (c.r > 1)
      c.r = 1;
    if (c.g > 1)
      c.g = 1;
    if (c.b > 1)
      c.b = 1;
    colors[i] = c;
  }
}

} // end namespace cg
