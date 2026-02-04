
#include <iostream>
#include <vector>
#include <fstream>
#include <unordered_set>
#include <unordered_map>
#include <algorithm>
#include <set>
#include <string>
#include <queue>
#include <functional>
#include <stdexcept>
using namespace std;

#define ll long long
//Структура даних, яка описує 1 пазл
struct P {
    int st; //start
    int end;
    int value;
    unsigned ll index;
};
struct Point {
    int way;
    int node;
};

//фактично це пазл, але без value і використовується для підграфів
struct Step {
    int st;       // з якої вершини
    int end;       // в яку
    int edgeId;  // id ребра
};
struct SCC {
    vector<int> localToGlobal; //з підграфу до графу
    unordered_map<int, int> subvout, subvin; //ноди підграфу в індекс в масиві longest
    vector<vector<Step>> longestVoutIndependent, longestVinIndependent;
    vector<Step> longestIndependent;
    vector<vector<vector<Step>>> longest;
    unordered_map<int, int> vout, vin; //глобальні ноди -> індекс в масиві
};

//Саме ця функція повністю згенерена чатом GPT(інші я сам страдав)
//знаходить кожен можливий шлях і приймає колбек і викликає для кожного кейсу послідовності ребер
//це далеко не оптимальне рішення і є O(2^n), але цикли в нас невеликі.
//оптимізовувати дуже складно, але можливо
void enumerate(
        const vector<vector<pair<int, int>>>& graph,
        function<void(const vector<Step>&)> onPath // змінив на std::function для ясності
) {
    int n = (int)graph.size();

    struct Frame {
        int node;
        int nextIndex;
        int enteredEdge;
    };

    vector<Frame> st;
    vector<Step> path;
    unordered_set<int> usedEdges;

    // Резервуємо пам'ять, щоб уникнути зайвих алокацій
    st.reserve(n);
    path.reserve(n);

    for (int start = 0; start < n; ++start) {
        // Очищення для нового старту
        st.clear();
        path.clear();
        usedEdges.clear();

        st.push_back({start, 0, -1});

        while (!st.empty()) {
            Frame &cur = st.back();

            // FIX: Викликаємо лише при першому відвідуванні цього стану
            if (cur.nextIndex == 0) {
                if (!path.empty()) {
                    onPath(path);
                }
            }

            // Якщо перебрали всі ребра -> Backtrack
            if (cur.nextIndex >= (int)graph[cur.node].size()) {
                if (cur.enteredEdge != -1) {
                    usedEdges.erase(cur.enteredEdge);
                    path.pop_back();
                }
                st.pop_back();
                continue;
            }

            // Беремо наступне ребро
            auto [to, edgeId] = graph[cur.node][cur.nextIndex];
            cur.nextIndex++; // Зсуваємо індекс для наступної ітерації (або повернення сюди)

            // Якщо ребро вже використане в поточному шляху — скіп
            if (usedEdges.count(edgeId)) continue;

            // Йдемо в глибину
            usedEdges.insert(edgeId);
            path.push_back({cur.node, to, edgeId});
            st.push_back({to, 0, edgeId});
        }
    }
}


void readFile(vector<P>& arr) {
    //читання файлу
    std::ifstream file("in.txt");
    if (!file.is_open()) {
        std::cerr << "Не вдалося відкрити файл in.txt\n";
        throw std::runtime_error("Cannot open file");
    }

    std::string line;
    while (std::getline(file, line)) {
        arr.push_back({
                              stoi(line.substr(0, 2)),
                              stoi(line.substr(line.size() - 2, 2)),
                              stoi(line.substr(2, 2)),
                              arr.size()
                      });
    }
    file.close();
}

