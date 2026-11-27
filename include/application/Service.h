#pragma once
#include "Repository.h"
namespace are {
class Service {
  public:
    explicit Service(Repository &repository) : repository(repository) {}
    Snapshot snapshot() const {
        return repository.load();
    }
    Result registerEmergency(const QString &node, const QString &category, const QString &description);
    Result saveAmbulance(const QString &id, const QString &node, Equipment equipment);
    Result saveHospital(const QString &id, const QString &name, const QString &node, int capacity,
                        bool enabled);
    Result dispatch(const QString &emergency, const QString &ambulance = {});
    Result arrive(const QString &emergency);
    Result deliver(const QString &emergency);
    Result discharge(const QString &reservation);
    Result evaluateQueues();
    Result advanceClock(Tick amount);
    Result publishRules(const QString &name, const std::map<QString, Rule> &entries);
    Result createScenario(const QString &name);
    Result schedule(const QString &scenario, EventType type, Tick at, const QString &subject,
                    const QString &description);
    Result advanceScenario(const QString &scenario);
    Result completeScenario(const QString &scenario);

  private:
    Repository &repository;
    Result audited(const QString &kind, const QString &subject, int limit,
                   const std::function<Result(Snapshot &)> &action);
    static Result assign(Snapshot &s, const QString &emergency, const QString &ambulance = {});
    static Result reserve(Snapshot &s, const QString &emergency);
    static Result arrival(Snapshot &s, const QString &emergency);
    static Result delivery(Snapshot &s, const QString &emergency);
    static Result release(Snapshot &s, const QString &reservation);
    static Result queues(Snapshot &s);
    static int ambulanceQueues(Snapshot &s, const QString &only = {});
    static int hospitalQueues(Snapshot &s);
};
} // namespace are
