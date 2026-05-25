classdef Sphere < Shape3

properties (Access = private)
  center;
  radius;
  r2;
end

methods
  function this = Sphere(center, radius)
    assert(size(center, 2) == 3, 'Point3 expected');
    assert(radius > 0, 'Invalid sphere radius');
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

  function h = draw(this, axes, edgeColor, faceColor, alpha)
    [x, y, z] = sphere;
    h = surf(axes, ...
      this.center(1) + this.radius * x, ...
      this.center(2) + this.radius * y, ...
      this.center(3) + this.radius * z);
    set(h, 'EdgeColor', edgeColor, 'FaceColor', faceColor, 'FaceAlpha', alpha);
  end
end
  
end % Sphere
