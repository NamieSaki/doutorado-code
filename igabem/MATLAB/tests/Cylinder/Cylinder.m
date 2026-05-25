clearvars;
mesh = readMesh('Cylinder.be', ...
  'CylTampa1.be', ...
  'CylTampa2.be');

idElemTampa1 = [129:192]; % Normal +Y
idElemTampa2 = [65:128]; %Normal -Y

mi = MeshInterface(mesh);

mi.selectElements(idElemTampa1);
mi.makeConstraint('xyz', 0);
mi.deselectAllElements;

mi.selectElements(idElemTampa2);
mi.makeConstraint('xz', [0.7, 0.9]);
mi.deselectAllElements;

solver = ElastostaticSolver(mesh);
solver.execute();

mi.selectAllElements
mi.moveElement([0,0,-140]); %Translate to Ground
mi.deselectAllElements;

mi.showColorbar;
mi.setScalar('u', 'x');
mi.showColorMap;