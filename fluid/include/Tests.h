#ifndef __FluidTests_h
#define __FluidTests_h

#include "graphics/Application.h"
#include "tbgg/CellToFaceStencil.h"
#include "tbgg/FaceToCellStencil.h"
#include "tbgg/FaceToParticleStencil.h"
#include "tbgg/ParticleToFaceStencil.h"
#include "tbgg/WeightMap.h"
#include "HaltonPointGenerator.h"
#include "TestSolver.h"
#include "TestWindow.h"
#include <omp.h>

template <typename PA>
void
printParticles(const PA& particles)
{
  printf("**Begin (size:%d)\n", particles.size());
  for (typename PA::ParticleId i = 0; i < particles.size(); ++i)
  {
    auto a = particles.active(i);

    printf("pid:%d %s", i, a ? "active" : "deactive");
    if (a)
    {
      printv(" p:", particles.position(i));
      printv(" v:", particles.velocity(i));
    }
    putchar('\n');
  }
  printf("**End\n\n");
}

template <int D>
inline void
particleArrayTest()
{
  using Particles = cg::sim::ParticleArray<D, float>;
  using pid = typename Particles::ParticleId;

  constexpr auto maxParticles = 10;
  Particles particles{maxParticles};
  float f{};

  for (pid i = 0; i < maxParticles; ++i, ++f)
    if (particles.add(f2vec<D>(f), f2vec<D>(f)) != -1)
      printf("**Added %g\n", f);
  for (pid i = 0; i < maxParticles - 2; ++i)
    if (particles.remove(i))
      printf("**Removed %d\n", i);
  for (pid i = 0; i < maxParticles; i += 3, ++f)
    if (particles.add(f2vec<D>(f), f2vec<D>(f)) != -1)
      printf("**Added %g\n", f);
  printParticles(particles);
}

template <int D>
inline void
particleEmitterTest()
{
  using Emitter = cg::sim::DomainParticleEmitter<D, float>;
  using Particles = typename Emitter::Particles;
  using Ball = cg::sim::BallShape<D, float>;
  using vecf = cg::Vector<float, D>;

  auto emitter = Emitter::builder()
    .shape(*Ball::New(vecf{4}, 2))
    .spacing(.02f)
    .execute();
  constexpr auto maxParticles = 1024;
  Particles particles{maxParticles};

  emitter->setBounds({vecf{0}, vecf{10}});
  emitter->setParticles(particles);
  emitter->update(0);
  printf("**Component: '%s'\n", emitter->name());
  printParticles(particles);
}

template <int D>
inline void
solverTest()
{
  using Solver = cg::sim::TestSolver<D, float>;
  using Emitter = cg::sim::DomainParticleEmitter<D, float>;
  using Ball = cg::sim::BallShape<D, float>;
  using vecf = cg::Vector<float, D>;

  auto solver = Solver::builder().execute();

  solver->addEmitter(Emitter::builder()
    .shape(*Ball::New(vecf{0.7f}, 0.2f))
    .spacing(.01f)
    .execute());
  solver->domainBounds().print("Solver bounds:");
  solver->advanceStep();
  printParticles(solver->particles());
}

template <int D>
inline auto
runTest(int argc, char** argv)
{
  using namespace cg;
  return Application{new sim::TestWindow<D>{1280, 720}}.run(argc, argv);
}

template <int D, template <int, class, class, class> typename Grid>
inline void
particleGridTest()
{
  using PA = cg::sim::ParticleArray<D, float>;
  using id = typename PA::ParticleId;
  using PG = Grid<D, float, PA, cg::IndexList<id>>;

  constexpr auto maxParticles = 10;
  PA particles{maxParticles};
  float f{};

  for (id i = 0; i < maxParticles; ++i, ++f)
    particles.add(f2vec<D>(f), f2vec<D>(f));

  PG grid1{particles, 2};
  PG grid2{std::move(grid1)};

  grid2.bounds().print("Grid bounds:");
}

template <int D>
inline void
haltonPointTest()
{
  constexpr auto N = 10;
  cg::HaltonPointGenerator<D, float> hpg;
  std::array<cg::Vector<float, D>, N> points;

  hpg.execute(points);
  printf("Generating %d %dD halton points...\n", N, D);
  for (int i = 0; i < N; ++i)
    points[i].print("");
}

template <int D>
struct TestTraits
{
  using Points = cg::sim::ParticleArray<D, float>;
  using vec_type = typename Points::vec_type;
  using PointId = typename Points::ParticleId;
  using CellContent = float;
  using FaceContent = float;

}; // TestTraits

