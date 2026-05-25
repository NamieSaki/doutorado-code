clearvars;
mesh = readMesh('HoleCylinderR1-8.be');
mesh.outerShell.flipNormalFlag = false;
mi = MeshInterface(mesh);

idElemTampa1 = [65:72,81:88]; % Normal -Z
idElemTampa2 = [73:80,89:96]; %Normal +Z
idFaceInt = 1:32;
idFaceExt = 33:64;
idElemFaixaSup = 57:64;

%%%%% Internal pressure
%mi.selectElements(idFaceInt);
%mi.makeConstraint('xyz', -0.1, 'direction', 'normal');
%mi.deselectAllElements;

%%%%% Opposite torque on the covers
% mi.selectElements(idElemTampa1);
% mi.makeLoad('torque', [0 0 0], [0 0 1], 10);
% mi.deselectAllElements;
% mi.selectElements(idElemTampa2);
% mi.makeLoad('torque', [0 0 0], [0 0 -1], 10);
% mi.deselectAllElements;

mi.selectElements(idElemTampa2);
mi.makeConstraint('xyz', 0);
mi.deselectAllElements;
mi.selectElements(idElemFaixaSup);
mi.makeLoad('torque', [0 0 0], [0 0 1], 10);
mi.deselectAllElements;


m = Material(1e5,0);

solver = ElastostaticSolver(mesh,m);
solver.execute();

%mi.deformMesh(10);
mi.showVectors('t');
mi.showColorbar;
mi.setScalar('u', 'y');
mi.showColorMap;

