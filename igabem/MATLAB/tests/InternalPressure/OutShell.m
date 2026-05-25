name = 'tests\InternalPressure\internalPressure';

% a = load(strcat(name,'.mat'),'mesh');
% mi = MeshInterface(a.mesh);

mesh = readMesh('-a', ...
'tests\InternalPressure\OutShell.be', ...
'tests\InternalPressure\InShellCentral.be', ...
'tests\InternalPressure\InShellRight.be', ...
'tests\InternalPressure\InShellLeft.be'); 
mi = MeshInterface(mesh);

idElemCentral = 993:(993+95);
idElemXpos = idElemCentral + 96;
idElemXneg = idElemXpos + 96;

mi.selectElements(idElemCentral); %Central
mi.flipVertexNormals;
mi.makeConstraint('xyz', -1, 'direction', 'normal');
mi.deselectAllElements;

mi.selectElements(idElemXpos); %+X
mi.flipVertexNormals;
mi.makeConstraint('xyz', -1, 'direction', 'normal');
mi.deselectAllElements;

mi.selectElements(idElemXneg); %-X
mi.flipVertexNormals;
mi.makeConstraint('xyz', -1, 'direction', 'normal');
mi.deselectAllElements;

m = Material(1e3,0.3);

saveSolverData(mesh, m, strcat(name,'.txt'));
saveMeshColors(mesh, strcat(name,'_colors.txt'));
  
solver = ElastostaticSolver(mesh,m);
solver.execute();

save(strcat(name,'.mat'),'mesh');
