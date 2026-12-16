// Call Auction Pricing Algorithm — FE570 Lecture 2, p.11–16
//
// D(p) = total buy volume with limit price >= p (cumulative from high to low)
// S(p) = total sell volume with limit price <= p (cumulative from low to high)
// Q(p) = min(D(p), S(p)), imbalance I(p) = |D(p) - S(p)|
// Rules: (1) Maximize Q  (2) On tie, minimize I  (3) If still tied, closest to previous auction price
//
// Complexity: sorting O(n log n), scanning O(n).
// Compile: g++ -O2 -std=c++17 call_auction.cpp -o call_auction && ./call_auction
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <optional>
#include <string>
#include <vector>

struct Order {
    std::string id;
    long long tick;   // Store price as integer ticks to avoid floating-point comparison errors (1 tick = 0.01)
    long long qty;
};

struct Level {
    long long tick, demand, supply, volume, imbalance;
};

struct Result {
    long long tick, volume, imbalance;
    std::vector<Level> book;  // Price discovery table, prices from high to low
};

Result call_auction(const std::vector<Order>& buys,
    const std::vector<Order>& sells,
    std::optional<long long> prev_tick = std::nullopt) {
    // 1. Aggregate buy and sell quantities at each price level
    std::map<long long, long long> bq, sq;
    for (auto& o : buys) bq[o.tick] += o.qty;
    for (auto& o : sells) sq[o.tick] += o.qty;

    std::vector<long long> prices;
    for (auto& [p, _] : bq) prices.push_back(p);
    for (auto& [p, _] : sq) prices.push_back(p);
    std::sort(prices.begin(), prices.end());
    prices.erase(std::unique(prices.begin(), prices.end()), prices.end());
    const size_t n = prices.size();

    // 2. S(p): prefix sum from low to high; D(p): suffix sum from high to low
    std::vector<long long> S(n), D(n);
    long long acc = 0;
    for (size_t i = 0; i < n; ++i) {
        auto it = sq.find(prices[i]);
        acc += (it == sq.end() ? 0 : it->second);
        S[i] = acc;
    }
    acc = 0;
    for (size_t i = n; i-- > 0;) {
        auto it = bq.find(prices[i]);
        acc += (it == bq.end() ? 0 : it->second);
        D[i] = acc;
    }

    // 3. Select price by the three rules
    Result r{ 0, -1, 0,{} };
    long long best_dist = 0;
    for (size_t i = 0; i < n; ++i) {
        long long q = std::min(D[i], S[i]);
        long long imb = std::llabs(D[i] - S[i]);
        long long dist = prev_tick ? std::llabs(prices[i] - *prev_tick) : 0;
        bool better = q > r.volume ||
            (q == r.volume && imb < r.imbalance) ||
            (q == r.volume && imb == r.imbalance && dist < best_dist);
        if (better) { r.tick = prices[i]; r.volume = q; r.imbalance = imb; best_dist = dist; }
        r.book.push_back({ prices[i], D[i], S[i], q, imb });
    }
    std::reverse(r.book.begin(), r.book.end());
    return r;
}

// 4. Allocate fills by price priority, then time priority (higher buy bids first, lower sell asks first)
void allocate(std::vector<Order> buys, std::vector<Order> sells, const Result& r) {
    std::stable_sort(buys.begin(), buys.end(), [](auto& a, auto& b) { return a.tick > b.tick; });
    std::stable_sort(sells.begin(), sells.end(), [](auto& a, auto& b) { return a.tick < b.tick; });
    auto fill = [&](std::vector<Order>& side, bool is_buy) {
        long long left = r.volume;
        for (auto& o : side) {
            bool eligible = is_buy ? o.tick >= r.tick : o.tick <= r.tick;
            long long f = eligible ? std::min(o.qty, left) : 0;
            left -= f;
            if (f > 0) std::printf("  %-3s %s %5lld / %5lld\n", o.id.c_str(), is_buy ? "BUY" : "SELL", f, o.qty);
        }
        };
    std::printf("Fill allocation (time priority within the same price level):\n");
    fill(buys, true);
    fill(sells, false);
}

int main() {
    // Pre-auction order book from FE570 p.13 (price unit: cents)
    std::vector<Order> buys = { { "B1", 990, 100 },{ "B2", 985, 200 },{ "B3", 980, 600 },
                               { "B4", 975, 500 },{ "B5", 970, 600 } };
    std::vector<Order> sells = { { "S1", 995, 700 },{ "S2", 990, 300 },{ "S3", 985, 400 },
                                { "S4", 985, 200 },{ "S5", 985, 100 },{ "S6", 980, 300 },
                                { "S7", 975, 500 } };

    Result r = call_auction(buys, sells);
    std::printf("%6s %8s %8s %8s %8s\n", "Price", "CumDemand", "CumSupply", "Volume", "Imbalance");
    for (auto& l : r.book)
        std::printf("%6.2f %8lld %8lld %8lld %8lld\n", l.tick / 100.0, l.demand, l.supply, l.volume, l.imbalance);
    std::printf("\nAuction price p* = %.2f, volume %lld, imbalance %lld\n\n", r.tick / 100.0, r.volume, r.imbalance);
    allocate(buys, sells, r);
    return 0;
}
