#include <algorithm>
#include <cassert>
#include <chrono>
#include <iostream>
#include <string>
#include <vector>

using namespace std;
using namespace std::chrono;

// Build Suffix Array using prefix doubling: O(n log^2 n)
vector<int> buildSuffixArray(const string& text) {
    int n = text.size();
    vector<int> sa(n), rank(n), tempRank(n);

    for (int i = 0; i < n; i++) {
        sa[i] = i;
        rank[i] = (unsigned char)text[i];
    }

    for (int k = 1; k < n; k *= 2) {
        auto cmp = [&](int a, int b) {
            if (rank[a] != rank[b]) return rank[a] < rank[b];
            int ra = (a + k < n) ? rank[a + k] : -1;
            int rb = (b + k < n) ? rank[b + k] : -1;
            return ra < rb;
        };

        sort(sa.begin(), sa.end(), cmp);

        tempRank[sa[0]] = 0;
        for (int i = 1; i < n; i++) {
            tempRank[sa[i]] = tempRank[sa[i - 1]] + (cmp(sa[i - 1], sa[i]) ? 1 : 0);
        }
        rank = tempRank;

        if (rank[sa[n - 1]] == n - 1) break; // All suffixes have unique ranks
    }
    return sa;
}

// Rank array: rank[i] gives the sorted position of suffix starting at i: O(n)
vector<int> buildRankArray(const vector<int>& sa) {
    int n = sa.size();
    vector<int> rank(n);
    for (int i = 0; i < n; i++) {
        rank[sa[i]] = i;
    }
    return rank;
}

// Kasai's Algorithm for LCP array: O(n)
vector<int> buildLcpArray(const string& text, const vector<int>& sa, const vector<int>& rank) {
    int n = text.size();
    vector<int> lcp(n, 0);
    int k = 0;

    for (int i = 0; i < n; i++) {
        int r = rank[i];
        if (r == 0) {
            k = 0;
            continue;
        }
        int prev = sa[r - 1];
        while (i + k < n && prev + k < n && text[i + k] == text[prev + k]) {
            k++;
        }
        lcp[r] = k;
        if (k > 0) k--;
    }
    return lcp;
}

// Binary search on Suffix Array for all occurrences of pattern: O(m log n)
vector<int> searchPattern(const string& text, const vector<int>& sa, const string& pattern) {
    vector<int> positions;
    int n = text.size(), m = pattern.size();
    if (m == 0 || m > n) return positions;

    // First suffix >= pattern
    int left = 0, right = n;
    while (left < right) {
        int mid = (left + right) / 2;
        if (text.compare(sa[mid], m, pattern) < 0) left = mid + 1;
        else right = mid;
    }
    int start = left;

    // First suffix > pattern
    right = n;
    while (left < right) {
        int mid = (left + right) / 2;
        if (text.compare(sa[mid], m, pattern) <= 0) left = mid + 1;
        else right = mid;
    }

    for (int i = start; i < left; i++) {
        positions.push_back(sa[i]);
    }
    sort(positions.begin(), positions.end());
    return positions;
}

// Longest repeated substring from maximum LCP value: O(n)
string longestRepeatedSubstring(const string& text, const vector<int>& sa, const vector<int>& lcp) {
    int maxLen = 0, bestPos = 0;
    for (int i = 1; i < (int)lcp.size(); i++) {
        if (lcp[i] > maxLen) {
            maxLen = lcp[i];
            bestPos = sa[i];
        }
    }
    return text.substr(bestPos, maxLen);
}

// Shared prefix length between suffixes at pos1 and pos2 using Rank and LCP arrays
int sharedPrefixLength(const string& text, const vector<int>& rank, const vector<int>& lcp, int pos1, int pos2) {
    int n = text.size();
    if (pos1 < 0 || pos1 >= n || pos2 < 0 || pos2 >= n) return 0;
    if (pos1 == pos2) return n - pos1;

    int r1 = rank[pos1], r2 = rank[pos2];
    if (r1 > r2) swap(r1, r2);

    int minLcp = lcp[r1 + 1];
    for (int i = r1 + 2; i <= r2; i++) {
        minLcp = min(minLcp, lcp[i]);
    }
    return minLcp;
}

void printTable(const string& text, const vector<int>& sa, const vector<int>& rank, const vector<int>& lcp) {
    int limit = min((int)text.size(), 25);
    cout << "\nIdx\tSA\tLCP\tRank\tSuffix\n";
    cout << "-----------------------------------------\n";
    for (int i = 0; i < limit; i++) {
        cout << i << "\t" << sa[i] << "\t" << lcp[i] << "\t" << rank[i]
             << "\t" << text.substr(sa[i], 25) << "\n";
    }
}

