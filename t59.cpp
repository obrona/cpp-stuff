#include <bits/stdc++.h>
using namespace std;

// only works when there are exactly num_procs threads.

struct Barrier {
    int num_procs;
    atomic<bool> front_gate{false}; // false means it is open
    atomic<bool> back_gate{true};   // true means it is closed
    atomic<int> cnt;

    Barrier(int n): num_procs(n), cnt(n) {}


    void arrive_and_wait() {
        front_gate.wait(true);

        if (cnt.fetch_sub(1) == 1) {
            front_gate.store(true);
            front_gate.notify_all();

            back_gate.store(false);
            back_gate.notify_all();
        } else {
            back_gate.wait(true);
        }

        int c = cnt.fetch_add(1);
        if (c == num_procs - 1) {
            back_gate.store(true);

            front_gate.store(false);
            front_gate.notify_all();
        }

    }
};

void test() {
    vector<int> store(6, 0);
    Barrier bar(6);
    
    {
        vector<jthread> ths;
        for (int i = 0; i < 6; i++) {
            ths.emplace_back([&store, &bar, i] () {
                for (int r = 0; r < 100000; r++) {
                    store[(r + i) % 6]++;
                    bar.arrive_and_wait();
                }
            });
        }
    }

    for (int x : store) print("{} ", x);
}

int main() {
    test();
}