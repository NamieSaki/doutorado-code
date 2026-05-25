#include <stdexcept>
#include <type_traits>

template <unsigned n>
inline constexpr unsigned fat()
{
  return n == 0 ? 1 : n * fat<n - 1>();
}

/*
template <>
inline constexpr unsigned fat<0>()
{
  return 1;
}
*/

template <unsigned n>
struct Fat
{
  enum
  {
    value = n * Fat<n - 1>::value
  };
};

template <>
struct Fat<0>
{
  enum
  {
    value = 1
  };
};

template <typename T>
struct is_floating_point
{
  static constexpr bool value = false;
};

template <>
struct is_floating_point<float>
{
  static constexpr bool value = true;
};

constexpr auto h = fat<5>();
constexpr auto H = Fat<5>::value;

template <typename T>
inline constexpr T
min(const T& a, const T& b)
{
  return a < b ? a : b;
}

template <unsigned a, unsigned b>
inline constexpr unsigned ipow()
{
  return b == 0 ? 1 : a * ipow<a, b - 1>();
}

/*
template <unsigned a, unsigned>
inline constexpr unsigned ipow<a, 0>()
{
  return 1;
}
*/

inline constexpr unsigned ipow2(unsigned a, unsigned b)
{
  return b == 0 ? 1 : a * ipow2(a, b - 1);
}

void t(int i, int j)
{
  constexpr auto a = min(2, 3);
  int b = min<float>(2.0f, a);
  int c = min<int>(2.0f, 3.0f);
  const auto d = min(i, j);
  constexpr auto e = ipow<2, 3>();
}

template <typename real, size_t D> class Vector_t;

template <typename real>
class Vector_t<real, 2>
{
public:
  static_assert(std::is_floating_point<real>::value,
    "Vector_t2: template argument is not a floating point type");

  using vec2 = Vector_t<real, 2>;

  real x;
  real y;

  Vector_t() = default;
  Vector_t(real x, real y);
  vec2 operator +(const vec2& v) const;
  bool operator <(const vec2& v) const;

  real& operator [](int i)
  {
#ifdef _DEBUG
    if (i < 0 || i >= 2)
      throw std::runtime_error("Vector_t2 index out of bounds");
#endif
    return (&x)[i];
  }

  const real& operator [](int i) const
  {
#ifdef _DEBUG
    if (i < 0 || i >= 2)
      throw std::runtime_error("Vector_t2 index out of bounds");
#endif
    return (&x)[i];
  }

};

template <typename real> using Vector_t2 = Vector_t<real, 2>;
using vec2 = Vector_t2<float>;

void f()
{
  vec2 p, q;
  auto x = p[0]; // p.operator [](0);
  p + q; // p.operator +(q)
}
