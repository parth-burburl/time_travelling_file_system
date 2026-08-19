#include <iostream>
#include <string>
#include <vector>
#include <cctype>
#include "DataStructures.hpp"
class FileSystem {
    HashMap<string, File*> files;
    struct ByModified {
        bool operator()(File* a, File* b){
            if((a->lastouch) < (b->lastouch)){
                return true;
            }
            return false;
        }
    };
    struct ByVersions {
        bool operator()(File* a, File* b){
            if((a->verCount) < (b->verCount)){
                return true;
            }
            return false;
        }
    };
    MaxHeap<File*, ByModified> recentFilesHeap;
    MaxHeap<File*, ByVersions> biggestTreesHeap;
    void skip(const string& s, size_t& pos) {
        while (pos < s.size() && isspace(s[pos])) {
            pos+=1;
        }
    }
    string parse(const string& s, size_t& pos) {
        skip(s, pos);
        if (pos >= s.size()) {
            return "";
        }
        size_t start = pos;
        while (pos < s.size() && !isspace(s[pos])) {
            pos+=1;
        }
        return s.substr(start, pos - start);
    }
    string parseRest(const string& s, size_t& pos) {
        skip(s, pos);
        return (s.substr(pos));
    }
public:
    ~FileSystem(){
        vector<File*> v1 = files.values();
        for (File* f : v1){
            delete f;
        }
    }
    void runCommand(const string& line) {
        size_t pos = 0;
        string cmd = parse(line, pos);
        string args = parseRest(line, pos);
        if (cmd == "CREATE"){
            doCreate(args);
        }
        else if (cmd == "READ"){
            doRead(args);
        }
        else if (cmd == "INSERT"){
            doInsert(args);
        }
        else if (cmd == "UPDATE"){
            doUpdate(args);
        }
        else if (cmd == "SNAPSHOT"){
            doSnapshot(args);
        }
        else if (cmd == "ROLLBACK"){
            doRollback(args);
        }
        else if (cmd == "HISTORY"){
            doHistory(args);
        }
        else if (cmd == "RECENT"){
            size_t arg_pos = 0;
            string sub = parse(args, arg_pos);
            if(sub == "FILES") {
                string remaining_args = parseRest(args, arg_pos);
                doRecent(remaining_args);
            }
        }
        else if (cmd == "BIGGEST_TREES"){
            doBiggest(args);
        }
        else{
            cout << "Error: Unknown command '" << cmd << "'." << endl;
        }
    }
private:
    void doCreate(const string& args) {
        size_t pos = 0;
        string fn = parse(args, pos);
        if (files.exists(fn)) {
            cout << "Task fail: File '" << fn << "' already exists." << endl;
        }
        else {
            File* newFile = new File(fn);
            if (files.insert(fn, newFile)) {
                recentFilesHeap.push(newFile);
                biggestTreesHeap.push(newFile);
                cout << "Done: New file '" << fn << "' is ready." << endl;
            }
            else {
                cout << "Error: Could'nt create '" << fn << "'. The file system may be at capacity.\n";
                delete newFile;
            }
        }
    }
    void doRead(const string& args){
        size_t pos = 0;
        string fn = parse(args, pos);
        File** p = files.get(fn);
        if(p){
            if(!(*p)->cur->text.empty())
                cout << (*p)->cur->text <<endl;
        }
        else{
            cout << "Error: File not found '" << fn << "'." << endl;
        }
    }
    void doInsert(const string& args) {
        size_t pos = 0;
        string fn = parse(args, pos);
        string s = parseRest(args, pos);
        File** p = files.get(fn);
        if(p){
            (*p)->write(s, true);
            cout << "Done: Content added to '" << fn << "'." << endl;
            rebuildHeaps();
        }
        else{
            cout << "Error: Can't find file named '" << fn << "'." << endl;
        }
    }
    void doUpdate(const string& args){
        size_t pos = 0;
        string fn = parse(args, pos);
        string s = parseRest(args, pos);
        File** p = files.get(fn);
        if (p) {
            (*p)->write(s, false);
            cout << "File '" << fn << "' has been updated." << endl;
            rebuildHeaps();
        }
        else{
            cout << "Error: Can't find file named '" << fn << "'." << endl;
        }
    }
    void doSnapshot(const string& args) {
        size_t pos = 0;
        string fn = parse(args, pos);
        string msg = parseRest(args, pos);
        File** p = files.get(fn);
        if (p) {
            (*p)->snapshot(msg);
            cout << "Done: snapshot created for '" << fn << "'." << endl;
            rebuildHeaps();
        }
        else{
            cout << "Error: Can't find file named '" << fn << "'." << endl;
        }
    }
    void doRollback(const string& args) {
        size_t pos = 0;
        string fn = parse(args, pos);
        File** p = files.get(fn);
        if (!p) {
            cout << "Error: Can't find file named '" << fn << "'." << endl;
            return;
        }
        string id_str = parse(args, pos);
        if (id_str.empty()){
            (*p)->rollback();
        }
        else{
            bool is = !id_str.empty();
            for(char const &c : id_str){
                if(isdigit(c) == 0) {
                    is = false;
                    break;
                }
            }
            if(is) {
                int id = stoi(id_str);
                (*p)->rollback(id);
            }
            else {
                cout << "Error: Version ID must be a number. Got: '" << id_str << "'." << endl;
            }
        }
    }
    void doHistory(const string& args) {
        size_t pos = 0;
        string fn = parse(args, pos);
        File** p = files.get(fn);
        if (p){
            (*p)->showHistory();
        }
        else{
            cout << "Error: Can't find file named '" << fn << "'." << endl;
        }
    }
    void rebuildHeaps() {
        while (!recentFilesHeap.empty()) {
            recentFilesHeap.pop();
        }
        while (!biggestTreesHeap.empty()) {
            biggestTreesHeap.pop();
        }
        vector<File*> allFiles = files.values();
        for (File* f : allFiles) {
            recentFilesHeap.push(f);
            biggestTreesHeap.push(f);
        }
    }
    void doRecent(const string& args) {
        size_t pos = 0;
        string num_str = parse(args, pos);
        int n = 0;
        if (num_str.empty()) {
            cout << "Error: RECENT FILES requires a number\n";
            return;
        }
        bool is_numeric = true;
        for (char const &c : num_str) {
            if (isdigit(c) == 0) {
                is_numeric = false;
                break;
            }
        }
        if (is_numeric) {
            n = stoi(num_str);
        }
        if (n <= 0) {
            cout << "Error: Argument for RECENT FILES must be a positive number. Got: '" << num_str << "'.\n";
            return;
        }
        cout << "Recently Modified\n";
        for (int i = 0; i < n && !recentFilesHeap.empty(); ++i) {
            File* f = recentFilesHeap.pop();
            string t = ctime(&f->lastouch);
            if (!t.empty() && t.back() == '\n') {
                t.pop_back();
            }
            cout << "  -> " << f->fname << " @ " << t << endl;
        }
        rebuildHeaps();
    }
    void doBiggest(const string& args) {
        size_t pos = 0;
        string num_str = parse(args, pos);
        int n = 0;
        if (num_str.empty()) {
            cout << "Error: BIGGEST_TREES requires a number\n";
            return;
        }
        bool is_numeric = true;
        for (char const &c : num_str) {
            if (isdigit(c) == 0) {
                is_numeric = false;
                break;
            }
        }
        if (is_numeric) {
            n = stoi(num_str);
        }
        if (n <= 0) {
            cout << "Error: Argument for BIGGEST_TREES must be a positive number. Got: '" << num_str << "'.\n";
            return;
        }
        cout << "Files With Most Versions\n";
        for (int i = 0; i < n && !biggestTreesHeap.empty(); ++i) {
            File* f = biggestTreesHeap.pop();
            cout << "  " << i + 1 << ". " << f->fname << " (" << f->verCount << " versions)\n";
        }
        rebuildHeaps();
    }
};
int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    FileSystem fs;
    string line;
    while (getline(std::cin, line)) {
        if (line.empty() || line[0] == '#'){
            continue;
        }
        fs.runCommand(line);
    }
    return 0;
}