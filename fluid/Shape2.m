classdef Shape2 < handle

methods (Abstract)
  b = bounds(this);
  f = inside(this, p);
  h = draw(this, axes, edgeColor, faceColor);
end
  
end % Shape2
