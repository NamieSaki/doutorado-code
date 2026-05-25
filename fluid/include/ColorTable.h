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
// OVERVIEW: ColorTable.h
// ========
// Class definition for simple color table.
//
// Author: Paulo Pagliosa
// Last revision: 23/01/2022

#ifndef __ColorTable_h
#define __ColorTable_h

#include "core/SharedObject.h"
#include "graphics/Color.h"

namespace cg
{ // begin namespace cg


/////////////////////////////////////////////////////////////////////
//
// ColorTableBase: simple color table base class
// ==============
template <int N>
class ColorTableBase
{
public:
  static_assert(N >= 0, "Invalid color table size");

  HOST DEVICE
  constexpr auto size() const
  {
    return N;
  }

  HOST DEVICE
  const auto& operator [](int i) const
  {
    return _colors[i];
  }

  HOST DEVICE
  auto minScalar() const
  {
    return _minScalar;
  }

  HOST DEVICE
  auto maxScalar() const
  {
    return _minScalar + _delta;
  }

  template <typename real>
  void setScalarRange(real s0, real s1)
  {
    _minScalar = (float)math::min(s0, s1);
    _delta = (float)math::abs(s1 - s0);
  }

  template <typename real>
  HOST DEVICE
  const auto& map(real s) const
  {
    auto i = (int)((s - _minScalar) / _delta * N);
    return _colors[i < 0 ? 0 : (i >= N ? N - 1 : i)];
  }

protected:
  Color _colors[N];
  float _minScalar;
  float _delta;

}; // ColorTableBase

void setHSVColorTable(Color*, int, float, float);
void setMonochromaticColorTable(Color*, int, const Color&);


/////////////////////////////////////////////////////////////////////
//
// ColorTable: simple color table class
// ==========
template <int N = 256>
class ColorTable: public ColorTableBase<N>, public SharedObject
{
public:
  static Reference<ColorTable<N>> jet();
  static Reference<ColorTable<N>> monochromatic(const Color&);

  static auto gray()
  {
    return monochromatic(Color::white);
  }

private:
  ColorTable()
  {
    this->_minScalar = 0;
    this->_delta = 1;
  }

  ColorTable(float minHue, float maxHue):
    ColorTable{}
  {
    setHSVColorTable(this->_colors, N, minHue, maxHue);
  }

}; // ColorTable

template <int N>
inline Reference<ColorTable<N>>
ColorTable<N>::jet()
{
  return new ColorTable<N>{float(2) / 3, 0};
}

template <int N>
Reference<ColorTable<N>>
ColorTable<N>::monochromatic(const Color& color)
{
  auto ct = new ColorTable<N>{};

  setMonochromaticColorTable(ct->_colors, N, color);
  return ct;
}

} // end namespace cg

#endif // __ColorTable_h
