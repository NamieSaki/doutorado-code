classdef TriangleMesh < handle

properties (SetAccess = private)
  id (1, 1) int32;
  vertices (:, 3) double;
  faces (:, 3) int32;
  vertexNormals (:, 3) double;
  scalars (:, 1) double;
end

methods
  function this = TriangleMesh(id, vertices, faces, normals)
    this.id = id;
    this.vertices = vertices;
    this.faces = faces;
    if nargin == 4
      this.setVertexNormals(normals);
    end
  end

  function setVertexNormals(this, normals)
    assert(all(size(normals) == size(this.vertices)));
    this.vertexNormals = normals;
  end

  function setScalars(this, scalars)
    assert(numel(scalars) == size(this.vertices, 1));
    this.scalars = scalars;
  end
end

end % TriangleMesh
