classdef PICSolver < FluidSolver

properties (GetAccess = public, SetAccess = protected)
  bounds;
  spacing;
  particles;
end

properties (Access = protected)
  particleEmitterCtor;
end

methods
  function addEmitter(this, shape)
    emitter = this.particleEmitterCtor(shape, this.bounds, this.spacing);
    emitter.setTarget(this.particles);
    this.addComponent(emitter);
  end
end

methods (Access = protected)
  function this = PICSolver(bounds, spacing)
    this.bounds = bounds;
    this.spacing = spacing;
    this.particles = ParticleSystem;
  end
end

end % PICSolver
