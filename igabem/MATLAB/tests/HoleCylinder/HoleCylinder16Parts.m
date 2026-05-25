clearvars;

mesh = readMesh('-a','HoleCyl16Ext.be', ...
  'HoleCyl16Tampa1.be', ...
  'HoleCyl16Tampa2.be', ...
  'HoleCyl16Int.be');
mesh.outerShell.flipNormalFlag = true;

mi = MeshInterface(mesh);

idElemTampa1 = 129:192; % Normal -Z
idElemTampa2 = 193:256; %Normal +Z
idFaceExt = 1:128;
idFaceInt = 257:384;

mi.selectElements(idFaceInt);
mi.makeConstraint('xyz', 0.01, 'direction', 'normal');

m = Material(1e5,0.3);
solver = ElastostaticSolver(mesh,m);
solver.execute();

mi.showColorbar;
mi.setScalar('u', 'y');
mi.showColorMap;

