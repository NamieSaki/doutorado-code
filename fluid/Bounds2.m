classdef Bounds2 < handle
% Bounds3: 2D bounding box class
%
% Author: Paulo Pagliosa
% Last revision: 05/12/2022
%
% Description
% ===========
% An object of the class Bounds2 represents a 2D axis-aligned
% bounding box (AABB). The class defines methods to compute AABB properties
% such as center, area, and size. Also, there are methods to draw and inflate
% to "swallow" a point.

%% Public read-only properties
properties (SetAccess = protected)
  p1;
  p2;
end

%% Public methods
methods
  % Constructor
  function this = Bounds2(p1, p2)
    if nargin == 0
      this.setEmpty;
      return;
    end
    narginchk(1, 2);
    if nargin == 2
      this.p1 = min(p1, p2);
      this.p2 = max(p1, p2);
    elseif ~isa(p1, 'Bounds2')
      error('bad arguments in Bounds2 ctor');
    else
      this.p1 = p1.p1;
      this.p2 = p1.p2;
    end
  end

  % Set empty
  function setEmpty(this)
    this.p1 = [+inf, +inf];
    this.p2 = [-inf, -inf];
  end

  % Compute center
  function c = center(this)
    c = (this.p1 + this.p2) * 0.5;
  end

  % Compute diagonal length
  function d = diagonalLength(this)
    d = this.p2 - this.p1;
    d = sqrt(d * d');
  end

  % Compute size
  function s = size(this)
    s = this.p2 - this.p1;
  end

  % Compute area
  function a = area(this)
    a = this.size;
    a = a(1) * a(2);
  end

  % Is empty
  function b = empty(this)
    b = any((this.p2 - this.p1) < 0);
  end

  % Draw
  function h = draw(this, axes, edgeColor, faceColor)
    if nargin < 4
      faceColor = [1 1 1];
    end
    if nargin < 3
      edgeColor = [0 0 0];
    end
    h = rectangle('Parent', axes, ...
      'Position', [this.p1, this.p2 - this.p1], ...
      'EdgeColor', edgeColor, ...
      'FaceColor', faceColor);
  end

  % Inflate
  function inflate(this, p)
    if isa(p, 'Bounds2')
      this.p1 = min(this.p1, p.p1);
      this.p2 = max(this.p2, p.p2);
    elseif isscalar(p) && p > 0
      c = this.center + (1 - p);
      this.p1 = this.p1 * p + c;
      this.p2 = this.p2 * p + c;
    elseif size(p, 1) > 1
      inflateAABB(this, min(p));
      inflateAABB(this, max(p));
    else
      inflateAABB(this, p);
    end
  end
end

%% Private methods
methods (Access = private)
  % Inflate AABB
  function inflateAABB(this, p)
    this.p1 = min(this.p1, p);
    this.p2 = max(this.p2, p);
  end
end

end % Bounds2
