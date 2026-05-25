classdef ParticleSystem < handle

properties (SetAccess = {?ParticleSystem, ?ParticleEmitter})
  positions
end

methods
  function clear(this)
    this.positions = [];
  end

  function addParticles(this, p)
    this.positions = [this.positions; p];
  end
end

end % ParticelSystem