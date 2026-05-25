function points = triangle_pg(bounds, spacing)
  points = [];
  halfSpacing = spacing / 2;
  ySpacing = spacing * sqrt(3) / 2;
  boxSize = bounds.size;
  hasOffset = false;
  j = 0;
  while j * ySpacing <= boxSize(2)
    y = j * ySpacing + bounds.p1(2);
    if hasOffset
      offset = halfSpacing;
    else
      offset = 0;
    end
    i = 0;
    while i * spacing + offset <= boxSize(1)
      x = i * spacing + offset + bounds.p1(1);
      points = [points; x y];
      i = i + 1;
    end
    j = j + 1;
    hasOffset = ~hasOffset;
  end
end
