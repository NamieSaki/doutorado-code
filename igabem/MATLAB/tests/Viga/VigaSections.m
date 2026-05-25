clearvars;

name = 'tests\Viga\vigaSections';

% a = load(strcat(name,'.mat'),'mesh');
% mi = MeshInterface(a.mesh);

mesh = readMesh(strcat(name,'.be'));
mi = MeshInterface(mesh);

idElemExtremidades = [3, 5, 7, 9, 12:15, 18:21, 24:27, 209:224];
%From +X to -X
idElemSec1 = [166, 168, 170, 172, 182, 184, 186, 188, 198, 200, 202, 204];
idElemSec2 = [118, 120, 122, 124, 134, 136, 138, 140, 150, 152, 154, 156];
idElemSec3 = [70, 72, 74, 76, 86, 88, 90, 92, 102, 104, 106, 108];
idElemSec4 = [10, 16, 22, 28, 38, 40, 42, 44, 54, 56, 58, 60];

mi.selectElements(idElemExtremidades);
mi.makeConstraint('xyz', 0);
mi.deselectAllElements;

mi.selectElements(idElemSec1);
mi.makeLoad([0,0,-1]);
mi.deselectAllElements;

mi.selectElements(idElemSec2);
mi.makeLoad([0,0,0]);
mi.deselectAllElements;

mi.selectElements(idElemSec3);
mi.makeLoad([0,0,-4]);
mi.deselectAllElements;

mi.selectElements(idElemSec4);
mi.makeLoad([0,0,-2]);
mi.deselectAllElements;

m = Material(1e3,0.3);

%saveSolverData(mesh, m, strcat(name,'.txt'));
%saveMeshColors(mesh, strcat(name,'_colors.txt'));
  
solver = ElastostaticSolver(mesh,m);
solver.execute();

%save(strcat(name,'.mat'),'mesh');

mi.showColorbar;
mi.setScalar('u', 'z');
mi.showColorMap;


