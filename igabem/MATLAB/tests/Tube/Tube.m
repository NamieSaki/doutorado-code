name = 'tests\Tube\Tube';

% a = load(strcat(name,'.mat'),'mesh');
% mi = MeshInterface(a.mesh);

fileName = strcat(name,'.be');
mesh = readMesh(fileName);
mi = MeshInterface(mesh);
mi.showGround(0);

idElemTorque = [167:196,217:226,269:278];
mi.selectElements(idElemTorque);
mi.makeLoad('torque', [0 0 0], [0 0 1], 10);
mi.deselectAllElements;
idElemFixed = [329:340,343:348,353:358];
mi.selectElements(idElemFixed);
mi.makeConstraint('xyz', 0);
mi.deselectAllElements;

m = Material(210e3,0.3);

saveSolverData(mesh, m, strcat(name,'.txt'));
saveMeshColors(mesh, strcat(name,'_colors.txt'));
  
solver = ElastostaticSolver(mesh,m);
solver.execute();

save(strcat(name,'.mat'),'mesh');

mi.showColorbar;
mi.setScalar('u', 'y');
mi.showColorMap;