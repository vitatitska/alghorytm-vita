#include <iostream>
#include <iomanip>
#include <string>
#include <vector>
#include <map>
#include <set>
#include <sstream>
#include <cmath>
#include <cstdint>
using namespace std;


class MiddleSquare {
    uint64_t r;
public:
    explicit MiddleSquare(uint64_t seed) : r(seed) {}
    uint64_t nextRaw() {
        uint64_t sq = r * r;          
        r = (sq / 10000ULL) % 100000000ULL; 
        return r;
    }
    double next() { return nextRaw() / 100000000.0; }
    int nextInt(int n) {
        int v = (int)(next() * n);
        return v >= n ? n - 1 : v;
    }
};


struct Record {
    int id;
    string key;
    vector<string> words;
    string text() const {
        string s;
        for (size_t i = 0; i < words.size(); i++) {
            if (i) s += ' ';
            s += words[i];
        }
        return s;
    }
};


class HashTable {
public:
    static const int M = 64;
private:
    struct Cell {
        bool used = false;
        string key;
        int recId = -1;
    };
    Cell cells[M];

    static uint32_t fnv1a(const string& s) {
        uint32_t h = 2166136261u;           
        for (unsigned char c : s) {
            h ^= c;
            h *= 16777619u;                
        }
        return h;
    }
public:
    bool insert(const string& key, int recId) {
        int start = fnv1a(key) % M;
        for (int i = 0; i < M; i++) {
            int idx = (start + i) % M;
            if (!cells[idx].used) {
                cells[idx].used = true;
                cells[idx].key = key;
                cells[idx].recId = recId;
                return true;
            }
            if (cells[idx].key == key) return false; 
        }
        return false; 
    }
    // повертає номер запису або -1
    int find(const string& key) const {
        int start = fnv1a(key) % M;
        for (int i = 0; i < M; i++) {
            int idx = (start + i) % M;
            if (!cells[idx].used) return -1;
            if (cells[idx].key == key) return cells[idx].recId;
        }
        return -1;
    }
    void print() const {
        cout << "=== HASH TABLE (m = " << M << ") ===\n";
        for (int i = 0; i < M; i++) {
            cout << setw(2) << i << ": ";
            if (cells[i].used) cout << cells[i].key << "  (запис " << cells[i].recId << ")";
            else cout << "-";
            cout << "\n";
        }
    }
};


class InvertedIndex {
    map<string, vector<int>> idx;
public:
    void add(const string& word, int recId) {
        vector<int>& p = idx[word];
        if (p.empty() || p.back() != recId) p.push_back(recId); 
    }
    const vector<int>* get(const string& word) const {
        auto it = idx.find(word);
        return it == idx.end() ? nullptr : &it->second;
    }
    void print() const {
        cout << "=== INVERTED INDEX ===\n";
        for (const auto& kv : idx) {
            cout << kv.first << ": ";
            for (size_t i = 0; i < kv.second.size(); i++) {
                if (i) cout << ", ";
                cout << kv.second[i];
            }
            cout << "\n";
        }
    }
};

vector<int> unionLists(const vector<int>& a, const vector<int>& b) {
    vector<int> r;
    size_t i = 0, j = 0;
    while (i < a.size() || j < b.size()) {
        if (j == b.size() || (i < a.size() && a[i] < b[j])) r.push_back(a[i++]);
        else if (i == a.size() || b[j] < a[i]) r.push_back(b[j++]);
        else { r.push_back(a[i]); i++; j++; }
    }
    return r;
}

vector<int> intersectLists(const vector<int>& a, const vector<int>& b) {
    vector<int> r;
    size_t i = 0, j = 0;
    while (i < a.size() && j < b.size()) {
        if (a[i] < b[j]) i++;
        else if (b[j] < a[i]) j++;
        else { r.push_back(a[i]); i++; j++; }
    }
    return r;
}


string randomWord(MiddleSquare& g) {
    int len = 3 + g.nextInt(6);                
    string w;
    for (int i = 0; i < len; i++) w += (char)('a' + g.nextInt(26));
    return w;
}

void printRecords(const vector<Record>& recs, const vector<int>& ids) {
    if (ids.empty()) { cout << "  (нічого не знайдено)\n"; return; }
    for (int id : ids)
        cout << "  запис " << recs[id - 1].id << ": " << recs[id - 1].text() << "\n";
}


