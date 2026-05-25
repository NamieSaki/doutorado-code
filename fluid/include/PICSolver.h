#ifndef __PICSolver_h
#define __PICSolver_h

#define _RUN_GRANULAR

//#define _PIC_DEBUG
#define _COLORED_TREE
#define _USE_OMP
#define _TEMP_CODE

#include "geometry/Index2.h"
#include "tbgg/FaceToParticleStencil.h"
#include "tbgg/ParticleToFaceStencil.h"
#include "Collider.h"
#include "HaltonPointGenerator.h"
#include "PBSolver.h"
#include "PICPressureSolver.h"
#include "BoundaryDetector.h"
#include "SimpleLog.h"
#include "TestUtils.h"
#ifdef _USE_OMP
#include <omp.h>
#endif // _USE_OMP

namespace cg::sim
{ // begin namespace cg::sim

template <int D> struct ReseedingParams;

template <>
struct ReseedingParams<2>
{
  static constexpr auto minParticles = 3u;
  static constexpr auto maxParticles = 12u;
  static constexpr auto dflParticles = 4u;

};

template <>
struct ReseedingParams<3>
{
  static constexpr auto minParticles = 6u;
  static constexpr auto maxParticles = 15u;
  static constexpr auto dflParticles = 8u;

};

namespace pic
{ // begin namespace pic

template <typename real>
struct DebugInfo
{
  real minPressure;
  real maxPressure;

}; // DebugInfo

} // end namespace pic


/////////////////////////////////////////////////////////////////////
//
// PICSolver: PIC solver class
// =========
template <int D, typename real, typename index_t = int32_t>
class PICSolver: public PBSolver<D, real, index_t>
{
public:
  class Builder;

  using Solver = PICSolver<D, real>;
  using Base = PBSolver<D, real, index_t>;
  using vec_type = typename Base::vec_type;
  using bounds_type = typename Base::bounds_type;
  using Particles = typename Base::Particles;
  using Emitter = typename Base::Emitter;

  class Traits
  {
  public:
    using PointId = index_t;
    using Points = Particles;
    using vec_type = Vector<real, D>;
    using FaceContent = real;

    struct CellContent
    {
      index_t id;
      real pressure;

    }; // CellContent

  }; // Traits

  using Tree = tbgg::TBGG<D, Traits>;
  using Face = tbgg::Face<D, Traits>;
  using Grid = tbgg::ControlGrid<D, real>;
  using CellIterator = typename Tree::CellIterator;
  using LaplacianMap = tbgg::LaplacianWeightMap<D, Traits>;
  using PDMap = tbgg::PDWeightMap<D, Traits>;

  SimpleLog log;
  pic::DebugInfo<real> debugInfo;

  static auto fluidCell(const CellIterator& cell)
  {
    return !Tree::emptyCell(cell);
  }

  static auto solidCell(const CellIterator& cell)
  {
    return cell.color() == (int)Tree::CellColor::BORDER_NON_EMPTY;
  }

  static auto fluidFace(const Face& face)
  {
    const auto& c0 = face.cell(0);
    const auto& c1 = face.cell(1);

    return !c0.isNull() && !c1.isNull() &&
      (fluidCell(c0) && !solidCell(c1) || fluidCell(c1) && !solidCell(c0));
  }

  Tree* tree() const
  {
    return _tree;
  }

  const auto& resolution() const
  {
    return _tree->resolution();
  }

protected:
  using VectorSupplier = std::function<vec_type(const vec_type&)>;
  using PressureSolver = PICPressureSolver<D, real, index_t>;
  using BoundarySolver = BoundaryDetector<D, real, index_t>;
  using CellVector = std::vector<CellIterator>;
  using FaceVector = std::vector<Face*>;

