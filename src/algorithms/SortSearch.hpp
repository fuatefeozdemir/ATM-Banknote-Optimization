#pragma once
#include <functional>
#include <utility>
#include <vector>
namespace atm {
using std::size_t;
template <class T, class Less>
void partitionSort(std::vector<T> &a, size_t l, size_t r, Less &less, size_t *swaps) {
    auto exchange = [&](size_t x, size_t y) {
        if (x == y)
            return;
        if (swaps)
            ++*swaps;
        std::swap(a[x], a[y]);
    };
    while (r - l > 1) {
        size_t m = l + (r - l) / 2, h = r - 1;
        if (less(a[m], a[l]))
            exchange(m, l);
        if (less(a[h], a[l]))
            exchange(h, l);
        if (less(a[h], a[m]))
            exchange(h, m);
        const T pivot = a[m];
        size_t i = l, j = l, k = r;
        while (j < k) {
            if (less(a[j], pivot)) {
                exchange(i, j);
                ++i;
                ++j;
            } else if (less(pivot, a[j]))
                exchange(j, --k);
            else
                ++j;
        }
        if (i - l < r - k) {
            partitionSort(a, l, i, less, swaps);
            l = k;
        } else {
            partitionSort(a, k, r, less, swaps);
            r = i;
        }
    }
}
template <class T, class Less = std::less<>>
void quickSort(std::vector<T> &a, Less less = {}, size_t *swaps = nullptr) {
    partitionSort(a, 0, a.size(), less, swaps);
}
template <class T, class K, class Key = std::identity>
size_t lowerBound(const std::vector<T> &a, K x, Key key = {}) {
    size_t l = 0, r = a.size();
    while (l < r) {
        auto m = l + (r - l) / 2;
        if (key(a[m]) < x)
            l = m + 1;
        else
            r = m;
    }
    return l;
}
template <class T, class K, class Key = std::identity>
size_t upperBound(const std::vector<T> &a, K x, Key key = {}) {
    size_t l = 0, r = a.size();
    while (l < r) {
        auto m = l + (r - l) / 2;
        if (key(a[m]) <= x)
            l = m + 1;
        else
            r = m;
    }
    return l;
}
template <class T, class K, class Key = std::identity>
size_t binarySearch(const std::vector<T> &a, K x, Key key = {}) {
    auto i = lowerBound(a, x, key);
    return i < a.size() && key(a[i]) == x ? i : a.size();
}
int gcd(int a, int b);
} // namespace atm
