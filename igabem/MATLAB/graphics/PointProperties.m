classdef PointProperties

properties
  color = 'black';
  shape = 'o';
  size = 5;
end

methods
  function this = PointProperties(color, shape, size)
    this.color = color;
    this.shape = shape;
    this.size = size;
  end
end

end % PointProperties
