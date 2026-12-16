#include <iostream>
#include "StrengthChecker.h"
#include "PasswordGenerator.h"
using namespace std;

int main() {
    string tests[] = {"abc", "password", "Hello123", "Hello@123xyz", "Tr0ub4dor&3-Horse!"};
    for (int i = 0; i < 5; i++) {
        StrengthResult r = StrengthChecker::check(tests[i]);
        cout << tests[i] << " -> " << r.label << " (" << r.score << "/7)" << endl;
        for (size_t j = 0; j < r.tips.size(); j++) cout << "    tip: " << r.tips[j] << endl;
    }

    cout << "\nGenerated passwords:" << endl;
    for (int i = 0; i < 5; i++)
        cout << PasswordGenerator::generate(16, true, true, true) << endl;
    return 0;
}