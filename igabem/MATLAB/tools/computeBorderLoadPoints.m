function mesh = computeBorderLoadPoints(mesh, eps, dlp)
  assert(isa(mesh, 'Mesh'), 'Mesh expected');
  ne = mesh.elementCount;
  assert(ne > 0, 'No elements in mesh');
  if nargin < 2
    eps = 1e-6;
  end
  if nargin < 3
    dlp = 1 / 5;
  end
  nn = mesh.nodeCount;
  lp_p = zeros(nn, 3);
  lp_element = cell(nn, 1);
  lp_lpk = cell(nn, 1);
  element_pidx = zeros(ne, 4);
  ip = 0;
  c_lc = [-1 -1; 1 -1; 1 1; -1 1];
  for e = 1:ne
    element = mesh.elements(e);
    for k = 1:4
      lp = c_lc(k, :);
      p = element.positionAt(lp(1), lp(2));
      pidx = findPoint(p, lp_p(1:ip, :), eps);
      if isempty(pidx)
        ip = ip + 1;
        lp_p(ip, :) = p;
        lp_element{ip} = element;
        lp_lpk{ip} = k;
        element_pidx(e, k) = ip;
      else
        temp = lp_element{pidx};
        lp_element{pidx} = [temp; element];
        temp = lp_lpk{pidx};
        lp_lpk{pidx} = [temp; k];
        element_pidx(e, k) = pidx;
      end
    end
  end
  fprintf('Number of nodes: %d\n', nn);
  fprintf('Number of load points: %d\n', ip);
  fprintf('%10.4f %10.4f %10.4f\n', lp_p');
  assert(nn == ip, 'Number of nodes and load point do not match');
  d_map = cell(4);
  d_map{1, 2} = [1 0]; d_map{2, 1} = [-1 0];
  d_map{2, 3} = [0 1]; d_map{3, 2} = [0 -1];
  d_map{4, 3} = [1 0]; d_map{3, 4} = [-1 0];
  d_map{1, 4} = [0 1]; d_map{4, 1} = [0 -1];
  for i = 1:nn
    lp = handleBorder(lp_lpk{i}, lp_element{i});
    mesh.nodes(i).loadPoint = LoadPoint(lp_element{i}, lp);
  end

  function pidx = findPoint(p, points, eps)
    [np, ~] = size(points);
    if np == 0
      pidx = [];
      return;
    end
    dist = zeros(np, 1);
    for d = 1:3
      dist = dist + (points(:,d) - p(d)) .^ 2; 
    end
    pidx = 1:np;
    pidx = pidx(dist <= eps * eps);
  end

  function lp = handleBorder(lpk, elements)
    lp = c_lc(lpk, :);
    [n, ~] = size(lpk);
    switch n
      case 1 % corner
        lp = sign(lp) * (1 - dlp);
      case 2 % edge
        k1 = [lpk(1) - 1, lpk(1) + 1];
        k2 = [lpk(2) - 1, lpk(2) + 1];
        for d = 1:2
          if k1(d) < 1
            k1(d) = 4;
          elseif k1(d) > 4
            k1(d) = 1;
          end
          if k2(d) < 1
            k2(d) = 4;
          elseif k2(d) > 4
            k2(d) = 1;
          end
        end
        ev = findEdgeVertex(k1, k2);
        assert(~isempty(ev), 'No common edge for adjacent elements');
        for d = 1:2
          lp(d, :) = lp(d, :) + d_map{lpk(d), ev(d)} * dlp;
        end
    end
    function ev = findEdgeVertex(k1, k2)
      ev = [];
      for f = 1:2
        v1 = k1(f);
        p1 = element_pidx(elements(1).id, v1);
        for s = 1:2
          v2 = k2(s);
          p2 = element_pidx(elements(2).id, v2);
          if p1 == p2
            ev = [v1 v2];
            return;
          end
        end
      end
    end
  end
end
