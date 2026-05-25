classdef DomainParticleEmitter2 < DomainParticleEmitter

methods
  function this = DomainParticleEmitter2(shape, bounds, spacing)
    assert(isa(shape, 'Shape2'));
    assert(isa(bounds, 'Bounds2'));
    this = this@DomainParticleEmitter(spacing);
    this.boundsCtor = @Bounds2;
    this.pointGenerator = @triangle_pg;
  end
end

end % DomainParticleEmitter2
