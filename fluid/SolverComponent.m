classdef SolverComponent < handle & matlab.mixin.Heterogeneous

methods (Abstract)
  update(this);
end

end % SolverComponent
