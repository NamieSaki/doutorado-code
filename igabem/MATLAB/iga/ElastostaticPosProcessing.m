classdef ElastostaticPosProcessing < PosProcessing

properties
  material (1,1);
  epp;
end

properties (Access = private)
  gaussPointXW (:,2) cell;
end

properties
    p = [];
end

methods
  function this = ElastostaticPosProcessing(mesh, material)
    this = this@PosProcessing(mesh);
    this.material = material;
    this.epp = EPP(mesh, material);
  end
end

methods (Access = protected)
  function [h, g] = computeHG(this, p, element)
    %Regular integral
    %[h, g] = this.regularIntegration(element, p);
    [h,g]=this.epp.computeHG(p, element);
  end
 
  function [gp_x, gp_w] = getGaussPoint(this, n)
    if(size(this.gaussPointXW,1)<=n || numel(this.gaussPointXW{n,1})==0)
        [this.gaussPointXW{n,1}, this.gaussPointXW{n,2}] = computeGaussPoints(n, -1, 1);
    end
    gp_x = this.gaussPointXW{n,1};
    gp_w = this.gaussPointXW{n,2};
  end
  
  function [h, g] = regularIntegration(this, element, sPos)
    h = zeros(3,element.nodeCount*3);
    g = zeros(3,element.nodeCount*3);

    regions = this.subdivRegular(element, sPos);
    nGaussPerElement = 0;
    for idxr=1:size(regions,1)
      [gp_xuv, gp_wuv, jacobReg] = this.getGaussRegion(regions(idxr,:));
      nGaussPerElement = nGaussPerElement + size(gp_xuv,1);
      for idx=1:size(gp_xuv,1)
        uv = gp_xuv(idx,:);
        wuv = prod(gp_wuv(idx,:));
        jacobR = jacobReg(idx); %the same for all points of region.

        [jacobN, normal, r, dr] = ElastostaticSolver.getKernelParameters(element, uv(1), uv(2), sPos);

        [Utemp, Ttemp] = Kelvin.eval(r, dr, normal, this.material);

        N = element.shapeFunction.eval(uv(1),uv(2))';

        JW = jacobN*jacobR*wuv*0.25;

        h = h + kron(N,Ttemp * JW); %transpose
        g = g + kron(N,Utemp * JW); %transpose
      end
    end
    %fprintf(strcat(num2str(element.id),' - ',num2str(nGaussPerElement),'\n'));
  end
      
	function [pgXUV, pgWUV, jac] = getGaussRegion(this, region, triangles)
    if nargin<3
      triangles = [];
    end

    xMapRegion = @(pgX, s, e) ((pgX + 1) * (e - s)) * 0.5 + s;

    jacobReg = (region(3) - region(1))*(region(4) - region(2))*0.25;
    [gp_u, gp_wu] = this.getGaussPoint(region(6));
    [gp_v, gp_wv] = this.getGaussPoint(region(7));

    nnpg = region(6)*region(7);
    pgXUV = zeros(nnpg,2);
    pgWUV = zeros(nnpg,2);
    jac = zeros(nnpg,1);

    i=1;
    if size(triangles,1)>0 %with triangles
      for it=1:size(triangles,1)
        triangle = triangles(it,:);
        for idxU=1:size(gp_u,1)
          for idxV=1:size(gp_v,1)
            [u, v, jacobTri] = ElastostaticSolver.uvTriangle(triangle, gp_u(idxU), gp_v(idxV));
            pgXUV(i,:) = [u v];
            pgWUV(i,:) = [gp_wu(idxU) gp_wv(idxV)];
            jac(i) = jacobTri; 
            i = i+1;
          end
        end    
      end
    else %without triangles
      for idxU=1:size(gp_u,1)
        u = xMapRegion(gp_u(idxU), region(1), region(3));
        for idxV=1:size(gp_v,1)
          v = xMapRegion(gp_v(idxV), region(2), region(4));
          pgXUV(i,:) = [u v];
          pgWUV(i,:) = [gp_wu(idxU) gp_wv(idxV)];
          i = i+1;
        end
      end
      jac = jacobReg * ones(nnpg,1);
    end
  end
end

