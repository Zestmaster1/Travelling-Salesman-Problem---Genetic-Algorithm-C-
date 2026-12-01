#include <raylib.h>
#include <cstdint>
#include <random>
#include <vector>
#include <cmath>
#include <iostream>
#include <utility>
#include <algorithm>
using namespace std;

const int worldWidth = 500;
const int worldHeight = 500;

const int cityCount = 50;
const int popSize = 500;

const int k = 3; // tournament size
const float mutationRate = 0.3;

const int frameRate = 30; // 0 for max speed
const bool drawAll = true; // draw population vs just the best individual

static random_device rd;
static uint64_t state = (uint64_t(rd()) << 32) + rd();

uint64_t xorshift64() {
  state ^= state << 13;
  state ^= state >> 7;
  state ^= state << 17;
  return state;
}

double getRandom() {
  static double max = pow(2, 53);
  return (xorshift64() >> 11) / max;
}

int randomPos(int length = 0) {
  return floor(getRandom() * length);
}

struct City {
  float x = getRandom() * worldWidth;
  float y = getRandom() * worldHeight;
};

struct Path {
  float totalDist = 0;
  vector<int> order;

  Path(vector<int> initOrder) {
    this->order = move(initOrder);
  }
};

vector<City> cities;
vector<Path> population;
vector<Path> newPop;

double getTotalDist(const Path &ind) {
  double totalDist = 0;
  for (size_t i = 1; i < ind.order.size(); i++) {
    double dx = cities[ind.order[i]].x - cities[ind.order[i - 1]].x;
    double dy = cities[ind.order[i]].y - cities[ind.order[i - 1]].y;
    totalDist += sqrt(dx * dx + dy * dy);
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
Path *overallBest;

void step() {
  // reused vector to check for repeats on crossover
  vector<bool> has(cityCount + 1, false);

  while (newPop.size() < popSize - 1) {
    // clear has vector
    for (int i = 0; i < cityCount + 1; i ++) has[i] = false;

    // crossover
    Path *parent1 = tournament();
    Path *parent2 = tournament();

    vector<int> childOrder;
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
      int a = 1 + randomPos(cityCount - 2);
      int b = 1 + randomPos(cityCount - 2);
      swap(childOrder[a], childOrder[b]);
    }

    // inversion mutation
    if (getRandom() < mutationRate) {
      int a = 1 + randomPos(childOrder.size() - 2);
      int b = 1 + randomPos(childOrder.size() - 2);

      if (b < a) swap(a, b);

      vector<int> reversedPath;

      // for (int i = b; i >= a; i--) {
      //   reversedPath.push_back(child.order[i]);
      // }

      // for (int i = a; i <= b; i++) {
      //   child.order[i] = reversedPath[i - a];
      // }

      reverse(childOrder.begin() + a, childOrder.begin() + b + 1);
    }

    Path child(move(childOrder));
    child.totalDist = getTotalDist(child);
    newPop.push_back(child);
  }

  //find best
  overallBest = &population.back();
  bool changed = false;
  for (Path &p : population) {
    if (p.totalDist < overallBest->totalDist) {
      overallBest = &p;
      changed = true;
    }
  }

  newPop.push_back(move(*overallBest));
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

int main() {
  cout << "\n" << "Seed: " << to_string(state) << "\n\n";

  // reserve memory for global vectors
  cities.reserve(cityCount);
  population.reserve(popSize);
  newPop.reserve(popSize);

  // initialize cities
  for (int i = 0; i < cityCount; i++) {
    cities.push_back(City());
  }

  // initialize population
  for (int i = 0; i < popSize; i++) {
    vector<int> order;
    order.reserve(cityCount + 1);

    for (int j = 0; j < cityCount; j++) {
      order.push_back(j);
    }
    order.push_back(0);

    // shuffle order
    for (int j = 0; j < cityCount; j++) {
      int a = 1 + randomPos(cityCount - 2);
      int b = 1 + randomPos(cityCount - 2);
      swap(order[a], order[b]);
    }

    Path ind(order);
    ind.totalDist = getTotalDist(ind);
    population.push_back(ind);
  }

  InitWindow(worldWidth, worldHeight, "");
  SetTargetFPS(frameRate);

  // sim loop
  while(!WindowShouldClose()) {
    step();
    render();
    cout << "Stagnation: " << stagnation << "\t Best distance: ";
    cout << overallBest->totalDist << "\n";

    // if (stagnation >= 2500) CloseWindow();
  }

  CloseWindow();
  return 0;
}
