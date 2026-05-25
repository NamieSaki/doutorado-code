function p = gridspace(n, domain)
  if nargin == 1
    domain = [-1 1];
  end
  p = zeros(n * n, 2);
  s = linspace(domain(1), domain(2), n);
  k = 1;
  for j = 1:n
    for i = 1:n
      p(k, :) = [s(i) s(j)];
      k = k + 1;
    end
  end
end
