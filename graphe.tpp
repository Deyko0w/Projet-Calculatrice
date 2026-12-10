#include <iostream>
#include <vector>
#include <functional>

using namespace std;

double INF = 1000000000;

struct ipair{
    int source;
    int sink;
};

template<typename T>
struct edge{
        ipair pair;
        T length;
};


// Initialise une matrice n,n de 0.
vector<vector<int>> init_nul(int n){ 
    vector<vector<int>> m;
    for(int i=0; i<n; i++){
        vector<int> vide = {};
        m.push_back(vide);
        for(int j=0; j<n; j++){
            m[i].push_back(0);
        }
    }
    return m;
}

vector<vector<int>> mat_sum(vector<vector<int>> g1, vector<vector<int>> g2){
    int n = g1.size();
    vector<vector<int>> sum = init_nul(n);
    for (int i =0; i<n; i++){
        for (int j =0; j<n; j++){
            sum[i][j] = g1[i][j] + g2[i][j];
        }
    }
    return sum;
}

// Initialise une matrice I_n.
vector<vector<int>> init_id(int n){
    vector<vector<int>> m;
    for(int i=0; i<n; i++){
        vector<int> vide = {};
        m.push_back(vide);
        for(int j=0; j<n; j++){
            if(i==j){
                m[i].push_back(1);
            }
            else{
                m[i].push_back(0);
            }
        }
    }
    return m;
}

void conc(vector<int>& l1, vector<int> l2){
    if (l2.size()!=0){
        for (int i=0; i<l2.size(); i++){
            l1.push_back(l2[i]);
        }
    }
}

// Renvoie la somme des coefficient d'un vecteur 
template<typename T>
    int sum_vect(vector<T> l){
        int s=0;
        for(int i=0; i < l.size(); i++){
            s+=l[i];
        }
        return s;
    }

// Renvoie le edge<T> qui vas de la source au minimum de vect qui n'est pas dans exclusion.
template<typename T>
    edge<T> min_vect( vector<T> vect, vector<int> exclusion, int source){
        edge<T> min;
        min.length = sum_vect(vect);
        min.pair.sink = 0;
        min.pair.source = source;
        for ( int i=0; i < vect.size(); i++){
            T v_i = vect[i];
            if (min.length > v_i && v_i!=0 && exclusion[i]==0){
                min.length = v_i;
                min.pair.sink = i;
            }
        }
        return min;
    }

// Renvoie le edge<T> qui a la plus petite valeurs dans une liste d'edge<T> et qui a l'indice le plus petit pour assurer l'unicité.
template<typename T>
    edge<T> min_vect_edge(vector<edge<T>> vect) {

        edge<T> min = vect[0];

        for (int i=1; i < vect.size(); i++) {

            auto a = min.pair;
            auto b = vect[i].pair;

            // Normalisation des extrémités
            int a1 = std::min(a.source, a.sink);
            int a2 = std::max(a.source, a.sink);

            int b1 = std::min(b.source, b.sink);
            int b2 = std::max(b.source, b.sink);

            if (vect[i].length < min.length ||
                (vect[i].length == min.length &&
                (b1 < a1 || (b1 == a1 && b2 < a2)))) {

                min = vect[i];
            }
        }

        return min;
    }

    
// Vérifie si une élement fait partie d'un vecteur.
template<typename T>
    bool contient(vector<T> l, T e){
        for(int i=0; i < l.size(); i++){
            if(l[i]==e){
                return true;
            }
        }
        return false;
    }

vector<int> skip(vector<int> list){
    int n = list.size();
    vector<int> no_duplicate = {};
    for (int i = 0; i < n; i++){
        if (not(contient(no_duplicate, list[i]))){
            no_duplicate.push_back(list[i]);
        }
    }
    return no_duplicate;
}


