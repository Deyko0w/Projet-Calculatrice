#include <iostream>
#include <vector>

using namespace std;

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
    edge<T> vide;
    if(min.length == 0){
        return vide;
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

template<typename T>
class Graphe{

    private:
        vector<vector<T>> mat;

    public:
    Graphe(vector<vector<T>> m){
        mat = m;
    }

    int len(){
        return mat.size();
    }

    Graphe<int> MST(){ //Boruvka. Possible amélioration en temps quasi-linéaire avec Chazelle.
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
                            cout << iheaps_origine << " -> " << ptr_min << '\n';
                        }
                    }
                    construction = construction_update;
                }
                Graphe<int> min_tree(min_tree_mat);
                return min_tree;
            }

    vector<vector<T>> get_mat(){
        return mat;
    }

};

int main(){
    vector<vector<int>> G1 = {
    {0, 0, 0, 0},
    {0, 0, 0, 0},
    {0, 0, 0, 0},
    {0, 0, 0, 0}
    };
    Graphe<int> graphe(G1);
    Graphe<int> arbre = graphe.MST();
    return 0;
}