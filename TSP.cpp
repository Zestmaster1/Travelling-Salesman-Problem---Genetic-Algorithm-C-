#include <raylib.h>
#include <cstdint>
#include <random>
#include <vector>
#include <cmath>
#include <iostream>
#include <utility>
#include <algorithm>

const int worldWidth = 500;
const int worldHeight = 500;
const int worldMargin = 25;

const int cityCount = 50;
const int popSize = 250;

const int k = 3; // tournament size
const float mutationRate = 0.3;

const int stepsPerSec = 30; // 0 for max speed
const bool drawAll = true; // draw population vs just the best individual

static std::random_device rd;
static uint64_t seed = (uint64_t(rd()) << 32) + rd();

uint64_t xorshift64() {
  static uint64_t state = seed;
  state ^= state << 13;
  state ^= state >> 7;
  state ^= state << 17;
  return state;
}

double getRandom() {
  static double max = pow(2, 53);
  return (xorshift64() >> 11) / max;
}

uint randomPos(uint length = 0) {
  return floor(getRandom() * length);
}

struct City {
  float x = worldMargin + getRandom() * (worldWidth - 2 * worldMargin);
  float y = worldMargin + getRandom() * (worldHeight - 2 * worldMargin);
};

struct Path {
  float totalDist = 0;
  std::vector<int> order;

  Path(std::vector<int> initOrder) {
    this->order = std::move(initOrder);
  }
};

std::vector<City> cities;
std::vector<Path> population;
std::vector<Path> newPop;

// precomputed distances
float distances[cityCount][cityCount];

double getTotalDist(const Path &ind) {
  double totalDist = 0;
  for (size_t i = 1; i < ind.order.size(); i++) {
    totalDist += distances[ind.order[i - 1]][ind.order[i]];
  }
  return totalDist;
}

Path *tournament() {
  Path *best = &population[randomPos(population.size())];

  for (int i = 0; i < k - 1; i++) {
    Path &ind = population[randomPos(population.size())];
    if (best->totalDist > ind.totalDist) best = &ind;
  }

  return best;
}

int stagnation = 0;
Path *lastBest; // track last best individual
double bestDist;
// reused vector to check for repeats on crossover
std::vector<bool> has(cityCount, false);

void step() {
  while (newPop.size() < popSize - 1) {
    // clear has vector
    for (int i = 0; i < cityCount; i ++) has[i] = false;

    // crossover
    Path *parent1 = tournament();
    Path *parent2 = tournament();

    std::vector<int> childOrder;
    childOrder.reserve(cityCount + 1);

    int crossoverPoint = 1 + randomPos(cityCount - 1);

    for (int i = 0; i < crossoverPoint; i++) {
      childOrder.push_back(parent1->order[i]);
      has[parent1->order[i]] = true;
    }

    for (int i = 1; i < cityCount; i++) {
      if (!has[parent2->order[i]]) {
        childOrder.push_back(parent2->order[i]);
      }
    }
    childOrder.push_back(0);

    // swap mutation
    if (getRandom() < mutationRate) {
      int a = 1 + randomPos(cityCount - 1);
      int b = 1 + randomPos(cityCount - 1);
      std::swap(childOrder[a], childOrder[b]);
    }

    // inversion mutation
    if (getRandom() < mutationRate) {
      int a = 1 + randomPos(cityCount - 1);
      int b = 1 + randomPos(cityCount - 1);

      if (b < a) std::swap(a, b);

      // std::vector<int> reversedPath;

      // for (int i = b; i >= a; i--) {
      //   reversedPath.push_back(child.order[i]);
      // }

      // for (int i = a; i <= b; i++) {
      //   child.order[i] = reversedPath[i - a];
      // }

      reverse(childOrder.begin() + a, childOrder.begin() + b + 1);
    }

    Path child(move(childOrder));
    if (child.order == parent1->order) {
      child.totalDist = parent1->totalDist;
    }
    else if (child.order == parent2->order) {
      child.totalDist = parent2->totalDist;
    }
    else {
      child.totalDist = getTotalDist(child);
    }
    newPop.push_back(std::move(child));
  }

  // find best
  lastBest = &population.back();
  bool changed = false;
  for (Path &p : population) {
    if (p.totalDist < lastBest->totalDist) {
      lastBest = &p;
      changed = true;
    }
  }

  bestDist = lastBest->totalDist;

  newPop.push_back(std::move(*lastBest));
  population = move(newPop);
  newPop.reserve(popSize);

  if (changed) {
    stagnation = 0;
  } else stagnation++;
}

void render() {
  BeginDrawing();
  ClearBackground(BLACK);

  static int start = drawAll ? 0 : popSize - 1;
  static Color pathColor = drawAll ? Fade(WHITE, 0.015f) : WHITE;

  // draw paths
  for (int i = start; i < popSize; i++) {
    const Path &p = population[i];

    for (int j = 1; j < cityCount + 1; j++) {
      DrawLineV(
        { cities[p.order[j]].x, cities[p.order[j]].y },
        { cities[p.order[j - 1]].x, cities[p.order[j - 1]].y },
        pathColor
      );
    }
  }

  // draw cities
  for (int i = cityCount - 1; i >= 0; i--) {
    Color cityColor = i == 0 ? GREEN : RED;
    DrawCircleV({ cities[i].x, cities[i].y }, 5, cityColor);
  }

  EndDrawing();
}

void initDistances() {
  for (int i = 0; i < cityCount; i++) {
    for (int j = i + 1; j < cityCount; j++) {
      float dx = cities[i].x - cities[j].x;
      float dy = cities[i].y - cities[j].y;
      float dist = sqrt(dx * dx + dy * dy);

      distances[i][j] = dist;
      distances[j][i] = dist;
    }
  }
}

int main() {
  // reserve memory for global vectors
  cities.reserve(cityCount);
  population.reserve(popSize);
  newPop.reserve(popSize);

  // initialize cities
  for (int i = 0; i < cityCount; i++) {
    cities.push_back(City());
  }

  // precompute city distances
  initDistances();

  // initialize population
  for (int i = 0; i < popSize; i++) {
    std::vector<int> order;
    order.reserve(cityCount + 1);

    for (int j = 0; j < cityCount; j++) {
      order.push_back(j);
    }
    order.push_back(0);

    // shuffle order
    for (int j = 0; j < cityCount; j++) {
      int a = 1 + randomPos(cityCount - 1);
      int b = 1 + randomPos(cityCount - 1);
      std::swap(order[a], order[b]);
    }

    Path ind(std::move(order));
    ind.totalDist = getTotalDist(ind);
    population.push_back(std::move(ind));
  }

  InitWindow(worldWidth, worldHeight, "");
  SetTargetFPS(stepsPerSec);

  // sim loop
  while(!WindowShouldClose()) {
    step();
    render();
    // std::cout << "Best distance: " << bestDist << "\t\t";
    // std::cout << "Stagnation: " << stagnation << "\n";

    // if (stagnation >= 2500) CloseWindow();
  }

  CloseWindow();
  std::cout << "\n" << "Seed: " << std::to_string(seed) << "\n\n";
  return 0;
}
