#include "task.h"
#include <iostream>
#include <algorithm>
#include <fstream>
#include <iomanip>
#include <numeric>

using namespace std;

Item::Item(int v, int w) : value(v), weight(w) {}

GreedyKnapsack::GreedyKnapsack(int cap, const vector<Item>& its)
    : capacity(cap), items(its) {}

pair<vector<int>, int> GreedyKnapsack::solve() {
    int n = items.size();
    vector<int> solution(n, 0);
    
    vector<pair<double, int>> ratio;
    for (int i = 0; i < n; i++) {
        ratio.push_back({(double)items[i].value / items[i].weight, i});
    }
    
    sort(ratio.begin(), ratio.end(),
         [](const pair<double, int>& a, const pair<double, int>& b) {
             return a.first > b.first;
         });
    
    int current_weight = 0;
    int total_value = 0;
    
    for (const auto& r : ratio) {
        int idx = r.second;
        if (current_weight + items[idx].weight <= capacity) {
            solution[idx] = 1;
            current_weight += items[idx].weight;
            total_value += items[idx].value;
        }
    }
    
    return {solution, total_value};
}

LocalSearchKnapsack::LocalSearchKnapsack(int cap, const vector<Item>& its)
    : capacity(cap), items(its),
      rng(chrono::steady_clock::now().time_since_epoch().count()) {
    n = items.size();
}

int LocalSearchKnapsack::total_value(const vector<int>& sol) {
    int sum = 0;
    for (int i = 0; i < n; i++)
        if (sol[i] == 1) sum += items[i].value;
    return sum;
}

int LocalSearchKnapsack::total_weight(const vector<int>& sol) {
    int sum = 0;
    for (int i = 0; i < n; i++)
        if (sol[i] == 1) sum += items[i].weight;
    return sum;
}

bool LocalSearchKnapsack::is_valid(const vector<int>& sol) {
    return total_weight(sol) <= capacity;
}

vector<int> LocalSearchKnapsack::get_greedy_initial() {
    vector<int> solution(n, 0);
    vector<pair<double, int>> ratio;
    for (int i = 0; i < n; i++) {
        ratio.push_back({(double)items[i].value / items[i].weight, i});
    }
    sort(ratio.begin(), ratio.end(),
         [](const pair<double, int>& a, const pair<double, int>& b) {
             return a.first > b.first;
         });
    
    int current_weight = 0;
    for (const auto& r : ratio) {
        int idx = r.second;
        if (current_weight + items[idx].weight <= capacity) {
            solution[idx] = 1;
            current_weight += items[idx].weight;
        }
    }
    return solution;
}

vector<int> LocalSearchKnapsack::get_flip_neighbour(const vector<int>& sol) {
    vector<int> best = sol;
    int best_val = total_value(sol);
    
    for (int i = 0; i < n; i++) {
        vector<int> neighbour = sol;
        neighbour[i] = 1 - neighbour[i];
        if (is_valid(neighbour)) {
            int val = total_value(neighbour);
            if (val > best_val) {
                best = neighbour;
                best_val = val;
            }
        }
    }
    return best;
}

vector<int> LocalSearchKnapsack::get_swap_neighbour(const vector<int>& sol) {
    vector<int> best = sol;
    int best_val = total_value(sol);
    
    for (int i = 0; i < n; i++) {
        for (int j = i + 1; j < n; j++) {
            if (sol[i] != sol[j]) {
                vector<int> neighbour = sol;
                swap(neighbour[i], neighbour[j]);
                if (is_valid(neighbour)) {
                    int val = total_value(neighbour);
                    if (val > best_val) {
                        best = neighbour;
                        best_val = val;
                    }
                }
            }
        }
    }
    return best;
}

