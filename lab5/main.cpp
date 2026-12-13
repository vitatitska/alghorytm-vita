#include <algorithm>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <random>
#include <set>
#include <utility>
#include <vector>
using namespace std;

const int N_RECORDS = 25;
const int BM = 4;   // B+ дерево
const int MM = 4;   // M-дерево

struct Record { int id, key, x, y; }; //об'єднуємо чотири змінні в одну структуру, щоб зручно зберігати інформацію про запис.

double dist(int x1, int y1, int x2, int y2) {
    return hypot(x1 - x2, y1 - y2);
}

// ======================= B+ ДЕРЕВО =======================

struct BNode {
    bool leaf;
    vector<pair<int,int>> keys;
    vector<Record*> recs;
    vector<BNode*> ch;
    BNode* next = nullptr;
    BNode(bool l) : leaf(l) {}
};

struct BPlusTree {
    BNode* root = new BNode(true);

    // Додавання елемента та розщеплення переповненого вузла
    bool ins(BNode* n, pair<int,int> k, Record* r,
             pair<int,int>& sep, BNode*& right) {
        if (n->leaf) {
            int i = upper_bound(n->keys.begin(), n->keys.end(), k) - n->keys.begin();
            n->keys.insert(n->keys.begin() + i, k);
            n->recs.insert(n->recs.begin() + i, r);

            if ((int)n->keys.size() > BM - 1) {
                int mid = n->keys.size() / 2;
                BNode* nr = new BNode(true);
                nr->keys.assign(n->keys.begin() + mid, n->keys.end());
                nr->recs.assign(n->recs.begin() + mid, n->recs.end());
                n->keys.resize(mid);
                n->recs.resize(mid);
                nr->next = n->next;
                n->next = nr;
                sep = nr->keys[0];
                right = nr;
                return true;
            }
            return false;
        }

        int i = upper_bound(n->keys.begin(), n->keys.end(), k) - n->keys.begin();
        pair<int,int> s;
        BNode* rt;

        if (ins(n->ch[i], k, r, s, rt)) {
            n->keys.insert(n->keys.begin() + i, s);
            n->ch.insert(n->ch.begin() + i + 1, rt);

            if ((int)n->keys.size() > BM - 1) {
                int mid = n->keys.size() / 2;
                BNode* nr = new BNode(false);
                sep = n->keys[mid];
                nr->keys.assign(n->keys.begin() + mid + 1, n->keys.end());
                nr->ch.assign(n->ch.begin() + mid + 1, n->ch.end());
                n->keys.resize(mid);
                n->ch.resize(mid + 1);
                right = nr;
                return true;
            }
        }
        return false;
    }

    void insert(Record* r) {
        pair<int,int> sep;
        BNode* right;
        if (ins(root, {r->key, r->id}, r, sep, right)) {
            BNode* nr = new BNode(false);
            nr->keys.push_back(sep);
            nr->ch = {root, right};
            root = nr;
        }
    }

    // Виведення B+ дерева за рівнями
    void print() {
        vector<BNode*> level = {root};
        for (int lvl = 0; !level.empty(); lvl++) {
            cout << "Рівень " << lvl << ":\n";
            vector<BNode*> nxt;

            for (BNode* n : level) {
                if (n->leaf) {
                    cout << "  [лист] ";
                    for (Record* r : n->recs)
                        cout << "\n    Номер запису: " << r->id
                             << " | Ключ: " << r->key
                             << " | Координати: (" << r->x << ", " << r->y << ")";
                    cout << "\n";
                } else {
                    cout << "  [вузол] ключі: ";
                    for (size_t i = 0; i < n->keys.size(); i++)
                        cout << (i ? ", " : "") << n->keys[i].first;
                    cout << "\n";
                    for (BNode* c : n->ch) nxt.push_back(c);
                }
            }
            level = nxt;
        }
    }

    // Завдання А: найменший ключ, який >= K
    vector<Record*> lowerBound(int K) {
        BNode* n = root;
        while (!n->leaf) {
            int i = upper_bound(n->keys.begin(), n->keys.end(),
                                make_pair(K, 0)) - n->keys.begin();
            n = n->ch[i];
        }

        vector<Record*> res;
        int best = -1;
        for (; n; n = n->next) {
            for (Record* r : n->recs) {
                if (best == -1) {
                    if (r->key >= K) {
                        best = r->key;
                        res.push_back(r);
                    }
                } else if (r->key == best) res.push_back(r);
                else return res;
            }
        }
        return res;
    }
};

// ======================= M-ДЕРЕВО =======================

struct MNode;

struct MEntry {
    int x, y;
    Record* rec = nullptr;
    double radius = 0;
    MNode* child = nullptr;
    double dpar = 0;
};

struct MNode {
    bool leaf;
    vector<MEntry> e;
    MNode* parent = nullptr;
    MNode(bool l) : leaf(l) {}
};

