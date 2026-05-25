classdef FluidSolver < handle

properties (GetAccess = public, SetAccess = protected)
  components;
end

methods
  function addComponent(this, component)
    assert(isa(component, 'SolverComponent'));
    this.components = [this.components; component];
  end

  function solve(this)
    this.update;
    this.execute;
  end
end

methods (Access = protected)
  function update(this)
    for i = 1:numel(this.components)
      this.components(i).update;
    end
  end
end

methods (Abstract, Access = protected)
  execute(this);
end

end % FluidSolver
