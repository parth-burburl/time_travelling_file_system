#ifndef DATA_STRUCTURES_HPP
#define DATA_STRUCTURES_HPP
#include <iostream>
#include <string>
#include <vector>
#include <ctime>
using namespace std;
using ll = long long;
struct TreeNode;
template<typename T>
void swp(T& a, T& b){
    T temp=a;
    a=b;
    b=temp;
}
template<typename T> struct Hash;
template<>
struct Hash<string> {
    ll operator()(const string& s) const {
        const ll MOD = 1e9 +7;
        int m=s.size();
        ll n = 5381;
        for (int j=0;j<m;j=j+1){
            n = (33 * n + s[j]) % MOD;
        }
        return n;
    }
};
template<>
struct Hash<int>{
    size_t operator()(int i) const {
        return i;
    }
};
template <typename K, typename V>
class HashMap {
    struct Node {
        K key;
        V val;
        bool used=false;
        bool deleted=false;
    };
    vector<Node> arr;
    int c;
    int it;
    int hashKey(const K& k) const {
        return Hash<K>()(k) % c;
    }
public:
    HashMap(int n = 1013) {
        c = n;
        it = 0;
        arr.resize(n);
    }
    bool insert(const K& k, const V& v) {
        int h = hashKey(k);
        int p = -1;
        for (int j = 0; j < c;j=j+1) {
            int ind = (h + j) % c;
            if (arr[ind].used == true && arr[ind].deleted == false && arr[ind].key == k) {
                arr[ind].val = v;
                return true;
            }
            if (p == -1 && (arr[ind].used == false || arr[ind].deleted == true)) {
                p = ind;
            }
            if (arr[ind].used == false && arr[ind].deleted == false) {
                break;
            }
        }
        if (p != -1) {
            arr[p].key = k;
            arr[p].val = v;
            arr[p].used = true;
            arr[p].deleted = false;
            it += 1;
            return true;
        }   
        return false;
    }
    V* get(const K& k) {
        int h = hashKey(k);
        for (int p = 0;p<c;p=p+1) {
            int ind1 = (h + p) % c;
            if (arr[ind1].used==false){
                return nullptr;
            }
            if (arr[ind1].deleted==false && arr[ind1].key == k) {
                return &arr[ind1].val;
            }
        }
        return nullptr;
    }
    bool exists(const K& k){
        if(get(k)!=nullptr){
            return true;
        }
        return false;
    }
    vector<V> values(){
        vector<V> out;
        for(Node &nd : arr) {
            if(nd.used==true && nd.deleted==false){
                out.push_back(nd.val);
            }
        }
        return out;
    }
};
struct TreeNode {
    int vid;
    string text;
    string note;
    time_t created;
    time_t snap;
    TreeNode* parent;
    vector<TreeNode*> child;
    TreeNode(int id, const string& t = "", TreeNode* p = nullptr) {
        vid = id;
        text = t;
        note = "";
        parent = p;
        snap = 0;
        created = time(nullptr);
    }
    ~TreeNode(){}
};
template<typename T, typename Comp>
class MaxHeap {
    vector<T> arr;
    Comp cmp;
    int par(int i){
        return (i - 1) / 2;
    }
    int L(int i){
        return 2 * i + 1;
    }
    int R(int i){
        return 2 * i + 2;
    }
    void up(int i) {
        if (i > 0 && cmp(arr[par(i)], arr[i])) {
            swp(arr[i], arr[par(i)]);
            up(par(i));
        }
    }
    void down(int i) {
        int m = i;
        int l = L(i);
        int r = R(i);
        if (l < arr.size() && cmp(arr[m], arr[l])){
            m = l;
        }
        if (r < arr.size() && cmp(arr[m], arr[r])){
            m = r;
        }
        if (m != i) {
            swp(arr[m], arr[i]);
            down(m);
        }
    }
public:
    void push(const T& v) {
        arr.push_back(v);
        up(arr.size() - 1);
    }
    T pop() {
        T top = arr[0];
        arr[0] = arr.back();
        arr.pop_back();
        if(!empty()){
            down(0);
        }
        return top;
    }
    bool empty() const {
        return arr.empty();
    }
    int size() const {
        return arr.size();
    }
};
struct CompareSnapshots {
    bool operator()(const TreeNode* a, const TreeNode* b) const {
        if(a->snap < b->snap){
            return true;
        }
        return false;
    }
};
class File {
public:
    string fname;
    TreeNode* root;
    TreeNode* cur;
    HashMap<int, TreeNode*> versions;
    int verCount;
    time_t lastouch;
    File(const string& n) : fname(n), versions(1013) {
        root = new TreeNode(0, "");
        cur = root;
        versions.insert(0, root);
        verCount = 1;
        snapshot("Initial snapshot");
        lastouch = time(nullptr);
    }
    ~File(){
        vector<TreeNode*> vv = versions.values();
        for (TreeNode* node : vv) {
            delete node;
        }
    }
    void write(const string& s, bool append) {
        if (cur->snap != 0) {
            string newtxt;
            if (append == true) {
                newtxt = cur->text + s;
            }
            else {
                newtxt = s;
            }
            TreeNode* node = new TreeNode(verCount, newtxt, cur);
            cur->child.push_back(node);
            if (versions.insert(node->vid, node)) {
                cur = node;
                verCount++;
            }
            else {
                cout << "Error: Could not track new version " << node->vid << " for file " << fname << ". Version map may be full.\n";
                cur->child.pop_back();
                delete node;
            }
        }
        else {
            if (append == true) {
                cur->text += s;
            }
            else {
                cur->text = s;
            }
        }
        lastouch = time(nullptr);
    }
    void snapshot(const string& msg){
        if (cur->snap == 0) {
            cur->snap = time(nullptr);
            cur->note = msg;
            lastouch = time(nullptr);
        }
    }
    void rollback(int id = -1) {
        if (id == -1) {
            if (cur->parent != nullptr) {
                cur = cur->parent;
                cout << "Rolled back to version " << cur->vid << endl;
            }
            else {
                cout << "Already at the root version.\n";
            }
        }
        else {
            TreeNode** p = versions.get(id);
            if (p) {
                cur = *p;
                cout << "Rolled back to version " << cur->vid <<endl;
            }
            else {
                cout << "No such version: " << id <<endl;
            }
        }
    }
    void showHistory() {
        vector<TreeNode*> snaps;
        collect(root, snaps);
        if (snaps.empty()) {
            cout << "No snapshots found for file: " << fname << endl;
            return;
        }
        MaxHeap<TreeNode*, CompareSnapshots> heap;
        for (TreeNode* node : snaps) {
            heap.push(node);
        }
        cout << "History for file: " << fname << endl;
        while (heap.empty() == false) {
            TreeNode* nd1 = heap.pop();
            string ts = ctime(&nd1->snap);
            if (!ts.empty() && ts.back() == '\n') {
                ts.pop_back();
            }
            cout << "  v" << nd1->vid << " @ " << ts << " | " << nd1->note << endl;
        }
    }
private:
    void collect(TreeNode* node,vector<TreeNode*>& out) {
        if (!node){
            return;
        }
        if (node->snap != 0){
            out.push_back(node);
        }
        for (TreeNode* c : node->child){
            collect(c, out);
        }
    }
};
#endif