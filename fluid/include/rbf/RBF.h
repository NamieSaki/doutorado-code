#ifndef __RBF_h
#define __RBF_h

//#define _RBF_DEBUG

#include "core/Exception.h"
#include "rbf/DiffOp.h"
#include <Eigen/Dense>

namespace cg::rbf
{ // begin namespace cg::rbf

inline constexpr int
maxStencilSize()
{
  return 1000;
}

template <int D,
  typename real,
  template <int, typename> typename RBF,
  template <int, typename, int> typename PolyBasis,
  int N>
inline auto
computeInterpolationWeights(const Vector<double, D>& t,
  const Vector<double, D>* x,
  const real* y,
  int n,
  const RBF<D, double>& rbf,
  const PolyBasis<D, double, N>& polyBasis,
  double weights[],
  double& polyTerm)
{
  assert(n != 0);

  constexpr auto polySize = polyBasis.size();

  // Polynomial basis terms must not be greater than the
  // number of stencil points
#ifdef _TEMP_CODE
  if (polySize - 1 > n)
#else
  if (polySize > n)
#endif // _TEMP_CODE
    runtimeError("RBF weights: bad poly basis");
#ifdef _RBF_DEBUG
  t.print("Target:");
  for (auto i = 0; i < n; ++i)
  {
    printf("x(%d):", i);
    x[i].print("");
  }
#endif// _RBF_DEBUG

  using Eigen::MatrixXd;
  using Eigen::VectorXd;

  double polyTerms[polySize];
  auto m = n + polySize;
  MatrixXd A = MatrixXd::Zero(m, m);
  VectorXd b = VectorXd::Zero(m);
  auto i = 0;

  for (; i < n; ++i)
  {
    auto j = i + 1;

    for (; j < n; ++j)
      A(i, j) = A(j, i) = rbf(x[i] - x[j]);
    polyBasis(x[i], polyTerms);
    for (; j < m; ++j)
      A(i, j) = A(j, i) = polyTerms[j - n];
    b(i) = y[i];
  }
#ifdef _RBF_DEBUG
  for (auto i = 0; i < m; ++i)
  {
    printf("A(%d,:):", i);
    for (auto j = 0; j < m; ++j)
      printf(" %g", A(i, j));
    printf(" b(%d): %g\n", i, b(i));
  }
#endif // _RBF_DEBUG

  Eigen::ColPivHouseholderQR<MatrixXd> qr(A);
  VectorXd r = qr.solve(b);

  if (r.hasNaN() || Eigen::isinf(r.array()).any())
    runtimeError("RBF weights: NaN or Inf detected!\n");
  for (i = 0; i < n; ++i)
    weights[i] = r(i);
  // adding the polynomial term for PHS
  polyBasis(t, polyTerms);
  for (int k = 0; k < polySize; ++k)
    polyTerm += r(n + k) * polyTerms[k];
}

template <int D,
  typename real,
  template <int, typename> typename RBF,
  template <int, typename, int> typename PolyBasis,
  int N>
auto
interpolate(const Vector<double, D>& t,
  const Vector<double, D>* x,
  const real* y,
  int n,
  const RBF<D, double>& rbf,
  const PolyBasis<D, double, N>& polyBasis)
{
  constexpr auto maxPoints = maxStencilSize();

  if (n > maxPoints)
    runtimeError("RBF interpolation: very big stencil");

  double weights[maxPoints];
  double result{};

  computeInterpolationWeights(t,
    x,
    y,
    n,
    rbf,
    polyBasis,
    weights,
    result);
  for (int i = 0; i < n; ++i)
    result += rbf(t - x[i]) * weights[i];
  return (real)result;
}

template <int D,
  typename Stencil,
  template <int, typename> typename RBF,
  template <int, typename> typename DOp,
  template <int, typename, int> typename PolyBasis,
  int N>
auto
computeWeights(Stencil& stencil,
  const RBF<D, double>& rbf,
  const DOp<D, double>& dop,
  const PolyBasis<D, double, N>& polyBasis,
  double w[])
{
  using vecd = Vector<double, D>;

  constexpr auto polySize = polyBasis.size();
  auto x = stencil.points();
  auto n = x.size();

  // Polynomial basis terms must not be greater than the
  // number of stencil points
  if (polySize > n)
    runtimeError("RBF weights: bad poly basis");

  auto t = vecd{stencil.targetPoint()};

#ifdef _RBF_DEBUG
  t.print("Target:");
  for (auto i = 0; i < n; ++i)
  {
    printf("x(%d):", i);
    x[i].print("");
  }
#endif // _RBF_DEBUG

  using Eigen::MatrixXd;
  using Eigen::VectorXd;

  double polyTerms[polySize];
  auto m = n + polySize;
  MatrixXd A = MatrixXd::Zero(m, m);
  VectorXd b = VectorXd::Zero(m);
  auto i = 0;

  for (; i < n; ++i)
  {
    auto j = i + 1;

    for (; j < n; ++j)
      A(i, j) = A(j, i) = rbf(x[i] - x[j]);

    auto p = x[i] - t;

    polyBasis(p, polyTerms);
    for (; j < m; ++j)
      A(i, j) = A(j, i) = polyTerms[j - n];
    b(i) = dop(rbf, p);
  }
  dop(polyBasis, vecd::null(), polyTerms);
  for (int k = 0; k < polySize; ++i, ++k)
    b(i) = polyTerms[k];
#ifdef _RBF_DEBUG
  for (auto i = 0; i < m; ++i)
  {
    printf("A(%d,:):", i);
    for (auto j = 0; j < m; ++j)
      printf(" %g", A(i, j));
    printf(" b(%d): %g\n", i, b(i));
  }
#endif //_RBF_DEBUG

  Eigen::ColPivHouseholderQR<MatrixXd> qr(A);
  VectorXd r = qr.solve(b);

  if (r.hasNaN() || Eigen::isinf(r.array()).any())
    runtimeError("RBF weights: NaN or Inf detected!\n");
  for (i = 0; i < n; ++i)
    w[i] = r(i);
  return n;
}

template <int D, typename real>
inline auto
computeFDLaplacianWeights(const Vector<real, D>& cellSize, double w[])
{
  constexpr auto N = 2 * D + 1;
  auto invSqr = (cellSize * cellSize).inverse();

  // 2D: 1 / [-2x^2 - 2y^2,        x^2, x^2, y^2, y^2]
  // 3D: 1 / [-2x^2 - 2y^2 -2z^-2, x^2, x^2, y^2, y^2, z^2, z^2]

  w[0] = -2 * sum(invSqr);
  for (int d = 0, i = 1; d < D; ++d, i += 2)
    w[i] = w[i + 1] = invSqr[d];
  return N;
}

} // end namespace cg::rbf

#endif // __RBF_h
