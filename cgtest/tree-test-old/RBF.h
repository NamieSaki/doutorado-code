#ifndef __RBF_h
#define __RBF_h

#include "RadialKernels.h"
#include <Eigen/Dense>

namespace cg::rbf
{ // begin namespace cg::rbf

template <int D, typename real, int Degree> class PolyBasis;

template <int D, typename real>
class PolyBasis<D, real, 1>
{
public:
  using vec = Vector<real, D>;

  void eval(const vec& p, real t[]) const
  {
    t[0] = 1;
    *((vec*)(t + 1)) = p;
  }

}; // PolyBasis

template <int D, typename real>
class UnityOp
{
public:
  template <template <int D, typename real> typename RBF>
  auto eval(const RBF<D, real>& rbf, const Vector<real, D>& r) const
  {
    return rbf.value(r);
  }

  constexpr auto eval1() const
  {
    return real(1);
  }

  constexpr auto evalP(int d) const
  {
    assert(d >= 0 && d < D);
    return real(0);
  }

}; // UnityOp

template <int D, typename real>
inline auto
oppoly(const UnityOp<D, real>& op,
  const PolyBasis<D, real, 1>& poly,
  real r[])
{
  r[0] = 1;
  for (int i = 0; i < D;)
    r[i++] = 0;
}

template <int D, typename real>
class LaplacianOp
{
public:
  template <template <int D, typename real> typename RBF>
  auto eval(const RBF<D, real>& rbf, const Vector<real, D>& r) const
  {
    return rbf.laplacian(r);
  }

  constexpr auto eval1() const
  {
    return real(0);
  }

  constexpr auto evalP(int d) const
  {
    assert(d >= 0 && d < D);
    return real(0);
  }

}; // LaplacianOp

template <int D,
  typename Stencil,
  template <int D, typename real> typename RBF,
  template <int D, typename real> typename DOp>
auto
computeWeights(Stencil& stencil,
  const RBF<D, double>& rbf,
  const DOp<D, double>& dop,
  double w[])
{
  auto t = stencil.targetPoint();
  auto x = stencil.points();
  auto n = x.size();

#ifdef _DEBUG
  t.print("Target:");
  for (auto i = 0; i < n; ++i)
  {
    printf("x(%d):", i);
    x[i].print("");
  }
#endif // _DEBUG

  using Eigen::MatrixXd;
  using Eigen::VectorXd;
  using vecd = Vector<double, D>;

  auto m = n + D + 1;
  MatrixXd A = MatrixXd::Zero(m, m);
  VectorXd b = VectorXd::Zero(m);
  auto i = 0;

  for (; i < n; ++i)
  {
    auto j = i + 1;

    for (; j < n; ++j)
    {
      auto f = rbf.value(vecd{x[i] - x[j]});

      A(i, j) = f;
      A(j, i) = f;
    }
    A(i, j) = 1;
    A(j, i) = 1;
    ++j;

    auto p = vecd{x[i] - t};

    for (auto d = 0; d < D; ++d, ++j)
    {
      A(i, j) = p[d];
      A(j, i) = p[d];
    }
    b(i) = dop.eval(rbf, p);
  }
  b(i++) = dop.eval1();
  for (auto d = 0; d < D; ++d, ++i)
    b(i) = dop.evalP(d);
#ifdef _DEBUG
  for (auto i = 0; i < m; ++i)
  {
    printf("A(%d,:):", i);
    for (auto j = 0; j < m; ++j)
      printf(" %g", A(i, j));
    printf(" b(%d): %g\n", i, b(i));
  }
#endif // _DEBUG

  Eigen::ColPivHouseholderQR<MatrixXd> qr(A);
  VectorXd r = qr.solve(b);

  for (i = 0; i < n; ++i)
    w[i] = r(i);
  return n;
}

} // end namespace cg::rbf

#endif // __RBF_h