  PICSolver(index_t maxParticles,
    const bounds_type& bounds,
    uint32_t minDepth,
    uint32_t maxDepth,
    uint32_t maxParticlesPerCell):
    Base{maxParticles, bounds}
  {
    HaltonPointGenerator<D, real>{}.execute(_haltonPoints);
    Grid::setFatFactor(1);
    Tree::setFatFactor(1);

    using CellIndex = typename Grid::CellIndex;

    _grid = new Grid{bounds, CellIndex{1LL << maxDepth}};
    _tree = Tree::New(bounds,
      this->particles(),
      minDepth,
      maxDepth,
      maxParticlesPerCell);
#ifdef _RUN_GRANULAR
    this->gravity.y = -0.1f;
    spring = real(0.8);
    damping = real(0.02);
    shear = real(0.02);
    _invMass = real(66);
#else
    this->setTimeStep(1.0f / 3000); // TODO
#endif // _RUN_GRANULAR
  }

  bool solveStep() override;

  void reseed(bool, VectorSupplier);
  void reseedCell(CellIterator&, size_t, VectorSupplier);

  void transferFromParticlesToFaces();
  void transferFromFacesToParticles();

  Stopwatch::ms_time detectBoundary();
  void applyExternalForces();
  Stopwatch::ms_time computePressure();
  void moveParticles();

private:
  using Reseeding = ReseedingParams<D>;
  using HaltonPoints = std::array<vec_type, Reseeding::maxParticles>;

  Reference<Tree> _tree;
  Reference<Grid> _grid;
  CellVector _fluidCells;
  FaceVector _fluidFaces;
  HaltonPoints _haltonPoints;
  // Laplacian stencil weights map
  LaplacianMap _laplacianMap;
  // Parcial derivatives stencil weights map
  PDMap _pdMap;

  void updateFluidCellVector()
  {
    index_t cellId{};
    // **BEGIN TEMPORARY CODE!!!
    const auto tree = this->tree();
    const auto r = tree->resolution();
    auto fluidBounds = tree->bounds();
    const auto min = fluidBounds.min() + r;
    const auto max = fluidBounds.max() - r;

    fluidBounds.set(min, max);
    // **END
    _fluidCells.clear();
    _fluidCells.reserve(_tree->leafCount());
    for (auto cell = _tree->leafBegin(); !cell.isNull(); ++cell)
    {
      auto& cellData = cell.data().data();

      if (fluidCell(cell))
      {
        cellData.id = cellId++;
        _fluidCells.push_back(cell);
      }
      else
        cellData.pressure = 0;
    }
  }

  void updateFluidFaceVector()
  {
    _fluidFaces.clear();
    _fluidFaces.reserve(_tree->faces().size());
    for (auto& face : _tree->faces())
      if (fluidFace(face))
        _fluidFaces.push_back(&face);
      else
        face.data() = 0;
  }

  void updateControlGrid()
  {
    using namespace tbgg;
    using CellIndex = typename Grid::CellIndex;

    // Set all cells as EMPTY
    _grid->clear();

    // Cells containing a particle are set as FLUID
    const auto& points = this->particles();
    auto np = points.size();

    for (decltype(np) i = 0; i < np; ++i)
      (*_grid)[points[i]] = CellType::FLUID;

    // Border cells are set as SOLID
    const auto gridSize = _grid->size();

    for (decltype(gridSize.y) y = 0; y < gridSize.y; ++y)
    {
      (*_grid)[CellIndex{0, y}] = CellType::SOLID;
      (*_grid)[CellIndex{gridSize.x - 1, y}] = CellType::SOLID;
    }
    for (decltype(gridSize.x) x = 0; x < gridSize.x; ++x)
    {
      (*_grid)[CellIndex{x, 0}] = CellType::SOLID;
      (*_grid)[CellIndex{x, gridSize.y - 1}] = CellType::SOLID;
    }
  }

  void updateGrid()
  {
    updateControlGrid();
    _tree->rebuild(*_grid);
    updateFluidCellVector();
    updateFluidFaceVector();
  }

  static auto interfaceCell(const CellIterator& cell)
  {
    return cell.color() == (int)Tree::CellColor::INTERFACE_NON_EMPTY;
  }

