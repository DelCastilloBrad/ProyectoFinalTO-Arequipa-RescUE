#pragma once
#include "application/Service.h"
#include <QObject>
namespace are {
class Controller final : public QObject {
    Q_OBJECT
  public:
    explicit Controller(Service &service, QObject *parent = nullptr) : QObject(parent), service(service) {}
    Snapshot snapshot() const {
        return service.snapshot();
    }
    void run(const std::function<Result(Service &)> &action);
  signals:
    void changed();
    void message(const QString &text, bool error);

  private:
    Service &service;
};
} // namespace are
