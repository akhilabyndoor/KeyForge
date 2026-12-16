#include <iostream>
#include "VaultManager.h"
#include "Exceptions.h"
using namespace std;

int main() {
    {
        VaultManager v("test_vault2.dat");
        v.unlock("master123");
        v.add("github.com", "rahul01", "Gh#Pass123", "Work");
        v.add("gmail.com", "rahul", "Gm@il2026", "Social");
        try { v.add("github.com", "rahul01", "other", "Work"); }
        catch (const exception& e) { cout << "Duplicate blocked: " << e.what() << endl; }

        vector<int> r = v.search("GIT");
        cout << "Search 'GIT' found " << r.size() << ": " << v.get(r[0]) << endl;  // uses operator<<

        v.remove(1);
        cout << "Count after remove: " << v.count() << endl;   // 1
        v.lock();
    }
    {
        VaultManager v2("test_vault2.dat");      // brand new object, reads from disk
        v2.unlock("master123");
        cout << "After reopening: " << v2.count() << " entry (data persisted)" << endl;
    }
    return 0;
}