pair<vector<int>, int> LocalSearchKnapsack::solve(int max_iter) {
    vector<int> current = get_greedy_initial();
    int current_val = total_value(current);
    
    int no_improvement = 0;
    int neighbourhood_type = 0;
    
    for (int iter = 0; iter < max_iter && no_improvement < 300; iter++) {
        vector<int> neighbour;
        if (neighbourhood_type == 0) {
            neighbour = get_flip_neighbour(current);
        } else {
            neighbour = get_swap_neighbour(current);
        }
        
        int neighbour_val = total_value(neighbour);
        
        if (neighbour_val > current_val) {
            current = neighbour;
            current_val = neighbour_val;
            no_improvement = 0;
        } else {
            no_improvement++;
            neighbourhood_type = (neighbourhood_type + 1) % 2;
        }
    }
    
    return {current, current_val};
}

BranchAndBound::BranchAndBound(int cap, const vector<Item>& its)
    : capacity(cap), items(its) {
    n = items.size();
    best_solution.assign(n, 0);
    best_value = 0;
}

double BranchAndBound::upper_bound(int level, int current_value, int current_weight,
                                   const vector<ItemWithRatio>& sorted) {
    double bound = current_value;
    int temp_weight = current_weight;
    
    for (int i = level; i < n; i++) {
        if (temp_weight + sorted[i].weight <= capacity) {
            temp_weight += sorted[i].weight;
            bound += sorted[i].value;
        } else {
            int remaining = capacity - temp_weight;
            bound += sorted[i].value * ((double)remaining / sorted[i].weight);
            break;
        }
    }
    return bound;
}

void BranchAndBound::dfs(int level, int current_value, int current_weight,
                         vector<int>& current_choice, const vector<ItemWithRatio>& sorted,
                         const vector<int>& original_indices) {
    
    if (level == n) {
        if (current_value > best_value) {
            best_value = current_value;
            for (int i = 0; i < n; i++) {
                best_solution[original_indices[i]] = current_choice[i];
            }
        }
        return;
    }
    
    if (current_weight + sorted[level].weight <= capacity) {
        current_choice[level] = 1;
        dfs(level + 1,
            current_value + sorted[level].value,
            current_weight + sorted[level].weight,
            current_choice, sorted, original_indices);
        current_choice[level] = 0;
    }
    
    double bound = upper_bound(level + 1, current_value, current_weight, sorted);
    if (bound > best_value) {
        current_choice[level] = 0;
        dfs(level + 1, current_value, current_weight,
            current_choice, sorted, original_indices);
    }
}

pair<vector<int>, int> BranchAndBound::solve() {
    vector<ItemWithRatio> sorted(n);
    for (int i = 0; i < n; i++) {
        sorted[i] = {items[i].value, items[i].weight,
                    (double)items[i].value / items[i].weight, i};
    }
    sort(sorted.begin(), sorted.end(),
         [](const ItemWithRatio& a, const ItemWithRatio& b) {
             return a.ratio > b.ratio;
         });
    
    vector<int> original_indices(n);
    for (int i = 0; i < n; i++) {
        original_indices[i] = sorted[i].index;
    }
    
    vector<int> current_choice(n, 0);
    dfs(0, 0, 0, current_choice, sorted, original_indices);
    
    return {best_solution, best_value};
}

GeneticAlgorithm::Individual::Individual() : genes(), fitness(0), weight(0) {}
GeneticAlgorithm::Individual::Individual(int size) : genes(size, 0), fitness(0), weight(0) {}

GeneticAlgorithm::GeneticAlgorithm(int cap, const vector<Item>& its)
    : capacity(cap), items(its),
      rng(chrono::steady_clock::now().time_since_epoch().count()),
      best_individual(its.size()) {
    n = items.size();
}

void GeneticAlgorithm::evaluate(Individual& ind) {
    ind.fitness = 0;
    ind.weight = 0;
    for (int i = 0; i < n; i++) {
        if (ind.genes[i] == 1) {
            ind.fitness += items[i].value;
            ind.weight += items[i].weight;
        }
    }
}

