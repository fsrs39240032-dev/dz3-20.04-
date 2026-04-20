#ifndef KNAPSACK_H
#define KNAPSACK_H

#include <vector>
#include <random>
#include <chrono>
#include <utility>

using namespace std;

struct Item {
    int value;
    int weight;
    Item(int v = 0, int w = 0);
};

class GreedyKnapsack {
private:
    int capacity;
    vector<Item> items;
    
public:
    GreedyKnapsack(int cap, const vector<Item>& its);
    pair<vector<int>, int> solve();
};

class LocalSearchKnapsack {
private:
    int capacity;
    vector<Item> items;
    mt19937 rng;
    int n;
    
    int total_value(const vector<int>& sol);
    int total_weight(const vector<int>& sol);
    bool is_valid(const vector<int>& sol);
    vector<int> get_greedy_initial();
    vector<int> get_flip_neighbour(const vector<int>& sol);
    vector<int> get_swap_neighbour(const vector<int>& sol);
    
public:
    LocalSearchKnapsack(int cap, const vector<Item>& its);
    pair<vector<int>, int> solve(int max_iter = 5000);
};

class BranchAndBound {
private:
    int capacity;
    vector<Item> items;
    int n;
    vector<int> best_solution;
    int best_value;
    
    struct ItemWithRatio {
        int value;
        int weight;
        double ratio;
        int index;
    };
    
    double upper_bound(int level, int current_value, int current_weight,
                       const vector<ItemWithRatio>& sorted);
    void dfs(int level, int current_value, int current_weight,
             vector<int>& current_choice, const vector<ItemWithRatio>& sorted,
             const vector<int>& original_indices);
    
public:
    BranchAndBound(int cap, const vector<Item>& its);
    pair<vector<int>, int> solve();
};

class GeneticAlgorithm {
private:
    int capacity;
    vector<Item> items;
    int n;
    mt19937 rng;
    
    int population_size = 200;
    double mutation_rate = 0.01;
    double crossover_rate = 0.8;
    int max_generations = 300;
    int elite_size = 2;
    
    struct Individual {
        vector<int> genes;
        int fitness;
        int weight;
        
        Individual();
        Individual(int size);
        Individual(const Individual& other) = default;
        Individual& operator=(const Individual& other) = default;
    };
    
    vector<Individual> population;
    Individual best_individual;
    
    void evaluate(Individual& ind);
    void repair(Individual& ind);
    vector<int> get_greedy_initial();
    void init_population();
    Individual tournament_select();
    void crossover(const Individual& p1, const Individual& p2, Individual& c1, Individual& c2);
    void mutate(Individual& ind);
    
public:
    GeneticAlgorithm(int cap, const vector<Item>& its);
    pair<vector<int>, int> solve();
};

struct TestResult {
    string name;
    int n;
    int capacity;
    int greedy_value;
    long long greedy_time;
    int local_value;
    long long local_time;
    int bb_value;
    long long bb_time;
    int ga_value;
    long long ga_time;
    int optimal;
};

class TestRunner {
private:
    vector<TestResult> results;
    vector<Item> load_test_data(int test_num, int& capacity, int& n);
    
public:
    void add_test(int test_num);

};

#endif