struct MTree {
    MNode* root = new MNode(true);

    MEntry* parentEntry(MNode* n) {
        if (!n->parent) return nullptr;
        for (auto& e : n->parent->e)
            if (e.child == n) return &e;
        return nullptr;
    }

    // Додавання точки в M-дерево
    void insert(Record* r) {
        MNode* n = root;
        while (!n->leaf) {
            MEntry* best = nullptr;
            double bd = 1e18;

            for (auto& e : n->e) {
                double d = dist(r->x, r->y, e.x, e.y);
                if (d <= e.radius && d < bd) {
                    bd = d;
                    best = &e;
                }
            }

            if (!best) {
                double bi = 1e18;
                for (auto& e : n->e) {
                    double inc = dist(r->x, r->y, e.x, e.y) - e.radius;
                    if (inc < bi) {
                        bi = inc;
                        best = &e;
                    }
                }
                best->radius = dist(r->x, r->y, best->x, best->y);
            }
            n = best->child;
        }

        MEntry ne;
        ne.x = r->x;
        ne.y = r->y;
        ne.rec = r;
        MEntry* pe = parentEntry(n);
        ne.dpar = pe ? dist(r->x, r->y, pe->x, pe->y) : 0;
        n->e.push_back(ne);

        if ((int)n->e.size() > MM) split(n);
    }

    // Розщеплення вузла на дві групи
    void split(MNode* n) {
        vector<MEntry> E = n->e;
        int a = 0, b = 1;
        double far = -1;

        // Знаходимо дві найдальші точки
        for (size_t i = 0; i < E.size(); i++)
            for (size_t j = i + 1; j < E.size(); j++) {
                double d = dist(E[i].x, E[i].y, E[j].x, E[j].y);
                if (d > far) {
                    far = d;
                    a = i;
                    b = j;
                }
            }

        int p1x = E[a].x, p1y = E[a].y;
        int p2x = E[b].x, p2y = E[b].y;

        // Розподіляємо елементи: у групах буде 2 або 3 записи
        vector<MEntry> g1 = {E[a]}, g2 = {E[b]};

        for (int i = 0; i < (int)E.size(); i++) {
            if (i == a || i == b) continue;

            double d1 = dist(E[i].x, E[i].y, p1x, p1y);
            double d2 = dist(E[i].x, E[i].y, p2x, p2y);

            if (g1.size() == 3) g2.push_back(E[i]);
            else if (g2.size() == 3) g1.push_back(E[i]);
            else if (d1 <= d2) g1.push_back(E[i]);
            else g2.push_back(E[i]);
        }

        // Перерахунок радіусів груп
        auto fix = [&](vector<MEntry>& g, int px, int py) {
            double r = 0;
            for (auto& e : g) {
                e.dpar = dist(e.x, e.y, px, py);
                r = max(r, e.dpar + (n->leaf ? 0.0 : e.radius));
            }
            return r;
        };

        double r1 = fix(g1, p1x, p1y);
        double r2 = fix(g2, p2x, p2y);

        MNode* nn = new MNode(n->leaf);
        n->e = g1;
        nn->e = g2;

        if (!n->leaf) {
            for (auto& e : n->e) e.child->parent = n;
            for (auto& e : nn->e) e.child->parent = nn;
        }

        MEntry m1;
        m1.x = p1x; m1.y = p1y; m1.radius = r1; m1.child = n;
        MEntry m2;
        m2.x = p2x; m2.y = p2y; m2.radius = r2; m2.child = nn;

        if (!n->parent) {
            MNode* nr = new MNode(false);
            n->parent = nn->parent = nr;
            nr->e = {m1, m2};
            root = nr;
            return;
        }

        MNode* par = n->parent;
        nn->parent = par;
        MEntry* gp = parentEntry(par);

        if (gp) {
            m1.dpar = dist(p1x, p1y, gp->x, gp->y);
            m2.dpar = dist(p2x, p2y, gp->x, gp->y);
        }

        for (auto& e : par->e)
            if (e.child == n) {
                e = m1;
                break;
            }

        par->e.push_back(m2);
        if ((int)par->e.size() > MM) split(par);
    }

    // Виведення M-дерева за рівнями
    void print() {
        vector<MNode*> level = {root};
        cout << fixed << setprecision(2);

        for (int lvl = 0; !level.empty(); lvl++) {
            cout << "Рівень " << lvl << ":\n";
            vector<MNode*> nxt;

            for (MNode* n : level) {
                if (n->leaf) {
                    cout << "  [лист] ";
                    for (auto& e : n->e)
                        cout << "\n    Номер запису: " << e.rec->id
                             << " | Ключ: " << e.rec->key
                             << " | Координати: (" << e.x << ", " << e.y << ")";
                } else {
                    cout << "  [вузол] ";
                    for (auto& e : n->e) {
                        cout << "(" << e.x << "," << e.y << ") r=" << e.radius << "  ";
                        nxt.push_back(e.child);
                    }
                }
                cout << "\n";
            }
            level = nxt;
        }
    }

