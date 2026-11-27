#include "presentation/Controller.h"
namespace are {
void Controller::run(const std::function<Result(Service &)> &action) {
    try {
        auto result = action(service);
        emit changed();
        emit message(result.message, false);
    } catch (const std::exception &e) {
        emit changed();
        emit message(QString::fromUtf8(e.what()), true);
    }
}
} // namespace are
