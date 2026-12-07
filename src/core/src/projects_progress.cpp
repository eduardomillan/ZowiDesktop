#include "zowi/projects_progress.h"

#include <algorithm>

namespace zowi {

std::string blockingProject(const std::vector<std::string> &order,
                            const std::string &id,
                            const std::function<bool(const std::string &)> &quizPassed)
{
    const auto it = std::find(order.begin(), order.end(), id);
    if (it == order.end() || it == order.begin()) return {};
    const std::string &previous = *(it - 1);
    return quizPassed(previous) ? std::string{} : previous;
}

} // namespace zowi
