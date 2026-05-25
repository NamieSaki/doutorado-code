classdef (Abstract) PosProcessing < handle

properties
  mesh;
end

properties (Access = protected)
  dofs;
  H;
  G;
  u;
  t;
  hMap;
  gMap;
end

methods (Access = protected)
  function this = PosProcessing(mesh)
    assert(isa(mesh, 'Mesh'), 'Mesh expected');
    this.mesh = mesh;
  end

  function initialize(this, nP)
    this.mesh.renumerateAll;
    nn = this.mesh.nodeCount;
    nu = 3 * nn;
    nP = 3 * nP; % number of rows of H and G
    this.dofs = zeros(nu, 1, 'int32');
    mIdx = zeros(nn, 1, 'int32');
    m = 0;
    for i = 1:nn
      node = this.mesh.nodes(i);
      mIdx(i) = m;
      m = m + node.multiplicity;
    end
    % Set the vectors u and t
    nt = 3 * m;
    this.u = zeros(nu, 1);
    this.t = zeros(nt, 1);
    n = 1;
    for i = 1:nn
      node = this.mesh.nodes(i);
      this.u(n:n + 2) = node.u(1:3);
      n = n + 3;
      for r = 1:node.multiplicity
        m = (mIdx(i) + (r - 1)) * 3 + 1;
        this.t(m:m + 2) = node.t(r, 1:3);
      end
    end
    % Allocate the matrices H and G
    this.H = zeros(nP, nu);
    this.G = zeros(nP, nt);
    % Compute the element location arrays
    ne = this.mesh.elementCount;
    this.hMap = cell(ne, 1);
    this.gMap = cell(ne, 1);
    for i = 1:ne
      element = this.mesh.elements(i);
      ids = element.nodeIds;
      idx = 3 * ids;
      idx = [idx - 2, idx - 1, idx]';
      this.hMap{element.id} = idx(:);
      idx = 3 * (mIdx(ids) + element.nodeRegions);
      idx = [idx - 2, idx - 1, idx]';
      this.gMap{element.id} = idx(:);
    end
  end
end

methods (Abstract, Access = protected)
  [h, g] = computeHG(s, p, element);
end

methods
  function u = evalInsideDisplacement(this, globalP)
    nP = size(globalP,1);
    u = zeros(3,nP);
    this.initialize(nP);
    fprintf('**Starting evalInsideDisplacement...\n');
    % Assembly system
    ne = this.mesh.elementCount;
    rows = [1 2 3];
    dots = min(40, nP);
    fprintf('%s\n', repmat('*', 1, dots));
    slen = dots / nP;
    step = 1;
    for k = 1:nP
      %print the percentage of process
      if k * slen >= step
        fprintf('.');
        step = step + 1;
      end
      p = globalP(k,:);
      for i = 1:ne
        element = this.mesh.elements(i);
        [h, g] = this.computeHG(p, element);
        %%%%%% Testing material scale - Pagliosa 16/11
        ue = reshape(element.nodeDisplacements', [], 1);
        te = reshape(element.nodeTractions', [], 1);
        u(:,k) = u(:,k) - h * ue + g * te / this.material.scale;
        %%%%%%
        %hCols = this.hMap{element.id};
        %gCols = this.gMap{element.id};
        %this.H(rows, hCols) = this.H(rows, hCols) + h;
        %this.G(rows, gCols) = this.G(rows, gCols) + g;
      end
      rows = rows + 3;
    end
    % Compute Values
    %u = (-this.H * this.u) + (this.G * this.t);
    fprintf('**End of evalInsideDisplaciment');
  end
end

end % PosProcessing