void GeneticAlgorithm::repair(Individual& ind) {
    if (ind.weight <= capacity) return;
    
    vector<int> taken;
    for (int i = 0; i < n; i++) {
        if (ind.genes[i] == 1) taken.push_back(i);
    }
    
    sort(taken.begin(), taken.end(),
         [this](int a, int b) {
             double ra = (double)items[a].value / items[a].weight;
             double rb = (double)items[b].value / items[b].weight;
             return ra < rb;
         });
    
    while (ind.weight > capacity && !taken.empty()) {
        int idx = taken.back();
        ind.genes[idx] = 0;
        ind.weight -= items[idx].weight;
        ind.fitness -= items[idx].value;
        taken.pop_back();
    }
}

vector<int> GeneticAlgorithm::get_greedy_initial() {
    vector<int> solution(n, 0);
    vector<pair<double, int>> ratio;
    for (int i = 0; i < n; i++) {
        ratio.push_back({(double)items[i].value / items[i].weight, i});
    }
    sort(ratio.begin(), ratio.end(),
         [](const pair<double, int>& a, const pair<double, int>& b) {
             return a.first > b.first;
         });
    
    int current_weight = 0;
    for (const auto& r : ratio) {
        int idx = r.second;
        if (current_weight + items[idx].weight <= capacity) {
            solution[idx] = 1;
            current_weight += items[idx].weight;
        }
    }
    return solution;
}

void GeneticAlgorithm::init_population() {
    population.clear();
    
    uniform_int_distribution<int> bit_dist(0, 1);
    vector<int> greedy_sol = get_greedy_initial();
    
    for (int i = 0; i < population_size; i++) {
        Individual ind(n);
        if (i == 0) {
            ind.genes = greedy_sol;
        } else {
            for (int j = 0; j < n; j++) {
                ind.genes[j] = bit_dist(rng);
            }
        }
        evaluate(ind);
        repair(ind);
        population.push_back(ind);
    }
    
    best_individual = Individual(n);
    best_individual.fitness = 0;
    for (const auto& ind : population) {
        if (ind.fitness > best_individual.fitness) {
            best_individual = ind;
        }
    }
}

GeneticAlgorithm::Individual GeneticAlgorithm::tournament_select() {
    uniform_int_distribution<int> idx_dist(0, population_size - 1);
    Individual best = population[idx_dist(rng)];
    for (int i = 1; i < 3; i++) {
        Individual contender = population[idx_dist(rng)];
        if (contender.fitness > best.fitness) {
            best = contender;
        }
    }
    return best;
}

void GeneticAlgorithm::crossover(const Individual& p1, const Individual& p2,
                                  Individual& c1, Individual& c2) {
    uniform_real_distribution<double> prob_dist(0, 1);
    uniform_int_distribution<int> point_dist(1, n - 1);
    
    c1 = Individual(n);
    c2 = Individual(n);
    
    if (prob_dist(rng) < crossover_rate) {
        int point = point_dist(rng);
        for (int i = 0; i < n; i++) {
            if (i < point) {
                c1.genes[i] = p1.genes[i];
                c2.genes[i] = p2.genes[i];
            } else {
                c1.genes[i] = p2.genes[i];
                c2.genes[i] = p1.genes[i];
            }
        }
    } else {
        c1.genes = p1.genes;
        c2.genes = p2.genes;
    }
    
    evaluate(c1);
    evaluate(c2);
    repair(c1);
    repair(c2);
}

void GeneticAlgorithm::mutate(Individual& ind) {
    uniform_real_distribution<double> prob_dist(0, 1);
    for (int i = 0; i < n; i++) {
        if (prob_dist(rng) < mutation_rate) {
            ind.genes[i] = 1 - ind.genes[i];
        }
    }
    evaluate(ind);
    repair(ind);
}

