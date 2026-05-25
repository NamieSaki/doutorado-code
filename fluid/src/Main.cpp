//#define _TESTS

#ifndef _TESTS
#include "graphics/Application.h"
#include "PICWindow2.h"
#include "PICWindow3.h"

template <int D>
inline auto
runFluid(int argc, char** argv)
{
  return cg::Application{new cg::sim::PICWindow<D, double>{1280, 720}}
    .run(argc, argv);
}

int
main(int argc, char** argv)
{
  return runFluid<2>(argc, argv);
}

#else
#define _COLORED_TREE
#include "Tests.h"

int
main(int argc, char** argv)
{
  //particleArrayTest<2>();
  //particleEmitterTest<3>();
  //solverTest<2>();
  //particleGridTest<2, cg::PointTree>();
  //haltonPointTest<3>();
  //stencilTest<2>();
  //weightMapTest<2>();
  /*
  puts("Press any key to exit...");
  (void)getchar();
  return 0;
  */
  return runTest<2>(argc, argv);
}

#endif // _TESTS
