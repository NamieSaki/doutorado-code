classdef Circle2 < Shape2

properties (Access = private)
  center;
  radius;
  r2;
end

methods
  function this = Circle2(center, radius)
    assert(size(center, 2) == 2, 'Point2 expected');
    assert(radius > 0, 'Invalid circle radius');
    this.center = center;
    this.radius = radius;
    this.r2 = radius * radius;
  end

  function b = bounds(this)
    b = Bounds2(this.center - this.radius, this.center + this.radius);
  end

  function f = inside(this, p)
    p = p - this.center;
    f = (p * p') <= this.r2;
  end

  function h = draw(this, axes, edgeColor, faceColor)
    h = rectangle('Parent', axes, ...
      'Position', [this.center - this.radius, this.radius, this.radius], ...
      'Curvature', [1 1], ...
      'EdgeColor', edgeColor, ...
      'FaceColor', faceColor);
  end
end
  
end % Circle2
