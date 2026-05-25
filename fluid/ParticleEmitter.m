classdef (Abstract) ParticleEmitter < SolverComponent

properties (GetAccess = public, SetAccess = protected)
  spacing;
  particles;
end

properties (Access = protected)
  boundsCtor;
end

methods
  function setTarget(this, particles)
    assert(isa(particles, 'ParticleSystem'));
    this.particles = particles;
  end

  function update(this)
    if ~isempty(this.particles)
      this.particles.addParticles(this.emit);
    end
  end
end

methods (Access = protected)
  function this = ParticleEmitter(spacing)
    assert(spacing > 0, 'Invalid particle spacing');
    this.spacing = spacing;
  end
end

methods (Abstract, Access = protected)
  points = emit(this);
end
  
end % ParticleEmitter
