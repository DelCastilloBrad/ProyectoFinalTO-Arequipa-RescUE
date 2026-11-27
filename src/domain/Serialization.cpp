#include "domain/Domain.h"
#include <QJsonArray>
#include <limits>
namespace are {
namespace {
using J = QJsonObject;
QJsonValue pack(const QString &v) {
    return v;
}
QJsonValue pack(bool v) {
    return v;
}
QJsonValue pack(int v) {
    return v;
}
QJsonValue pack(qint64 v) {
    return QString::number(v);
}
template <class E, typename std::enable_if<std::is_enum<E>::value, int>::type = 0> QJsonValue pack(E v) {
    return int(v);
}
QString str(const J &o, const char *k) {
    require(o.value(k).isString(), QString("Campo inválido: ") + k);
    return o.value(k).toString();
}
qint64 num(const J &o, const char *k) {
    bool ok = false;
    auto n = str(o, k).toLongLong(&ok);
    require(ok, QString("Entero inválido: ") + k);
    return n;
}
int integer(const J &o, const char *k) {
    auto v = o.value(k);
    require(v.isDouble() && v.toDouble() == v.toInt(), QString("Número inválido: ") + k);
    return v.toInt();
}
bool boolean(const J &o, const char *k) {
    require(o.value(k).isBool(), QString("Booleano inválido: ") + k);
    return o.value(k).toBool();
}
template <class E> E enumeration(const J &o, const char *k, int max) {
    int n = integer(o, k);
    require(n >= 0 && n <= max, "Enumeración inválida.");
    return E(n);
}
J routeJson(const Route &r) {
    J o;
    o["origin"] = r.origin;
    o["destination"] = r.destination;
    o["cost"] = r.cost;
    o["nodes"] = QJsonArray::fromStringList(r.nodes);
    o["at"] = QString::number(r.at);
    o["exists"] = r.exists;
    return o;
}
Route readRoute(const J &o) {
    Route r;
    r.origin = str(o, "origin");
    r.destination = str(o, "destination");
    r.cost = integer(o, "cost");
    r.at = num(o, "at");
    r.exists = boolean(o, "exists");
    require(o.value("nodes").isArray(), "Ruta inválida.");
    for (auto n : o.value("nodes").toArray()) {
        require(n.isString(), "Nodo inválido.");
        r.nodes << n.toString();
    }
    return r;
}
QJsonValue pack(const Route &r) {
    return routeJson(r);
}
J writeNode(const Node &v) {
    J o;
    o["id"] = pack(v.id);
    o["name"] = pack(v.name);
    return o;
}
Node readNode(const J &o) {
    Node v;
    v.id = str(o, "id");
    v.name = str(o, "name");
    return v;
}
J writeEdge(const Edge &v) {
    J o;
    o["from"] = pack(v.from);
    o["to"] = pack(v.to);
    o["cost"] = pack(v.cost);
    return o;
}
Edge readEdge(const J &o) {
    Edge v;
    v.from = str(o, "from");
    v.to = str(o, "to");
    v.cost = integer(o, "cost");
    return v;
}
J writeAmbulanceData(const Ambulance::Data &v) {
    J o;
    o["id"] = pack(v.id);
    o["node"] = pack(v.node);
    o["emergency"] = pack(v.emergency);
    o["equipment"] = pack(v.equipment);
    o["state"] = pack(v.state);
    return o;
}
Ambulance::Data readAmbulanceData(const J &o) {
    Ambulance::Data v;
    v.id = str(o, "id");
    v.node = str(o, "node");
    v.emergency = str(o, "emergency");
    v.equipment = enumeration<Equipment>(o, "equipment", 1);
    v.state = enumeration<AmbulanceState>(o, "state", 3);
    return v;
}
J writeHospitalData(const Hospital::Data &v) {
    J o;
    o["id"] = pack(v.id);
    o["name"] = pack(v.name);
    o["node"] = pack(v.node);
    o["capacity"] = pack(v.capacity);
    o["reserved"] = pack(v.reserved);
    o["occupied"] = pack(v.occupied);
    o["enabled"] = pack(v.enabled);
    return o;
}
Hospital::Data readHospitalData(const J &o) {
    Hospital::Data v;
    v.id = str(o, "id");
    v.name = str(o, "name");
    v.node = str(o, "node");
    v.capacity = integer(o, "capacity");
    v.reserved = integer(o, "reserved");
    v.occupied = integer(o, "occupied");
    v.enabled = boolean(o, "enabled");
    return v;
}
J writeEmergencyData(const Emergency::Data &v) {
    J o;
    o["id"] = pack(v.id);
    o["node"] = pack(v.node);
    o["category"] = pack(v.category);
    o["description"] = pack(v.description);
    o["priority"] = pack(v.priority);
    o["ruleVersion"] = pack(v.ruleVersion);
    o["ambulance"] = pack(v.ambulance);
    o["hospital"] = pack(v.hospital);
    o["lastOutcome"] = pack(v.lastOutcome);
    o["equipment"] = pack(v.equipment);
    o["state"] = pack(v.state);
    o["registered"] = pack(v.registered);
    o["queued"] = pack(v.queued);
    o["assigned"] = pack(v.assigned);
    o["incident"] = pack(v.incident);
    o["hospitalQueued"] = pack(v.hospitalQueued);
    o["transport"] = pack(v.transport);
    o["completed"] = pack(v.completed);
    o["discharged"] = pack(v.discharged);
    o["legA"] = pack(v.legA);
    o["legB"] = pack(v.legB);
    return o;
}
Emergency::Data readEmergencyData(const J &o) {
    Emergency::Data v;
    v.id = str(o, "id");
    v.node = str(o, "node");
    v.category = str(o, "category");
    v.description = str(o, "description");
    v.priority = str(o, "priority");
    v.ruleVersion = str(o, "ruleVersion");
    v.ambulance = str(o, "ambulance");
    v.hospital = str(o, "hospital");
    v.lastOutcome = str(o, "lastOutcome");
    v.equipment = enumeration<Equipment>(o, "equipment", 1);
    v.state = enumeration<EmergencyState>(o, "state", 6);
    v.registered = num(o, "registered");
    v.queued = num(o, "queued");
    v.assigned = num(o, "assigned");
    v.incident = num(o, "incident");
    v.hospitalQueued = num(o, "hospitalQueued");
    v.transport = num(o, "transport");
    v.completed = num(o, "completed");
    v.discharged = num(o, "discharged");
    v.legA = readRoute(o.value("legA").toObject());
    v.legB = readRoute(o.value("legB").toObject());
    return v;
}
J writeReservation(const Reservation &v) {
    J o;
    o["id"] = pack(v.id);
    o["emergency"] = pack(v.emergency);
    o["hospital"] = pack(v.hospital);
    o["status"] = pack(v.status);
    o["reserved"] = pack(v.reserved);
    o["occupied"] = pack(v.occupied);
    o["discharged"] = pack(v.discharged);
    return o;
}
Reservation readReservation(const J &o) {
    Reservation v;
    v.id = str(o, "id");
    v.emergency = str(o, "emergency");
    v.hospital = str(o, "hospital");
    v.status = str(o, "status");
    v.reserved = num(o, "reserved");
    v.occupied = num(o, "occupied");
    v.discharged = num(o, "discharged");
    return v;
}
J writeScenario(const Scenario &v) {
    J o;
    o["id"] = pack(v.id);
    o["name"] = pack(v.name);
    o["status"] = pack(v.status);
    o["clock"] = pack(v.clock);
    return o;
}
Scenario readScenario(const J &o) {
    Scenario v;
    v.id = str(o, "id");
    v.name = str(o, "name");
    v.status = str(o, "status");
    v.clock = num(o, "clock");
    return v;
}
J writeEvent(const Event &v) {
    J o;
    o["id"] = pack(v.id);
    o["scenario"] = pack(v.scenario);
    o["subject"] = pack(v.subject);
    o["description"] = pack(v.description);
    o["status"] = pack(v.status);
    o["note"] = pack(v.note);
    o["type"] = pack(v.type);
    o["at"] = pack(v.at);
    o["sequence"] = pack(v.sequence);
    return o;
}
Event readEvent(const J &o) {
    Event v;
    v.id = str(o, "id");
    v.scenario = str(o, "scenario");
    v.subject = str(o, "subject");
    v.description = str(o, "description");
    v.status = str(o, "status");
    v.note = str(o, "note");
    v.type = enumeration<EventType>(o, "type", 3);
    v.at = num(o, "at");
    v.sequence = num(o, "sequence");
    return v;
}
J writeOperation(const Operation &v) {
    J o;
    o["id"] = pack(v.id);
    o["emergency"] = pack(v.emergency);
    o["kind"] = pack(v.kind);
    o["result"] = pack(v.result);
    o["attempts"] = pack(v.attempts);
    o["retries"] = pack(v.retries);
    o["at"] = pack(v.at);
    return o;
}
Operation readOperation(const J &o) {
    Operation v;
    v.id = str(o, "id");
    v.emergency = str(o, "emergency");
    v.kind = str(o, "kind");
    v.result = str(o, "result");
    v.attempts = integer(o, "attempts");
    v.retries = integer(o, "retries");
    v.at = num(o, "at");
    return v;
}
J writeAttempt(const Attempt &v) {
    J o;
    o["operation"] = pack(v.operation);
    o["emergency"] = pack(v.emergency);
    o["kind"] = pack(v.kind);
    o["result"] = pack(v.result);
    o["number"] = pack(v.number);
    o["at"] = pack(v.at);
    o["conflict"] = pack(v.conflict);
    return o;
}
Attempt readAttempt(const J &o) {
    Attempt v;
    v.operation = str(o, "operation");
    v.emergency = str(o, "emergency");
    v.kind = str(o, "kind");
    v.result = str(o, "result");
    v.number = integer(o, "number");
    v.at = num(o, "at");
    v.conflict = boolean(o, "conflict");
    return v;
}
J writeRule(const RuleVersion &v) {
    J o;
    o["id"] = v.id;
    o["name"] = v.name;
    o["active"] = v.active;
    J entries;
    for (const auto &[id, r] : v.entries)
        entries[id] = J{{"priority", r.priority}, {"equipment", int(r.equipment)}};
    o["entries"] = entries;
    return o;
}
RuleVersion readRule(const J &o) {
    RuleVersion v;
    v.id = str(o, "id");
    v.name = str(o, "name");
    v.active = boolean(o, "active");
    require(o.value("entries").isObject(), "Reglas inválidas.");
    auto entries = o.value("entries").toObject();
    for (auto i = entries.begin(); i != entries.end(); ++i) {
        auto x = i.value().toObject();
        v.entries.emplace(i.key(), Rule{str(x, "priority"), enumeration<Equipment>(x, "equipment", 1)});
    }
    return v;
}
} // namespace
QJsonObject Snapshot::toJson() const {
    J root;
    root["schema"] = 1;
    root["tick"] = pack(tick);
    root["nextEmergency"] = pack(nextEmergency);
    root["nextAmbulance"] = pack(nextAmbulance);
    root["nextHospital"] = pack(nextHospital);
    root["nextReservation"] = pack(nextReservation);
    root["nextEvent"] = pack(nextEvent);
    {
        QJsonArray a;
        for (const auto &v : nodes)
            a.append(writeNode(v));
        root["nodes"] = a;
    }
    {
        QJsonArray a;
        for (const auto &v : edges)
            a.append(writeEdge(v));
        root["edges"] = a;
    }
    {
        QJsonArray a;
        for (const auto &[id, v] : ambulances)
            a.append(writeAmbulanceData(v.data()));
        root["ambulances"] = a;
    }
    {
        QJsonArray a;
        for (const auto &[id, v] : hospitals)
            a.append(writeHospitalData(v.data()));
        root["hospitals"] = a;
    }
    {
        QJsonArray a;
        for (const auto &[id, v] : emergencies)
            a.append(writeEmergencyData(v.data()));
        root["emergencies"] = a;
    }
    {
        QJsonArray a;
        for (const auto &[id, v] : reservations)
            a.append(writeReservation(v));
        root["reservations"] = a;
    }
    {
        QJsonArray a;
        for (const auto &[id, v] : scenarios)
            a.append(writeScenario(v));
        root["scenarios"] = a;
    }
    {
        QJsonArray a;
        for (const auto &[id, v] : events)
            a.append(writeEvent(v));
        root["events"] = a;
    }
    {
        QJsonArray a;
        for (const auto &v : operations)
            a.append(writeOperation(v));
        root["operations"] = a;
    }
    {
        QJsonArray a;
        for (const auto &v : attempts)
            a.append(writeAttempt(v));
        root["attempts"] = a;
    }
    QJsonArray a;
    for (const auto &[id, r] : rules)
        a.append(writeRule(r));
    root["rules"] = a;
    return root;
}
Snapshot Snapshot::fromJson(const J &root) {
    require(integer(root, "schema") == 1, "Versión de base no compatible. No se modificó el archivo.");
    Snapshot s;
    s.tick = num(root, "tick");
    s.nextEmergency = num(root, "nextEmergency");
    s.nextAmbulance = num(root, "nextAmbulance");
    s.nextHospital = num(root, "nextHospital");
    s.nextReservation = num(root, "nextReservation");
    s.nextEvent = num(root, "nextEvent");
    require(root.value("nodes").isArray(), "Colección ausente: nodes");
    for (auto item : root.value("nodes").toArray()) {
        require(item.isObject(), "Registro inválido.");
        auto v = readNode(item.toObject());
        s.nodes.push_back(v);
    }
    require(root.value("edges").isArray(), "Colección ausente: edges");
    for (auto item : root.value("edges").toArray()) {
        require(item.isObject(), "Registro inválido.");
        auto v = readEdge(item.toObject());
        s.edges.push_back(v);
    }
    require(root.value("ambulances").isArray(), "Colección ausente: ambulances");
    for (auto item : root.value("ambulances").toArray()) {
        require(item.isObject(), "Registro inválido.");
        auto v = readAmbulanceData(item.toObject());
        auto id = v.id;
        require(s.ambulances.emplace(id, Ambulance(v)).second, "Identificador duplicado.");
    }
    require(root.value("hospitals").isArray(), "Colección ausente: hospitals");
    for (auto item : root.value("hospitals").toArray()) {
        require(item.isObject(), "Registro inválido.");
        auto v = readHospitalData(item.toObject());
        auto id = v.id;
        require(s.hospitals.emplace(id, Hospital(v)).second, "Identificador duplicado.");
    }
    require(root.value("emergencies").isArray(), "Colección ausente: emergencies");
    for (auto item : root.value("emergencies").toArray()) {
        require(item.isObject(), "Registro inválido.");
        auto v = readEmergencyData(item.toObject());
        auto id = v.id;
        require(s.emergencies.emplace(id, Emergency(v)).second, "Identificador duplicado.");
    }
    require(root.value("reservations").isArray(), "Colección ausente: reservations");
    for (auto item : root.value("reservations").toArray()) {
        require(item.isObject(), "Registro inválido.");
        auto v = readReservation(item.toObject());
        auto id = v.id;
        require(s.reservations.emplace(id, v).second, "Identificador duplicado.");
    }
    require(root.value("scenarios").isArray(), "Colección ausente: scenarios");
    for (auto item : root.value("scenarios").toArray()) {
        require(item.isObject(), "Registro inválido.");
        auto v = readScenario(item.toObject());
        auto id = v.id;
        require(s.scenarios.emplace(id, v).second, "Identificador duplicado.");
    }
    require(root.value("events").isArray(), "Colección ausente: events");
    for (auto item : root.value("events").toArray()) {
        require(item.isObject(), "Registro inválido.");
        auto v = readEvent(item.toObject());
        auto id = v.id;
        require(s.events.emplace(id, v).second, "Identificador duplicado.");
    }
    require(root.value("operations").isArray(), "Colección ausente: operations");
    for (auto item : root.value("operations").toArray()) {
        require(item.isObject(), "Registro inválido.");
        auto v = readOperation(item.toObject());
        s.operations.push_back(v);
    }
    require(root.value("attempts").isArray(), "Colección ausente: attempts");
    for (auto item : root.value("attempts").toArray()) {
        require(item.isObject(), "Registro inválido.");
        auto v = readAttempt(item.toObject());
        s.attempts.push_back(v);
    }
    require(root.value("rules").isArray(), "Colección ausente: rules");
    for (auto item : root.value("rules").toArray()) {
        require(item.isObject(), "Registro inválido.");
        auto v = readRule(item.toObject());
        auto id = v.id;
        require(s.rules.emplace(id, v).second, "Identificador duplicado.");
    }
    s.validate();
    return s;
}
} // namespace are