    // Пошук точок у радіусі r від заданої точки
    void range(MNode* n, int qx, int qy, double r, double dqPar, bool hasPar,
               vector<pair<Record*, double>>& res) {
        for (auto& e : n->e) {
            if (hasPar && fabs(dqPar - e.dpar) > r + e.radius) continue;

            double d = dist(qx, qy, e.x, e.y);
            if (n->leaf) {
                if (d <= r) res.push_back({e.rec, d});
            } else if (d <= r + e.radius) {
                range(e.child, qx, qy, r, d, true, res);
            }
        }
    }

    vector<pair<Record*, double>> rangeSearch(int qx, int qy, double r) {
        vector<pair<Record*, double>> res;
        range(root, qx, qy, r, 0, false, res);
        return res;
    }
};

// ======================= ВВЕДЕННЯ ДАНИХ =======================

int readInt(const string& prompt, int lo, int hi) {
    int v;
    while (true) {
        cout << prompt;
        if (cin >> v && v >= lo && v <= hi) return v;
        cin.clear();
        cin.ignore(1000, '\n');
        cout << "  Введіть ціле число від " << lo << " до " << hi << ".\n";
    }
}

// ======================= MAIN =======================

int main() {
    vector<Record> recs(N_RECORDS);
    cout << "Записи: 1 - згенерувати, 2 - ввести з клавіатури: ";
    int mode;
    cin >> mode;

    // Введення записів вручну
    if (mode == 2) {
        set<pair<int,int>> used;
        for (int i = 0; i < N_RECORDS; i++) {
            int k, x, y;
            while (true) {
                cout << "Запис " << i + 1 << " (ключ x y): ";
                if (cin >> k >> x >> y && k >= 1 && k <= 100 &&
                    x >= 0 && x <= 100 && y >= 0 && y <= 100 &&
                    !used.count({x, y})) break;

                cin.clear();
                cin.ignore(1000, '\n');
                cout << "  Некоректно або точка повторюється.\n";
            }
            used.insert({x, y});
            recs[i] = {i + 1, k, x, y};
        }
    } else {
        // Автоматична генерація записів
        mt19937 gen(random_device{}());
        set<pair<int,int>> used;

        for (int i = 0; i < N_RECORDS; i++) {
            int x, y;
            do {
                x = gen() % 101;
                y = gen() % 101;
            } while (used.count({x, y}));

            used.insert({x, y});
            recs[i] = {i + 1, (int)(gen() % 100) + 1, x, y};
        }
    }

    cout << "\nЗаписи:\n";
    for (auto& r : recs)
        cout << "Номер запису: " << r.id
             << " | Ключ: " << r.key
             << " | Координати: (" << r.x << ", " << r.y << ")\n";

    // Побудова обох індексів
    BPlusTree bt;
    MTree mt;
    for (auto& r : recs) {
        bt.insert(&r);
        mt.insert(&r);
    }

    cout << "\n=== B+ tree (m = 4) ===\n";
    bt.print();

    cout << "\n=== M-tree (M = 4) ===\n";
    mt.print();

    // Завдання А
    cout << "\n--- Завдання А ---\n";
    int K = readInt("K (1..100): ", 1, 100);
    auto a = bt.lowerBound(K);

    if (a.empty()) cout << "Запису з ключем >= K немає.\n";
    for (Record* r : a)
        cout << "Номер запису: " << r->id
             << " | Ключ: " << r->key
             << " | Координати: (" << r->x << ", " << r->y << ")\n";

    // Завдання Б
    cout << "\n--- Завдання Б ---\n";
    int qx = readInt("q.x (0..100): ", 0, 100);
    int qy = readInt("q.y (0..100): ", 0, 100);

    auto b = mt.rangeSearch(qx, qy, 10);
    sort(b.begin(), b.end(), [](auto& p, auto& q) {
        return p.first->id < q.first->id;
    });

    if (b.empty()) cout << "Точок на відстані <= 10 немає.\n";

    cout << fixed << setprecision(2);
    for (auto& p : b)
        cout << "Номер запису: " << p.first->id
             << " | Ключ: " << p.first->key
             << " | Координати: (" << p.first->x << ", " << p.first->y << ")"
             << " | Відстань: " << p.second << "\n";

    // Завдання В
    cout << "\n--- Завдання В ---\n";
    auto c = mt.rangeSearch(qx, qy, 0);

    if (c.empty()) cout << "Запису з такою точкою немає.\n";
    for (auto& p : c)
        cout << "Номер запису: " << p.first->id
             << " | Ключ: " << p.first->key
             << " | Координати: (" << p.first->x << ", " << p.first->y << ")\n";
}
