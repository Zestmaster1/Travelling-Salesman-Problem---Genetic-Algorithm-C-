# Travelling Salesman Problem - Genetic Algorithm

(requires raylib)

A genetic algorithm evolves ordered routes visiting every point once, optimizing for shortest total distance. Each route is a permutation, starting and ending at index 0.

Algorithm Details

- Generates random points (cities) on the map
- Generates a randomized population of paths visiting every point once
- Population evolves increasingly shorter paths

Evolution

- Tournament selection
- One-cut permutation crossover
- Random index swap mutation + 2opt mutation, random chance of either
- Elitism, best route always copied each generation
