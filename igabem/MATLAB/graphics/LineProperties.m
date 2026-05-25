classdef LineProperties

properties
  color = 'black';
  style = '-';
  width = 1;
end

methods
  function this = LineProperties(color, style, width)
    this.color = color;
    this.style = style;
    this.width = width;
  end
end

end % LineProperties
