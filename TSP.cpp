#include <raylib.h>
#include <vector>
#include <random>
#include <cstdint>
#include <cmath>
#include <utility>
#include <algorithm>
#include <iostream>
using namespace std;

int worldWidth = 500;
int worldHeight = 500;

int numPoints = 50;
int popSize = 500;

int k = 3; // tournament size

bool drawAll = true; // draw all paths vs only best path

random_device rd;

double xorshift64() {
  static double scale = pow(2, 53);
  static uint64_t state = (uint64_t(rd()) << 32) + rd();
  state ^= state << 13;
  state ^= state >> 7;
  state ^= state << 17;
  return (state >> 11) / scale;
}

int randomPos(int length) {
  if (length < 1) length = 1;
  static mt19937_64 rng(rd());
  uniform_int_distribution<int> dist(0, length - 1);
  return dist(rng);
}

struct Point {
  float x = xorshift64() * worldWidth;
  float y = xorshift64() * worldHeight;
};

struct Path {
  double totalDist = 0;
  vector<int> order;

  Path(vector<int> initOrder = {}) {
    this->order = move(initOrder);
  }
};

vector<Point> points;
vector<Path> population;
vector<Path> newPop;

double getTotalDist(const Path &ind) {
  double totalDist = 0;

  for (size_t i = 1; i < ind.order.size(); i++) {
    double dx = points[ind.order[i]].x - points[ind.order[i - 1]].x;
    double dy = points[ind.order[i]].y - points[ind.order[i - 1]].y;
    totalDist += sqrt(dx * dx + dy * dy);
  }

  return totalDist;
}

Path tournament() {
  Path *best = &population[randomPos(population.size())];

  for (int i = 0; i < k - 1; i++) {
    Path &ind = population[randomPos(population.size())];
    if (ind.totalDist < best->totalDist) best = &ind;
  }

  return *best;
}

int stagnation = 0;

void step() {
  while (newPop.size() < popSize - 1) {

    // crossover
    Path parent1 = tournament();
    Path parent2 = tournament();

    int crossoverPoint = 1 + randomPos(points.size() - 2);
    vector<int> childOrder;

    vector<bool> has(points.size(), false);

    for (int i = 0; i < crossoverPoint; i++) {
      int p = parent1.order[i];
      childOrder.push_back(p);
      has[p] = true;
    }

    for (size_t i = 1; i < parent2.order.size() - 1; i++) {
      int p = parent2.order[i];
      if (!has[p]) childOrder.push_back(parent2.order[i]);
    }

    childOrder.push_back(0);

    Path child(childOrder);

    // swap mutation
    if (xorshift64() < 0.3) {
      int i = 1 + randomPos(child.order.size() - 2);  
      int j = 1 + randomPos(child.order.size() - 2);

      swap(child.order[i], child.order[j]);
    }

    // inversion mutation
    if (xorshift64() < 0.3) {
      int a = 1 + randomPos(child.order.size() - 2);
      int b = 1 + randomPos(child.order.size() - 2);

      if (b < a) swap(a, b);

      vector<int> reversedPath;

      // for (int i = b; i >= a; i--) {
      //   reversedPath.push_back(child.order[i]);
      // }

      // for (int i = a; i <= b; i++) {
      //   child.order[i] = reversedPath[i - a];
      // }

      reverse(child.order.begin() + a, child.order.begin() + b + 1);
    }

    child.totalDist = getTotalDist(child);
    newPop.push_back(move(child));
  }


  // finding best
  Path overallBest = population.back();

  bool newFound = false;

  for (const Path &p : newPop) {
    if (p.totalDist < overallBest.totalDist) {
      overallBest = p;
      newFound = true;
    }
  }

  if (newFound) {
    stagnation = 0;
  } else stagnation++;

  newPop.push_back(move(overallBest));
  population = move(newPop);
  newPop.clear();
}

void render() {
  BeginDrawing();
  ClearBackground(BLACK);

  size_t start = drawAll ? 0 : population.size() - 1;

  for (size_t i = start; i < population.size(); i++) {
    const Path &ind = population[i];
    const Color c = drawAll ? Fade(WHITE, 0.015f) : WHITE;

    for (size_t j = 1; j < ind.order.size(); j++) {
      DrawLineV(
        { points[ind.order[j]].x, points[ind.order[j]].y },
        { points[ind.order[j - 1]].x, points[ind.order[j - 1]].y },
        c
      );
    }
  }

  for (int32_t i = points.size() - 1; i >= 0; i--) { 
    // drawn backwards to ensure point 0 is on top
    Color c = RED;
    if (i == 0) c = GREEN;
    DrawCircleV({ points[i].x, points[i].y }, 5, c);
  }

  EndDrawing();
}

int main() {
  newPop.reserve(popSize);

  // initialize points
  for (int i = 0; i < numPoints; i++) points.push_back(Point());

  // initialize population
  for (int i = 0; i < popSize; i++) {
    vector<int> order;

    for (size_t j = 0; j < points.size(); j++) order.push_back(j);
    order.push_back(0);

    for (size_t j = 0; j < order.size(); j++) {
      int a = 1 + randomPos(order.size() - 2);
      int b = 1 + randomPos(order.size() - 2);

      swap(order[a], order[b]);
    }

    Path ind(order);
    ind.totalDist = getTotalDist(ind);
    population.push_back(ind);
  }
  
  InitWindow(worldWidth, worldHeight, "");
  SetTargetFPS(60);

  while (!WindowShouldClose()) {
    render();
    step();

    cout << stagnation << "\n";

    // if (stagnation >= 2500) CloseWindow();
  }

  CloseWindow();
  return 0;
}
