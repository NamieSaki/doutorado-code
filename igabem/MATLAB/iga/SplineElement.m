classdef SplineElement < Element

methods
  function this = SplineElement(mesh, id, degree, nodeIds, patchType, mask, C)
    assert(degree == 3, 'Bad spline shape function degree');
    this = this@Element(mesh, id, nodeIds);
    switch patchType
      case 1 % B-spline
        this.shapeFunction = SplineShapeFunction(mask, C);
      case 2 % Gregory
        this.shapeFunction = Gregory(C);
      otherwise
        error('Invalid spline patch type');
    end
  end
end

end % SplineElement
