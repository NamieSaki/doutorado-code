clearvars;
mesh = readMesh('HoleCylinderR1-16.be');
mesh.outerShell.flipNormalFlag = true;
mi = MeshInterface(mesh);

idElemTampa1 = 321:384; % Normal -Z
idElemTampa2 = 257:320; %Normal +Z
idFaceExt = 1:128;
idFaceInt = 129:256;

mi.selectElements(idFaceInt);
mi.makeConstraint('xyz', -0.1, 'direction', 'normal');
mi.deselectAllElements;

m = Material(1e5,0);

solver = ElastostaticSolver(mesh,m);
solver.execute();

mi.deformMesh(10);
mi.showColorbar;
mi.setScalar('u', 'xyz');
mi.showColorMap;