vector<int> list_substraction(vector<int> l1, vector<int> l2){
    if (l2.size() > l1.size()){
        cout << "Erreur: list_soustraction avec " << &l1 << " et " << &l2 << '\n';
    }
    vector<int> difference = {};
    for (int i = 0; i < l1.size(); i++){
        int* p_i = &l1[i];
        if (not(contient(l2 ,*p_i))){
            difference.push_back(*p_i);
        }
    }
    return difference;
}

template<typename T>
    Graphe<T>::Graphe(vector<vector<T>> m){
            mat = m;
        }
template<typename T>
    int Graphe<T>::len(){
            return mat.size();
        }

template<typename T>
    Graphe<int> Graphe<T>::MST(){ //Boruvka. Possible amélioration en temps quasi-linéaire avec Chazelle.
                int n = len();
                vector<vector<int>> min_tree_mat=init_nul(n);
                vector<vector<int>> construction = init_id(n);
                vector<vector<int>> construction_update = init_id(n); // Il est important de ne pas mettre à jour construction en temps réel mais seulement une fois que tous les clusters ont été visité.
                while (sum_vect(construction[0]) < n){ // Vérifie si le sommet 0 est connecté à tous les autres ou pas.
                    vector<int> check= {};
                    for ( int i = 0; i<n; i++){
                            if (not(contient(check,i))){
                            vector<edge<T>> min_list = {};
                            for (int j=0; j<n; j++){
                                if (construction[i][j]==1){
                                    min_list.push_back(min_vect(mat[j], construction[j],j));
                                    check.push_back(j);
                                }
                            }
                            edge<T> min = min_vect_edge(min_list);
                            int ptr_min = min.pair.sink;
                            int iheaps_origine = min.pair.source;
                            for (int j = 0; j<n; j++){
                                if ( construction_update[i][j]==1){
                                    for(int k=0; k<n; k++){
                                        if(construction_update[k][ptr_min]==1){
                                            construction_update[j][k]=1;
                                            construction_update[k][j]=1;
                                        }
                                    }
                                }
                            }
                            min_tree_mat[iheaps_origine][ptr_min] = 1;
                            min_tree_mat[ptr_min][iheaps_origine] = 1;
                        }
                    }
                    construction = construction_update;
                }
                Graphe<int> min_tree(min_tree_mat);
                return min_tree;
            }

template<typename T>
    vector<vector<T>> Graphe<T>::get_mat(){
        return mat;
    }

template<typename T>
    int Graphe<T>::degree(int vertex){
        int deg = 0;
        for (int j = 0; j < len(); j++){
            if (get_mat()[vertex][j]!=0){
                deg +=1;
            }
        }
        return deg;
    }

template<typename T>
    int Graphe<T>::nearest_neighbour(vector<int> list, int source){
        int neighbour = list[0];
        int dist = get_mat()[source][list[0]];
        for (int i = 1; i < list.size(); i++){
            double* p_adj = &get_mat()[source][list[i]];
            if (*p_adj < dist){
                dist = *p_adj;
                neighbour = list[i];
            }
        }
        return neighbour;
    }

template<typename T>
vector<vector<int>> Graphe<T>::min_matching(vector<int> list) {

    int n = len();

    vector<vector<int>> current = init_nul(n);
    vector<vector<int>> best = init_nul(n);

    // Un nombre impair de sommets ne peut pas être apparié entièrement
    if (list.size() % 2 != 0) {
        return best;
    }

    bool found = false;
    T best_cost = 0;

    // Fonction récursive qui teste tous les appariements possibles
    function<void(vector<int>, T)> search =
        [&](vector<int> remaining, T cost) {

        // Tous les sommets sont appariés
        if (remaining.empty()) {

            if (!found || cost < best_cost) {
                best_cost = cost;
                best = current;
                found = true;
            }

            return;
        }

        // On prend le premier sommet
        int a = remaining[0];

        // On essaie de l'apparier avec chacun des autres
        for (int i = 1; i < remaining.size(); i++) {

            int b = remaining[i];

            // Zéro signifie qu'il n'y a pas d'arête
            if (mat[a][b] == 0) {
                continue;
            }

            // On crée l'appariement
            current[a][b] = 1;
            current[b][a] = 1;

            // On construit la liste sans a et b
            vector<int> next;

            for (int j = 1; j < remaining.size(); j++) {
                if (j != i) {
                    next.push_back(remaining[j]);
                }
            }

            // On explore cette possibilité
            search(next, cost + mat[a][b]);

            // On annule l'appariement pour essayer une autre possibilité
            current[a][b] = 0;
            current[b][a] = 0;
        }
    };

    search(list, 0);

    // Si aucun appariement complet n'a été trouvé
    if (!found) {
        return init_nul(n);
    }

    return best;
}

