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
// OVERVIEW: Geosphere.cpp
// ========
// Source file for geospehere.
//
// Author: Paulo Pagliosa
// Last revision: 30/07/2023

#include "Geosphere.h"
#include <cassert>
#include <cstring>
#include <map>

namespace cg
{ // begin namespace cg

static inline void
setIcosahedronVertices(vec3f v[12])
{
  constexpr auto sqrt_5 = float(2.2360679774997896964091736687313);
  constexpr auto phi = (1 + sqrt_5) * 0.5f;
  const auto s = 1 / sqrt(1 + phi * phi);
  const auto p = phi * s;

  v[ 0] = { s,  p,  0};
  v[ 1] = {-s,  p,  0};
  v[ 2] = { s, -p,  0};
  v[ 3] = {-s, -p,  0};
  v[ 4] = { 0,  s,  p};
  v[ 5] = { 0, -s,  p};
  v[ 6] = { 0,  s, -p};
  v[ 7] = { 0, -s, -p};
  v[ 8] = { p,  0,  s};
  v[ 9] = {-p,  0,  s};
  v[10] = { p,  0, -s};
  v[11] = {-p,  0, -s};
}

static inline void
setIcosahedronTriangles(TriangleMesh::Triangle t[20])
{
  t[ 0] = { 0,  1,  4};
  t[ 1] = { 1,  9,  4};
  t[ 2] = { 4,  9,  5};
  t[ 3] = { 5,  9,  3};
  t[ 4] = { 2,  3,  7};
  t[ 5] = { 3,  2,  5};
  t[ 6] = { 7, 10,  2};
  t[ 7] = { 0,  8, 10};
  t[ 8] = { 0,  4,  8};
  t[ 9] = { 8,  2, 10};
  t[10] = { 8,  4,  5};
  t[11] = { 8,  5,  2};
  t[12] = { 1,  0,  6};
  t[13] = {11,  1,  6};
  t[14] = { 3,  9, 11};
  t[15] = { 6, 10,  7};
  t[16] = { 3, 11,  7};
  t[17] = {11,  6,  7};
  t[18] = { 6,  0, 10};
  t[19] = { 9,  1, 11};
}

template <typename T>
static inline auto
copyArray(T* dst, const T* src, int count)
{
  return static_cast<T*>(memcpy(dst, src, sizeof(T) * count));
}

template <typename T>
static inline auto
newCopyArray(const T* src, int count)
{
  return copyArray<T>(new T[count], src, count);
}

// Make an icosahdedron of unit radius
static inline auto
makeIcosahedron()
{
  constexpr auto nv = 12;
  constexpr auto nt = 20;
  TriangleMesh::Data data;

  data.vertexCount = nv;
  data.vertices = new vec3f[nv];
  setIcosahedronVertices(data.vertices);
  data.triangleCount = nt;
  data.triangles = new TriangleMesh::Triangle[nt];
  setIcosahedronTriangles(data.triangles);
  data.vertexNormals = newCopyArray(data.vertices, nv);
  return new TriangleMesh{std::move(data)};
}

static inline auto
heId(int i, int j)
{
  return (int64_t(j) << 32) | i;
}

// Subdivide each triangular face of a geosphere of *UNIT*
// radius into new four triangular faces.
static auto
subdivide(const TriangleMesh* geosphere)
{
  using HalfedgeMap = std::map<int64_t, int>;

  const auto& data = geosphere->data();
  auto nv = data.vertexCount;
  auto nt = data.triangleCount;
  const auto ne = nv + nt - 2; // Euler's Polyhedral Formula
  TriangleMesh::Data nd;

  nd.vertices = new vec3f[nd.vertexCount = nv + ne];
  copyArray(nd.vertices, data.vertices, nv);
  nd.triangles = new TriangleMesh::Triangle[nd.triangleCount = nt * 4];

  HalfedgeMap heMap;
  auto t = nd.triangles;

  for (int tidx = 0; tidx < nt; ++tidx, t += 4)
  {
    auto [v0, v1, v2] = data.triangles[tidx].v;
    const auto& p0 = data.vertices[v0];
    const auto& p1 = data.vertices[v1];
    const auto& p2 = data.vertices[v2];
    auto& m0 = heMap[heId(v0, v1)];
    auto& m1 = heMap[heId(v1, v2)];
    auto& m2 = heMap[heId(v2, v0)];

    if (!m0)
    {
      nd.vertices[nv] = (p0 + p1).versor();
      heMap[heId(v1, v0)] = m0 = nv++;
    }
    if (!m1)
    {
      nd.vertices[nv] = (p1 + p2).versor();
      heMap[heId(v2, v1)] = m1 = nv++;
    }
    if (!m2)
    {
      nd.vertices[nv] = (p2 + p0).versor();
      heMap[heId(v0, v2)] = m2 = nv++;
    }
    t[0] = {v0, m0, m2};
    t[1] = {m0, m1, m2};
    t[2] = {v1, m1, m0};
    t[3] = {m1, v2, m2};
  }
  nd.vertexNormals = newCopyArray(nd.vertices, nd.vertexCount);
  return new TriangleMesh{std::move(nd)};
}

inline Reference<TriangleMesh>
makeGeosphere(int subdivision)
{
  assert(subdivision >= 1);

  Reference<TriangleMesh> mesh = makeIcosahedron();

  for (int i = 0; i < subdivision; ++i)
    mesh = subdivide(mesh);
  return mesh;
}


/////////////////////////////////////////////////////////////////////
//
// Geosphere implementation
// =========
Geosphere::Geosphere(int subdivision):
  _subdivision{subdivision},
  _mesh{makeGeosphere(subdivision)}
{
  // do nothing
}

bool
Geosphere::setSubdivision(int subdivision)
{
  if (subdivision < 1 || _subdivision == subdivision)
    return false;
  if (subdivision > _subdivision)
    while (_subdivision++ < subdivision)
      _mesh = subdivide(_mesh);
  else
  {
    _mesh = makeGeosphere(subdivision);
    _subdivision = subdivision;
  }
  return true;
}

} // end namespace cg
