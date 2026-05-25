classdef SplineShapeFunction < ShapeFunction

methods (Access = public)
  function this = SplineShapeFunction(mask, C)
    this.basis = @SplineShapeFunction.basisBSpline;
    this.derivativeU = @SplineShapeFunction.derivativeUBSpline;
    this.derivativeV = @SplineShapeFunction.derivativeVBSpline;
    this.mask = mask;
    this.C = C;
  end

  function N = eval(this, u, v)
    N = this.C * reshape(this.basis(u, v)', [], 1);
  end

  function [Du, Dv] = diff(this, u, v)
    Du = this.C * reshape(this.derivativeU(u, v)', [], 1);
    Dv = this.C * reshape(this.derivativeV(u, v)', [], 1);
  end
end

properties (Access = private)
  mask;
  basis;
  derivativeU;
  derivativeV;
  C double;
end

methods (Static, Access = private)
  function b = evalBSplineCurve(u)
    t1 = (u + 1) / 2;
    t2 = t1 * t1;
    t3 = t1 * t2;
    b(4) = t3;
    b(3) = 1 + 3 * (t1 + t2 - t3);
    b(2) = 4 - 6 * t2 + 3 * t3;
    b(1) = 1 - 3 * (t1 - t2) - t3;
    b = b / 6;
  end

  function d = diffBSplineCurve(u)
    t1 = (u + 1) / 2;
    t2 = t1 * t1;
    d(4) = +t2;
    d(3) = -3 * t2 + 2 * t1 + 1;
    d(2) = +3 * t2 - 4 * t1;
    d(1) = -t2 + 2 * t1 - 1;
    d = d / 2;
  end

  function b = basisBSpline(u, v)
    bu = SplineShapeFunction.evalBSplineCurve(u);
    bv = SplineShapeFunction.evalBSplineCurve(v);
    b = kron(bu, bv');
  end

  function d = derivativeUBSpline(u, v)
    du = SplineShapeFunction.diffBSplineCurve(u);
    bv = SplineShapeFunction.evalBSplineCurve(v);
    d = kron(du, bv');
  end

  function d = derivativeVBSpline(u, v)
    bu = SplineShapeFunction.evalBSplineCurve(u);
    dv = SplineShapeFunction.diffBSplineCurve(v);
    d = kron(bu, dv');
  end
end

end % SplineShapeFunction
