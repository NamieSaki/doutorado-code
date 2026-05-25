clearvars;
name = 'tests\HoleCylinder\HoleCylinder621';

a = load(strcat(name,'.mat'),'mesh');
mi = MeshInterface(a.mesh);
mesh = a.mesh; 

fileName = strcat(name,'.be');
mesh = readMesh(fileName);
mi = MeshInterface(mesh);

idFaceInt = [1:12];

%%%% Presão interna
mi.selectElements(idFaceInt);
%mi.makeLoad(1200, 'direction', 'normal');
mi.makeConstraint('xyz', -0.1, 'direction', 'normal');
mi.deselectAllElements;

m = Material(1e5,0);

solver = ElastostaticSolver(mesh,m);
solver.execute();

save(strcat(name,'.mat'),'mesh');

%mi.deformMesh(10);
mi.showGround(0);
mi.showColorbar;
mi.setScalar('u', 'x');
mi.showColorMap;