void testGenerator(uint64_t seed) {
    const int N = 1000, K = 10;
    MiddleSquare g(seed);
    vector<double> x(N);
    for (int i = 0; i < N; i++) x[i] = g.next();

    double mean = 0;
    for (double v : x) mean += v;
    mean /= N;

    double var = 0;
    for (double v : x) var += (v - mean) * (v - mean);
    var /= N;

    int cnt[K] = {0};
    for (double v : x) {
        int b = (int)(v * K);
        if (b >= K) b = K - 1;
        cnt[b]++;
    }
    double expected = (double)N / K, chi2 = 0;
    for (int i = 0; i < K; i++) chi2 += (cnt[i] - expected) * (cnt[i] - expected) / expected;

    const double theoryMean = 0.5, theoryVar = 1.0 / 12.0;
    const double chiCrit = 16.919; 

    set<uint64_t> distinct;
    {
        MiddleSquare g2(seed);
        for (int i = 0; i < N; i++) distinct.insert(g2.nextRaw());
    }

    cout << "\n=== ПЕРЕВІРКА ГЕНЕРАТОРА (N = " << N << ") ===\n";
    cout << fixed << setprecision(5);
    cout << "Середнє:   " << mean << "  (теоретичне 0.50000, відхилення "
         << fabs(mean - theoryMean) << ")\n";
    cout << "Дисперсія: " << var << "  (теоретична " << theoryVar << ", відхилення "
         << fabs(var - theoryVar) << ")\n";
    cout << "Кількість різних значень серед 1000: " << distinct.size() << "\n";
    cout << "Частоти по 10 інтервалах (очікувано " << (int)expected << "):\n";
    for (int i = 0; i < K; i++)
        cout << "  [" << i / 10.0 << "; " << (i + 1) / 10.0 << "): " << cnt[i] << "\n";
    cout << setprecision(3);
    cout << "chi^2 = " << chi2 << ", критичне значення (df = 9, alpha = 0.05) = " << chiCrit << "\n";
    cout << (chi2 < chiCrit ? "Гіпотезу про рівномірність НЕ відхилено.\n"
                            : "Гіпотезу про рівномірність відхилено.\n");
}

int main() {
    const uint64_t SEED = 30102999ULL;
    const int RECORDS = 50;

    MiddleSquare gen(SEED);

    vector<string> dict;
    {
        set<string> seen;
        int guard = 0;
        while ((int)dict.size() < 15 && guard++ < 100000) {
            string w = randomWord(gen);
            if (seen.insert(w).second) dict.push_back(w);
        }
    }
    if (dict.size() < 15) {
        cout << "Генератор вироджується: не вдалося отримати 15 різних слів.\n";
        return 1;
    }

    cout << "Набір з 15 слів: ";
    for (size_t i = 0; i < dict.size(); i++) cout << dict[i] << (i + 1 < dict.size() ? ", " : "\n");

    vector<Record> recs;
    set<string> usedKeys;
    int guard = 0;
    while ((int)recs.size() < RECORDS && guard++ < 1000000) {
        string key = randomWord(gen);
        if (usedKeys.count(key)) continue;          
        Record r;
        r.id = (int)recs.size() + 1;
        r.key = key;
        int cntWords = 3 + gen.nextInt(4);          
        for (int i = 0; i < cntWords; i++) r.words.push_back(dict[gen.nextInt(15)]);
        usedKeys.insert(key);
        recs.push_back(r);
    }
    if ((int)recs.size() < RECORDS) {
        cout << "Генератор вироджується: згенеровано лише " << recs.size() << " записів.\n";
        return 1;
    }

    cout << "\n=== ЗАПИСИ ===\n";
    for (const Record& r : recs)
        cout << setw(2) << r.id << " | ключ: " << setw(8) << left << r.key << right
             << " | текст: " << r.text() << "\n";

    HashTable ht;
    InvertedIndex ii;
    for (const Record& r : recs) {
        ht.insert(r.key, r.id);
        for (const string& w : r.words) ii.add(w, r.id);
    }
    cout << "\n";
    ht.print();
    cout << "\n";
    ii.print();

    cout << "\n=== ЗАВДАННЯ А ===\nВведіть ключ K: ";
    string K;
    cin >> K;
    int id = ht.find(K);
    if (id < 0) cout << "Запису з ключем \"" << K << "\" немає.\n";
    else cout << "Номер: " << id << "\nТекст: " << recs[id - 1].text() << "\n";

    cout << "\nВведіть слова w1 та w2: ";
    string w1, w2;
    cin >> w1 >> w2;
    static const vector<int> EMPTY;
    const vector<int>* p1 = ii.get(w1);
    const vector<int>* p2 = ii.get(w2);
    const vector<int>& a = p1 ? *p1 : EMPTY;
    const vector<int>& b = p2 ? *p2 : EMPTY;

    cout << "\n=== ЗАВДАННЯ Б (є w1 АБО w2) ===\n";
    printRecords(recs, unionLists(a, b));

    cout << "\n=== ЗАВДАННЯ В (є і w1, і w2) ===\n";
    printRecords(recs, intersectLists(a, b));

    testGenerator(SEED);

    return 0;
}
