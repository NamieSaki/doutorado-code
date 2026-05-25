clearvars;
mesh = 0;
type = 1;
if(type == 1) %change the order of faces Cube
  mesh = readMesh('-g',...
  'face31.be', ... %y2
  'face32.be', ... %x1
  'face33.be', ... %z1
  'face34.be', ... %y1
  'face35.be', ... %x2
  'face36.be'); %z2
  idFaceY2 = [1:9];
  idFaceX1 = [10:18];
  idFaceZ1 = [19:27];
  idFaceY1 = [28:36];
  idFaceX2 = [37:45];
  idFaceZ2 = [46:54];
  
elseif type==2
  mesh = readMesh('-g',...
  'face32.be', ... %); %x1  
  'face31.be', ... %y2
  'face33.be', ... %z1
  'face34.be', ... %y1
  'face36.be', ... %z2
  'face35.be'); %x2
  
  idFaceX1 = [1:9];
  idFaceY2 = [10:18];
  idFaceZ1 = [19:27];
  idFaceY1 = [28:36];
  idFaceZ2 = [37:45];
  idFaceX2 = [46:54];
else
  mesh = readMesh('-g',...
  'face31.be', ... %y2
  'face33.be', ... %z1
  'face34.be', ... %y1
  'face36.be', ... %z2
  'face35.be', ... %x2
  'face32.be'); %x1

  idFaceY2 = [1:9];
  idFaceZ1 = [10:18];
  idFaceY1 = [19:27];
  idFaceZ2 = [28:36];
  idFaceX2 = [37:45];
  idFaceX1 = [46:54];
end

nodesToAjust = [13 34 9 5 17 1 19 16 15 27 22 76 71 68 89 69 81 67 70 88 39 60 56 48 66 112 95 98 101 45 42 54 49 25 8 12 33 23 31 2 3 4 63 52 40 57 37 111 93 94 103 92 123 127 117 121 ];
elements = {[19 39]; 39; 38; 38; 37; [37 46]; 19; 22; 22; 25; [12 25]; 39; 42; 42; 45; [30 45]; 30; 33; 33; 36; [27 36]; 26; 26; 27; 25; 43; 44; 44; 45; 34; 35; 35; 36; 10; 11; 11; 12; 46; 52; 49; 49; [10 52]; 52; 54; 53; 53; [34 54]; 48; 51; 51; 54; [43 48]; 46; 48; 47; 47};
for i=1:numel(nodesToAjust)
  ajustLoadPoints(mesh.nodes(nodesToAjust(i)), mesh.elements(cell2mat(elements(i))));
end

%for i=1:152
%  mesh.nodes(i).loadPoint.localPositions = [rand*1.8-0.9, rand*1.8-0.9];
%end

%Alterando apenas um LP
%mesh.nodes(46).loadPoint.localPositions = [-0.6,-0.6];

%mesh.nodes(39).loadPoint.localPositions(1,:) = mesh.nodes(39).loadPoint.localPositions(1,:) + [0.3,0.3];
%mesh.nodes(49).loadPoint.localPositions(1,:) = mesh.nodes(49).loadPoint.localPositions(1,:) + [0.3,0.3];
%mesh.nodes(71).loadPoint.localPositions(1,:) = mesh.nodes(71).loadPoint.localPositions(1,:) + [0.3,0.3];
%mesh.nodes(72).loadPoint.localPositions(1,:) = mesh.nodes(72).loadPoint.localPositions(1,:) + [0.3,0.3];
%mesh.nodes(141).loadPoint.localPositions(1,:) = [-0.8,-0.2];
%mesh.nodes(141).loadPoint.elements(1,:) = mesh.nodes(39).loadPoint.elements(1,:);
%mesh.nodes(113).loadPoint.localPositions(1,:) = [-0.2,-0.8];
%mesh.nodes(113).loadPoint.elements(1,:) = mesh.nodes(39).loadPoint.elements(1,:);

mi = MeshInterface(mesh);
mi.showLoadPoints;
%mapLoadPoint = [1:9,19:27,28:36,46:54,37:45,10:18];


mi.selectElements(idFaceX1);
mi.makeConstraint('xyz', 0);
mi.deselectAllElements;

mi.selectElements(idFaceX2);
mi.makeConstraint('x', -0.1);
%mi.makeLoad([-0.07 0 0]);
mi.deselectAllElements;

m = Material(1e1,0.41);

solver = ElastostaticSolver(mesh,m);
solver.execute();

%p = zeros(10,3);
%for i=1:10
%  p(i,:) = [i*0.9-5,0,5];
%end
%posProcess = ElastostaticPosProcessing(mesh);
%u = posProcess.evalInsideDisplacement(p);

mi.setScalar('t', 'xyz');
mi.showColorMap;
mi.showColorbar;

mi.showVectors('t');

function ajustLoadPoints(node, elements)
  
  uv = [1,1];
  
  localuv = node.loadPoint.localPositions(1,:);
  coord = node.loadPoint.localPositions(1,:) < 0;
  uv(coord) = -1;
  
  uvTests(1,:) = [uv(1) localuv(2)];
  uvTests(2,:) = [localuv(1) uv(2)];
  uvTests(3,:) = uv;

  for t=1:3
  
    node.loadPoint.localPositions(1,:) = uvTests(t,:);

    p = node.loadPoint.elements(1).positionAt(node.loadPoint.localPositions(1,1), node.loadPoint.localPositions(1,2));
    inAllElements = 1;
    for e=1:numel(elements)
      [uv,d] = shortestDistance(elements(e), p);
      node.loadPoint.elements(e+1) = elements(e);
      node.loadPoint.localPositions(e+1,:) = uv;
      node.loadPoint.smooth = 0;

       if d>0.001
         inAllElements = 0;
         break;
       end         
    end
    if inAllElements
      break;
    end
  end
end

function [uv,d] = shortestDistance(element, xP)

    MAXITERATION=15;
    DAMPFACTOR = 0.2;
    TOL = 0.00001;
    
    uv = [0 0]; %mid
    xS = element.positionAt(uv(1),uv(2));
    d = norm(xS-xP);
    
    for i=1:MAXITERATION
      [su, sv] = element.tangentAt(uv(1),uv(2));
      du = su * (xP-xS)'/2;
      dv = sv * (xP-xS)'/2;
      
      uv = uv + [du,dv]*DAMPFACTOR;
      uv = min(max(uv, [-1,-1]), [1,1]);
      
      xS = element.positionAt(uv(1),uv(2));
      d0 = d;
      d = norm(xS-xP);
      if abs(d-d0) < TOL
        break;
      end      
    end
  end