void runQuickTests() {
    // 1. Normal case
    string s1 = "banana";
    auto sa1 = buildSuffixArray(s1);
    auto r1 = buildRankArray(sa1);
    auto lcp1 = buildLcpArray(s1, sa1, r1);
    assert(sa1 == (vector<int>{5, 3, 1, 0, 4, 2}));
    assert(lcp1 == (vector<int>{0, 1, 3, 0, 0, 2}));
    assert(searchPattern(s1, sa1, "ana") == (vector<int>{1, 3}));
    assert(longestRepeatedSubstring(s1, sa1, lcp1) == "ana");
    assert(sharedPrefixLength(s1, r1, lcp1, 1, 3) == 3);

    // 2. Boundary cases: empty, single char, all same, no repeats
    assert(buildSuffixArray("").empty());
    assert(buildSuffixArray("a") == (vector<int>{0}));
    assert(longestRepeatedSubstring("aaaa", buildSuffixArray("aaaa"),
           buildLcpArray("aaaa", buildSuffixArray("aaaa"), buildRankArray(buildSuffixArray("aaaa")))) == "aaa");
    assert(longestRepeatedSubstring("abcd", buildSuffixArray("abcd"),
           buildLcpArray("abcd", buildSuffixArray("abcd"), buildRankArray(buildSuffixArray("abcd")))) == "");

    // 3. Large input test (20,000 chars)
    string large(20000, 'x');
    large.replace(12345, 6, "target");
    auto t0 = steady_clock::now();
    auto saLarge = buildSuffixArray(large);
    auto rLarge = buildRankArray(saLarge);
    auto lcpLarge = buildLcpArray(large, saLarge, rLarge);
    auto t1 = steady_clock::now();

    auto q0 = steady_clock::now();
    auto found = searchPattern(large, saLarge, "target");
    auto q1 = steady_clock::now();

    assert(found == (vector<int>{12345}));

    cout << "All tests passed!\n";
    cout << "Large input (20,000 chars) -> Build: "
         << duration_cast<microseconds>(t1 - t0).count() << " us, Query: "
         << duration_cast<microseconds>(q1 - q0).count() << " us\n";
}

int main() {
    // Sample Demo
    string text = "banana";
    auto t0 = steady_clock::now();
    vector<int> sa = buildSuffixArray(text);
    vector<int> rank = buildRankArray(sa);
    vector<int> lcp = buildLcpArray(text, sa, rank);
    auto t1 = steady_clock::now();

    cout << "=== Repeated Substring Query Engine ===\n";
    cout << "Sample text: \"" << text << "\" (built in "
         << duration_cast<microseconds>(t1 - t0).count() << " us)\n";
    printTable(text, sa, rank, lcp);

    auto matches = searchPattern(text, sa, "ana");
    cout << "\nPattern \"ana\" found at: ";
    for (int pos : matches) cout << pos << " ";
    cout << "\nLongest repeated substring: \"" << longestRepeatedSubstring(text, sa, lcp) << "\"\n";
    cout << "Shared prefix of pos 1 and 3: " << sharedPrefixLength(text, rank, lcp, 1, 3) << "\n\n";

    runQuickTests();

    // Simple Interactive Menu
    int choice;
    while (true) {
        cout << "\n--- Menu (current text length: " << text.size() << ") ---\n"
             << "1. Enter new text\n"
             << "2. Search pattern\n"
             << "3. Longest repeated substring\n"
             << "4. Shared prefix of two positions\n"
             << "5. Print SA / Rank / LCP table\n"
             << "0. Exit\n"
             << "Choice: ";
        if (!(cin >> choice) || choice == 0) break;
        cin.ignore();

        if (choice == 1) {
            cout << "Enter text: ";
            getline(cin, text);
            auto start = steady_clock::now();
            sa = buildSuffixArray(text);
            rank = buildRankArray(sa);
            lcp = buildLcpArray(text, sa, rank);
            auto stop = steady_clock::now();
            cout << "Indexed in " << duration_cast<microseconds>(stop - start).count() << " us.\n";
        } else if (choice == 2) {
            string pattern;
            cout << "Enter pattern: ";
            getline(cin, pattern);
            auto start = steady_clock::now();
            auto pos = searchPattern(text, sa, pattern);
            auto stop = steady_clock::now();
            if (pos.empty()) {
                cout << "Not found";
            } else {
                cout << "Found at indices: ";
                for (int p : pos) cout << p << " ";
            }
            cout << " (" << duration_cast<microseconds>(stop - start).count() << " us)\n";
        } else if (choice == 3) {
            string lrs = longestRepeatedSubstring(text, sa, lcp);
            if (lrs.empty()) cout << "No repeated substring.\n";
            else cout << "Longest repeated substring: \"" << lrs << "\" (length " << lrs.size() << ")\n";
        } else if (choice == 4) {
            int p1, p2;
            cout << "Enter two positions (0 to " << (int)text.size() - 1 << "): ";
            cin >> p1 >> p2;
            int len = sharedPrefixLength(text, rank, lcp, p1, p2);
            cout << "Shared prefix length: " << len;
            if (len > 0) cout << " (\"" << text.substr(p1, len) << "\")";
            cout << "\n";
        } else if (choice == 5) {
            printTable(text, sa, rank, lcp);
        } else {
            cout << "Invalid choice.\n";
        }
    }

    return 0;
}
