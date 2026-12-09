#include <bits/stdc++.h>
using namespace std;

int main() {
    unordered_map<int, int> store{{1, 1}};
    for (auto& [k, v] : store) {
        v = 10;
    }

    cout << store[1] << endl;
}