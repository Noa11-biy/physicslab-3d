-- Courbe de résonance d'un circuit RLC par le texte : on balaie la fréquence de la source, on lit le courant maximal.
sim.select(24)
sim.set('forced', 1)
print('f0 =', sim.get('f0'), 'Hz', ' Q =', sim.get('Q'))

-- facteur de qualité Q selon R : Q = (1/R) sqrt(L/C)
for _, R in ipairs({10, 20, 40}) do
  sim.set('R', R)
  print(string.format('R = %2d ohm  ->  Q = %.3f', R, sim.get('Q')))
end

-- ressort : la période mesurée sur la courbe retrouve 2 pi / omega0
sim.select(2)
sim.set('damping', 0)
sim.run(600, 1 / 60)
local t, x = sim.series('x_exact')
local crossings = {}
for i = 2, #x do
  if x[i - 1] > 0 and x[i] <= 0 then crossings[#crossings + 1] = t[i] end
end
print(string.format('omega0 = %.4f rad/s ; passages par zero : %d', sim.get('omega0'), #crossings))
