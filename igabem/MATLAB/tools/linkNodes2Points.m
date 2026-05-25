function points = linkNodes2Points(mesh, eps)
  assert(isa(mesh, 'Mesh'), 'Mesh expected');
  ne = mesh.elementCount;
  assert(ne > 0, 'No elements in mesh');
  if nargin < 2
    eps = 1e-6;
  end
  nn = mesh.nodeCount;
  points(nn) = struct('k', [], 'element', []);
  cp_p = zeros(nn, 3);
  c_lc = [-1 -1; 1 -1; 1 1; -1 1];
  ip = 0;
  for e = 1:ne
    element = mesh.elements(e);
    nne = element.nodeCount;
    for k = 1:4
      csi = c_lc(k, :);
      x = element.positionAt(csi(1), csi(2));
      cidx = findPoint(x, cp_p(1:ip, :), eps);
      if ~isempty(cidx)
        continue;
      end
      ip = ip + 1;
      cp_p(ip, :) = x;
      [xu, xv] = element.tangentAt(csi(1), csi(2));
      xu = xu / norm(xu);
      xv = xv / norm(xv);
      for i = 1:nne
        node = element.nodes(i);
        id = node.id;
        if ~isempty(points(id).k)
          continue;
        end
        p = node.position;
        p = p(1:3) / p(4);
        r = x - p;
        len = norm(r);
        if len > eps % point coincidence
          r = r / len;
          % TODO: **********************
          if abs(xu * r') > eps || abs(xv * r') > eps % zero cosine
            continue;
          end
        end
        points(id).k = k;
        points(id).element = element;
        break;
      end
    end
  end
  fprintf('Number of nodes: %d\n', nn);
  fprintf('Number of element corners: %d\n', ip);
  assert(nn == ip, 'Number of nodes and element corners do not match');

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
end
