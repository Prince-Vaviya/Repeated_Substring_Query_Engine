# Case Study No. 33: Repeated Substring Query Engine

A simple, indexed C++ query engine for document platforms that answers substring lookup, repeated-region, and shared-prefix queries using a **Suffix Array**, **Rank Array**, **Kasai's LCP Array**, and **Binary Search**.

---

## 1. How to Compile and Run (For Presentation)

Open Terminal and run:

```bash
cd /Users/princevaviya/Documents/dsa_III
g++ -std=c++17 -O2 -Wall -Wextra main.cpp -o engine
./engine
```

### What Happens When You Run `./engine`
1. **Automatic Demo (`"banana"`)**: Builds the index, prints the `SA / LCP / Rank` table, and runs sample queries (pattern lookup, longest repeated substring, shared prefix).
2. **Built-in Verification Tests**: Automatically checks normal, boundary (`""`, `"a"`, `"aaaa"`, `"abcd"`), and large-input (`20,000` chars) cases with build and query timings.
3. **Interactive Menu**: Lets you type any custom document live in front of professors and run queries.

### Live Presentation Script (Suggested Flow)
When the interactive menu opens, you can demonstrate a fresh word like `mississippi`:
- Enter `1` → type `mississippi` *(rebuilds Suffix, Rank, and LCP arrays)*
- Enter `5` → prints the sorted suffix table with `SA`, `LCP`, and `Rank`
- Enter `2` → type `issi` → outputs indices `1 4`
- Enter `3` → outputs longest repeated substring `"issi"` (length `4`)
- Enter `4` → type `1 4` → outputs shared prefix length `4` (`"issi"`)
- Enter `0` → exits cleanly

---

## 2. End-to-End System Flow

The engine separates **one-time preprocessing** from **fast repeated queries**:

```mermaid
flowchart LR
    A["Input Document<br/>e.g. 'banana'"] --> B["Stage 1: buildSuffixArray()<br/>Prefix Doubling O(n log^2 n)"]
    B --> C["Stage 2: buildRankArray()<br/>Inverse Lookup O(n)"]
    B --> D["Stage 3: buildLcpArray()<br/>Kasai's Algorithm O(n)"]
    C --> D
    B --> E["Stage 4A: searchPattern()<br/>Binary Search O(m log n)"]
    D --> F["Stage 4B: longestRepeatedSubstring()<br/>Max LCP Scan O(n)"]
    C --> G["Stage 4C: sharedPrefixLength()<br/>Min LCP Range O(|r1 - r2|)"]
    D --> G
```

---

## 3. Phase-by-Phase Walkthrough (Example: `"banana"`)

Input string: `text = "banana"` (`n = 6`)

| Index `i` | `0` | `1` | `2` | `3` | `4` | `5` |
|---|---|---|---|---|---|---|
| **Character** | `b` | `a` | `n` | `a` | `n` | `a` |
| **Suffix starting at `i`** | `"banana"` | `"anana"` | `"nana"` | `"ana"` | `"na"` | `"a"` |

---

### Phase 1: Build Suffix Array (`buildSuffixArray`)

Instead of sorting full suffixes from scratch in $O(n^2 \log n)$, **prefix doubling** sorts suffixes by their first `1`, `2`, `4`, ... characters using integer rank pairs `(rank[i], rank[i + k])`.

```mermaid
flowchart TD
    S0["Start: rank = ASCII values<br/>b(98), a(97), n(110), a(97), n(110), a(97)"]
    --> S1["k = 1 (compare first 2 chars)<br/>Ranks: a->0, an->1, ba->2, na->3"]
    --> S2["k = 2 (compare first 4 chars)<br/>All 6 suffixes get unique ranks 0..5"]
    --> S3["Done: SA = [5, 3, 1, 0, 4, 2]"]
```

Resulting sorted suffixes (`SA`):

| `Idx` | `SA[Idx]` | Suffix |
|---|---|---|
| `0` | `5` | `"a"` |
| `1` | `3` | `"ana"` |
| `2` | `1` | `"anana"` |
| `3` | `0` | `"banana"` |
| `4` | `4` | `"na"` |
| `5` | `2` | `"nana"` |

---

### Phase 2: Build Rank Array (`buildRankArray`)

`rank[i]` is the inverse of `SA`: it answers **"Where is suffix `i` located in the sorted Suffix Array?"** in $O(1)$ time using `rank[sa[i]] = i`.

```mermaid
flowchart LR
    SA["SA[2] = 1<br/>(Sorted slot 2 holds suffix 1)"] <-->|"Inverse mapping"| RK["rank[1] = 2<br/>(Suffix 1 sits at sorted slot 2)"]
```

For `"banana"`:
- `SA   = [5, 3, 1, 0, 4, 2]`
- `Rank = [3, 2, 5, 1, 4, 0]` (for example, suffix `0` `"banana"` is at sorted index `3`, and suffix `5` `"a"` is at sorted index `0`).

