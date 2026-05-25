classdef Box2 < Shape2

properties (Access = private)
  p1;
  p2;
end

methods
  function this = Box2(bounds)
    assert(isa(bounds, 'Bounds2'));
    this.p1 = bounds.p1;
    this.p2 = bounds.p2;
  end

  function b = bounds(this)
    b = Bounds2(this.p1, this.p2);
  end

  function f = inside(this, p)
    f = false;
    if p(1) < this.p1(1) || p(1) > this.p2(1)
      return;
    end
    if p(2) < this.p1(2) || p(2) > this.p2(2)
      return;
    end
    f = true;
  end

  function h = draw(this, axes, edgeColor, faceColor)
    h = this.bounds.draw(axes, edgeColor, faceColor);
  end
end
  
end % Box2