  class ParticlesToFacesTransfer
  {
  public:
    ParticlesToFacesTransfer(Tree& tree):
      _stencil{tree}
    {
      // do nothing
    }

    // This functor is called once for the target face
    auto operator ()(const Face& face)
    {
      _stencil.setTarget(face);

      Points points{rbf::maxStencilSize()};
      Values values{rbf::maxStencilSize()};
      const auto& particles = _stencil.tree().points();
      auto stencilSize = _stencil.pointsAndValues(points,
        values,
        [&](auto pid, auto d)
        {
          assert(particles.active(pid));
          return particles.velocity(pid)[d];
        });
      auto minValue = +math::Limits<real>::inf();
      auto maxValue = -math::Limits<real>::inf();

      for (int i = 0; i < stencilSize; ++i)
      {
        if (values[i] < minValue)
          minValue = values[i];
        if (values[i] > maxValue)
          maxValue = values[i];
      }

      real v;

      if (stencilSize < PolyBasis1::size())
        v = rbf::interpolate(_stencil.targetPoint(),
          points.data(),
          values.data(),
          stencilSize,
          RBF{},
          PolyBasis0{});
      else
        v = rbf::interpolate(_stencil.targetPoint(),
          points.data(),
          values.data(),
          stencilSize,
          RBF{},
          PolyBasis1{});
      return math::clamp(v, minValue, maxValue);
    }

  private:
    using Stencil = tbgg::ParticleToFaceStencil<D, Traits>;
    using Points = typename Stencil::Points;
    using Values = typename Stencil::Values;
    using PolyBasis0 = rbf::PolyBasis0<D, double>;
    using PolyBasis1 = rbf::PolyBasis1<D, double>;
    using RBF = rbf::PHS3<D, double>;

    Stencil _stencil;

  }; // ParticlesToFacesTransfer

  class FacesToParticlesTransfer
  {
  public:
    FacesToParticlesTransfer(Tree& tree):
      _stencil{tree}
    {
      // do nothing
    }

    void setTargetCell(const CellIterator& cell)
    {
      _stencil.setTargetCell(cell, fluidFace, fluidCell);
      for (int d = 0; d < D; ++d)
      {
        _stencil.setAxis(d);
        _stencil.pointsAndValues(_points[d], _values[d]);

        auto& minValue = _minValue[d];
        auto& maxValue = _maxValue[d];
        auto* values = _values[d].data();

        minValue = +math::Limits<real>::inf();
        maxValue = -math::Limits<real>::inf();
        for (int n = _values[d].size(), i = 0; i < n; ++i)
        {
          if (values[i] < minValue)
            minValue = values[i];
          if (values[i] > maxValue)
            maxValue = values[i];
        }
      }
    }

    // This functor is called for each particle within the
    // target cell
    auto operator ()(const vec_type& p)
    {
      setTarget(p);

      auto v = vec_type::null();

      for (int d = 0; d < D; ++d)
      {
        _stencil.setAxis(d);

        auto vi = rbf::interpolate(_stencil.targetPoint(),
          _points[d].data(),
          _values[d].data(),
          _stencil.neighborCount(),
          RBF{},
          PolyBasis{});

        v[d] = math::clamp(vi, _minValue[d], _maxValue[d]);
      }
      return v;
    }

  private:
    using Stencil = tbgg::FaceToParticleStencil<D, Traits>;
    using Points = typename Stencil::Points;
    using Values = typename Stencil::Values;
    using PolyBasis = rbf::PolyBasis1<D, double>;
    using RBF = rbf::PHS3<D, double>;

    Stencil _stencil;
    Points _points[D];
    Values _values[D];
    real _minValue[D];
    real _maxValue[D];

    void setTarget(const vec_type& p)
    {
      if (_stencil.targetCell().isNull())
        _stencil.setTargetCell(_stencil.tree().pickLeaf(p));
      _stencil.setTargetPoint(p);
    }
    
  }; // FacesToParticlesTransfer

