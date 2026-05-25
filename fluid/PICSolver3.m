classdef PICSolver3 < PICSolver

methods
  function this = PICSolver3(bounds, spacing)
    assert(isa(bounds, 'Bounds3'));
    this = this@PICSolver(bounds, spacing);
    this.particleEmitterCtor = @DomainParticleEmitter3;
  end
end

methods (Access = protected)
  function execute(~)
    % TODO
  end
end

end % PICSolver3
