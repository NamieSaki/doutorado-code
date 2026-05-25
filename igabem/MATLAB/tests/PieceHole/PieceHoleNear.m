name = 'tests\PieceHole\pieceHoleNear';

% a = load(strcat(name,'.mat'),'mesh');
% mi = MeshInterface(a.mesh);

fileName = strcat(name,'.be');
mesh = readMesh(fileName);
mi = MeshInterface(mesh);
mi.showGround(0);

idElemCenter = [13:24,205:252];
idElem1 = [133:144,433:480];
idElem2 = [109:120,373:420];
idElem3 = [1:12,157:204];
idElem4 = [61:72,289:336];

%name = strcat(name,'N'); %NORMAL
name = strcat(name,'T'); %TORQUE

% mi.selectElements(idElemCenter);
% mi.makeConstraint('xyz', -1, 'direction', 'normal');
% mi.deselectAllElements;

mi.deselectAllElements;
mi.selectElements(idElemCenter);
mi.makeLoad('torque', [0 0 0], [0 0 1], 1000);
mi.deselectAllElements;
mi.selectElements(idElem1);
mi.makeConstraint('xyz', 0);
mi.deselectAllElements;
mi.selectElements(idElem2);
mi.makeConstraint('xyz', 0);
mi.deselectAllElements;
mi.selectElements(idElem3);
mi.makeConstraint('xyz', 0);
mi.deselectAllElements;
mi.selectElements(idElem4);
mi.makeConstraint('xyz', 0);
mi.deselectAllElements;

m = Material(210e3,0.3);

saveSolverData(mesh, m, strcat(name,'.txt'));
saveMeshColors(mesh, strcat(name,'_colors.txt'));
  
solver = ElastostaticSolver(mesh,m);
solver.execute();

save(strcat(name,'.mat'),'mesh');

mi.showColorbar;
mi.setScalar('u', 'xy');
mi.showColorMap;