clearvars;
mesh = readMesh('-g', 'face9+x.be', ...
  'face9+y.be', ...
  'face9-x.be', ...
  'face9-y.be', ...
  'face9-z.be', ...
  'face9+zbl.be', ...
  'face9+zb.be', ...
  'face9+zbr.be', ...
  'face9+zl.be', ...
  'face9+zr.be', ...
  'face9+ztl.be', ...
  'face9+zt.be', ...
  'face9+ztr.be', ...
  'face9+zc.be');

    

faceX1 = [1:81];   %Normal +X
faceY1 = [82:162];   %Normal +Y
faceX2 = [163:243]; % Normal -X
faceY2 = [244:324];   %Normal -Y
faceZ2 = [325:405];   %Normal -Z
faceZ1Border = [406:477];   %Normal +Z
faceZ1Center = [478:486];   %Normal +Z

for i=1:numel(faceZ2)
  mesh.makeConstraint(faceZ2(i), 'x', 0);
  mesh.makeConstraint(faceZ2(i), 'y', 0);
  mesh.makeConstraint(faceZ2(i), 'z', 0);
end

for i=1:numel(faceZ1Center)
  mesh.makeLoad(faceZ1Center(i), -1);
end

solver = ElastostaticSolver(mesh);
solver.execute();

mi = MeshInterface(mesh);
mi.showColorbar;
mi.setScalar('u', 'z');
mi.showColorMap;