  friend Builder;
  friend PressureSolver;
  friend BoundarySolver;

#ifdef _RUN_GRANULAR
public:
  real spring;
  real damping;
  real shear;

  void setParticleMass(real mass)
  {
    if (mass > 0)
      _invMass = 1 / mass;
  }

  auto particleMass() const
  {
    return 1 / _invMass;
  }

private:
  real _invMass;
  std::vector<vec_type> _forces;

  void computeParticleForces();
  void updateParticleState();
  int testC2CStencil();
  int testC2FStencil();
#endif // _RUN_GRANULAR

public:
  static Builder& builder();

}; // PICSolver

template <int D, typename real, typename index_t>
inline void
PICSolver<D, real, index_t>::reseedCell(CellIterator& cell,
  size_t nnp,
  VectorSupplier velocityAt)
{
  auto& particles = this->particles();
  auto& pids = cell.data();
  // current number of particles
  auto cnp = pids.size();

  // remove excess particles
  for (; cnp > nnp; --cnp)
  {
    auto pit = pids.begin();
    auto pid = *pit;

    pids.remove(pit);
    particles.remove(pid);
  }
  // add new particles if needed
  for (; cnp < nnp; ++cnp)
    if (auto pid = particles.add({}, {}); pid == -1)
      runtimeError("Reseed: full particle array");
    else
      pids.add(pid);
  // set particle position and velocity
  assert(cnp == nnp && cnp == pids.size());

  const auto bounds = _tree->bounds(cell);
  const auto cellSize = bounds.size();
  size_t i = 0;

  for (auto pid : pids)
  {
    assert(particles.active(pid));

    const auto p = bounds.min() + _haltonPoints[i++] * cellSize;

    assert(bounds.contains(p));
    particles.set(pid, p, velocityAt(p));
  }
}

template <int D, typename real, typename index_t>
inline void
PICSolver<D, real, index_t>::reseed(bool skipInterface,
  VectorSupplier velocityAt)
{
#ifdef _PIC_DEBUG
  const auto& particles = this->particles();
  size_t cellCount = 0;

  printf("#Particles: %d\n", particles.activeCount());
#endif // _PIC_DEBUG
  for (auto& cell : _fluidCells)
  {
    auto np = cell.data().size();

    assert(np != 0);
    if (!(skipInterface && interfaceCell(cell)))
    {
      if (np < ReseedingParams<D>::minParticles)
        np = ReseedingParams<D>::dflParticles;
      else if (np > ReseedingParams<D>::maxParticles)
        np = ReseedingParams<D>::maxParticles;
      else
        continue;
      reseedCell(cell, np, velocityAt);
#ifdef _PIC_DEBUG
      ++cellCount;
#endif // _PIC_DEBUG
    }
  }
#ifdef _PIC_DEBUG
  printf("#Particles (after reseeding): %d\n"
    "#Reseeded cells: %lld\n",
    particles.activeCount(),
    cellCount);
#endif // _PIC_DEBUG
}

template <int D, typename real, typename index_t>
inline void
PICSolver<D, real, index_t>::transferFromParticlesToFaces()
{
  auto nf = (int)_fluidFaces.size();

#ifdef _USE_OMP
#pragma omp parallel for
#endif // _USE_OMP
  for (int i = 0; i < nf; ++i)
  {
    auto face = _fluidFaces[i];
    auto v = ParticlesToFacesTransfer{*this->_tree}(*face);

    face->setData(v);
  }
}

template <int D, typename real, typename index_t>
inline void
PICSolver<D, real, index_t>::transferFromFacesToParticles()
{
  auto& particles = this->particles();
  auto nc = (int)_fluidCells.size();

#ifdef _USE_OMP
#pragma omp parallel for
#endif // _USE_OMP
  for (int i = 0; i < nc; ++i)
  {
    auto& cell = _fluidCells[i];
    const auto& pids = cell.data();

    assert(pids.size() != 0);

    FacesToParticlesTransfer f2p{*this->_tree};

    f2p.setTargetCell(cell);
    for (auto pid : pids)
    {
      assert(particles.active(pid));
      particles.setVelocity(pid, f2p(particles.position(pid)));
    }
  }
}

namespace pic
{ // begin namespace pic

struct SolverStats
{
  Stopwatch::ms_time step0; // grid updating
  Stopwatch::ms_time step1; // reseeding
  Stopwatch::ms_time step2; // particle-to-grig transfer
  Stopwatch::ms_time step3; // external forces
  Stopwatch::ms_time step4; // pressure
  Stopwatch::ms_time step5; // grid-to-particle transfer
  Stopwatch::ms_time step6; // advection
  Stopwatch::ms_time total;

}; // SolverStats

} // end namespace pic

#ifdef _RUN_GRANULAR
template <int D, typename real, typename index_t>
inline void
PICSolver<D, real, index_t>::computeParticleForces()
{
  const auto& particles = this->particles();

  _forces.resize(particles.size());

  auto tree = this->tree();
  const auto dt = this->timeStep();
  const auto nc = (int)_fluidCells.size();
  const auto diameter = tree->resolution().x;
  auto collideParticles = [&](auto& pi, auto& vi, auto& pj, auto& vj)
  {
    auto f_ij = vec_type::null();
    auto p_ij = pj - pi;
    auto d_ij = p_ij.length();

    // Is d_ij zero? Wow, what a lot of pressure!!
    // Let us ignore this infinite repulsive force
    // and (hopeful) wait for some space to appear
    // between those particles...
    if (!math::isZero(d_ij)) 
      if (auto r_ij = diameter - d_ij; r_ij > 0)
      {
        auto n_ij = p_ij * (1 / d_ij);
        auto v_ij = vj - vi;
        auto t_ij = v_ij - v_ij.dot(n_ij) * n_ij;

        // spring force
        f_ij -= n_ij * (r_ij * this->spring);
        // dashpot (damping) force
        f_ij += v_ij * this->damping;
        // tangential shear force
        f_ij += t_ij * this->shear;
      }
    return f_ij;
  };

#ifdef _USE_OMP
#pragma omp parallel for
#endif // _USE_OMP
  for (int i = 0; i < nc; ++i)
    for (auto pid : _fluidCells[i].data())
    {
      assert(particles.active(pid));

      const auto& pi = particles.position(pid);
      const auto& vi = particles.velocity(pid);
      auto force = vec_type::null();
      typename Tree::pid_list nids;

      tree->findNeighbors(pi, diameter, nids);
      for (auto nid : nids)
      {
        if (nid == pid)
          continue;
        assert(particles.active(nid));

        const auto& pj = particles.position(nid);
        const auto& vj = particles.velocity(nid);

        force += collideParticles(pi, vi, pj, vj);
      }
      _forces[pid] = force;
    }
}

template <int D, typename real, typename index_t>
inline void
PICSolver<D, real, index_t>::updateParticleState()
{
  auto& particles = this->particles();
  auto dt = this->timeStep();
  auto nc = (int)_fluidCells.size();
  const auto& bounds = this->tree()->bounds();
  //const auto& min = bounds.min();
  //const auto& max = bounds.max();
  constexpr auto eps = real{1e-5};
  // **BEGIN TEMPORARY CODE!!!
  const auto r = this->tree()->resolution();
  const auto min = bounds.min() + r;
  const auto max = bounds.max() - r;
  // **END

#ifdef _USE_OMP
#pragma omp parallel for
#endif // _USE_OMP
  for (int i = 0; i < nc; ++i)
    for (auto pid : _fluidCells[i].data())
    {
      assert(particles.active(pid));

      auto& p = particles.position(pid);
      auto& v = particles.velocity(pid);

      v += (_forces[pid] * _invMass + this->gravity) * dt;
      p += v * dt;
      for (int d = 0; d < D; ++d)
      {
        if (p[d] <= min[d])
        {
          p[d] = min[d] + eps;
          v[d] *= -damping;
        }
        if (p[d] >= max[d])
        {
          p[d] = max[d] - eps;
          v[d] *= -damping;
        }
      }
      _forces[pid] = 0;
    }
}

#define _TEST_STENCIL_MAPS

template <int D, typename real, typename index_t>
inline int
PICSolver<D, real, index_t>::testC2CStencil()
{
  using C2CStencil = tbgg::CellToCellStencil<D, Traits>;
  using C2CWeights = tbgg::Weights<C2CStencil>;

  int regularCount{};
  auto tree = this->tree();
  auto nc = (int)_fluidCells.size();

#ifdef _USE_OMP
#pragma omp parallel reduction(+:regularCount)
#endif // _USE_OMP
  {
    C2CWeights _c2cWeights;
    auto c2cWeights = &_c2cWeights;
    C2CStencil c2cStencil{*tree};

#ifdef _USE_OMP
#pragma omp for
#endif // _USE_OMP
    for (int i = 0; i < nc; ++i)
    {
      const auto& cell = _fluidCells[i];

      c2cStencil.setTarget(cell);
      if (c2cStencil.regular())
        ++regularCount;
      else
#ifdef _TEST_STENCIL_MAPS
        _laplacianMap.weights(c2cStencil, c2cWeights);
#else
        _laplacianMap.computeWeights(c2cStencil, *c2cWeights);
#endif // _TEST_STENCIL_MAPS
    }
  }
  return regularCount;
}

template <int D, typename real, typename index_t>
inline int
PICSolver<D, real, index_t>::testC2FStencil()
{
  using C2FStencil = tbgg::CellToFaceStencil<D, Traits>;
  using C2FWeights = tbgg::Weights<C2FStencil>;

  auto isRegular = [](const auto& face)
  {
    const auto& c0 = face.cell(0);
    const auto& c1 = face.cell(1);
    assert(!c0.isNull() && !c1.isNull());

    return c0.depth() == c1.depth();
  };
  int regularCount{};
  auto tree = this->tree();
  auto nf = (int)_fluidFaces.size();

#ifdef _USE_OMP
#pragma omp parallel reduction(+:regularCount)
#endif // _USE_OMP
  {
    C2FWeights _c2fWeights;
    auto c2fWeights = &_c2fWeights;
    C2FStencil c2fStencil{*tree};

#ifdef _USE_OMP
#pragma omp for
#endif // _USE_OMP
    for (int i = 0; i < nf; ++i)
    {
      auto face = _fluidFaces[i];

      if (isRegular(*face))
        ++regularCount;
      else
      {
        c2fStencil.setTarget(*face);
#ifdef _TEST_STENCIL_MAPS
        _pdMap.weights(c2fStencil, c2fWeights);
#else
        _pdMap.computeWeights(c2fStencil, *c2fWeights);
#endif // _TEST_STENCIL_MAPS
      }
    }
  }
  return regularCount;
}

template <int D, typename real, typename index_t>
bool
PICSolver<D, real, index_t>::solveStep()
{
  pic::SolverStats s;
  Stopwatch timer;

  log.printf("**Begin time step %lld\n", this->currentStep());
  s.total = 0;
  // update the grid
  log.printf("Updating the grid............................. ");
  timer.start();
  updateGrid();
  s.total += s.step0 = timer.lap();
  timer.reset();
  log.printf("%g ms\n", s.step0);
  // detect the boundary particles (not timed)
  detectBoundary();
  // apply external forces
  log.printf("Computing particle forces..................... ");
  timer.start();
  computeParticleForces();
  s.total += s.step1 = timer.lap();
  log.printf("%g ms\n", s.step1);
  timer.reset();
  // move particles
  log.printf("Moving particles.............................. ");
  timer.start();
  updateParticleState();
  s.total += s.step2 = timer.lap();
  log.printf("%g ms\n", s.step2);
  timer.reset();
  // testing C2C stencil
  log.printf("Testing C2C stencil........................... ");
  {
    auto c2cHits = _laplacianMap.hitCount();

    timer.start();

    auto regularCount = testC2CStencil();

    s.total += s.step3 = timer.lap();
    c2cHits = _laplacianMap.hitCount() - c2cHits;
    log.printf("%g ms\n", s.step3);
    log.printf("C2C regular stencils: %d/%lld\n",
      regularCount,
      _fluidCells.size());
    log.printf("C2C map hits: %d\n", c2cHits);
  }
  timer.reset();
  // testing C2F stencil
  log.printf("Testing C2F stencil........................... ");
  {
    auto c2fHits = _pdMap.hitCount();

    timer.start();

    auto regularCount = testC2FStencil();

    s.total += s.step4 = timer.lap();
    c2fHits = _pdMap.hitCount() - c2fHits;
    log.printf("%g ms\n", s.step4);
    log.printf("C2F regular stencils: %d/%lld\n",
      regularCount,
      _fluidFaces.size());
    log.printf("C2F map hits: %d\n", c2fHits);
  }
  log.printf("**End time step (total time: %g s)\n", s.total / 1000);
  log.printf("**C2C map size: %d\n**C2C map total hits: %d\n",
    _laplacianMap.size(),
    _laplacianMap.hitCount());
  log.printf("**C2F map size: %d\n**C2F map total hits: %d\n\n",
    _pdMap.size(),
    _pdMap.hitCount());
  return true;
}
#else
template <int D, typename real, typename index_t>
bool
PICSolver<D, real, index_t>::solveStep()
{
  pic::SolverStats s;
  Stopwatch timer;

  log.printf("**Begin time step %lld\n", this->currentStep());
  s.total = 0;
  // update the grid
  log.printf("Updating the grid............................. ");
  timer.start();
  updateGrid();
  s.total += s.step0 = timer.lap();
  timer.reset();
  log.printf("%g ms\n", s.step0);
  // reseed particles
  log.printf("Reseeding particles........................... ");
  timer.start();
  if (this->currentStep() == -1)
    reseed(false,
      [](const auto&)
      {
        return vec_type::null();
      });
  s.total += s.step1 = timer.lap();
  log.printf("%g ms\n", s.step1);
  timer.reset();
  // transfer from particles to faces
  log.printf("Transfering velocity from particles to grid... ");
  timer.start();
  transferFromParticlesToFaces();
  s.total += s.step2 = timer.lap();
  log.printf("%g ms\n", s.step2);
  timer.reset();
  // apply external forces
  log.printf("Applying external forces...................... ");
  timer.start();
  applyExternalForces();
  s.total += s.step3 = timer.lap();
  log.printf("%g ms\n", s.step3);
  timer.reset();
  // compute pressure
  s.total += s.step4 = computePressure();
  log.printf("Total pressure solving time................... ");
  log.printf("%g ms\n", s.step4);
  // transfer from faces to particles
  log.printf("Transfering velocity from grid to particles... ");
  timer.start();
  transferFromFacesToParticles();
  s.total += s.step5 = timer.lap();
  log.printf("%g ms\n", s.step5);
  timer.reset();
  // move particles
  log.printf("Moving particles.............................. ");
  timer.start();
  moveParticles();
  s.total += s.step6 = timer.lap();
  log.printf("%g ms\n", s.step6);
  log.printf("**End time step (total time: %g s)\n", s.total / 1000);
  log.printf("**Laplacian map size: %d\n**Laplacian map hits: %d\n",
    _laplacianMap.size(),
    _laplacianMap.hitCount());
  log.printf("**PD map size: %d\n**PD map hits: %d\n\n",
    _pdMap.size(),
    _pdMap.hitCount());
  return true;
}
#endif // _RUN_GRANULAR

template <int D, typename real, typename index_t>
void
PICSolver<D, real, index_t>::applyExternalForces()
{
  const auto& gravity = this->gravity;

  if (gravity.isNull())
    return;

  const auto v = gravity * this->timeStep();
  auto nf = (int)_fluidFaces.size();

#ifdef _USE_OMP
#pragma omp parallel for
#endif // _USE_OMP
  for (int i = 0; i < nf; ++i)
    if (auto face = _fluidFaces[i]; fluidFace(*face))
      face->data() += v[face->axis()];
}

template <int D, typename real, typename index_t>
inline Stopwatch::ms_time
PICSolver<D, real, index_t>::detectBoundary()
{
    return BoundarySolver{ *this }.execute();
}

template <int D, typename real, typename index_t>
inline Stopwatch::ms_time
PICSolver<D, real, index_t>::computePressure()
{
  return PressureSolver{*this}.execute();
}

template <int D, typename real, typename index_t>
void
PICSolver<D, real, index_t>::moveParticles()
{
  auto& particles = this->particles();
  auto ts = this->timeStep();
  auto nc = (int)_fluidCells.size();
  const auto& bounds = this->tree()->bounds();
  //const auto& min = bounds.min();
  //const auto& max = bounds.max();
  constexpr auto eps = real{1e-5};
  // **BEGIN TEMPORARY CODE!!!
  const auto r = this->tree()->resolution();
  const auto min = bounds.min() + r;
  const auto max = bounds.max() - r;
  // **END

#ifdef _USE_OMP
#pragma omp parallel for
#endif // _USE_OMP
  for (int i = 0; i < nc; ++i)
    for (auto pid : _fluidCells[i].data())
    {
      assert(particles.active(pid));

      auto& p = particles.position(pid);
      auto& v = particles.velocity(pid);

      p += v * ts;
      for (int d = 0; d < D; ++d)
      {
        if (p[d] <= min[d])
        {
          p[d] = min[d] + eps;
          v[d] = 0;
        }
        if (p[d] >= max[d])
        {
          p[d] = max[d] - eps;
          v[d] = 0;
        }
      }
    }
}

template <int D, typename real, typename index_t>
class PICSolver<D, real, index_t>::Builder
{
public:
  static constexpr auto maxReseedingParticles = Reseeding::maxParticles;
  static constexpr auto dflMaxParticles = 256 * 1024; // for test only
  static constexpr auto dflMaxParticlesPerCell = maxReseedingParticles * 2;

