#pragma once

#include <functional>
#include <string>
#include <vector>

namespace zowi {

// Progressive unlock of the projects: each one needs the quiz of the previous
// one (in the order of projects/index.json) to be passed.
//
// Returns the id of the project that blocks `id`, or "" when `id` is available:
// it is the first one, it is not in `order`, or the previous project's quiz is
// passed. A quiz passed earlier does not open its own project: the chain counts.
std::string blockingProject(const std::vector<std::string> &order,
                            const std::string &id,
                            const std::function<bool(const std::string &)> &quizPassed);

} // namespace zowi
