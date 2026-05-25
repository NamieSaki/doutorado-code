function points = grid2_pg(bounds, spacing)
  points = [];
  boxSize = bounds.size;
  j = 0;
  while j * spacing <= boxSize(2)
    y = j * spacing + bounds.p1(2);
    i = 0;
    while i * spacing <= boxSize(1)
      x = i * spacing + bounds.p1(1);
      points = [points; x y];
      i = i + 1;
    end
    j = j + 1;
  end
end
