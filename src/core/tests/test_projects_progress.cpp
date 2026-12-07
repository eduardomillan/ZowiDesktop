// Progressive unlock of the projects (each needs the previous quiz passed).
#include <cassert>
#include <set>
#include <string>
#include <vector>
#include "zowi/projects_progress.h"

int main()
{
    const std::vector<std::string> order = {"a", "b", "c", "d"};
    std::set<std::string> passed;
    auto done = [&](const std::string &id) { return passed.count(id) > 0; };

    // Nothing passed: only the first one is available.
    assert(zowi::blockingProject(order, "a", done).empty());
    assert(zowi::blockingProject(order, "b", done) == "a");
    assert(zowi::blockingProject(order, "c", done) == "b");
    assert(zowi::blockingProject(order, "d", done) == "c");

    // Passing a opens b only.
    passed = {"a"};
    assert(zowi::blockingProject(order, "b", done).empty());
    assert(zowi::blockingProject(order, "c", done) == "b");

    // A quiz passed out of order does not open its own project: only the
    // previous project's quiz counts.
    passed = {"c"};
    assert(zowi::blockingProject(order, "b", done) == "a");
    assert(zowi::blockingProject(order, "c", done) == "b");
    assert(zowi::blockingProject(order, "d", done).empty());

    // Unknown ids and an empty order never block.
    assert(zowi::blockingProject(order, "zzz", done).empty());
    assert(zowi::blockingProject({}, "a", done).empty());
    return 0;
}