pair<vector<int>, int> GeneticAlgorithm::solve() {
    init_population();
    
    int no_improvement = 0;
    int last_best = best_individual.fitness;
    
    for (int gen = 0; gen < max_generations; gen++) {
        sort(population.begin(), population.end(),
             [](const Individual& a, const Individual& b) {
                 return a.fitness > b.fitness;
             });
        
        vector<Individual> new_pop;
        
        for (int i = 0; i < elite_size && i < population_size; i++) {
            new_pop.push_back(population[i]);
        }
        
        while (new_pop.size() < population_size) {
            Individual p1 = tournament_select();
            Individual p2 = tournament_select();
            Individual c1(n), c2(n);
            crossover(p1, p2, c1, c2);
            mutate(c1);
            mutate(c2);
            new_pop.push_back(c1);
            if (new_pop.size() < population_size) {
                new_pop.push_back(c2);
            }
        }
        
        population = new_pop;
        
        for (const auto& ind : population) {
            if (ind.fitness > best_individual.fitness) {
                best_individual = ind;
            }
        }
        
        if (best_individual.fitness > last_best) {
            last_best = best_individual.fitness;
            no_improvement = 0;
        } else {
            no_improvement++;
        }
        
        if (no_improvement > 50) break;
    }
    
    return {best_individual.genes, best_individual.fitness};
}