methods (Static)  
  function [jacob, normal, r, dr, drdn] = getKernelParameters(element, u, v, sPos)
    [normal, jacob] = element.normalAt(u, v);
    tPos = element.positionAt(u, v);
    d = tPos - sPos;
    r = norm(d);
    dr = d ./ r;
    drdn = dr' * normal;
  end

  function regions = subdivRegular(element, sPos, regions)
    ngDefault = 4;
    maxLevel = 3;
    if nargin < 3
      regions = [-1,-1,1,1, 0, 0, 0]; %u1, v1, u2, v2, level, nGaussU, nGaussV
    end
    regions(:, 6:7) = ngDefault;

    %return; %Test without regular subdivision

    i=1;
    while i<=size(regions,1)
      r = regions(i,:);

      %uvMid = [(r(1)+r(3))*0.5 (r(2)+r(4))*0.5];
      %pc = element.positionAt(uvMid(1), uvMid(2));
      %R = norm(pc-sPos);
      R = projectPoint(element, sPos, r);

      bl = element.positionAt(r(1), r(2));
      br = element.positionAt(r(3), r(2));
      tl = element.positionAt(r(1), r(4));
      tr = element.positionAt(r(3), r(4));

      %average distance of botton and top, and left and right of surface
      Lu = (norm(bl-br) + norm(tl-tr)) * 0.5;
      Lv = (norm(bl-tl) + norm(br-tr)) * 0.5;

      ngU = 2; %nGaussByBeer(R,Lu);
      subDivU = ngU > ngDefault;
      ngV = 2; %nGaussByBeer(R,Lv);
      subDivV = ngV > ngDefault;

      if (subDivU || subDivV) && r(5) < maxLevel
        regions = [regions; ElastostaticPosProcessing.subdivRegion(r, subDivU, subDivV)];
        regions(i,:) = []; %remove region i        
      else
        if(r(5) == 0) %no subdivision
          regions(i,6:7) = [ngDefault ngDefault]; %[ngU ngV];  
        else
          regions(i,6:7) = [ngU ngV];
        end
        i = i+1;
      end
    end    

    function ng = nGaussByBeer(R, L)
      tableErrorBeer = [ 1.45 0.85 0.55 0.45 0.35 0.30 0 ];
      tableNGaussBeer = [ 2 3 4 5 6 7 8];
      %tableNGaussBeer = [ 6 7 8 9 10 11 12];
      if R==0
        ids = numel(tableErrorBeer);
      else
        ids = find((R/L) > tableErrorBeer);
      end
      ng = tableNGaussBeer(ids(1));
    end
  end

  function subRegions = subdivRegion(r, subDU, subDV, mid)
      
      if nargin < 4
        mid = [(r(1)+r(3))*0.5 (r(2)+r(4))*0.5];
      end
      if nargin < 2
        subDU = true;
        subDV = true;
      end
      if subDU && subDV
        subRegions(1,:) = [r(1) r(2) mid(1) mid(2) r(5)+1 0 0];
        subRegions(2,:) = [mid(1) r(2) r(3) mid(2) r(5)+1 0 0];
        subRegions(3,:) = [r(1) mid(2) mid(1) r(4) r(5)+1 0 0];
        subRegions(4,:) = [mid(1) mid(2) r(3) r(4) r(5)+1 0 0];
      elseif subDU
        subRegions(1,:) = [r(1) r(2) mid(1) r(4) r(5)+1 0 0];
        subRegions(2,:) = [mid(1) r(2) r(3) r(4) r(5)+1 0 0];
      elseif subDV
        subRegions(1,:) = [r(1) r(2) r(3) mid(2) r(5)+1 0 0];
        subRegions(2,:) = [r(1) mid(2) r(3) r(4) r(5)+1 0 0];
      end      
  end

  function [d, uv] = shortestDistance(element, xP, region)
    MAXITERATION=10;
    DAMPFACTOR = 0.2;
    TOL = 0.001;

    if nargin < 3
      region = [-1,-1,1,1]; %BezierElements
    end

    uv = [(region(1)+region(3))*0.5 (region(2)+region(4))*0.5]; %mid
    xS = element.positionAt(uv(1),uv(2));
    d = norm(xS-xP);

    for i=1:MAXITERATION
      [su, sv] = element.tangentAt(uv(1),uv(2));
      du = su * (xP-xS)'/2;
      dv = sv * (xP-xS)'/2;

      uv = uv + [du,dv]*DAMPFACTOR;
      uv = min(max(uv, region(1:2)), region(3:4));

      xS = element.positionAt(uv(1),uv(2));
      d0 = d;
      d = norm(xS-xP);
      if abs(d-d0) < TOL
        break;
      end
    end
  end
end
end % ElastostaticPosProcessing

