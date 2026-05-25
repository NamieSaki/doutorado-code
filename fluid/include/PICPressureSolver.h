#ifndef __PICPressureSolver_h
#define __PICPressureSolver_h

//#define _USE_C2C_MAP
//#define _USE_C2F_MAP

#include "tbgg/CellToFaceStencil.h"
#include "tbgg/FaceToCellStencil.h"
#include "tbgg/WeightMap.h"
#include "rbf/RBF.h"
#include "utils/Stopwatch.h"
#include <Eigen/Sparse>
#include <Eigen/IterativeLinearSolvers>

namespace cg::sim
{ // begin namespace cg::sim

template <int D, typename real, typename index_t> class PICSolver;

namespace pic
{ // begin namespace pic

struct PressureSolverStats
{
  Stopwatch::ms_time step0; // assembly LS
  Stopwatch::ms_time step1; // solve LS
  Stopwatch::ms_time step2; // store pressure
  Stopwatch::ms_time step3; // apply pressure gradient
  Stopwatch::ms_time total;

}; // PressureSolverStats

} // end namespace pic


/////////////////////////////////////////////////////////////////////
//
// PICPressureSolver: PIC pressure solver class
// =================
template <int D, typename real, typename index_t>
class PICPressureSolver final
{
public:
  using Solver = PICSolver<D, real, index_t>;
  using Tree = typename Solver::Tree;
  using CellVector = typename Solver::CellVector;

  PICPressureSolver(Solver& solver):
    _solver{solver}
  {
    // do nothing
  }

  Stopwatch::ms_time execute();

private:
  using Traits = typename Solver::Traits;
  using SparseMatrix = Eigen::SparseMatrix<double>;
  using Vector = Eigen::VectorXd;
 
  Solver& _solver;
  SparseMatrix _A;
  Vector _b;
  Vector _x;