template<typename T>
    vector<vector<int>> Graphe<T>::links(){
        int n = len();
        vector<vector<int>> l = init_nul(n);
        for ( int i = 0; i<n; i++){
            for ( int j = 0; j<n; j++){
                if (get_mat()[i][j]>0){
                    l[i][j]+=1;
                }
            }
        }
        return l;
    }

bool is_zero(vector<int> list){
    int n =list.size();
    for (int i=0; i<n; i++){
        if ( list[i]!=0){
            return false;
        }
    }
    return true;
}

vector<int> dfs(vector<vector<int>>& mat, int start){
    vector<int> path = {};
    int at = start;
    while (not(is_zero(mat[at]))){
        for (int i=0; i<mat.size(); i++){
            if (mat[at][i]>0){
                path.push_back(i);
                mat[at][i]--;
                mat[i][at]--;
                at = i;
                break;
            }
        }
    }
    return path;
}

vector<int> ET(vector<vector<int>> links){ // Tour eulérien pour un gaphe ou tous les sommets sont de degrés pairs.
    int n = links.size();
    vector<int> tour = {};
    vector<int> search = dfs(links, 0);
    while (search.size()>0){
        tour.push_back(search.back());
        search.pop_back();
        int buffer_size = search.size(); // La fct size() revoit un entier non signé.
        if ( buffer_size >= 1){
            conc(search, dfs(links,search[buffer_size-1]));
        }
    }
    tour.push_back(0); // Comme tous les degree sont pair, on choisit arbitrairement 0 comme le début. (Voir la 3ème ligne de la fonction)
    return tour;
}

template<typename T>
    vector<int> Graphe<T>::TSP(){ // Crhistofides
        int n = len();
        Graphe<int> min_tree = MST();
        vector<int> odd_degree = {}; 
        for (int i = 0; i < n; i++ ){
            if (MST().degree(i)%2 == 1){
                odd_degree.push_back(i);
            }
        }
        vector<vector<int>> new_edges = min_matching(odd_degree);
        vector<vector<int>> links_mat = mat_sum(MST().links(), new_edges);
        vector<int> eulerian = ET(links_mat);
        vector<int> min_tour = skip(eulerian);
        return min_tour;
    }


vector<vector<int>> vect_to_mat(const vector<int>& vect, int n) {
    vector<vector<int>> mat = init_nul(n);

    // Aucun parcours à convertir
    if (vect.empty()) {
        return mat;
    }

    // Vérification des indices
    for (int i = 0; i < vect.size(); ++i) {
        if (vect[i] < 0 || vect[i] >= n) {
            return init_nul(n);
        }
    }

    // Création des arêtes du cycle
    for (int i = 0; i < vect.size() - 1; ++i) {
        int a = vect[i];
        int b = vect[i + 1];

        mat[a][b] = 1;
        mat[b][a] = 1;
    }

    // Fermeture du cycle
    int dernier = vect.back();

    mat[dernier][vect[0]] = 1;
    mat[vect[0]][dernier] = 1;

    return mat;
}


// int main(){
//     vector<vector<int>> G1 = {
//     {0, 1, 4, 3},
//     {1, 0, 2, 5},
//     {4, 2, 0, 6},
//     {3, 5, 6, 0}
//     };
//     Graphe<int> graphe(G1);
//     Graphe<int> arbre = graphe.MST();
//     cout << "taille d'arbre = " << arbre.len() << '\n';
//     return 0;
// }