vector<Item> TestRunner::load_test_data(int test_num, int& capacity, int& n) {
    vector<Item> items;
    
    // Тест 1
    if (test_num == 1) {
        n = 4;
        capacity = 11;
        items = {
            Item(8, 4), Item(10, 5), Item(15, 8), Item(4, 3)
        };
    }
    // Тест 2
    else if (test_num == 2) {
        n = 19;
        capacity = 31181;
        int values[] = {1945, 321, 2945, 4136, 1107, 1022, 1101, 2890, 962, 1060, 805, 689, 1513, 3878, 13504, 1865, 667, 1833, 16553};
        int weights[] = {4990, 1142, 7390, 10372, 3114, 2744, 3102, 7280, 2624, 3020, 2310, 2078, 3926, 9656, 32708, 4830, 2034, 4766, 40006};
        for (int i = 0; i < n; i++) {
            items.push_back(Item(values[i], weights[i]));
        }
    }
    // Тест 3
    else if (test_num == 3) {
        n = 30;
        capacity = 100000;
        int data[30][2] = {
            {90000, 90001}, {89750, 89751}, {10001, 10002}, {89500, 89501}, {10252, 10254},
            {89250, 89251}, {10503, 10506}, {89000, 89001}, {10754, 10758}, {88750, 88751},
            {11005, 11010}, {88500, 88501}, {11256, 11262}, {88250, 88251}, {11507, 11514},
            {88000, 88001}, {11758, 11766}, {87750, 87751}, {12009, 12018}, {87500, 87501},
            {12260, 12270}, {87250, 87251}, {12511, 12522}, {87000, 87001}, {12762, 12774},
            {86750, 86751}, {13013, 13026}, {86500, 86501}, {13264, 13278}, {86250, 86251}
        };
        for (int i = 0; i < n; i++) {
            items.push_back(Item(data[i][0], data[i][1]));
        }
    }
    // Тест 4
    else if (test_num == 4) {
        n = 40;
        capacity = 100000;
        int data[40][2] = {
            {90001, 90000}, {89751, 89750}, {10002, 10001}, {89501, 89500}, {10254, 10252},
            {89251, 89250}, {10506, 10503}, {89001, 89000}, {10758, 10754}, {88751, 88750},
            {11010, 11005}, {88501, 88500}, {11262, 11256}, {88251, 88250}, {11514, 11507},
            {88001, 88000}, {11766, 11758}, {87751, 87750}, {12018, 12009}, {87501, 87500},
            {12270, 12260}, {87251, 87250}, {12522, 12511}, {87001, 87000}, {12774, 12762},
            {86751, 86750}, {13026, 13013}, {86501, 86500}, {13278, 13264}, {86251, 86250},
            {13530, 13515}, {86001, 86000}, {13782, 13766}, {85751, 85750}, {14034, 14017},
            {85501, 85500}, {14286, 14268}, {85251, 85250}, {14538, 14519}, {86131, 86130}
        };
        for (int i = 0; i < n; i++) {
            items.push_back(Item(data[i][0], data[i][1]));
        }
    }
    // Тест 5
    else if (test_num == 5) {
        n = 45;
        capacity = 58181;
        int values[] = {1945, 321, 2945, 4136, 1107, 1022, 1101, 2890, 47019, 1530, 3432, 2165, 1703, 1106, 370, 657, 962, 1060, 805, 689, 1513, 3878, 13504, 1865, 667, 1833, 16553, 1261, 2593, 1170, 794, 671, 7421, 6009, 1767, 2622, 831, 701, 5222, 3086, 900, 3121, 1029, 52555, 389};
        int weights[] = {4990, 1142, 7390, 10372, 3114, 2744, 3102, 7280, 112738, 3960, 8564, 5630, 4506, 3112, 1240, 2014, 2624, 3020, 2310, 2078, 3926, 9656, 32708, 4830, 2034, 4766, 40006, 3422, 6686, 3240, 2288, 2042, 18142, 14718, 4634, 6744, 2362, 2102, 12944, 7872, 2500, 7942, 2958, 126010, 1278};
        for (int i = 0; i < n; i++) {
            items.push_back(Item(values[i], weights[i]));
        }
    }
    // Тест 6
    else if (test_num == 6) {
        n = 50;
        capacity = 341045;
        int values[] = {1906, 41516, 23527, 559, 45136, 2625, 492, 1086, 5516, 4875, 7570, 4436, 620, 50897, 2129, 4265, 706, 2721, 16494, 29688, 3383, 2181, 96601, 1795, 7512, 1242, 2889, 2133, 103, 4446, 11326, 3024, 217, 13269, 281, 77174, 952, 15572, 566, 4103, 313, 14393, 1313, 348, 419, 246, 445, 23552, 23552, 67};
        int weights[] = {4912, 99732, 56554, 1818, 108372, 6750, 1484, 3072, 13532, 12050, 18440, 10972, 1940, 122094, 5558, 10630, 2112, 6942, 39888, 71276, 8466, 5662, 231302, 4690, 18324, 3384, 7278, 5566, 706, 10992, 27552, 7548, 934, 32038, 1062, 184848, 2604, 37644, 1832, 10306, 1126, 34886, 3526, 1196, 1338, 992, 1390, 56804, 56804, 634};
        for (int i = 0; i < n; i++) {
            items.push_back(Item(values[i], weights[i]));
        }
    }
    // Тест 7
    else if (test_num == 7) {
        n = 100;
        capacity = 100000;
        int data[100][2] = {
            {90000, 90001}, {89750, 89751}, {10001, 10002}, {89500, 89501}, {10252, 10254},
            {89250, 89251}, {10503, 10506}, {89000, 89001}, {10754, 10758}, {88750, 88751},
            {11005, 11010}, {88500, 88501}, {11256, 11262}, {88250, 88251}, {11507, 11514},
            {88000, 88001}, {11758, 11766}, {87750, 87751}, {12009, 12018}, {87500, 87501},
            {12260, 12270}, {87250, 87251}, {12511, 12522}, {87000, 87001}, {12762, 12774},
            {86750, 86751}, {13013, 13026}, {86500, 86501}, {13264, 13278}, {86250, 86251},
            {13515, 13530}, {86000, 86001}, {13766, 13782}, {85750, 85751}, {14017, 14034},
            {85500, 85501}, {14268, 14286}, {85250, 85251}, {14519, 14538}, {85000, 85001},
            {14770, 14790}, {84750, 84751}, {15021, 15042}, {84500, 84501}, {15272, 15294},
            {84250, 84251}, {15523, 15546}, {84000, 84001}, {15774, 15798}, {83750, 83751},
            {16025, 16050}, {83500, 83501}, {16276, 16302}, {83250, 83251}, {16527, 16554},
            {83000, 83001}, {16778, 16806}, {82750, 82751}, {17029, 17058}, {82500, 82501},
            {17280, 17310}, {82250, 82251}, {17531, 17562}, {82000, 82001}, {17782, 17814},
            {81750, 81751}, {18033, 18066}, {81500, 81501}, {18284, 18318}, {81250, 81251},
            {18535, 18570}, {81000, 81001}, {18786, 18822}, {80750, 80751}, {19037, 19074},
            {80500, 80501}, {19288, 19326}, {80250, 80251}, {19539, 19578}, {80000, 80001},
            {19790, 19830}, {79750, 79751}, {20041, 20082}, {79500, 79501}, {20292, 20334},
            {79250, 79251}, {20543, 20586}, {79000, 79001}, {20794, 20838}, {78750, 78751},
            {21045, 21090}, {78500, 78501}, {21296, 21342}, {78250, 78251}, {21547, 21594},
            {78000, 78001}, {21798, 21846}, {77750, 77751}, {22049, 22098}, {77500, 77501}
        };
        for (int i = 0; i < n; i++) {
            items.push_back(Item(data[i][0], data[i][1]));
        }
    }
    
    return items;
}

