set title "Custo por elemento"
set xlabel "N (matriz N x N)"
set ylabel "ns por elemento"
set grid
plot "results.dat" using 1:2 with linespoints title "sum\\_row"
