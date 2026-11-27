#pragma once
#include "WeightedGraph.h"
#include <QJsonObject>
#include <QStringList>
#include <QVector>
#include <map>
#include <stdexcept>

namespace are {
using Tick = qint64;
constexpr Tick Unset = -1;
enum class Equipment { Basic, Specialized };
enum class EmergencyState {
    Registered,
    WaitingAmbulance,
    Assigned,
    AtIncident,
    WaitingHospital,
    InTransport,
    Completed
};
enum class AmbulanceState { Available, Assigned, AtIncident, Transporting };
enum class EventType { ResourceRelease, AmbulanceArrival, QueueEvaluation, EmergencyRegistration };
QString code(Equipment value);
QString code(EmergencyState value);
QString code(AmbulanceState value);
QString code(EventType value);
QString label(EmergencyState value);
QString label(Equipment value);
class ValidationError : public std::runtime_error {
  public:
    explicit ValidationError(const QString &message) : std::runtime_error(message.toUtf8().constData()) {}
};
void require(bool valid, const QString &message);
struct Node {
    QString id, name;
};
struct Edge {
    QString from, to;
    int cost = 1;
};
struct Route {
    QString origin, destination;
    int cost = 0;
    QStringList nodes;
    Tick at = 0;
    bool exists = false;
};

class Ambulance {
  public:
    struct Data {
        QString id, node, emergency;
        Equipment equipment = Equipment::Basic;
        AmbulanceState state = AmbulanceState::Available;
    };
    explicit Ambulance(Data value);
    const Data &data() const {
        return value;
    }
    void configure(Equipment equipment, const QString &node);
    void assign(const QString &emergency);
    void arrive(const QString &node);
    void transport();
    void release(const QString &node);

  private:
    Data value;
};
class Hospital {
  public:
    struct Data {
        QString id, name, node;
        int capacity = 0, reserved = 0, occupied = 0;
        bool enabled = true;
    };
    explicit Hospital(Data value);
    const Data &data() const {
        return value;
    }
    int available() const {
        return value.capacity - value.reserved - value.occupied;
    }
    void configure(const QString &name, const QString &node, int capacity, bool enabled);
    void reserve();
    void occupy();
    void discharge();

  private:
    Data value;
};
class Emergency {
  public:
    struct Data {
        QString id, node, category, description, priority, ruleVersion, ambulance, hospital, lastOutcome;
        Equipment equipment = Equipment::Basic;
        EmergencyState state = EmergencyState::Registered;
        Tick registered = 0, queued = Unset, assigned = Unset, incident = Unset, hospitalQueued = Unset,
             transport = Unset, completed = Unset, discharged = Unset;
        Route legA, legB;
    };
    explicit Emergency(Data value);
    const Data &data() const {
        return value;
    }
    void waitAmbulance(Tick at, const QString &reason);
    void assign(const QString &ambulance, const Route &route, Tick at);
    void arrive(Tick at);
    void waitHospital(Tick at, const QString &reason);
    void transportTo(const QString &hospital, const Route &route, Tick at);
    void complete(Tick at);
    void discharge(Tick at);
    void outcome(const QString &reason) {
        value.lastOutcome = reason;
    }

  private:
    Data value;
};
struct Rule {
    QString priority;
    Equipment equipment = Equipment::Basic;
};
struct RuleVersion {
    QString id, name;
    bool active = false;
    std::map<QString, Rule> entries;
};
struct Reservation {
    QString id, emergency, hospital, status = "RESERVED";
    Tick reserved = 0, occupied = Unset, discharged = Unset;
};
struct Scenario {
    QString id, name, status = "ACTIVE";
    Tick clock = 0;
};
struct Event {
    QString id, scenario, subject, description, status = "PENDING", note;
    EventType type = EventType::QueueEvaluation;
    Tick at = 0;
    qint64 sequence = 0;
};
struct Attempt {
    QString operation, emergency, kind, result;
    int number = 1;
    Tick at = 0;
    bool conflict = false;
};
struct Operation {
    QString id, emergency, kind, result;
    int attempts = 1, retries = 0;
    Tick at = 0;
};
struct Result {
    QString message, id, outcome;
};
struct Candidate {
    QString id;
    Route route;
    bool supplemental = false;
};
struct Metric {
    QString id, name, value, detail;
    int closed = 0, inProgress = 0;
};

struct Snapshot {
    Tick tick = 0;
    qint64 nextEmergency = 1, nextAmbulance = 1, nextHospital = 1, nextReservation = 1, nextEvent = 1;
    QVector<Node> nodes;
    QVector<Edge> edges;
    std::map<QString, Ambulance> ambulances;
    std::map<QString, Hospital> hospitals;
    std::map<QString, Emergency> emergencies;
    std::map<QString, RuleVersion> rules;
    std::map<QString, Reservation> reservations;
    std::map<QString, Scenario> scenarios;
    std::map<QString, Event> events;
    QVector<Operation> operations;
    QVector<Attempt> attempts;
    static Snapshot empty();
    static Snapshot demo();
    WeightedGraph<QString> graph() const;
    Route route(const QString &from, const QString &to) const;
    QString activeScenario() const;
    QString activeRule() const;
    QString nodeName(const QString &id) const;
    void validate() const;
    QJsonObject toJson() const;
    static Snapshot fromJson(const QJsonObject &json);
};
QVector<Candidate> eligibleAmbulances(const Snapshot &state, const Emergency &emergency);
QVector<Candidate> eligibleHospitals(const Snapshot &state, const Emergency &emergency);
QVector<QString> ambulanceQueue(const Snapshot &state);
QVector<QString> hospitalQueue(const Snapshot &state);
QVector<Metric> calculateMetrics(const Snapshot &state);
QByteArray traceCsv(const Snapshot &state, const QString &stateFilter = {},
                    const QString &priorityFilter = {}, Tick from = Unset, Tick to = Unset);
} // namespace are
