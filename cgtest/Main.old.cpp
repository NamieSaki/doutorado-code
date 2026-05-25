#include "BroadPhaseTest.h"
#include "DynamicTreeTest.h"
#include "GridColliderTest.h"
#include "GridTest.h"
#include "KTXViewer.h"
#include "MathTest.h"
#include "utils/Stopwatch.h"

void
countStars(int n, cg::Stopwatch& t)
{
  for (int i = 0; i < n; ++i)
    ;
  std::cout << "Lap: " << t.lap() << '\n';
  std::cout << "Total time: " << t.time() << '\n';
}

int
main(int argc, char** argv)
{
  /*
  cg::Stopwatch t;

  t.start();
  countStars(10000000, t);
  countStars(10000000, t);
  countStars(10000000, t);
  t.stop();
  countStars(10000000, t);
  countStars(10000000, t);
  countStars(10000000, t);
  t.start();
  countStars(10000000, t);
  countStars(10000000, t);
  countStars(10000000, t);
  getchar();
  return 0;
  */
  /*
  testMath();
  return 0;
  */
  //return gridTest<2>(argc, argv);
  //return gridColliderTest(argc, argv);
  //return dynamicTreeTest(argc, argv);
  //return broadPhaseTest(argc, argv);
  return cg::Application{new KTXViewer{1280, 720}}.run(argc, argv);
}
