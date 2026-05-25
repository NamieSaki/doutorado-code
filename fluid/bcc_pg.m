function points = bcc_pg(bounds, spacing)
  points = [];
  halfSpacing = spacing / 2;
  boxSize = bounds.size;
  hasOffset = false;
  k = 0;
  while k * halfSpacing <= boxSize(3)
    z = k * halfSpacing + bounds.p1(3);
    if hasOffset
      offset = halfSpacing;
    else
      offset = 0;
    end
    j = 0;
    while j * spacing + offset <= boxSize(2)
      y = j * spacing + offset + bounds.p1(2);
      i = 0;
      while i * spacing + offset <= boxSize(1)
        x = i * spacing + offset + bounds.p1(1);
        points = [points; x y z];
        i = i + 1;
      end
      j = j + 1;
    end
    k = k + 1;
    hasOffset = ~hasOffset;
  end
end
