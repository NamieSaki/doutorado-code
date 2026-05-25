classdef DomainParticleEmitter3 < DomainParticleEmitter

methods
  function this = DomainParticleEmitter3(shape, bounds, spacing)
    assert(isa(shape, 'Shape3'));
    assert(isa(bounds, 'Bounds3'));
    this = this@DomainParticleEmitter(shape, bounds, spacing);
    this.boundsCtor = @Bounds3;
    this.pointGenerator = @bcc_pg;
  end
end

end % DomainParticleEmitter3
