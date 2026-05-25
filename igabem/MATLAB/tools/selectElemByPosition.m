function idElem = selectElemByPosition(mesh, fTestPosition)
  idElem = [];
  for i=1:numel(mesh.elements)
    e = mesh.elements(i);
    testElem = [fTestPosition(e.positionAt(1,1)),
      fTestPosition(e.positionAt(-1,1)),
      fTestPosition(e.positionAt(1,-1)),
      fTestPosition(e.positionAt(-1,-1))];
    if(sum(testElem)==4)
      idElem = [idElem, i];
    end
  end

  % n = numel(idElem);
  % v = idElem(1);
  % fprintf('[%d:', v);
  % for i=2:n
  %   v=v+1;
  %   if(idElem(i)~=v)
  %     fprintf('%d,%d:', v-1, idElem(i));
  %     v = idElem(i);
  %   end
  % end
  % fprintf('%d]', idElem(end));
end
