classdef Box3 < Shape3

properties (Access = private)
  p1;
  p2;
end

methods
  function this = Box3(bounds)
    assert(isa(bounds, 'Bounds3'));
    this.p1 = bounds.p1;
    this.p2 = bounds.p2;
  end

  function b = bounds(this)
    b = Bounds3(this.p1, this.p2);
  end

  function f = inside(this, p)
    f = false;
    if p(1) < this.p1(1) || p(1) > this.p2(1)
      return;
    end
    if p(2) < this.p1(2) || p(2) > this.p2(2)
      return;
    end
    if p(3) < this.p1(3) || p(3) > this.p2(3)
      return;
    end
    f = true;
  end

  function h = draw(this, axes, edgeColor, faceColor, alpha)
    h = this.bounds.draw(axes, edgeColor, faceColor, alpha);
  end
end
  
end % Box3
