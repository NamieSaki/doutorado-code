mesh = readMesh('Brick.be');
mi = MeshInterface(mesh);

idElemZpos = [449:512,833:896,961:1024,1537:1600,1921:1984,2049:2112];
mi.selectElements(idElemZpos);
mi.makeLoad([0 0 -1]);
idElemZneg = [513:576,897:960,1025:1088,1601:1664,1985:2048,2113:2176];
mi.selectElements(idElemZneg);
mi.makeConstraint('xyz', 0);
mi.deselectAllElements;

m = Material(210e3,0.3);

saveSolverData(mesh, m, 'Brick.txt');

solver = ElastostaticSolver(mesh,m);
solver.execute();