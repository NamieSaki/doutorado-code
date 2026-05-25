clearvars;
n = 5; %3, 4, 5 or 6
name = strcat('tests\Cube\Cube',num2str(n));
face = strcat('tests\Cube\face',num2str(n));
mesh = readMesh('-a',...
strcat(face,'x+.be'), ... %x+
strcat(face,'x-.be'), ... %x-
strcat(face,'y+.be'), ... %y+
strcat(face,'y-.be'), ... %y-
strcat(face,'z+.be'), ... %z+
strcat(face,'z-.be')); %z-

neFace = n*n;
idFaceX1 = [1:neFace];
idFaceX2 = [neFace+1:neFace*2];
idFaceY1 = [neFace*2+1:neFace*3];
idFaceY2 = [neFace*3+1:neFace*4];
idFaceZ1 = [neFace*4+1:neFace*5];
idFaceZ2 = [neFace*5+1:neFace*6];
  
mi = MeshInterface(mesh);

%Like Scott 2013
% mi.selectElements(idFaceX2);
% mi.makeConstraint('x', 0);
% mi.deselectAllElements;
% mi.selectElements(idFaceY2);
% mi.makeConstraint('y', 0);
% mi.deselectAllElements;
% mi.selectElements(idFaceZ2);
% mi.makeConstraint('z', 0);
% mi.deselectAllElements;
% mi.selectElements(idFaceX1);
% mi.makeConstraint('x', 0.1);
% mi.deselectAllElements;

mi.selectElements(idFaceX1);
mi.makeConstraint('xyz', [0 0 0]);
mi.deselectAllElements;
mi.selectElements(idFaceY1);
mi.makeConstraint('xyz', [0 0 0]);
mi.deselectAllElements;
mi.selectElements(idFaceZ1);
mi.makeLoad([0 0 1]);
mi.deselectAllElements;

m = Material(1e3,0.3);

%saveSolverData(mesh, m, strcat(name,'.txt'));
%saveMeshColors(mesh, strcat(name,'_colors.txt'));
  
solver = ElastostaticSolver(mesh,m);
solver.execute();

save(strcat(name,'UT.mat'),'mesh');

mi.setScalar('t', 'xyz');
mi.showColorMap;
mi.showColorbar;

mi.showVectors('t');