classdef PICSolver2 < PICSolver

methods
  function this = PICSolver2(bounds, spacing)
    assert(isa(bounds, 'Bounds2'));
    this = this@PICSolver(bounds, spacing);
    this.particleEmitterCtor = @DomainParticleEmitter2;
  end
end

methods (Access = protected)
  function execute(~)
    % TODO
  end
end

end % PICSolver2
