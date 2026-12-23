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
        start:
            front_gate.wait(true);

        int c = cnt.load();
        while (1) {
            if (c == 0) {
                // there may be a gap between this thread and the last entered thread raising the front gate.
                // so need to wait while the gate is opened.
                front_gate.wait(false); 
                goto start;
            }
            else if (cnt.compare_exchange_strong(c, c - 1)) break;
        }

        if (c == 1) {
            front_gate.store(true);
            front_gate.notify_all();

            back_gate.store(false);
            back_gate.notify_all();
        } else {
            back_gate.wait(true);
        }

        c = cnt.fetch_add(1);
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