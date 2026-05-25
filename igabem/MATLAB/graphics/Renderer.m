classdef (Abstract) Renderer < handle

properties (SetAccess = private)
  axes;
end

methods
  function showAxes(this, flag)
    if nargin > 1 && ~flag
      flag = 'off';
    else
      flag = 'on';
    end
    axis(this.axes, flag);
  end

  function savePdf(this, fileName)
    f = get(this.axes, 'Parent');
    saveas(f, fileName, 'pdf');
  end
  
  function savePng(this, fileName)
    f = get(this.axes, 'Parent');
    saveas(f, fileName, 'png');
  end
end

methods
  function this = Renderer(axes)
    this.axes = axes;
  end
end

methods (Access = protected)
  function h = drawPoint(this, p, color, marker, size)
    h = line('Parent', this.axes, ...
      'XData', p(:, 1), ...
      'YData', p(:, 2), ...
      'ZData', p(:, 3), ...
      'LineStyle', 'none', ...
      'MarkerFaceColor', color, ...
      'MarkerEdgeColor', color, ...
      'Marker', marker, ...
      'MarkerSize', size, ...
      'HitTest', 'off');
  end

  function h = drawLine(this, p, color, style, width)
    h = line('Parent', this.axes, ...
      'XData', p(:, 1), ...
      'YData', p(:, 2), ...
      'ZData', p(:, 3), ...
      'Color', color, ...
      'LineStyle', style, ...
      'LineWidth', width, ...
      'HitTest', 'off'); 
  end
end

methods (Access = protected, Static)
  function setPointPropertiess(h, props)
    set(h, ...
      'MarkerFaceColor', props.color, ...
      'MarkerEdgeColor', props.color, ...
      'Marker', props.shape, ...
      'MarkerSize', props.size);
  end

  function setLineProperties(h, props)
    set(h, ...
      'Color', props.color, ...
      'LineStyle', props.style, ...
      'LineWidth', props.width);
  end
end

end % Renderer
