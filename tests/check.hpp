// check.hpp : un mini-framework de tests maison (aucune dépendance) : t.run(nom, test), CHECK, CHECK_NEAR.
#pragma once

#include <cmath>
#include <functional>
#include <iostream>
#include <string>

class TestRunner {
public:
    void run(const std::string& name, const std::function<void()>& test) {
        current = name;
        const int before = failures;
        test();
        ++total;
        if (failures != before) ++failedTests;
    }

    void check(bool ok, const char* expression, const char* file, int line) {
        if (ok) return;
        ++failures;
        std::cerr << file << ':' << line << "  [" << current << "]  échec : " << expression << '\n';
    }

    int finish() const {
        std::cout << (total - failedTests) << " / " << total << " tests réussis\n";
        return failedTests == 0 ? 0 : 1;
    }

private:
    std::string current;
    int total = 0;
    int failedTests = 0;
    int failures = 0;
};

// Les macros attendent un TestRunner nommé « t » (le paramètre de chaque fonction de test)
#define CHECK(expression) t.check(static_cast<bool>(expression), #expression, __FILE__, __LINE__)
#define CHECK_NEAR(a, b) t.check(std::fabs((a) - (b)) < 1e-3, #a " == " #b, __FILE__, __LINE__)
