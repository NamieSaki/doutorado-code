classdef DomainParticleEmitter < ParticleEmitter

properties (GetAccess = public, SetAccess = protected)
  shape;
  bounds;
  pointGenerator;
end
  
methods
  function this = DomainParticleEmitter(shape, bounds, spacing)
    this = this@ParticleEmitter(spacing);
    this.shape = shape;
    this.bounds = bounds;
  end

end

methods (Access = protected)
  function points = emit(this)
    shapeBounds = this.shape.bounds;
    p1 = max(this.bounds.p1, shapeBounds.p1);
    p2 = min(this.bounds.p2, shapeBounds.p2);
    region = this.boundsCtor(p1, p2);
    points = this.pointGenerator(region, this.spacing);
    np = size(points, 1);
    flags = false(np, 1);
    for i = 1:np
      flags(i) = this.shape.inside(points(i, :));
    end
    points = points(flags, :);
  end
end

end % DomainParticleEmitter
