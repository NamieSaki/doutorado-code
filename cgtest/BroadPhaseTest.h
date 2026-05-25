#include "graphics/Application.h"
#include "graphics/GLRenderWindow2.h"
#include "BroadPhase.h"
#include "Line2.h"
#include "RigidBody2.h"
#include "Utils.h"
#include <time.h>

struct ContactInfo
{
  size_t objectIndex1;
  size_t objectIndex2;

};

class BroadPhaseTest final: public cg::GLRenderWindow2
{
public:
  static constexpr auto initSceneSize = 50;

  BroadPhaseTest(int width, int height):
    cg::GLRenderWindow2{"Broad Phase Test", width, height},
    _worldBounds{{-20, -20}, {20, 20}}
  {
    initializeScene();
  }

private:
  cg::BroadPhase2<float> _bp;
  std::vector<cg::Reference<cg::RigidBody2>> _bodies;
  std::vector<ContactInfo> _contacts;
  cg::Bounds2f _worldBounds;
  bool _pause{true};

  void initializeScene();
  void drawContacts();

  void initialize() override;
  void renderScene() override;
  void update() override;
  bool keyInputEvent(int, int, int) override;

  static void collide(const cg::Bounds2f&, cg::RigidBody2&);

  static auto makeRigidBody(cg::Shape2* shape)
  {
    auto b = new cg::RigidBody2{shape};

    b->v = vrand<2>(-1, 1);
    b->w = frand(-1, 1);
    return b;
  }

  auto makeWorldPoint() const
  {
    const auto& p1 = _worldBounds.min();
    const auto& p2 = _worldBounds.max();

    return cg::vec2f{frand(p1.x, p2.x) * 0.25f, frand(p1.y, p2.y) * 0.25f};
  }

  auto makeWorldLine() const
  {
    return new cg::Line2{makeWorldPoint(), makeWorldPoint()};
  }

  void addRigidBody(cg::Shape2* shape)
  {
    _bodies.push_back(makeRigidBody(shape));
  }

  void drawRigidBody(const cg::RigidBody2*);

  void testPair(void*, void*);

  friend cg::BroadPhase2<float>;

}; // BroadPhaseTest

inline void
BroadPhaseTest::drawRigidBody(const cg::RigidBody2* rb)
{
  auto g2 = this->g2();
  auto s = rb->shape();

  s->draw(*g2, rb->pose);

}

inline void
BroadPhaseTest::drawContacts()
{
  for (size_t i = 0; i < _contacts.size(); ++i)
  {
    const auto& rb1 = _bodies[_contacts[i].objectIndex1];
    const auto& rb2 = _bodies[_contacts[i].objectIndex2];

    g2()->drawBounds(_bp.proxyIterator((int)(size_t)rb1->userData).bounds());
    g2()->drawBounds(_bp.proxyIterator((int)(size_t)rb2->userData).bounds());
    drawRigidBody(rb1);
    drawRigidBody(rb2);
  }
}

void
BroadPhaseTest::initializeScene()
{
  srand((unsigned int)time(nullptr));
  for (int i = 0; i < initSceneSize; ++i)
    addRigidBody(makeWorldLine());
  for (size_t n = _bodies.size(), i = 0; i < n; ++i)
  {
    const auto& rb = _bodies[i];
    auto index = _bp.addProxy(rb->shape()->bounds(rb->pose), (void*)i);

    rb->userData = (void*)(size_t)index;
  }
  printf("Proxy count: %d\n", _bp.proxyCount());
  _bp.bounds().print("Bounds:");
}

void
BroadPhaseTest::initialize()
{
  cg::GLRenderWindow2::initialize();
  g2()->setBounds(_worldBounds);
  g2()->setPolygonMode(cg::GLGraphics2::LINE);
  glDisable(GL_DEPTH_TEST);
  glEnable(GL_POLYGON_OFFSET_FILL);
  glPolygonOffset(1.0f, 1.0f);
}

void
BroadPhaseTest::renderScene()
{
  using namespace cg;

  g2()->setLineColor(Color::darkGray);
  g2()->drawBounds(_worldBounds);
  g2()->setLineColor(Color::blue);
  for (size_t i = 0; i < _bodies.size(); ++i)
    drawRigidBody(_bodies[i]);
  g2()->setLineColor(Color::red);
  drawContacts();
}

inline void
BroadPhaseTest::collide(const cg::Bounds2f & b, cg::RigidBody2 & r)
{
  constexpr auto eps = 1e-3f;
  const auto rb = r.shape()->bounds(r.pose);
  auto p1 = rb.min();
  auto p2 = rb.max();

  if ((p1.x -= b.min().x + eps) <= 0)
  {
    r.pose.position.x -= p1.x;
    r.v.x *= -1.0f;
  }
  else if ((p2.x -= b.max().x - eps) >= 0)
  {
    r.pose.position.x -= p2.x;
    r.v.x *= -1.0f;
  }
  if ((p1.y -= b.min().y + eps) <= 0)
  {
    r.pose.position.y -= p1.y;
    r.v.y *= -1.0f;
  }
  else if ((p2.y -= b.max().y - eps) >= 0)
  {
    r.pose.position.y -= p2.y;
    r.v.y *= -1.0f;
  }
}

void
BroadPhaseTest::update()
{
  if (_pause)
    return;

  auto ts = 1.0f; // time scale (constant for now)
  auto dt = this->deltaTime() / 1000.f * ts; // seconds

  for (size_t n = _bodies.size(), i = 0; i < n; ++i)
  {
    const auto& rb = _bodies[i];

    rb->pose.position += rb->v * dt;
    rb->pose.setAngle(rb->pose.angle() + rb->w * dt);
    collide(_worldBounds, *rb);

    auto index = (int)(size_t)rb->userData;

    _bp.removeProxy(index);
    index = _bp.addProxy(rb->shape()->bounds(rb->pose), (void*)i);
    rb->userData = (void*)(size_t)index;
  }
  _contacts.clear();
  _bp.execute(this);
}

inline void
BroadPhaseTest::testPair(void* data1, void* data2)
{
  _contacts.push_back({(size_t)data1, (size_t)data2});
}

bool
BroadPhaseTest::keyInputEvent(int key, int action, int mods)
{
  if (action != GLFW_RELEASE && mods == GLFW_MOD_ALT)
    switch (key)
    {
      case GLFW_KEY_P:
        _pause ^= true;
        break;
      case GLFW_KEY_I:
        // TODO
        break;
      case GLFW_KEY_R:
        // TODO
        break;
      default:
        return cg::GLRenderWindow2::keyInputEvent(key, action, mods);
    }
  return false;
}

inline auto
broadPhaseTest(int argc, char** argv)
{
  return cg::Application{new BroadPhaseTest{1280, 720}}.run(argc, argv);
}
