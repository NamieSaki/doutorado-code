name = 'tests\InternalPressure\internalPressure2';

% a = load(strcat(name,'.mat'),'mesh');
% mi = MeshInterface(a.mesh);

%P. Gauss = 6400

mesh = readMesh('-a', ...
'tests\InternalPressure\OutShell2.be', ...
'tests\InternalPressure\InShellCentral.be', ...
'tests\InternalPressure\InShellRight.be'); 
mi = MeshInterface(mesh);

idElemShellFixed = 177:192;
idElemCentral = 193:(192+96);
idElemXpos = idElemCentral + 96;

mi.selectElements(idElemShellFixed); %Fixed
mi.makeConstraint('xyz', 0);
mi.deselectAllElements;

mi.selectElements(idElemCentral); %Central
mi.flipVertexNormals;
mi.makeLoad(-1000, 'direction', 'normal')
%mi.makeConstraint('xyz', -0.1, 'direction', 'normal');
mi.deselectAllElements;

mi.selectElements(idElemXpos); %+X
mi.flipVertexNormals;
mi.makeLoad([0,0,-100])
mi.deselectAllElements;

m = Material(1e6,0);

saveSolverData(mesh, m, strcat(name,'.txt'));
saveMeshColors(mesh, strcat(name,'_colors.txt'));
  
solver = ElastostaticSolver(mesh,m);
solver.execute();

save(strcat(name,'.mat'),'mesh');
