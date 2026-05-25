classdef SplineElementReader < ElementReader

methods
  function this = SplineElementReader
    this@ElementReader('SplineElement');
  end

  function element = read(this, file, ~)
    elementInfo = fscanf(file, '%d', 5);
    id = elementInfo(1); % id
    pt = elementInfo(2); % patch type (1:B-spline, 2:Gregory)
    nn = elementInfo(3); % number of nodes
    dg = elementInfo(4); % degree
    pm = elementInfo(5); % patch mask
    nodeIds = fscanf(file, '%d', nn);
    nodeRegions = fscanf(file, '%d', nn);
    C = 1;
    if pt == 2 % Gregory
      C = fscanf(file, '%f', [nn, 20]);
    elseif pm ~= 0 % boundary or adaptive
      C = fscanf(file, '%f', [nn, 16]);
    end
    element = this.mesh.makeElement(id, dg, nodeIds, pt, pm, C);
    Mesh.setNodeRegions(element, nodeRegions);
  end
end

end % SplineElementReader