---

### Phase 3: Kasai's LCP Array (`buildLcpArray`)

`LCP[r]` stores the length of the **Longest Common Prefix** between adjacent sorted suffixes `SA[r]` and `SA[r - 1]` (with `LCP[0] = 0`).

**Why Kasai is $O(n)$:** When moving from text index `i` to `i + 1`, the matched prefix length `k` drops by at most `1` (`if (k > 0) k--`), so we never re-compare characters from zero.

```mermaid
flowchart TD
    K0["i=0 ('banana' vs 'anana'): k=0 -> LCP[3]=0"]
    --> K1["i=1 ('anana' vs 'ana'): match 'ana' (k=3) -> LCP[2]=3, k becomes 2"]
    --> K2["i=2 ('nana' vs 'na'): start at k=2 -> LCP[5]=2, k becomes 1"]
    --> K3["i=3 ('ana' vs 'a'): start at k=1 -> LCP[1]=1, k becomes 0"]
    --> K4["i=4 ('na' vs 'banana'): k=0 -> LCP[4]=0"]
    --> K5["i=5 ('a' is at r=0): LCP[0]=0"]
```

Combined Index Table printed by `printTable()`:

| `Idx` | `SA` | `LCP` | `Rank` | Suffix |
|---|---|---|---|---|
| `0` | `5` | `0` | `3` | `"a"` |
| `1` | `3` | `1` | `2` | `"ana"` *(shares `"a"` with `"a"`)* |
| `2` | `1` | `3` | `5` | `"anana"` *(shares `"ana"` with `"ana"`)* |
| `3` | `0` | `0` | `1` | `"banana"` |
| `4` | `4` | `0` | `4` | `"na"` |
| `5` | `2` | `2` | `0` | `"nana"` *(shares `"na"` with `"na"`)* |

---

### Phase 4: Query Execution

#### 4A. Pattern Lookup (`searchPattern("banana", sa, "ana")`)
Since `SA` is sorted lexicographically, all occurrences of `"ana"` are grouped in one contiguous range. Two binary searches find the lower bound (`start`) and upper bound (`left`):

```mermaid
flowchart LR
    B1["Binary Search 1 (lower bound)<br/>First suffix >= 'ana' -> Idx 1 (SA=3)"]
    --> B2["Binary Search 2 (upper bound)<br/>First suffix > 'ana' -> Idx 3 (SA=0)"]
    --> B3["Collect SA[1..2] = [3, 1]<br/>Sort -> [1, 3]"]
```

#### 4B. Longest Repeated Substring (`longestRepeatedSubstring`)
Scan `LCP` for the maximum value:
- Max `LCP` is `3` at `Idx = 2` (`SA[2] = 1`).
- Result: `text.substr(1, 3)` → **`"ana"`**.

#### 4C. Shared Prefix Between Two Positions (`sharedPrefixLength(..., 1, 3)`)
Look up both positions in `Rank`, then take the minimum `LCP` between them:
- `rank[1] = 2`, `rank[3] = 1` → range `[1, 2]`.
- `min(LCP[2]) = 3` → **`"ana"`** (length `3`).

---

## 4. Complexity Analysis & Limitations

| Operation | Time Complexity | Space Complexity | Notes |
|---|---|---|---|
| Suffix Array (`buildSuffixArray`) | $O(n \log^2 n)$ | $O(n)$ | Uses `std::sort` in $\log n$ doubling rounds |
| Rank Array (`buildRankArray`) | $O(n)$ | $O(n)$ | Single linear pass |
| Kasai LCP (`buildLcpArray`) | $O(n)$ | $O(n)$ | Total character comparisons $\le 2n$ |
| Pattern Search (`searchPattern`) | $O(m \log n + k \log k)$ | $O(k)$ | $m$ = pattern length, $k$ = matches |
| Longest Repeated Substring | $O(n)$ | $O(1)$ | Single scan over `lcp` |
| Shared Prefix (`sharedPrefixLength`) | $O(\lvert \text{rank}[p_1] - \text{rank}[p_2] \rvert)$ | $O(1)$ | Range minimum scan over `lcp` |

### Limitations (Good Points for Viva)
- **Static Index**: If the document is edited, `SA`, `Rank`, and `LCP` are rebuilt from scratch.
- **No Sparse Table RMQ**: `sharedPrefixLength` scans between the two ranks in $O(\lvert r_1 - r_2 \rvert)$ to keep the code simple; adding a Sparse Table would reduce it to $O(1)$ per query at the cost of $O(n \log n)$ extra memory.
- **Prefix Doubling with `std::sort`**: Takes $O(n \log^2 n)$ instead of $O(n \log n)$ (radix sort) or $O(n)$ (SA-IS), which is fast enough for tens of thousands of characters while remaining concise.

