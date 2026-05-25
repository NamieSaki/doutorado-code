//[]---------------------------------------------------------------[]
//|                                                                 |
//| Copyright (C) 2019, 2023 Paulo Pagliosa.                        |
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
// OVERVIEW: ParticleArray.h
// ========
// Class definition for particle array.
//
// Author: Paulo Pagliosa
// Last revision: 17/01/2023

#ifndef __ParticleArray_h
#define __ParticleArray_h

#include "geometry/PointArray.h"

namespace cg::sim
{ // begin namespace cg::sim

template <typename vec_type, typename index_t>
using ParticleArrayBase = PointArray<ArrayAllocator,
  index_t,
  vec_type,
  vec_type>; // velocity


/////////////////////////////////////////////////////////////////////
//
// ParticleArray: particle array class
// =============
template <int D, typename real, typename index_t = int32_t>
class ParticleArray: public ParticleArrayBase<Vector<real, D>, index_t>
{
public:
  using vec_type = Vector<real, D>;
  using Base = ParticleArrayBase<vec_type, index_t>;
  using ParticleId = typename Base::PointId;

  ParticleArray(index_t capacity):
    Base{capacity}
  {
    // do nothing
  }

  const auto& velocity(ParticleId i) const
  {
    return this->template get<1>(i);
  }

  auto& velocity(ParticleId i)
  {
    return this->template get<1>(i);
  }

  void setVelocity(ParticleId i, const vec_type& v)
  {
    velocity(i) = v;
  }

}; // ParticleArray

template <int D, typename real, typename index_t>
inline auto
activePointFlag(const ParticleArray<D, real, index_t>& points, index_t i)
{
  return points.active(i);
}

} // end namespace cg::sim

#endif // __ParticleArray_h
