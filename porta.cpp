#include <iostream>
#include <vector>
#include <fstream>
#include <set>
#include <unordered_map>
#include <algorithm>
#include <string>
#include <future>
#include <mutex>
#include <atomic>

using namespace std;

#define ll long long
//Структура даних, яка описує 1 пазл
struct P {
    int st; //start
    int end;
    int value;
    unsigned ll index;
};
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




int main() {
    vector<P> arr;
    readFile(arr);

        set<int> qnodes;
        for (auto &elem: arr) {
            qnodes.insert(elem.st);
            qnodes.insert(elem.end);
        }
        vector<int> vnodes(qnodes.begin(), qnodes.end());
        unordered_map<int, int> transit; //
        for (int i = 0; i < vnodes.size(); i++) {
            transit.insert({vnodes[i], i});
        }

        vector<vector<int>> graph(vnodes.size()), grapht(vnodes.size()); //граф і транспонований граф
        vector<vector<int>> graphIndex(vnodes.size()), graphIndext(vnodes.size()); //індекси ребер
//    pv(vnodes);
        for (auto &elem: arr) {
            graph[transit[elem.st]].push_back(transit[elem.end]);
            grapht[transit[elem.end]].push_back(transit[elem.st]);
            graphIndex[transit[elem.st]].push_back((int) elem.index);
            graphIndext[transit[elem.end]].push_back((int) elem.index);
        }

    vector<int> longest;
    mutex longestMutex;
    atomic<size_t> bestLength{0};
    auto func = [&](int i) {
        vector<int> path;
        set<int> indexes;
        vector<int> nodes;
        vector<int> vindexes;
        path.push_back(0);
        nodes.push_back(i);
        while(!path.empty()) {
            for(int k = path.back(); k < graph[nodes.back()].size(); k++){
                if(indexes.find(graphIndex[nodes.back()][k]) != indexes.end()) {
                    path.back()++;
                } else {
                    indexes.insert(graphIndex[nodes.back()][path.back()]);
                    vindexes.push_back(graphIndex[nodes.back()][path.back()]);
                    nodes.push_back(graph[nodes.back()][path.back()]);
                    path.back()++;
                    path.push_back(0);
//                    pv(nodes);
//                    pv(path);
                    // --- іноді оновлюємо longest ---
                    if (vindexes.size() > bestLength.load(std::memory_order_relaxed)) {
                        std::lock_guard<std::mutex> lock(longestMutex);

                        if (vindexes.size() > longest.size()) {
                            longest = vindexes; // або std::move(candidate)
                            bestLength.store(longest.size(), std::memory_order_relaxed);
                        }
                    }
                }
            }
            if(path.back() >= graph[nodes.back()].size()) {
                path.pop_back();
                nodes.pop_back();
                indexes.erase(vindexes.back());
                vindexes.pop_back();
            }

        }


    };
    std::vector<std::future<void>> futures;
    futures.reserve( graph.size());
    for(int i = 0; i < graph.size(); i++) {
        futures.emplace_back(
                std::async(std::launch::async, func, i)
        );
    }
    for (auto& f : futures) {
        f.get(); // чекаємо + ловимо exception
    }

    cout<<"Longest path length = "<<longest.size()<<endl;
    cout<<"Longest path: "<<endl;

    for (int v : longest) {
        cout<<arr[v].st<<" "<<arr[v].value<<" "<<arr[v].end<<endl;
    }
    cout<<"ans: ";
    for (int v : longest) {
        cout<<arr[v].st<<arr[v].value;
    }
    cout<<arr[longest.back()].end<<endl;
    return 0;
}