template <int D>
inline auto
makeTree(typename TestTraits<D>::Points& points)
{
  using TBGG = cg::tbgg::TBGG<D, TestTraits<D>>;
  using vec_type = typename TBGG::vec_type;

  return TBGG::New({vec_type{0}, vec_type{1}}, // bounds
    points,// point array
    3, // min depth
    7, // max depth
    20); // max particles per cell
}

template <int D>
inline void
stencilTest()
{
  using Traits = TestTraits<D>;
  using Points = typename Traits::Points;

  constexpr auto maxParticles = 100;
  Points particles{maxParticles};

  for (auto i = 0; i < maxParticles; ++i)
    particles.add(vrand<D>(), vnull<D>());

  using vec_type = typename Traits::vec_type;

  auto tree = makeTree<D>(particles);
  auto cell = tree->pickLeaf(vec_type{0.5f});
  auto face = cell.data().face0(0);
  {
    using C2C = cg::tbgg::CellToCellStencil<D, Traits>;
    C2C stencil(*tree);

    stencil.setTarget(cell);
    printf("C2C #neighbors:%d key:%lld\n",
      stencil.neighborCount(),
      size_t(stencil.key()));

    double w[C2C::Points::capacity()];
    auto np = cg::rbf::computeWeights(stencil,
      cg::rbf::PHS5<D, double>{},
      cg::rbf::Laplacian<D, double>{},
      cg::rbf::PolyBasis<D, double, 2>{},
      w);

    for (int i = 0; i < np; ++i)
      printf("w[%d]:%g\n", i, w[i]);
  }
  {
    using F2C = cg::tbgg::FaceToCellStencil<D, Traits>;
    F2C stencil(*tree);

    stencil.setTarget(cell);
    printf("F2C #neighbors:%d\n", stencil.neighborCount());
  }
  {
    using C2F = cg::tbgg::CellToFaceStencil<D, Traits>;
    C2F stencil(*tree);

    stencil.setTarget(*face);
    printf("C2F #neighbors:%d key:%lld\n",
      stencil.neighborCount(),
      size_t(stencil.key()));
  }
  {
    using F2P = cg::tbgg::FaceToParticleStencil<D, Traits>;
    F2P stencil(*tree);

    stencil.setTargetCell(cell);
    printf("F2P #neighbors:%d\n", stencil.neighborCount());
  }
  {
    using P2F = cg::tbgg::ParticleToFaceStencil<D, Traits>;
    P2F stencil(*tree);

    stencil.setTarget(*face);
    printf("P2F #neighbors:%d\n", stencil.neighborCount());

    auto points = stencil.points();

    for (auto n = points.size(), i = 0; i < n; ++i)
      points[i].print("");
  }
}

template <int D>
inline void
weightMapTest()
{
  using Traits = TestTraits<D>;
  using Points = typename Traits::Points;
  using vec_type = typename Traits::vec_type;
  using C2C = cg::tbgg::CellToCellStencil<D, Traits>;

  constexpr auto maxParticles = 100;
  Points particles{maxParticles};

  for (auto i = 0; i < maxParticles; ++i)
    particles.add(vrand<D>(), vnull<D>());

  auto tree = makeTree<D>(particles);
  auto cell = tree->pickLeaf(vec_type{0.5f});

  using LapMap = cg::tbgg::LaplacianWeightMap<D, Traits>;
  using LapWeights = typename LapMap::Weights;
  
  LapMap map;
  C2C stencil(*tree);

  stencil.setTarget(cell);
  {
    LapWeights w;

    for (int np = map.computeWeights(stencil, w), i = 0; i < np; ++i)
      printf("w[%d]:%g\n", i, w.data[i]);
  }

  constexpr auto nt = 10000;

#pragma omp for
  for (int i = 0; i < 10000; ++i)
  {
    LapWeights* wptr;
    map.weights(stencil, wptr);
  }

  LapWeights* wptr;

  map.weights(stencil, wptr); // recover
  printf("Map size:%d hits:%d\n", map.size(), map.hitCount());
  printf("Weight hits: %d\n", wptr->hits);
  for (int i = 0; i < wptr->size; ++i)
    printf("w[%d]:%g\n", i, wptr->data[i]);
  map.removeLRU(nt);
  printf("Map size:%d hits:%d\n", map.size(), map.hitCount());
}

#endif // __FluidTests_h
