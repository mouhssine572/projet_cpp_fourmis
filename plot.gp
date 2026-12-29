set terminal pngcairo size 1000,600 enhanced font 'Sans,11'
set output 'evolution.png'
set grid
set multiplot layout 2,1 title "Evolution de la colonie"

set title "Population"
set xlabel "Tour (heures)"
set ylabel "Individus"
plot 'evolution.txt' using 1:2 with lines lw 2 title 'Total', \
     'evolution.txt' using 1:4 with lines title 'Ouvrieres', \
     'evolution.txt' using 1:5 with lines title 'Eclaireurs', \
     'evolution.txt' using 1:6 with lines title 'Soldats', \
     'evolution.txt' using 1:7 with lines title 'Esclavagistes'

set title "Stock de nourriture"
set xlabel "Tour (heures)"
set ylabel "Unites"
plot 'evolution.txt' using 1:8 with lines lw 2 title 'Nourriture'

unset multiplot

# Heatmap des pheromones cumulees (echelle logarithmique)
set terminal pngcairo size 900,800 enhanced font 'Sans,11'
set output 'heatmap.png'
set title "Heatmap des pheromones cumulees"
set xlabel "X"
set ylabel "Y"
set cblabel "log10(1 + pheromones)"
set size ratio -1
set yrange [] reverse
set palette defined (0 "#0b0b12", 1 "#1e3a8a", 2 "#06b6d4", 3 "#f59e0b", 4 "#ef4444", 5 "#fef08a")
plot 'pheromones.dat' matrix using 1:2:(log10(1 + $3)) with image notitle
