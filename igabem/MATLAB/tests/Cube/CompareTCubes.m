compareValues();
return;

n=5;
mi.selectElements(idFaceX1);
elements = [mi.selectedElements];
ne = numel(elements);
tValues = zeros(n*n*ne,3);
pos = zeros(n*n*ne,3);
it=1;
for i = 1:ne
  e = elements(i);
  t = e.nodeTractions;
  u = linspace(-0.9, 0.9, n);
  for i=1:n
    for j=1:n
      pos(it,:) = e.positionAt(u(i), u(j));
      tValues(it,:) = e.shapeFunction.interpolate(t, u(i), u(j));
      it=it+1;
    end
  end  
end

%save('tests\Cube\CompareCube5Unique.mat','tValues','pos');


function compareValues()
  g = load('tests\Cube\CompareCube5glue.mat');
  a = load('tests\Cube\CompareCube5add.mat');
  u = load('tests\Cube\CompareCube5Unique.mat');
  tol = 8e-2;
  maxDiffag = 0;
  maxDiffau = 0;
  maxDiffgu = 0;  
  n = size(g.tValues,1);
  for gi=1:n
    p = g.pos(gi,:);
    p = repmat(p,n,1);
    ai = find(vecnorm([a.pos-p]')<tol);
    ui = find(vecnorm([u.pos-p]')<tol);
    
    if(numel(ui)<1)
      a=1;
    end
    
    dag = norm(a.tValues(ai,:)-g.tValues(gi,:));
    dau = norm(a.tValues(ai,:)-u.tValues(ui,:));
    dgu = norm(g.tValues(gi,:)-u.tValues(ui,:));
    maxDiffag = max(maxDiffag, dag);
    maxDiffau = max(maxDiffau, dau);
    maxDiffgu = max(maxDiffgu, dgu);
    
    [norm(u.tValues(ui,:)), norm(a.tValues(ai,:)), norm(g.tValues(gi,:))]    
    [dag, dau, dgu]
  end
  maxDiffag
  maxDiffau
  maxDiffgu  
end