void TestRunner::add_test(int test_num) {
    int capacity, n;
    vector<Item> items = load_test_data(test_num, capacity, n);
    if (items.empty()) return;
    
    TestResult tr;
    tr.name = "Test " + to_string(test_num);
    tr.n = n;
    tr.capacity = capacity;
    
    cout << "\nТестирование: Test " << test_num << " (n=" << n << ", cap=" << capacity << ")" << endl;
    cout << "----------------------------------------" << endl;
    
    auto start = chrono::high_resolution_clock::now();
    GreedyKnapsack greedy(capacity, items);
    auto greedy_result = greedy.solve();
    auto end = chrono::high_resolution_clock::now();
    tr.greedy_value = greedy_result.second;
    tr.greedy_time = chrono::duration_cast<chrono::microseconds>(end - start).count();
    cout << "  Жадный: " << tr.greedy_value << " (" << tr.greedy_time << " мкс)" << endl;
    
    start = chrono::high_resolution_clock::now();
    LocalSearchKnapsack local(capacity, items);
    auto local_result = local.solve();
    end = chrono::high_resolution_clock::now();
    tr.local_value = local_result.second;
    tr.local_time = chrono::duration_cast<chrono::microseconds>(end - start).count();
    cout << "  Локальный: " << tr.local_value << " (" << tr.local_time << " мкс)" << endl;
    
    if (n <= 35) {
        start = chrono::high_resolution_clock::now();
        BranchAndBound bb(capacity, items);
        auto bb_result = bb.solve();
        end = chrono::high_resolution_clock::now();
        tr.bb_value = bb_result.second;
        tr.bb_time = chrono::duration_cast<chrono::microseconds>(end - start).count();
        tr.optimal = bb_result.second;
        cout << "  BB: " << tr.bb_value << " (" << tr.bb_time << " мкс)" << endl;
    } else {
        tr.bb_value = -1;
        tr.bb_time = -1;
        tr.optimal = max(tr.greedy_value, max(tr.local_value, tr.ga_value));
        cout << "  BB: пропущен (n > 35)" << endl;
    }
    
    start = chrono::high_resolution_clock::now();
    GeneticAlgorithm ga(capacity, items);
    auto ga_result = ga.solve();
    end = chrono::high_resolution_clock::now();
    tr.ga_value = ga_result.second;
    tr.ga_time = chrono::duration_cast<chrono::microseconds>(end - start).count();
    cout << "  GA: " << tr.ga_value << " (" << tr.ga_time << " мкс)" << endl;
    
    if (n > 35) {
        tr.optimal = max(tr.greedy_value, max(tr.local_value, tr.ga_value));
    }
    
    results.push_back(tr);
}
