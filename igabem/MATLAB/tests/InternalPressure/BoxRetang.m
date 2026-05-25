name = 'tests\InternalPressure\internalPressure3';

% a = load(strcat(name,'.mat'),'mesh');
% mi = MeshInterface(a.mesh);

%P. Gauss = 6400

mesh = readMesh('-a', ...
'tests\InternalPressure\BoxRetangT.be', ...
'tests\InternalPressure\InSphereCenter.be', ...
'tests\InternalPressure\InSphereX.be'); 
mi = MeshInterface(mesh);

idElemFixed = [3,5,7,9,11,13,16:21,24:29,32:37,40:45];
idElemSCenter = 381:(380+96);
idElemSX = idElemSCenter + 96;

mi.selectElements(idElemFixed); %Fixed
mi.makeConstraint('xyz', 0);
mi.deselectAllElements;

mi.selectElements(idElemSCenter); %Central
mi.flipVertexNormals;
mi.makeLoad(-1e5, 'direction', 'normal');
%mi.makeConstraint('xyz', -0.1, 'direction', 'normal');
mi.deselectAllElements;

mi.selectElements(idElemSX); %+X
mi.flipVertexNormals;
mi.makeLoad([0,0,-400]);
mi.deselectAllElements;

m = Material(1e6,0);

saveSolverData(mesh, m, strcat(name,'.txt'));
saveMeshColors(mesh, strcat(name,'_colors.txt'));
  
solver = ElastostaticSolver(mesh,m);
solver.execute();

save(strcat(name,'.mat'),'mesh');
