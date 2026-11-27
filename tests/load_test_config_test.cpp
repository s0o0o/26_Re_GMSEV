#include "../stress_test/STRESS_TEST/load_test_config.hpp"
#include "../stress_test/STRESS_TEST/gui_load_options.hpp"
#include <cassert>

int main() {
    int account=0;
    assert(approvedGuiRange("1","900001000",300,account) && account==900001000);
    assert(!approvedGuiRange("1","900001000",301,account));
    assert(!isolatedGuiRange("1",false,301,account));
    assert(!isolatedGuiRange("0",true,301,account));
    assert(isolatedGuiRange("1",true,301,account) && account==isolated_gui_load::firstAccount);
    assert(isolatedGuiRange("1",true,10000,account));
    assert(!isolatedGuiRange("1",true,10001,account));
    assert(parseLoadTestAttempts(nullptr) == 30);
    assert(parseLoadTestAttempts("") == 30);
    assert(parseLoadTestAttempts("30") == 30);
    assert(parseLoadTestAttempts("100") == 100);
    assert(parseLoadTestAttempts("1") == 1);
    assert(parseLoadTestAttempts("10000") == 10000);
    assert(parseLoadTestAttempts("10001") == 30);
    assert(parseLoadTestAttempts("0") == 30);
    assert(parseLoadTestAttempts("-1") == 30);
    assert(parseLoadTestAttempts("abc") == 30);
    assert(parseLoadTestAttempts("100x") == 30);
    assert(parseLoadTestAttempts("99999999999999999999") == 30);
}
