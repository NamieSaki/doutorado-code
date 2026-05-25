classdef OldSolver < Solver

properties (Access = private)
  gaussPointXW (:,2) cell;
  material (1,1);
end

properties
    p = [];
    nGaussReg = 0;
    nGaussSing = 0; 
end

methods
  function this = OldSolver(mesh, material)
    if nargin == 1
      material = Material;
    end
    this = this@Solver(mesh);
    this.material = material;
  end
end

methods (Access = protected)
  function [c, h, g] = computeHG(this, s, p, element)
    % TODO: insert your code here
    [sInElement, suv] = this.inElement(s, p, element);

    if(~sInElement) %Regular integral
      [c, h, g] = this.regularIntegration(element, p);
    else %Singular integral
      [c, h, g] = this.singularWeaklyIntegration(element, p, suv);
      %c
    end
  end

  function [in, suv] = inElement(this, s, sPos, element)
    suv = [0,0];
    [in, idx] = ismember(element, s.elements); %s{2} contain elementIds
    if(in)
      suv = s.localPositions(idx,:);
      return;
    end
  end

  function [gp_x, gp_w] = getGaussPoint(this, n)
    if(size(this.gaussPointXW,1)<=n || numel(this.gaussPointXW{n,1})==0)
        [this.gaussPointXW{n,1}, this.gaussPointXW{n,2}] = computeGaussPoints(n,-1,1);
    end
    gp_x = this.gaussPointXW{n,1};
    gp_w = this.gaussPointXW{n,2};
  end

  function [c, h, g] = regularIntegration(this, element, sPos)
    c = zeros(3,3);
    h = zeros(3,element.nodeCount*3);
    g = zeros(3,element.nodeCount*3);

    regions = this.subdivRegular(element, sPos);
    %regions = this.oneRegion(10);
    
    for idxr=1:size(regions,1)
      [gp_xuv, gp_wuv, jacobReg] = this.getGaussRegion(regions(idxr,:));

      %TEST
      this.nGaussReg = this.nGaussReg + size(gp_xuv,1);

      for idx=1:size(gp_xuv,1)
        uv = gp_xuv(idx,:);
        wuv = prod(gp_wuv(idx,:));
        jacobR = jacobReg(idx); %the same for all points of region.

        %TEST
        this.p(end+1,:) = element.positionAt(uv(1),uv(2));

        [jacobN, normal, r, dr] = OldSolver.getKernelParameters(element, uv(1), uv(2), sPos);

        [Utemp, Ttemp] = OldSolver.computeKernels(r, dr, normal, this.material);

        N = element.shapeFunction.eval(uv(1),uv(2))';

        JW = jacobN*jacobR*wuv*0.25;

        Ttemp = Ttemp * JW; %transposto

        c = c - Ttemp;
        h = h + kron(N,Ttemp);
        g = g + kron(N,Utemp * JW); %transposto
      end
    end
  end

  function [c, h, g] = singularWeaklyIntegration(this, element, sPos, suv)
    c = zeros(3,3);
    h = zeros(3,element.nodeCount*3);
    g = zeros(3,element.nodeCount*3);

    %Subdivid in regions and the square region in triangles
    [regions, triangles, idRegionTriangles] = this.subdivSingularByEqTriangle(element, sPos, suv);
    %subdivid in triangles Beer
    %[regions, triangles, idRegionTriangles] = this.subdivSingularTriangle(suv);    
    
    %new approach subDiv middles
    %[regions, triangles, idRegionTriangles] = this.MidSubDivAndCalcTriangles(element, suv, sPos);
    
    %TEST
    %regions
    %triangles
    %idRegionTriangles    

    for idReg=1:size(regions,1)
      if(idRegionTriangles == idReg)
        [gp_xuv, gp_wuv, jacobReg] = this.getGaussRegion(regions(idReg,:), triangles);
      else
        [gp_xuv, gp_wuv, jacobReg] = this.getGaussRegion(regions(idReg,:));
      end
      %TEST
      %if(idReg == idRegionTriangles)
      %  fprintf('s Tri = %d\n', size(gp_xuv,1));
      %else
      %  fprintf('s Reg = %d\n', size(gp_xuv,1));
      %end
      this.nGaussSing = this.nGaussSing + size(gp_xuv,1);
      
      for idx=1:size(gp_xuv,1)
          uv = gp_xuv(idx,:);
          wuv = prod(gp_wuv(idx,:));
          jacobR = jacobReg(idx);
          %TEST
          this.p(end+1,:) = element.positionAt(uv(1),uv(2));

          [jacobN, normal, r, dr] = OldSolver.getKernelParameters(element, uv(1),uv(2), sPos);

          [Utemp, Ttemp] = OldSolver.computeKernels(r, dr, normal, this.material);

          N = element.shapeFunction.eval(uv(1),uv(2))';

          JW = jacobN*jacobR*wuv*0.25;
          %TEST
          eps = 0.01;
          if(JW<eps)
              maxTtemp = max(abs(reshape(Ttemp.',1,[])));
              JWTtemp = JW * maxTtemp;
              %fprintf("JW: %f max(Ttemp): %f *:%f ", JW, maxTtemp, JWTtemp);
              %fprintf("r: %f  U: %f, %f\n", r, uv(1), uv(2));
              %this.p(end+1,:) = element.positionAt(uv(1),uv(2));
          end

          Ttemp = Ttemp * JW; %transposto

          c = c - Ttemp;
          h = h + kron(N, Ttemp);
          g = g + kron(N, Utemp * JW); %transposto
      end
    end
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
            [u, v, jacobTri] = OldSolver.uvTriangle(triangle, gp_u(idxU), gp_v(idxV));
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

  function [ U, T ] = computeKernels(r, dxr, normal, m)
    conr = m.c1/r;
    U(1,1)= conr*(m.c2 + dxr(1)*dxr(1));
    U(2,2)= conr*(m.c2 + dxr(2)*dxr(2));
    U(3,3)= conr*(m.c2 + dxr(3)*dxr(3));
    U(1,2)= conr*dxr(1)*dxr(2); 
    U(2,1)= U(1,2); 
    U(1,3)= conr*dxr(1)*dxr(3);
    U(3,1)= U(1,3);
    U(2,3)= conr*dxr(2)*dxr(3);
    U(3,2)= U(2,3);

    costh= normal*dxr';
    conr= -m.c3/(r*r);

    T(1,1)= conr*(m.c4 + 3.0*dxr(1)*dxr(1))*costh;
    T(2,2)= conr*(m.c4 + 3.0*dxr(2)*dxr(2))*costh;
    T(3,3)= conr*(m.c4 + 3.0*dxr(3)*dxr(3))*costh;
    
    T(1,2)= conr*(3.0*dxr(1)*dxr(2)*costh - m.c4*(normal(2)*dxr(1) - normal(1)*dxr(2)));	
    T(2,1)= conr*(3.0*dxr(1)*dxr(2)*costh - m.c4*(normal(1)*dxr(2) - normal(2)*dxr(1)));
    
    T(1,3)= conr*(3.0*dxr(1)*dxr(3)*costh - m.c4*(normal(3)*dxr(1) - normal(1)*dxr(3)));
    T(3,1)= conr*(3.0*dxr(1)*dxr(3)*costh - m.c4*(normal(1)*dxr(3) - normal(3)*dxr(1)));
    
    T(2,3)= conr*(3.0*dxr(2)*dxr(3)*costh - m.c4*(normal(3)*dxr(2) - normal(2)*dxr(3)));
    T(3,2)= conr*(3.0*dxr(2)*dxr(3)*costh - m.c4*(normal(2)*dxr(3) - normal(3)*dxr(2)));
  end

  function n = getNGaussPoint(element, p, type)
    %TODO: review parameters to deternime n
    if( strcmp( type,'regular'))
      n = 6;
    elseif( strcmp( type,'singular'))
      n = 6;
    end
  end

  function ar = aspectRatio(triangle)
    a = norm(triangle(1:2)-triangle(3:4));
    b = norm(triangle(1:2)-triangle(5:6));
    c = norm(triangle(3:4)-triangle(5:6));
    ar = max([a,b,c])/min([a,b,c]);
  end
  
  function ng = nGaussByBeer(R, L)
      %tableErrorBeer = [ 1.45 0.85 0.55 0.45 0.35 0.30 0 ];
      %tableNGaussBeer = [ 2 3 4 5 6 7 8];
      tableErrorBeer = [ 3.05 1.45 0.95 0.75 0.55 0.5 0 ];
      tableNGaussBeer = [ 2 3 4 5 6 7 8];

      if R==0
        ids = numel(tableErrorBeer);
      else
        ids = find((R/L) > tableErrorBeer);
      end
      ng = tableNGaussBeer(ids(1));
  end

  function [regions, triangles, idRegionTriangles] = subdivSingularByEqTriangle(element, sPos, suv)
    NGAUSSMIN = 3;
    NGAUSS = 8; %8
    BIGREGIONLEN = 0; %1.5;
    regions = [-1,-1,1,1,0,0,0];
    idRegionTriangles = 1;

    while 1
      r = regions(idRegionTriangles,:);

      boundDist = [suv(1)-r(1), r(3)-suv(1), suv(2)-r(2), r(4)-suv(2)]; %u- u+ v- v+
      minU = min(boundDist(1:2));
      minV = min(boundDist(3:4));      
      minValue = min(boundDist(boundDist > eps)); %ignore zero values

      uvDiv = [0,0];

      if minU~=0 || minV~=0 %not corner
        if boundDist(1) > boundDist(2)+eps && boundDist(1) ~= minValue
          uvDiv(1) = -minValue;      
        elseif (boundDist(1)+eps < boundDist(2)) && boundDist(2) ~= minValue
          uvDiv(1) = minValue;
        end

        if boundDist(3) > boundDist(4)+eps  && boundDist(3) ~= minValue
          uvDiv(2) = -minValue;
        elseif (boundDist(3)+eps < boundDist(4)) && boundDist(4) ~= minValue
          uvDiv(2) = minValue;
        end
      end
      divU = uvDiv(1)~=0;
      divV = uvDiv(2)~=0;

      if divU==0 && divV==0
        %triangles = OldSolver.calcTriangles(suv, r);
        [regions, triangles, idRegionTriangles] = OldSolver.MidSubDivAndCalcTriangles(element, suv, sPos, r);
        break;
      else
        regions = [regions; OldSolver.subdivRegion(r, divU, divV, suv+uvDiv)];
        regions(idRegionTriangles,:) = []; %remove subdivided
        idRegionTriangles = find(suv(1)>=regions(:,1) & suv(1)<=regions(:,3)...
        & suv(2)>=regions(:,2) & suv(2)<=regions(:,4));
      end
    end
        %proportional to region parametric dimension
    regions(:,6) = max(NGAUSSMIN, ceil(NGAUSS * abs(regions(:,3)-regions(:,1))/2));
    regions(:,7) = max(NGAUSSMIN, ceil(NGAUSS * abs(regions(:,4)-regions(:,2))/2));

    %TEST Fix nGauss in Triangle
    %ngInTri = 10;
    %regions(idRegionTriangles,6) = ngInTri;
    %regions(idRegionTriangles,7) = ngInTri;

    %Subdiv Regions in Element like Regular Subdiv when source is near of
    %element
    idBigRegions = find((regions(:,3)-regions(:,1)) > BIGREGIONLEN | (regions(:,4)-regions(:,2)) > BIGREGIONLEN);

    %remove region of Triangle
    idBigRegions = idBigRegions(idBigRegions~=idRegionTriangles);

    for i=1:numel(idBigRegions)
      if idBigRegions(i) ~= idRegionTriangles
        regions = [regions; OldSolver.subdivRegular(element, sPos, regions(idBigRegions(i),:))];  
      end
    end   
    regions(idBigRegions,:) = []; %remove subdivided

    %update idRegionTriangle because removed regions
    idRegionTriangles = find(suv(1)>=regions(:,1) & suv(1)<=regions(:,3)...
    	& suv(2)>=regions(:,2) & suv(2)<=regions(:,4));
  end

  %Subdivid a region default region in retangular regions until triangles
  %reaches a Aspect Ratio
  function [regions, triangles, idRegionTriangles] = subdivSingularByAR(suv)
    LIM_ASPECTRATIO = 1.7;
    MAX_SUBDIV = 7;
    NGAUSS = 6;

    regions = [-1,-1,1,1,0,0,0];
    idRegionTriangles = 1;
    levelSubdiv = 0;
    arCase = true;
    while arCase
      triangles = OldSolver.calcTriangles(suv, regions(idRegionTriangles,:));
      arCase = false;
      maxAR = 0;
      for it=1:size(triangles,1) %Test AR triangles
        arCase = arCase || OldSolver.aspectRatio(triangles(it,:)) > LIM_ASPECTRATIO;
        maxAR = max(maxAR,OldSolver.aspectRatio(triangles(it,:)));
      end

      if ~arCase || levelSubdiv == MAX_SUBDIV
        break;
      end
      %Subdiv region from triangles
      regions = [regions; OldSolver.subdivRegion(regions(idRegionTriangles,:))]; %add subdivided
      regions(idRegionTriangles,:) = []; %remove subdivided
      idRegionTriangles = find(suv(1)>=regions(:,1) & suv(1)<regions(:,3)...
        & suv(2)>=regions(:,2) & suv(2)<regions(:,4));
      levelSubdiv = levelSubdiv + 1;
    end
    regions(:,6:7) = NGAUSS;
  end  

  function [region, triangles, idRegionTriangles] = subdivSingularTriangle(suv)
    NGAUSS = 4;
    region = [-1,-1,1,1,0,NGAUSS,NGAUSS];
    idRegionTriangles = 1;
    triangles = OldSolver.calcTriangles(suv, region);
  end

  function dist = lengthInPath(element, uv1, uv2)
    n = 2; %number of subdiv to aproximate length

    uv(1,:) = uv1; %first
    uv(n+2,:) = uv2; %last

    uvD = (uv2-uv1)/(n+1);
    for i=1:n
        uv(i+1,:) = uv(i,:) + uvD;
    end

    dist = 0;
    p1 = element.positionAt(uv(1,1), uv(1,2));

    for i=2:size(uv)
        p2 = element.positionAt(uv(i,1), uv(i,2));
        dSeg = norm(p2-p1);
        dist = dist + dSeg;
        p1 = p2;
    end
  end

  function [regions, triangles, rid] = MidSubDivAndCalcTriangles(element, suv, sPos, region)
    %Used only in the case when suv is on the corner
    if nargin < 4
      region = [-1,-1,1,1,0,0,0];
    end
    factor = 1.5; %empirical value obtained from examples
    regions(1,:) = region;
    rid = 1;
    while 1
        
        r = regions(rid,:);

        Lu = OldSolver.lengthInPath(element, [r(1),r(2)], [r(3),r(2)]);
        Lv = OldSolver.lengthInPath(element, [r(1),r(2)], [r(1),r(4)]);
    
        if(Lu/Lv > factor) %Lu is greater, subdvid in U
            subDivU = (r(3)+r(1))/2;
            regions(rid,:) = [r(1), r(2), subDivU, r(4), 0, 0, 0];
            regions = [regions; [subDivU, r(2), r(3), r(4), 0, 0, 0]];

            [R,suvEl] = projectPoint(element, sPos, regions(rid,:));
            regions(rid,6:7) = [OldSolver.nGaussByBeer(R,Lu/2), OldSolver.nGaussByBeer(R,Lv)];            
            [R,suvEl] = projectPoint(element, sPos, regions(end,:));
            regions(end,6:7) = [OldSolver.nGaussByBeer(R,Lu/2), OldSolver.nGaussByBeer(R,Lv)];            
            
        elseif(Lv/Lu > factor) %Lv is greater, subdvid in V
            subDivV = (r(4)+r(2))/2;
            regions(rid,:) = [r(1), r(2), r(3), subDivV, 0, 0, 0];
            regions = [regions; [r(1), subDivV, r(3), r(4), 0, 0, 0]];

            [R,suvEl] = projectPoint(element, sPos, regions(rid,:));
            regions(rid,6:7) = [OldSolver.nGaussByBeer(R,Lu), OldSolver.nGaussByBeer(R,Lv/2)];            
            [R,suvEl] = projectPoint(element, sPos, regions(end,:));
            regions(end,6:7) = [OldSolver.nGaussByBeer(R,Lu), OldSolver.nGaussByBeer(R,Lv/2)]; 
        else
            break;
        end

        rid = find(suv(1)>=regions(:,1) & suv(1)<=regions(:,3)...
        & suv(2)>=regions(:,2) & suv(2)<=regions(:,4));

        assert(length(rid) == 1, "Rid diferente de 1");
    end
    
    %subDiv the region that contains suv in Triangles
    triangles = OldSolver.calcTriangles(suv, regions(rid,:));
  end

  function [regions, triangles] = OneSubDivAndCalcTriangles(element, suv, region)
    %Used only in the case when suv is on the corner
    factor = 2.5; %empirical value obtained from examples

    Lu = OldSolver.lengthInPath(element, [region(1),region(2)], [region(3),region(2)]);
    Lv = OldSolver.lengthInPath(element, [region(1),region(2)], [region(1),region(4)]);

    sinal = 1; %go forward or backward
    subdiv = false;

    if(Lu/Lv > factor) %Lu is greater, subdvid in U
        if(abs(region(1)-suv(1)) > abs(region(3)-suv(1))) sinal = -1; end
        subDivU = suv(1) + sinal*abs(region(3)-region(1))/(Lu/Lv);
        regions(1,:) = [region(1), region(2), subDivU, region(4)];
        regions(2,:) = [subDivU, region(2), region(3), region(4)];
        subdiv = true;
    elseif(Lv/Lu > factor) %Lv is greater, subdvid in V
        if(abs(region(2)-suv(2)) > abs(region(4)-suv(2))) sinal = -1; end
        subDivV = suv(2) + sinal*abs(region(4)-region(2))/(Lv/Lu);
        regions(1,:) = [region(1), region(2), region(3), subDivV];
        regions(2,:) = [region(1), subDivV, region(3), region(4)];
        subdiv = true;
    end

    if(subdiv)
        if(sinal>0)
            triangles = OldSolver.calcTriangles(suv, regions(1,:));
            %regions(1) = [];
        else
            triangles = OldSolver.calcTriangles(suv, regions(2,:));
            %regions(2) = [];
        end
    end
  end

  function triangles = calcTriangles(suv, region)
    %Beer - 2015 - 5.8 Weakly Singular Integrals -> "node 3 being the node
    %where the singularity occurs."

    if nargin < 2
      region = [-1,-1,1,1]; %BezierElements
    end
    p1 = [region(1) region(2)]; 
    p2 = [region(3) region(2)];   %p4--p3
    p3 = [region(3) region(4)];   %|    |
    p4 = [region(1) region(4)];   %p1--p2

    triangles = [p1 p2 suv; p2 p3 suv; p3 p4 suv; p4 p1 suv];

    it=1;
    while it<=size(triangles,1)
      tri = triangles(it,:);
      if (tri(1)==suv(1) && tri(3)==suv(1))...
        || (tri(2)==suv(2) && tri(4)==suv(2))
        triangles(it,:) = [];       
      else
        it = it + 1;
      end
    end
  end

  function [u, v, jacob] = uvTriangle(triangle, epson, eta)
    N1 = @(epson,eta) (1+epson)*(1-eta)*0.25;
    N2 = @(epson,eta) (1+epson)*(1+eta)*0.25;
    N3 = @(epson,eta) (1-epson)*0.5;

    coord = @(x,epson,eta) N1(epson, eta)*x(1) + N2(epson, eta)*x(2) + N3(epson, eta)*x(3);

    dXdEpson = @(x,eta) x(1)*(1-eta)*0.25 + x(2)*(1+eta)*0.25 - x(3)*0.5;
    dXdEta = @(x,epson) -x(1)*(1+epson)*0.25 + x(2)*(1+epson)*0.25 + 0;

    jacobEE = @(u,v,epson,eta) dXdEpson(u,eta)*dXdEta(v,epson)-dXdEpson(v,eta)*dXdEta(u,epson);

    u = coord(triangle(1:2:5), epson, eta); %u positions are 1, 3, 5
    v = coord(triangle(2:2:6), epson, eta); %v positions are 2, 4, 6
    jacob = jacobEE(triangle(1:2:5), triangle(2:2:6), epson, eta);
  end

  function regions = oneRegion(nGauss)
    regions = [-1,-1,1,1, 0, nGauss, nGauss]; %u1, v1, u2, v2, level, nGaussU, nGaussV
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
      %R = OldSolver.shortestDistance(element, sPos, r);
      [R,suv] = projectPoint(element, ...
        sPos, ...
        QuadRegion([r(1), r(2)], [r(3)-r(1), r(4)-r(2)], 0));

      bl = element.positionAt(r(1), r(2));
      br = element.positionAt(r(3), r(2));
      tl = element.positionAt(r(1), r(4));
      tr = element.positionAt(r(3), r(4));

      %average distance of botton and top, and left and right of surface
      Lu = (norm(bl-br) + norm(tl-tr)) * 0.5;
      Lv = (norm(bl-tl) + norm(br-tr)) * 0.5;

      ngU = OldSolver.nGaussByBeer(R,Lu);
      subDivU = ngU > ngDefault;
      ngV = OldSolver.nGaussByBeer(R,Lv);
      subDivV = ngV > ngDefault;

      if (subDivU || subDivV) && r(5) < maxLevel
        regions = [regions; OldSolver.subdivRegion(r, subDivU, subDivV)];
        regions(i,:) = []; %remove region i
      else
        %if(r(5) == 0) %no subdivision
        %  regions(i,6:7) = [ngDefault ngDefault];  
        %else
          regions(i,6:7) = [ngU ngV];
        %end
        i = i+1;
      end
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

    MAXITERATION=100;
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
end % OldSolver