template <typename T>
void pv(const vector<T>& a) {
    for (const auto& element : a) {
        cout << element << " ";
    }
    cout << endl;
}
pair<vector<vector<pair<int, int>>>, unordered_map<int, int>> subgraphFunc(vector<int>& nodes, set<int>& one, vector<vector<int>>& graph, vector<vector<int>>& graphIndex) {
    unordered_map<int, int> subtransit;
    for(int j = 0; j < nodes.size(); j++){
        subtransit.insert({nodes[j], j});
    }
    vector<vector<pair<int, int>>> subgraph(nodes.size());
    //elem - масив нод в нашому циклі (погана назва, але як є)
    //graph[elem[i]] - гілка
    for(int i = 0; i < nodes.size(); i++) {
//                subgraph[i].push_back({subtransit[elem[i]], arr[]});
        for(int j = 0; j < graph[nodes[i]].size(); j++) {
            if(one.find(graph[nodes[i]][j]) != one.end()) {
                //додаємо нову гілку де first це отримуємо куди йдемо в глобальному графі і переводимо в локальні завдяки subtransit
                //second це індекс на відповідне ребро
                subgraph[i].push_back({subtransit[graph[nodes[i]][j]], graphIndex[nodes[i]][j]});
            }

        }
    }
    return {subgraph, subtransit};
}
int main() {
    //edges
    vector<P> arr;
    readFile(arr);
    set<int> nodes;
    for(auto& elem : arr) {
        nodes.insert(elem.st);
        nodes.insert(elem.end);
    }
    vector<int> vnodes(nodes.begin(), nodes.end());
    unordered_map<int, int> transit; //
    for(int i = 0; i < vnodes.size(); i++) {
        transit.insert({vnodes[i], i});
    }
    vector<vector<int>> graph(vnodes.size()), grapht(vnodes.size()); //граф і транспонований граф
    vector<vector<int>> graphIndex(vnodes.size()), graphIndext(vnodes.size()); //індекси ребер
//    pv(vnodes);
    for(auto& elem : arr) {
        graph[transit[elem.st]].push_back(transit[elem.end]);
        grapht[transit[elem.end]].push_back(transit[elem.st]);
        graphIndex[transit[elem.st]].push_back((int)elem.index);
        graphIndext[transit[elem.end]].push_back((int)elem.index);
    }

    for(int i = 0; i < graph.size(); i++){
//        cout<<i<<": ";
//        pv(graph[i]);
        for(int j = 0; j < graph[i].size(); j++) {
            cout<<i<<" "<<graph[i][j]<<endl;
        }
    }
    cout<<"\n\n\n";
    //топологічне сортування
    vector<int> st;
    {
        vector<Point> mem;
//    unordered_set<int> visited;
        unordered_set<int> visitedLocal;
        for (int i = 0; i < graph.size(); i++) {
//        st.clear();
            mem.clear();
//        visitedLocal.clear();
            if (visitedLocal.find(i) != visitedLocal.end()) {
                continue;
            }
            mem.push_back({0, i});
            visitedLocal.insert(i);

            while (true) {
                bool slu = true;
                int node = mem.back().node;
                if (graph[node].size() > mem.back().way) {
                    if (visitedLocal.find(graph[node][mem.back().way]) == visitedLocal.end()) {
                        visitedLocal.insert(graph[node][mem.back().way]);
                        mem.push_back({0, graph[node][mem.back().way]});

                        slu = false;
                    }
                } else {
                    st.push_back(mem.back().node);
                    mem.pop_back();
                    if (mem.empty()) break;
                    mem.back().way++;
                }
                if (slu) {
                    mem.back().way++;
                }

            }
//        pv(st);
            pv(st);

        }
    }
    vector<vector<int>> ccl; //підграфи сильної зв'язності (цикли)
    {
        vector<Point> mem;
//    unordered_set<int> visited;
        unordered_set<int> visitedLocal;
        vector<int> localCCL;
        for (int i = st.size()-1; i >= 0; i--) {

//        st.clear();
            localCCL.clear();
            mem.clear();
//        visitedLocal.clear();
            if (visitedLocal.find(st[i]) != visitedLocal.end()) {
                continue;
            }
            mem.push_back({0, st[i]});
            visitedLocal.insert(st[i]);

            while (true) {
                bool slu = true;
                int node = mem.back().node;
                if (grapht[node].size() > mem.back().way) {
                    if (visitedLocal.find(grapht[node][mem.back().way]) == visitedLocal.end()) {
                        visitedLocal.insert(grapht[node][mem.back().way]);
                        mem.push_back({0, grapht[node][mem.back().way]});

                        slu = false;
                    }
                } else {
                    localCCL.push_back(mem.back().node);
                    mem.pop_back();
                    if (mem.empty()) break;
                    mem.back().way++;
                }
                if (slu) {
                    mem.back().way++;
                }

            }
//        pv(st);

            ccl.push_back(localCCL);
        }
    }
//    int i = 0;
//    for(auto& elem : ccl) {
//        cout<<i<<": ";
//        pv(elem);
//        i++;
//    }


    vector<int> whichSCC(nodes.size(), -1);
    vector<SCC> sccs;
    //для кожного сильно зв'язного компонента знаходимо входи і виходи
    //після відповідно шукаємо найдовші шляхи в циклах
    int count = 0;
    for(auto& elem : ccl) {


        if(elem.size() > 1) {

            set<int> one(elem.begin(), elem.end());
            set<int> vin, vout;
            for (auto &v: elem) {
                for(auto& item : graph[v]) {
                    if(one.find(item) == one.end()) {
                        vout.insert(v);
                        break;
                    }
                }
                for(auto& item : grapht[v]) {
                    if(one.find(item) == one.end()) {
                        vin.insert(v);
                        break;
                    }
                }
            }
            //vin це вихідні точки, однак bfs проходить в оберненому порядку до тополог. тому це всхід


            //subtransit перекладач з глобальних нод на локальні (все зроблено щоб збільшити performance щоб не використовувати граф з map)
            auto [subgraph, subtransit] = subgraphFunc(elem, one, graph, graphIndex);
            //вивід: щоб пересвідчитись що підграф правильно створився

            cout<<"\nSubgraph"<<endl;

            for(int i = 0; i < subgraph.size(); i++) {
                cout<<i<<": "<<elem[i]<<": ";
                for(int j = 0; j < subgraph[i].size(); j++) {
                    cout<<elem[subgraph[i][j].first]<<" "<<subgraph[i][j].second<<": ";
                }
                cout<<endl;
            }


            //Жосткий dfs

            unordered_map<int, int> subvout, subvin; //вершини входу і виходу з вузла(цикла) і значення це індекс в масиві з найдовших шляхів саме з цієї вершини
            {
                int i = 0;
                for (auto &item: vout) {
                    subvout.insert({subtransit[item], i});
                    i++;
                }
            }
            {
                int i = 0;
                for (auto &item: vin) {
                    subvin.insert({subtransit[item], i});
                    i++;
                }
            }
            //найдовші шляхи в порожні множини
            vector<vector<Step>> longestVoutIndependent(subvout.size()), longestVinIndependent(subvin.size());
            vector<Step> longestIndependent; //найдовший граф з незалежною кінцівкою
            //попарні шляхи subvout декартово subvin
            vector<vector<vector<Step>>> longest(subvin.size());
            for(int i = 0; i < subvin.size(); i++) {
                longest[i].resize(subvout.size());
            }
            enumerate(subgraph,[&](const vector<Step>& path) {
                cout<<"Path"<<endl;
                for(auto& i : path) {
                    cout<<i.st<<" "<<i.end<<" "<<i.edgeId<<" : ";
                }
                cout<<endl;
                if(subvin.find(path[0].st) != subvin.end()) {
                    if(subvout.find(path.back().end) != subvout.end()) {
                        //в декартик (від ноди до ноди)
                        vector<Step>& temp = longest[subvin[path[0].st]][subvout[path.back().end]];
                        if(temp.size() < path.size()) {
                            temp = path;
                        }
                    } else {
                        //в longestVinIndependent від ноди до порожньої множини
                        vector<Step>& temp = longestVinIndependent[subvin[path[0].st]];
                        if(temp.size() < path.size()) {
                            temp = path;
                        }
                    }
                }
                if(subvout.find(path.back().end) != subvout.end()) {
                    vector<Step>& temp = longestVoutIndependent[subvout[path.back().end]];
                    if(temp.size() < path.size()) {
                        temp = path;
                    }
                }
                    if(longestIndependent.size() < path.size()) {
                        longestIndependent = path;
                    }

            }
            );
            for(auto& i: elem) {
                whichSCC[i] = count;
            }
            unordered_map<int, int> voutg, ving; //глобальні ноди -> індекс в масиві
            for(auto& subnodeAndIndex : subvout) {
                voutg.insert({elem[subnodeAndIndex.first], subnodeAndIndex.second});
            }
            for(auto& subnodeAndIndex : subvin) {
                ving.insert({elem[subnodeAndIndex.first], subnodeAndIndex.second});
            }
            sccs.push_back({elem, subvout, subvin, longestVoutIndependent, longestVinIndependent, longestIndependent, longest, voutg, ving});
            count++;
        } else continue;


    }

    cout<<endl;
    pv(whichSCC);


    //Пошук нод або компонент сильної зв'язності з яких почати

    //якщо true тоді це SCC, якщо false звичайна вершина
    vector<pair<int, bool>> starts;
    for(int i = 0; i < ccl.size(); i++) {
        if(whichSCC[ccl[i][0]] == -1) {
            if(graph[ccl[i][0]].empty()) {
                starts.push_back({ccl[i][0], false});
            }

        } else {
            if(sccs[whichSCC[i]].subvout.empty()) {
                starts.push_back({whichSCC[i], true});
            }
        }
    }
    //whichSCC[індекс ноди] видає -1 якщо не в SCC інаше індекс до SCC
    //sccs[whichSCC[індекс ноди]] видає SCC до якої нода належить

    //робимо bfs із-за того що цикли можуть генерувати кращі виходи ніж кінцеві гілки longestVinIndependent
    //працюємо з транспонованим графом
    vector<int> nodeHistory(vnodes.size(), 0); //максимальна довжина шляху до даної точки
    //щоб перестрахуватись, це хоч і bfs, але початкові ноди починають з різної дистанції
    vector<bool> nodeActive(vnodes.size(), false);
    //grapht, graphIndext ---- працюємо з цими графами
    queue<int> q;
    //з якої ноди починати писати відповідь
    int maxIndex = -1;
    for(int i = 0; i < starts.size(); i++) {

        //true SCC starts[i].first вже є whichSCC[i]
        if(starts[i].second) {
            for(auto& subnodeAndIndex  :  sccs[starts[i].first].subvin) {
                int globalNode = sccs[starts[i].first].localToGlobal[subnodeAndIndex.first];
                vector<Step>& path = sccs[starts[i].first].longestVinIndependent[subnodeAndIndex.second];
                q.push(globalNode);
                nodeHistory[globalNode] = (int)path.size();
                nodeActive[globalNode] = true;
            }
//            sccs[starts[i].first].longestVinIndependent

        } else {
            //false звичайна
            q.push(starts[i].first);
            nodeHistory[starts[i].first] = 0;
            nodeActive[starts[i].first] = true;
        }
    }
    //по дефолту початковим значенням для scc початкв буде до ∅
    for(auto& scc : sccs) {
        for(auto& subnodeAndIndex  :  scc.subvin) {
            int globalNode = scc.localToGlobal[subnodeAndIndex.first];
            vector<Step>& path = scc.longestVinIndependent[subnodeAndIndex.second];
            nodeHistory[globalNode] = (int)path.size();
        }
    }
    while(!q.empty()) {
        int point = q.front();
        q.pop();

        for(auto& next :grapht[point]) {

            if(whichSCC[next] == -1){
            if(nodeHistory[next] < nodeHistory[point]+1) {
                nodeHistory[next] = nodeHistory[point]+1;
                if(nodeHistory[maxIndex] < nodeHistory[next]) {
                    maxIndex = next;
                }
            }
            bool ableToAdd = true;
            for(auto& backFromNext :graph[next]) {
                if(!nodeActive[backFromNext]) {
                    ableToAdd = false;
                    break;
                }
            }
            if(ableToAdd) {
//                if(!nodeActive[next]) {
                    q.push(next);
                    nodeActive[next] = true;
//                }
            }
            } else {
                {
                    if(whichSCC[next] == whichSCC[point]) continue;
                    //все теж саме що і зверху, але не додаємо в чергу, лише позначаємо що нода всебічно оброблена
                    if (nodeHistory[next] < nodeHistory[point] + 1) {
                        nodeHistory[next] = nodeHistory[point] + 1;
                        if (nodeHistory[maxIndex] < nodeHistory[next]) {
                            maxIndex = next;
                        }
                    }
                    bool ableToAdd = true;
                    for (auto &backFromNext: graph[next]) {
                        if (!nodeActive[backFromNext]) {
                            if(whichSCC[next] == whichSCC[backFromNext]) continue;
                            ableToAdd = false;
                            break;
                        }
                    }
                    if (ableToAdd) {
                        nodeActive[next] = true;
                    }
                }
                auto& scc = sccs[whichSCC[next]];
                //присвоєння найдовшого шляху від next, яка є vout, до vin-ів
                for(auto& it : scc.vin) {
//                    nodeHistory[it.first] scc.longest[it.second][scc.vout[next]].size();
                    if(nodeHistory[it.first] < scc.longest[it.second][scc.vout[next]].size()+nodeHistory[next]) {
                        nodeHistory[it.first] = scc.longest[it.second][scc.vout[next]].size()+nodeHistory[next];
                        if(nodeHistory[maxIndex] < nodeHistory[it.first]) {
                            maxIndex = it.first;
                        }
                    }
                }
                bool ableToAdd = true;
                for(auto& nodeAndIndex  :  scc.vout) {
//                    vector<Step>& path = scc.longestVinIndependent[subnodeAndIndex.second];
//                    nodeHistory[globalNode] = (int)path.size();
                    if(!nodeActive[nodeAndIndex.first]) {
                        ableToAdd = false;
                        break;
                    }
                }
                if(ableToAdd) {
                    for(auto& nodeAndIndex  :  scc.vin) {
                        q.push(nodeAndIndex.first);
                        nodeActive[nodeAndIndex.first] = true;
                    }
                }
            }
        }
    }

    pv(nodeHistory);
    cout<<endl;
    pv(nodeActive);

}