  void assemblyLS();
  void solveLS();
  void storePressure();
  void applyPressureGradient();

}; // PICPressureSolver

template <int D, typename real, typename index_t>
inline void
PICPressureSolver<D, real, index_t>::assemblyLS()
{
  using C2CStencil = tbgg::CellToCellStencil<D, Traits>;
  using C2CWeights = tbgg::Weights<C2CStencil>;
  using F2CStencil = tbgg::FaceToCellStencil<D, Traits>;
  using Triplet = Eigen::Triplet<double>;

  auto& fluidCells = _solver._fluidCells;
  auto nc = (int)fluidCells.size();

  assert(nc != 0);
  _A = SparseMatrix{nc, nc};
  _b = Vector::Zero(nc);

  constexpr auto lapWeightSize = C2CWeights::maxSize;
  auto& tree = *_solver.tree();
  std::vector<Triplet> triplets;

  triplets.reserve(nc * lapWeightSize);

#ifdef _USE_OMP
#pragma omp parallel
#endif // _USE_OMP
  {
    C2CWeights _lapWeights;
    auto lapWeights = &_lapWeights;
    C2CStencil lapStencil{tree};
    Triplet threadTriplets[lapWeightSize];

#ifdef _USE_OMP
#pragma omp for
#endif // _USE_OMP
    for (int i = 0; i < nc; ++i)
    {
      const auto& cell = fluidCells[i];
      auto& cellData = cell.data();
      auto row = cellData.data().id;

      assert(row >= 0 && row < nc);

      auto ntriplets = 1;

      lapStencil.setTarget(cell);
      // If the stencil is regular, then use FD to compute
      // both the pressure Laplacian weights (LHS) and the
      // velocity divergence (RHS)
      if (lapStencil.regular())
      {
        // LSH
        auto cellSize = tree.bounds(cell).size();
        auto w = lapWeights->data;

        rbf::computeFDLaplacianWeights(cellSize, w);
        threadTriplets[0] = {row, row, w[0]};
        for (int d = 0; d < 2 * D; ++d, ++ntriplets)
        {
          const auto k = d * C2CStencil::maxNeighborsPerFace();
          auto& neighbor = lapStencil.neighbor(k);

          // Neumann BC
          if (neighbor.isNull() || Solver::solidCell(neighbor))
            threadTriplets[ntriplets] = {row, row, w[ntriplets]};
          // Dirichlet BC
          else if (_solver.fluidCell(neighbor))
          {
            auto col = neighbor.data().data().id;

            assert(col >= 0 && col < nc);
            threadTriplets[ntriplets] = {row, col, w[ntriplets]};
          }
        }

        // RHS
        auto invCellSize = cellSize.inverse();
        auto div = real{};

        for (int k = 0, d = 0; d < D; ++d)
        {
          auto v0 = cellData.face0(k++)->data();
          auto v1 = cellData.face0(k++)->data();

          div += (v1 - v0) * invCellSize[d];
        }
        _b(row) = div;
      }
      // Otherwise, use RBF-FD. In this case, Laplacian and
      // divergence stencils should not contain solid cells
      // (for now)
      else
      {
        // LSH
        auto& lapMap = _solver._laplacianMap;
        auto wid = 1;

#ifdef _USE_C2C_MAP
        lapMap.weights(lapStencil, lapWeights);
#else
        lapMap.computeWeights(lapStencil, *lapWeights);
#endif // _USE_C2C_MAP

        auto w = lapWeights->data;

        threadTriplets[0] = {row, row, w[0]};
        for (int k = 0; k < C2CStencil::maxNeighbors(); ++k)
        {
          auto& neighbor = lapStencil.neighbor(k);

          if (neighbor.isNull())
            continue;
          if (_solver.fluidCell(neighbor))
          {
            auto col = neighbor.data().data().id;

            assert(col >= 0 && col < nc&& ntriplets <= lapWeightSize);
            threadTriplets[ntriplets++] = {row, col, w[wid]};
          }
          else if (Solver::solidCell(neighbor))
            runtimeError("Pressure LS: bad stencil");
          ++wid;
        }
        assert(wid == lapWeights->size); // iterate over all weights

        // RHS
        constexpr auto divWeightSize = F2CStencil::Points::capacity();
        double divWeights[divWeightSize];
        F2CStencil divStencil{tree};

        divStencil.setTarget(cell);

        auto& rhs = _b(row);

        for (int d = 0; d < D; ++d)
        {
          divStencil.setAxis(d);

          auto n = rbf::computeWeights(divStencil,
            rbf::PHS3<D, double>{},
            rbf::Derivative<D, double>{d},
            rbf::PolyBasis1<D, double>{},
            divWeights);
          for (int k = 0; k < n; ++k)
            rhs += divWeights[k] * divStencil.neighbor(k).face->data();
        }
      }
#ifdef _USE_OMP
#pragma omp critical
#endif // _USE_OMP
      {
        triplets.insert(triplets.end(),
          threadTriplets,
          threadTriplets + ntriplets);
      }
    }
  }
  _A.setFromTriplets(triplets.begin(), triplets.end());
}

template <int D, typename real, typename index_t>
inline void
PICPressureSolver<D, real, index_t>::solveLS()
{
  using LSSolver = Eigen::BiCGSTAB<SparseMatrix>;

  LSSolver solver{_A};

  if (solver.info() != Eigen::Success)
    runtimeError("Pressure LS: bad matrix");
  _x = solver.solve(_b);
  if (solver.info() != Eigen::Success)
    runtimeError("Pressure LS: solving failed");
}

template <int D, typename real, typename index_t>
inline void
PICPressureSolver<D, real, index_t>::storePressure()
{
  auto& fluidCells = _solver._fluidCells;
  auto nc = (int)fluidCells.size();

  assert(nc != 0);

  auto& pMin = _solver.debugInfo.minPressure;
  auto& pMax = _solver.debugInfo.maxPressure;

  pMin = +math::Limits<real>::inf();
  pMax = -math::Limits<real>::inf();
#ifdef _USE_OMP
#pragma omp parallel
#endif // _USE_OMP
  {
    auto tpMin = pMin;
    auto tpMax = pMax;

#ifdef _USE_OMP
#pragma omp for
#endif // _USE_OMP
    for (int i = 0; i < nc; ++i)
    {
      auto& cell = fluidCells[i];
      auto p = real(_x[cell.data().data().id]);

      if (p < tpMin)
        tpMin = p;
      if (p > tpMax)
        tpMax = p;
      cell.data().data().pressure = p;
    }
#ifdef _USE_OMP
#pragma omp critical
#endif // _USE_OMP
    {
      if (tpMin < pMin)
        pMin = tpMin;
      if (tpMax > pMax)
        pMax = tpMax;
    }
  }

  using C2CStencil = tbgg::CellToCellStencil<D, Traits>;

  auto& tree = *_solver.tree();
  C2CStencil c2cStencil{tree};

#ifdef _USE_OMP
#pragma omp for
#endif // _USE_OMP
  for (int i = 0; i < nc; ++i)
  {
    auto& cell = fluidCells[i];

    c2cStencil.setTarget(cell, false); // no diag
    if (!c2cStencil.regular())
      continue;
    for (int d = 0; d < 2 * D; ++d)
    {
      const auto k = d * C2CStencil::maxNeighborsPerFace();
      auto& neighbor = c2cStencil.neighbor(k);

      if (neighbor.isNull() || !Solver::solidCell(neighbor))
        continue;

      // Neumann BC
      const auto m = d & 1 ? d - 1 : d + 1;
      const auto o = m * C2CStencil::maxNeighborsPerFace();
      auto& opposite = c2cStencil.neighbor(o);

      if (opposite.isNull())
        runtimeError("Pressure LS: no ghost pressure");
      neighbor.data().data().pressure = opposite.data().data().pressure;
    }
  }
}

template <int D, typename real, typename index_t>
inline void
PICPressureSolver<D, real, index_t>::applyPressureGradient()
{
  using C2FStencil = tbgg::CellToFaceStencil<D, Traits>;
  using C2FWeights = tbgg::Weights<C2FStencil>;
  auto& faces = _solver._fluidFaces;
  auto nf = (int)faces.size();

#ifdef _TEMP_CODE
  auto isRegular = [](const auto& face)
  {
    const auto& c0 = face.cell(0);
    const auto& c1 = face.cell(1);
    assert(!c0.isNull() && !c1.isNull());

    return c0.depth() == c1.depth();
  };
#endif // _TEMP_CODE

#ifdef _USE_OMP
#pragma omp parallel
#endif // _USE_OMP
  {

    C2FWeights _gradWeights;
    auto gradWeights = &_gradWeights;
    C2FStencil gradStencil{*_solver.tree()};
    auto& gradMap = _solver._pdMap;

#ifdef _USE_OMP
#pragma omp for
#endif // _USE_OMP
    for (int i = 0; i < nf; ++i)
    {
      auto face = faces[i];
      auto& v = face->data();

#ifdef _TEMP_CODE
      if (isRegular(*face))
      {
        auto invSp = math::inverse(_solver.tree()->bounds(face->cell(0)).size()[face->axis()]);
        auto p0 = face->cell(0).data().data().pressure;
        auto p1 = face->cell(1).data().data().pressure;

        v += (p1 - p0) * invSp;
        continue;
      }
#endif // _TEMP_CODE

      gradStencil.setTarget(*face);

      auto nc = gradStencil.neighborCount();

#ifdef _USE_C2F_MAP
      gradMap.weights(gradStencil, gradWeights);
#else
      gradMap.computeWeights(gradStencil, *gradWeights);
#endif // _USE_C2F_MAP
      assert(gradWeights->size == gradStencil.neighborCount());

      auto w = gradWeights->data;

      for (int k = 0, wid = 0; k < C2FStencil::maxNeighborCells(); ++k)
      {
        auto& neighbor = gradStencil.neighborCell(k);

        if (neighbor.isNull())
          continue;

        auto p = neighbor.data().data().pressure;

        // non-fluid cells must have zero pressure // TODO (not true)
        assert(_solver.fluidCell(neighbor) || p == 0);
        assert(wid < gradWeights->size);
        v += p * real(w[wid++]);
      }
    }
  }
}

template <int D, typename real, typename index_t>
Stopwatch::ms_time
PICPressureSolver<D, real, index_t>::execute()
{
  auto& log = _solver.log;
  pic::PressureSolverStats s;
  Stopwatch timer;

  s.total = 0;
  // assembly LS
  log.printf("Assemblying pressure LS....................... ");
  timer.start();
  assemblyLS();
  s.total += s.step0 = timer.lap();
  log.printf("%g ms\n", s.step0);
  timer.reset();
  // solve LS
  log.printf("Solving pressure LS........................... ");
  timer.start();
  solveLS();
  s.total += s.step1 = timer.lap();
  log.printf("%g ms\n", s.step1);
  timer.reset();
  // store pressure
  log.printf("Storing pressure in grid...................... ");
  timer.start();
  storePressure();
  s.total += s.step2 = timer.lap();
  log.printf("%g ms\n", s.step2);
  timer.reset();
  // apply pressure gradient
  log.printf("Applying pressure gradient.................... ");
  timer.start();
  applyPressureGradient();
  s.total += s.step3 = timer.lap();
  log.printf("%g ms\n", s.step3);
  return s.total;
}

} // end namespace cg::sim

#endif // __PICPressureSolver_h
