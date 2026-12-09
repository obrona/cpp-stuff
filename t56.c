#include <stdio.h>
#include <stdlib.h>

typedef struct {
    int len;
    int *arr;
} SegTree;

SegTree* init(int len) {
    SegTree *st = calloc(1, sizeof(SegTree));
    st->len = len;
    st->arr = calloc(4 * len, sizeof(int));
    return st;
}

void clear(SegTree *st) {
    free(st->arr);
    free(st);
}

void point_update(SegTree *st, int i, int v, int p, int s, int e) {
    if (s == e) {
        st->arr[p] = v;
        return;
    }

    int m = (s + e) >> 1;
    if (i <= m) point_update(st, i, v, (p << 1) + 1, s, m);
    else point_update(st, i, v, (p << 1) + 2, m + 1, e);
    st->arr[p] = st->arr[(p << 1) + 1] + st->arr[(p << 1) + 2];
}

int range_sum(SegTree *st, int l, int r, int p, int s, int e) {
    if (s == l && e == r) return st->arr[p];

    int m = (s + e) >> 1;
    if (r <= m) return range_sum(st, l, r, (p << 1) + 1, s, m);
    else if (l > m) return range_sum(st, l, r, (p << 1) + 2, m + 1, e);
    else return range_sum(st, l, m, (p << 1) + 1, s, m) + range_sum(st, m + 1, r, (p << 1) + 2, m + 1, e);
}

// ---------- test helpers ----------
static int failures = 0, checks = 0;

#define CHECK_EQ(got, want, ...) do {                                   \
    int g_ = (got), w_ = (want);                                        \
    checks++;                                                           \
    if (g_ != w_) {                                                     \
        failures++;                                                     \
        printf("FAIL %s:%d: got %d, want %d  ", __FILE__, __LINE__, g_, w_); \
        printf(__VA_ARGS__);                                            \
        printf("\n");                                                   \
    }                                                                   \
} while (0)

static void upd(SegTree *st, int i, int v) { point_update(st, i, v, 0, 0, st->len - 1); }
static int qry(SegTree *st, int l, int r) { return range_sum(st, l, r, 0, 0, st->len - 1); }

static int naive_sum(const int *a, int l, int r) {
    int s = 0;
    for (int i = l; i <= r; i++) s += a[i];
    return s;
}

// After setting every element, every [l, r] must match a brute-force sum.
static void check_all_ranges(SegTree *st, const int *a, const char *name) {
    for (int l = 0; l < st->len; l++)
        for (int r = l; r < st->len; r++)
            CHECK_EQ(qry(st, l, r), naive_sum(a, l, r), "[%s] sum(%d, %d)", name, l, r);
}

// ---------- tests ----------
static void test_single_element(void) {
    SegTree *st = init(1);
    upd(st, 0, 42);
    CHECK_EQ(qry(st, 0, 0), 42, "single element");
    upd(st, 0, -7);
    CHECK_EQ(qry(st, 0, 0), -7, "single element overwrite");
    clear(st);
}

static void test_basic_10(void) {
    int a[10] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10};
    SegTree *st = init(10);
    for (int i = 0; i < 10; i++) upd(st, i, a[i]);
    CHECK_EQ(qry(st, 0, 9), 55, "full range");
    CHECK_EQ(qry(st, 0, 0), 1, "first element");
    CHECK_EQ(qry(st, 9, 9), 10, "last element");
    CHECK_EQ(qry(st, 2, 5), 18, "middle range");
    CHECK_EQ(qry(st, 4, 5), 11, "range straddling midpoint");
    check_all_ranges(st, a, "basic_10");
    clear(st);
}

static void test_overwrite(void) {
    int a[8] = {0};
    SegTree *st = init(8);
    for (int i = 0; i < 8; i++) { a[i] = i; upd(st, i, i); }
    a[3] = 100; upd(st, 3, 100);    // overwrite, not add
    a[3] = 5;   upd(st, 3, 5);
    a[7] = -20; upd(st, 7, -20);
    check_all_ranges(st, a, "overwrite");
    clear(st);
}

static void test_negatives_and_zeros(void) {
    int a[7] = {-5, 0, 3, -3, 0, 10, -10};
    SegTree *st = init(7);
    for (int i = 0; i < 7; i++) upd(st, i, a[i]);
    CHECK_EQ(qry(st, 0, 6), -5, "full range with negatives");
    CHECK_EQ(qry(st, 2, 3), 0, "cancelling pair");
    check_all_ranges(st, a, "negatives");
    clear(st);
}

// Non-power-of-two and odd sizes stress the tree's array sizing.
static void test_various_sizes(void) {
    int sizes[] = {2, 3, 5, 6, 9, 16, 17, 31, 33, 100};
    for (size_t k = 0; k < sizeof sizes / sizeof *sizes; k++) {
        int n = sizes[k];
        int *a = malloc(n * sizeof(int));
        SegTree *st = init(n);
        for (int i = 0; i < n; i++) { a[i] = (i * 37) % 11 - 5; upd(st, i, a[i]); }
        char name[32];
        snprintf(name, sizeof name, "size_%d", n);
        check_all_ranges(st, a, name);
        clear(st);
        free(a);
    }
}

// Random interleaved updates and queries vs. a plain array.
static void test_random(void) {
    srand(12345);
    for (int trial = 0; trial < 50; trial++) {
        int n = 1 + rand() % 64;
        int *a = malloc(n * sizeof(int));
        SegTree *st = init(n);
        for (int i = 0; i < n; i++) { a[i] = rand() % 201 - 100; upd(st, i, a[i]); }
        for (int op = 0; op < 200; op++) {
            if (rand() % 2) {
                int i = rand() % n, v = rand() % 201 - 100;
                a[i] = v; upd(st, i, v);
            } else {
                int l = rand() % n, r = rand() % n;
                if (l > r) { int t = l; l = r; r = t; }
                CHECK_EQ(qry(st, l, r), naive_sum(a, l, r),
                         "[random trial %d n=%d op %d] sum(%d, %d)", trial, n, op, l, r);
            }
        }
        clear(st);
        free(a);
    }
}

int main() {
    test_single_element();
    test_basic_10();
    test_overwrite();
    test_negatives_and_zeros();
    test_various_sizes();
    test_random();

    printf("%d/%d checks passed\n", checks - failures, checks);
    return failures != 0;
}