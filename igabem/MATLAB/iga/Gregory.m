classdef Gregory < ShapeFunction

properties (Constant, Access = private)
  bpIdx = [1 2 8 6 3 7 17 13 16 18 12 11];
  ipIdx = [4 5 9 10 14 15 19 20];
  buIdx = [1 2 3 4 1 4 1 4 1 2 3 4];
  bvIdx = [1 1 1 1 2 2 3 3 4 4 4 4];
  iuIdx = [2 2 3 3 3 3 2 2];
  ivIdx = [2 2 2 2 3 3 3 3];
  Ndu = [1 0 0 -1 -1 0 0 1];
  Ndv = [0 1 1 0 0 -1 -1 0];
  Ddu = [1 1 -1 -1 -1 -1 1 1];
  Ddv = [1 1 1 1 -1 -1 -1 -1];
end

properties (Access = private)
  % Cache
  u; % last u
  v; % last v
  b; % last Bézier functions
  d; % last denominators
  g; % last G[i]
  C double;
end

methods (Access = public)
  function this = Gregory(C)
    this.u = inf;
    this.v = inf;
    this.C = C;
  end

  function N = eval(this, u, v)
    N = zeros(20, 1);
    this.validateCache(u, v);
    bu = this.b{1};
    bv = this.b{2};
    N(Gregory.bpIdx) = bu(Gregory.buIdx) .* bv(Gregory.bvIdx);
    N(Gregory.ipIdx) = bu(Gregory.iuIdx) .* bv(Gregory.ivIdx) .* this.g;
    N = this.C * N;
  end

  function [Nu, Nv] = diff(this, u, v)
    Nu = zeros(20, 1);
    Nv = zeros(20, 1);
    [u, v] = this.validateCache(u, v);
    bu = this.b{1};
    bv = this.b{2};
    du = Gregory.bezier3Derivative(u);
    dv = Gregory.bezier3Derivative(v);
    Nu(Gregory.bpIdx) = du(Gregory.buIdx) .* bv(Gregory.bvIdx);
    Nv(Gregory.bpIdx) = dv(Gregory.bvIdx) .* bu(Gregory.buIdx);
    dg([2 4 6 8]) = this.d;
    dg([1 3 5 7]) = this.d;
    gu = (Gregory.Ndu - Gregory.Ddu .* this.g) .* dg;
    gv = (Gregory.Ndv - Gregory.Ddv .* this.g) .* dg;
    Nu(Gregory.ipIdx) = (du(Gregory.iuIdx) .* this.g + bu(Gregory.iuIdx) .* ...
      gu) .* bv(Gregory.ivIdx);
    Nv(Gregory.ipIdx) = (dv(Gregory.ivIdx) .* this.g + bv(Gregory.ivIdx) .* ...
      gv) .* bu(Gregory.iuIdx);
    Nu = this.C * Nu;
    Nv = this.C * Nv;
  end
end

methods (Static, Access = private)
  function b = bezier3Basis(u)
    b(4) = u ^ 3;
    b(3) = 3 * (1 - u) * u ^ 2;
    b(2) = 3 * (1 - u) ^ 2 * u;
    b(1) = (1 - u) ^ 3;
  end

  function b = bezier2Basis(u)
    b(3) = u ^ 2;
    b(2) = 2 * (1 - u) * u;
    b(1) = (1 - u) ^ 2;
  end

  function d = bezier3Derivative(u)
    b = 3 * Gregory.bezier2Basis(u);
    d(4) = +b(3);
    d(3) = +b(2) - b(3);
    d(2) = +b(1) - b(2);
    d(1) = -b(1);
  end

  function d = bezier3Derivative2(u)
    b = 6 * [1 - u, u];
    d(4) = b(3);
    d(3) = b(1) - 2 * b(2);
    d(2) = b(2) - 2 * b(1);
    d(1) = b(1);
  end

  function [g, d] = G(u, v)
    d = [1 1 1 1];
    t = (1 - v) + u;
    if t > 0
      d(4) = 1 / t;
    end
    t = (1 - u) + (1 - v);
    if t > 0
      d(3) = 1 / t;
    end
    t = (1 - u) + v;
    if t > 0
      d(2) = 1 / t;
    end
    t = u + v;
    if t > 0
      d(1) = 1 / t;
    end
    g(8) = u * d(4);
    g(7) = (1 - v) * d(4);
    g(6) = (1 - v) * d(3);
    g(5) = (1 - u) * d(3);
    g(4) = (1 - u) * d(2);
    g(3) = v * d(2);
    g(2) = v * d(1);
    g(1) = u * d(1);
  end
end

methods (Access = private)
  function [u, v] = validateCache(this, u, v)
    u = (u + 1) / 2;
    v = (v + 1) / 2;
    valid = true;
    if u ~= this.u
      this.b{1} = Gregory.bezier3Basis(u);
      this.u = u;
      valid = false;
    end
    if v ~= this.v
      this.b{2} = Gregory.bezier3Basis(v);
      this.v = v;
      valid = false;
    end
    if ~valid
      [this.g, this.d] = Gregory.G(u, v);
    end
  end
end

end % Gregory
