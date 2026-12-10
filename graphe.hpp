#ifndef GRAPHE_HPP
#define GRAPHE_HPP

#include <vector>
#include <iostream>

using namespace std;

template<typename T>
class Graphe {
private:
    vector<vector<T>> mat;

public:
    Graphe(vector<vector<T>> matrice);
    int len();
    Graphe<int> MST();
    vector<vector<T>> get_mat();
    int degree(int vertex);
    int nearest_neighbour(vector<int> list, int source);
    vector<vector<int>> min_matching(vector<int> list);
    vector<vector<int>> links();
    vector<int> TSP();
};

#include "graphe.tpp"

#endif