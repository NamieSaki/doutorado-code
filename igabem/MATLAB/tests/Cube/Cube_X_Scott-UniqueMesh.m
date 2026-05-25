
name = 'tests\Cube\Cube5-10';
mesh = readMesh(strcat(name,'.be'));

idFaceX1 = [3,5,7,9,11,14:18,21:25,28:32,35:39];
idFaceX2 = [126:150];
  
mi = MeshInterface(mesh);

mi.selectElements(idFaceX1);
mi.makeConstraint('xyz', 0);
mi.deselectAllElements;
mi.selectElements(idFaceX2);
mi.makeLoad([-1 0 0]);
mi.deselectAllElements;

m = Material(1e3,0.3);

%saveSolverData(mesh, m, strcat(name,'.txt'));
%saveMeshColors(mesh, strcat(name,'_colors.txt'));
  
solver = ElastostaticSolver(mesh,m);
solver.execute();

save(strcat(name,'Unique.mat'),'mesh');

mi.setScalar('t', 'xyz');
mi.showColorMap;
mi.showColorbar;

mi.showVectors('t');