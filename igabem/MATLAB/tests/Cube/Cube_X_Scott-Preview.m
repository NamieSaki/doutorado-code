clearvars;
n = 3; %3, 4, 5 or 6
name = strcat('tests\Cube\Cube',num2str(n));
neFace = n*n;
idFaceX1 = [1:neFace];
idFaceX2 = [neFace+1:neFace*2];
idFaceY1 = [neFace*2+1:neFace*3];
idFaceY2 = [neFace*3+1:neFace*4];
idFaceZ1 = [neFace*4+1:neFace*5];
idFaceZ2 = [neFace*5+1:neFace*6];
  
a = load(strcat(name,'.mat'),'mesh');
mi = MeshInterface(a.mesh);

mi.showGround(0);
mi.showPatchEdges(0);
mi.selectNode(10);


% mi.setScalar('t', 'xyz');
% mi.showColorMap;
% mi.showColorbar;
% 
% mi.showVectors('t');