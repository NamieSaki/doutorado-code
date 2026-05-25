name = 'tests\PieceHole\pieceHole';

% a = load(strcat(name,'.mat'),'mesh');
% mi = MeshInterface(a.mesh);

fileName = strcat(name,'.be');
mesh = readMesh(fileName);
mi = MeshInterface(mesh);
mi.flipVertexNormals;

idElemCentral = [1:64];
mi.selectElements(idElemCentral);
mi.makeLoad('torque', [0 0 0], [0 0 1], 10);
mi.deselectAllElements;

%Fixed Holes
mi.selectElements([997:997+23]);
mi.selectElements([493:493+23]);
mi.selectElements([893:893+23]);
mi.selectElements([945:945+23]);
mi.makeConstraint('xyz', 0);
mi.deselectAllElements;

m = Material(210e3,0.3);

saveSolverData(mesh, m, strcat(name,'.txt'));
saveMeshColors(mesh, strcat(name,'_colors.txt'));

solver = ElastostaticSolver(mesh,m);
solver.execute();

save(strcat(name,'.mat'),'mesh');

