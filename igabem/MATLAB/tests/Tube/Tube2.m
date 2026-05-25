name = 'tests\Tube\Tube2';

% a = load(strcat(name,'.mat'),'mesh');
% mi = MeshInterface(a.mesh);

fileName = strcat(name,'.be');
mesh = readMesh(fileName);
mi = MeshInterface(mesh);
mi.flipVertexNormals;
mi.showGround(0);

idElemTorque = [322:351,372:381,402:411];
mi.selectElements(idElemTorque);
mi.makeLoad('torque', [0 0 0], [0 0 1], 10);
mi.deselectAllElements;
idElemFixed = [559:568];
mi.selectElements(idElemFixed);
mi.makeConstraint('xyz', 0);
mi.deselectAllElements;
idElemFixed = [569:578];
mi.selectElements(idElemFixed);
mi.makeConstraint('xyz', 0);
mi.deselectAllElements;

m = Material(210e3,0.3);

%saveSolverData(mesh, m, strcat(name,'.txt'));
%saveMeshColors(mesh, strcat(name,'_colors.txt'));

solver = ElastostaticSolver(mesh,m);
solver.execute();

save(strcat(name,'.mat'),'mesh');

mi.showColorbar;
mi.setScalar('u', 'y');
mi.showColorMap;