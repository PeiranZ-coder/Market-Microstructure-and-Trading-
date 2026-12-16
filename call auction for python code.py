"""
集合竞价（call auction）定价算法 —— FE570 Lecture 2, p.11–16

D(p) = 挂单价 >= p 的买单总量（从高价往低价累加）
S(p) = 挂单价 <= p 的卖单总量（从低价往高价累加）
Q(p) = min(D(p), S(p))，不平衡 I(p) = |D(p) - S(p)|
规则：① Q 最大  ② 同分时 I 最小  ③ 仍同分时最接近上次竞价价格

复杂度：排序 O(n log n)，扫描 O(n)。价格用整数 tick（美分）避免浮点误差。
运行：python call_auction.py
"""
from collections import defaultdict
from itertools import accumulate


def call_auction(buys, sells, prev_tick=None):
    """buys/sells: [(id, tick, qty), ...]。返回 (p*, 成交量, 不平衡, 价格发现表)。"""
    bq, sq = defaultdict(int), defaultdict(int)
    for _, p, q in buys:
        bq[p] += q
    for _, p, q in sells:
        sq[p] += q
    prices = sorted(set(bq) | set(sq))                     # 从低到高

    S = list(accumulate(sq[p] for p in prices))            # 前缀和
    D = list(accumulate(bq[p] for p in reversed(prices)))[::-1]  # 后缀和

    rows = [(p, d, s, min(d, s), abs(d - s)) for p, d, s in zip(prices, D, S)]
    key = lambda r: (-r[3], r[4], abs(r[0] - prev_tick) if prev_tick is not None else 0)
    best = min(rows, key=key)
    return best[0], best[3], best[4], rows[::-1]


def allocate(buys, sells, p_star, volume):
    """价格优先、时间优先分配成交。sorted 是稳定排序，同价位保持到达顺序。"""
    fills = []
    for side, eligible, order in ((buys, lambda p: p >= p_star, True),
                                  (sells, lambda p: p <= p_star, False)):
        left = volume
        for oid, p, q in sorted(side, key=lambda o: -o[1] if order else o[1]):
            f = min(q, left) if eligible(p) else 0
            left -= f
            if f:
                fills.append((oid, f, q))
    return fills


if __name__ == "__main__":
    # FE570 p.13 的竞价前挂单（价格单位：美分）
    buys = [("B1", 990, 100), ("B2", 985, 200), ("B3", 980, 600), ("B4", 975, 500), ("B5", 970, 600)]
    sells = [("S1", 995, 700), ("S2", 990, 300), ("S3", 985, 400), ("S4", 985, 200),
             ("S5", 985, 100), ("S6", 980, 300), ("S7", 975, 500)]

    p, vol, imb, rows = call_auction(buys, sells)
    print(f"{'价格':>6} {'累计需求':>8} {'累计供给':>8} {'成交量':>8} {'不平衡':>8}")
    for t, d, s, q, i in rows:
        print(f"{t / 100:>6.2f} {d:>8} {s:>8} {q:>8} {i:>8}")
    print(f"\n竞价价格 p* = {p / 100:.2f}，成交 {vol}，不平衡 {imb}\n")
    print("成交分配（同价位按到达顺序）：")
    for oid, f, q in allocate(buys, sells, p, vol):
        print(f"  {oid:<3} {f:>5} / {q:>5}")
