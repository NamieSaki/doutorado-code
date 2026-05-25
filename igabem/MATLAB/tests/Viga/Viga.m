clearvars;

name = 'tests\Viga\viga';

% a = load(strcat(name,'.mat'),'mesh');
% mi = MeshInterface(a.mesh);

mesh = readMesh(strcat(name,'+x.be'), ...
  strcat(name,'+y.be'), ...
  strcat(name,'+z.be'), ...
  strcat(name,'-x.be'), ...
  strcat(name,'-y.be'), ...
  strcat(name,'-z.be'));

faceX1 = [1:16];   %Normal +X
faceY1 = [17:56];   %Normal +Y
faceZ1 = [57:96];   %Normal +Z
faceX2 = [97:112]; % Normal -X
faceY2 = [113:152];   %Normal -Y
faceZ2 = [153:192];   %Normal -Z

mi = MeshInterface(mesh);

mi.selectElements(faceX2);
mi.makeConstraint('xyz', 0);
mi.deselectAllElements;

mi.selectElements(faceX1);
mi.makeConstraint('xyz', 0);
mi.deselectAllElements;

mi.selectElements(faceZ2);
mi.makeLoad([0,0,-1]);
mi.deselectAllElements;

m = Material(1e3,0.3);

saveSolverData(mesh, m, strcat(name,'.txt'));
saveMeshColors(mesh, strcat(name,'_colors.txt'));
  
solver = ElastostaticSolver(mesh,m);
solver.execute();

save(strcat(name,'.mat'),'mesh');

mi.deformMesh(20);
mi.showColorbar;
mi.setScalar('u', 'z');
mi.showColorMap;


