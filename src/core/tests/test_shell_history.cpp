#include <zowi/shell_history.h>
#include <cassert>
#include <iostream>
#include <string>

using zowi::ShellHistory;

static void testEmpty() {
    std::cout << "test_empty: " << std::flush;
    ShellHistory h;
    assert(h.empty());
    assert(h.up("typing") == "typing");    // nothing to recall: the draft stays
    assert(h.down() == "");
    std::cout << "OK" << std::endl;
}

static void testNavigationAndDraft() {
    std::cout << "test_navigation_and_draft: " << std::flush;
    ShellHistory h;
    h.add("move fw 3");
    h.add("gesture happy");
    h.add("mouth smile");
    assert(h.up("mo") == "mouth smile");    // newest first, the draft is kept
    assert(h.up("") == "gesture happy");
    assert(h.up("") == "move fw 3");
    assert(h.up("") == "move fw 3");        // the oldest line stays
    assert(h.down() == "gesture happy");
    assert(h.down() == "mouth smile");
    assert(h.down() == "mo");               // back to what was being typed
    assert(h.down() == "mo");               // and it stays there
    std::cout << "OK" << std::endl;
}

static void testAddRules() {
    std::cout << "test_add_rules: " << std::flush;
    ShellHistory h;
    h.add("");
    h.add("   ");
    assert(h.empty());                      // blank lines are not stored
    h.add("status");
    h.add("status");                        // a repeat of the last line is not stored
    assert(h.size() == 1);
    h.add("help");
    h.add("status");                        // not consecutive: stored again
    assert(h.size() == 3);

    // A new line sends navigation back to the bottom.
    assert(h.up("") == "status");
    assert(h.up("") == "help");
    h.add("quit");
    assert(h.up("") == "quit");
    std::cout << "OK" << std::endl;
}

static void testCap() {
    std::cout << "test_cap: " << std::flush;
    ShellHistory h;
    for (std::size_t i = 0; i < ShellHistory::kMaxEntries + 5; ++i) h.add("cmd " + std::to_string(i));
    assert(h.size() == ShellHistory::kMaxEntries);
    std::string oldest;
    for (std::size_t i = 0; i < ShellHistory::kMaxEntries + 10; ++i) oldest = h.up("");
    assert(oldest == "cmd 5");              // the first five went
    std::cout << "OK" << std::endl;
}

int main() {
    testEmpty();
    testNavigationAndDraft();
    testAddRules();
    testCap();
    std::cout << "\nAll shell history tests passed!" << std::endl;
    return 0;
}