  auto& maxParticles(index_t n)
  {
    _maxParticles = n;
    return *this;
  }

  auto& domainBounds(const bounds_type& bounds)
  {
    _bounds = bounds;
    return *this;
  }

  auto& minDepth(uint32_t d)
  {
    _minDepth = d;
    return *this;
  }

  auto& maxDepth(uint32_t d)
  {
    _maxDepth = d;
    return *this;
  }

  auto& maxParticlesPerCell(uint32_t n)
  {
    _maxParticlesPerCell = n;
    return *this;
  }

  Reference<Solver> execute()
  {
    if (_maxParticles < 0)
      error("Invalid particle array size");
    if (_maxParticlesPerCell <= 0)
      error("Invalid max particles per tree cell");
    if (_minDepth > _maxDepth)
      error("Invalid tree depth range");
    return new Solver{_maxParticles,
      _bounds,
      _minDepth,
      _maxDepth,
      _maxParticlesPerCell};
  }

private:
  index_t _maxParticles;
  bounds_type _bounds;
  uint32_t _minDepth;
  uint32_t _maxDepth;
  uint32_t _maxParticlesPerCell;

  auto& setDefaults()
  {
    _maxParticles = dflMaxParticles;
    _maxParticlesPerCell = dflMaxParticlesPerCell;
    _bounds = {vec_type{0}, vec_type{1}};
    _minDepth = 3;
    _maxDepth = 7;
    return *this;
  }

  void error(const char* m)
  {
    runtimeError("PICSolver: %s", m);
  }

  friend Solver;

}; // Builder

template <int D, typename real, typename index_t>
inline typename PICSolver<D, real, index_t>::Builder&
PICSolver<D, real, index_t>::builder()
{
  static Builder builder;
  return builder.setDefaults();
}

} // end namespace cg::sim

#endif // __PICSolver_h
