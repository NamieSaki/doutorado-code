#include <concepts>
/*
#include "graphics/Application.h"
#include "BroadPhaseTest.h"
#include "DynamicTreeTest.h"
#include "FramebufferTest.h"
#include "GLTestSuite.h"
#include "GridTest.h"
#include "LineTest.h"
#include "QuadTest.h"
#include "TextureTest.h"
#include "TriangleTest.h"

inline auto
testSuite()
{
  return new GLTestSuite({new LineTest,
    new TriangleTest,
    new QuadTest,
    new TextureTest,
    new MultiTextureTest,
    new FramebufferTest});
}
*/

void indexListTest();

#include "TreeTest.h"

template <typename> class MyFace;
template <typename> class MyVertex;

struct Traits
{
  using vec_type = cg::vec3f;

  struct MyFaceData
  {
    MyVertex<Traits>* v;
  };

  struct MyVertexData
  {
    MyFace<Traits>* f;
  };
};

template <typename T>
class MyFace
{
public:
  using FD = typename T::MyFaceData;

  FD data;
};

template <typename T>
class MyVertex
{
public:
  using VD = typename T::MyVertexData;

  VD data;
  typename T::vec_type _position;

  const auto& position() const
  {
    return _position;
  }
};

namespace cg
{

template <typename T>
concept BRepVertex = requires (T vertex)
{
  { vertex.position() } -> std::convertible_to<vec3f>;
};

inline void
vprint(const char* name, const BRepVertex auto& v)
{
  v.position().print(name);
}

}

void refListTest()
{
  struct X: public cg::SharedObject
  {
    X(int v): value{v} {}
    int value;
  };
  cg::List<cg::Reference<X>> xlist;
  X* x;
  cg::Reference<X> rx;

  for (int i = 0; i < 10; ++i)
    xlist.add(rx = x = new X{i});
  std::cout << "Size: " << xlist.size() << '\n';
  if (xlist.contains(x))
    std::cout << "Found\n";
  if (xlist.contains(rx))
    std::cout << "Found\n";
  xlist.remove(x);
  xlist.remove(xlist.begin());
  std::cout << "Size: " << xlist.size() << '\n';
  for (const auto* x : xlist)
    std::cout << x->value << '\n';
  for (auto e = xlist.end(), xit = xlist.begin(); xit != e; xit++)
    std::cout << (xit->value = -3) << '\n';
  (void)getchar();
}

void f()
{
  MyFace<Traits> face;
  MyVertex<Traits> vertex;

  face.data.v = &vertex;
  vertex.data.f = &face;
  cg::vprint("v", vertex);
}

extern int tfgTest(int argc, char** argv);

int
main(int argc, char** argv)
{
  //indexListTest();
  //return cg::Application{testSuite()}.run(argc, argv);
  //return broadPhaseTest(argc, argv);
  //return gridTest<2>(argc, argv);
  //return treeTest<2>(argc, argv);
  //return tfgTest(argc, argv);
  refListTest();
  return 0;
}
