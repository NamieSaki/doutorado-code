classdef Shape3 < handle

methods (Abstract)
  b = bounds(this);
  f = inside(this, p);
  h = draw(this, axes, edgeColor, faceColor, alpha);
end
  
end % Shape3
