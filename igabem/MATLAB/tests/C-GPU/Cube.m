clearvars;
for n=3:2:25
  n=13;
  folder = 'tests\C-GPU\';
  name = strcat('Cube', num2str(n));

  fileName = strcat(folder,name,'.be');
  mesh = readMesh(fileName);

  n
  mesh.elementCount
  mesh.nodeCount
    
  idElemTop = selectElemByPosition(mesh, @(p) p(3)>4.9);
  idElemBotton = selectElemByPosition(mesh, @(p) p(3)<0.1);

  mi = MeshInterface(mesh);

  mi.selectElements(idElemTop);
  mi.makeLoad([0 0 1]);
  mi.deselectAllElements;
  mi.selectElements(idElemBotton);
  mi.makeConstraint('xyz', 0);
  mi.deselectAllElements;

  m = Material(1e3,0.3);

  %saveSolverData(mesh, m, strcat(folder,name,'.txt'));
  %saveMeshColors(mesh, strcat(folder,name,'_colors.txt'));
  solver = ElastostaticSolver(mesh,m);
  solver.execute();
end