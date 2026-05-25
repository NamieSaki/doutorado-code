clearvars;
% mesh = readMesh('SpringSquare.be');
% idEndSquare1 = 417:432; % Normal -Z
% idEndSquare2 = 433:448; %Normal +Z
% mesh.outerShell.flipNormalFlag = true;

 mesh = readMesh('SpringSquare4.be');
 idEndSquare1 = 161:176; %Normal -Z
 idEndSquare2 = [201:210,219:223,227]; % Normal +Z

%  mesh = readMesh('SpringSquare1.be');
%  idEndSquare1 = 1:16; %Normal -Z
%  idEndSquare2 = 17:32; % Normal +Z

%  mesh = readMesh('-g','SpringSquare1Open.be', 'SpringSquare1Cover1.be', 'SpringSquare1Cover2.be');
%  idEndSquare1 = 209:224; % Normal -Z
%  idEndSquare2 = 193:208; %Normal +Z

mi = MeshInterface(mesh);

mi.selectElements(idEndSquare1);
mi.makeConstraint('xyz', 0);
mi.deselectAllElements;

mi.selectElements(idEndSquare2);
mi.makeConstraint('xyz', [0 0 -0.1]);
mi.deselectAllElements;

m = Material(210e6,0.3);

solver = ElastostaticSolver(mesh,m);
solver.execute();

%mi.deformMesh(10);
mi.showVectors('u');
mi.showColorbar;
mi.setScalar('u', 'z');
mi.showColorMap;
