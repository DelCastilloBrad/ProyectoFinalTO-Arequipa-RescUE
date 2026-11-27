#include "domain/Domain.h"
#include <QJsonArray>
#include <algorithm>
#include <cmath>
#include <set>
#include <tuple>

namespace are {
void require(bool valid, const QString &message) {
    if (!valid)
        throw ValidationError(message);
}
QString code(Equipment v) {
    return v == Equipment::Basic ? "BASIC" : "SPECIALIZED";
}
QString label(Equipment v) {
    return v == Equipment::Basic ? "Básica" : "Especializada";
}
QString code(EmergencyState v) {
    return QStringList{"REGISTERED",       "WAITING_AMBULANCE", "ASSIGNED", "AT_INCIDENT",
                       "WAITING_HOSPITAL", "IN_TRANSPORT",      "COMPLETED"}
        .at(int(v));
}
QString label(EmergencyState v) {
    return QStringList{"Registrada",         "Espera de ambulancia", "Asignada",  "En el incidente",
                       "Espera de hospital", "En traslado",          "Completada"}
        .at(int(v));
}
QString code(AmbulanceState v) {
    return QStringList{"AVAILABLE", "ASSIGNED", "AT_INCIDENT", "TRANSPORTING"}.at(int(v));
}
QString code(EventType v) {
    return QStringList{"RESOURCE_RELEASE", "AMBULANCE_ARRIVAL_AT_INCIDENT", "WAITING_QUEUE_EVALUATION",
                       "EMERGENCY_REGISTRATION"}
        .at(int(v));
}

Ambulance::Ambulance(Data data) : value(std::move(data)) {
    require(!value.id.isEmpty() && !value.node.isEmpty(), "Ambulancia sin identificador o ubicación.");
    require((value.state == AmbulanceState::Available) == value.emergency.isEmpty(),
            "Vinculación de ambulancia inconsistente.");
}
void Ambulance::configure(Equipment equipment, const QString &node) {
    require(value.state == AmbulanceState::Available, "Solo se puede editar una ambulancia disponible.");
    value.equipment = equipment;
    value.node = node;
}
void Ambulance::assign(const QString &emergency) {
    require(value.state == AmbulanceState::Available && !emergency.isEmpty(),
            "La ambulancia ya no está disponible.");
    value.emergency = emergency;
    value.state = AmbulanceState::Assigned;
}
void Ambulance::arrive(const QString &node) {
    require(value.state == AmbulanceState::Assigned, "La ambulancia no está asignada.");
    value.node = node;
    value.state = AmbulanceState::AtIncident;
}
void Ambulance::transport() {
    require(value.state == AmbulanceState::AtIncident, "La ambulancia no está en el incidente.");
    value.state = AmbulanceState::Transporting;
}
void Ambulance::release(const QString &node) {
    require(value.state == AmbulanceState::Transporting, "La ambulancia no está transportando.");
    value.node = node;
    value.emergency.clear();
    value.state = AmbulanceState::Available;
}
Hospital::Hospital(Data data) : value(std::move(data)) {
    require(!value.id.isEmpty() && !value.node.isEmpty() && !value.name.trimmed().isEmpty(),
            "Hospital incompleto.");
    require(value.capacity >= 0 && value.reserved >= 0 && value.occupied >= 0 && available() >= 0,
            "Capacidad hospitalaria inconsistente.");
}
void Hospital::configure(const QString &name, const QString &node, int capacity, bool enabled) {
    require(!name.trimmed().isEmpty() && name.trimmed().size() <= 200,
            "El nombre del hospital es obligatorio y admite hasta 200 caracteres.");
    require(capacity >= value.reserved + value.occupied,
            "La capacidad no puede ser menor que las plazas reservadas y ocupadas.");
    require((value.reserved + value.occupied == 0) || node == value.node,
            "No se puede cambiar la ubicación con plazas comprometidas.");
    value.name = name.trimmed();
    value.node = node;
    value.capacity = capacity;
    value.enabled = enabled;
}
void Hospital::reserve() {
    require(value.enabled && available() > 0, "El hospital no tiene una plaza disponible.");
    ++value.reserved;
}
void Hospital::occupy() {
    require(value.reserved > 0, "No existe plaza reservada para la entrega.");
    --value.reserved;
    ++value.occupied;
}
void Hospital::discharge() {
    require(value.occupied > 0, "No existe plaza ocupada para el alta.");
    --value.occupied;
}
Emergency::Emergency(Data data) : value(std::move(data)) {
    require(!value.id.isEmpty() && !value.node.isEmpty() && value.registered >= 0, "Emergencia incompleta.");
    require(value.description.size() <= 500, "La descripción admite hasta 500 caracteres.");
}
void Emergency::waitAmbulance(Tick at, const QString &reason) {
    require(value.state == EmergencyState::Registered || value.state == EmergencyState::WaitingAmbulance,
            "La emergencia no admite despacho.");
    value.state = EmergencyState::WaitingAmbulance;
    if (value.queued == Unset)
        value.queued = at;
    value.lastOutcome = reason;
}
void Emergency::assign(const QString &ambulance, const Route &route, Tick at) {
    require((value.state == EmergencyState::Registered || value.state == EmergencyState::WaitingAmbulance) &&
                route.exists,
            "Asignación inválida.");
    value.ambulance = ambulance;
    value.legA = route;
    value.assigned = at;
    value.state = EmergencyState::Assigned;
    value.lastOutcome = "ASSIGNED";
}
void Emergency::arrive(Tick at) {
    require(value.state == EmergencyState::Assigned, "La emergencia no está asignada.");
    value.incident = at;
    value.state = EmergencyState::AtIncident;
}
void Emergency::waitHospital(Tick at, const QString &reason) {
    require(value.state == EmergencyState::AtIncident || value.state == EmergencyState::WaitingHospital,
            "La emergencia no espera hospital.");
    if (value.hospitalQueued == Unset)
        value.hospitalQueued = at;
    value.state = EmergencyState::WaitingHospital;
    value.lastOutcome = reason;
}
void Emergency::transportTo(const QString &hospital, const Route &route, Tick at) {
    require((value.state == EmergencyState::AtIncident || value.state == EmergencyState::WaitingHospital) &&
                route.exists,
            "Reserva hospitalaria inválida.");
    value.hospital = hospital;
    value.legB = route;
    value.transport = at;
    value.state = EmergencyState::InTransport;
    value.lastOutcome = "IN_TRANSPORT";
}
void Emergency::complete(Tick at) {
    require(value.state == EmergencyState::InTransport, "La emergencia no está en traslado.");
    value.completed = at;
    value.state = EmergencyState::Completed;
    value.lastOutcome = "COMPLETED";
}
void Emergency::discharge(Tick at) {
    require(value.state == EmergencyState::Completed && value.discharged == Unset,
            "El alta ya se registró o falta la entrega.");
    value.discharged = at;
    value.lastOutcome = "DISCHARGED";
}

Snapshot Snapshot::empty() {
    Snapshot s;
    s.nodes = {{"N01", "Cercado"},
               {"N02", "Yanahuara"},
               {"N03", "Cayma"},
               {"N04", "Cerro Colorado"},
               {"N05", "J. L. Bustamante y Rivero"},
               {"N06", "Paucarpata"},
               {"N07", "Miraflores"},
               {"N08", "Socabaya"},
               {"N09", "Sachaca"},
               {"N10", "Yura aislado"}};
    s.edges = {{"N01", "N02", 2}, {"N01", "N05", 2}, {"N01", "N07", 3}, {"N01", "N09", 4},
               {"N02", "N03", 3}, {"N02", "N09", 2}, {"N03", "N04", 2}, {"N03", "N07", 2},
               {"N04", "N09", 4}, {"N05", "N06", 3}, {"N05", "N08", 3}, {"N06", "N07", 2}};
    RuleVersion v;
    v.id = "RUL-V01";
    v.name = "Reglas iniciales";
    v.active = true;
    v.entries = {{"INC-A", {"HIGH", Equipment::Specialized}},
                 {"INC-B", {"MEDIUM", Equipment::Basic}},
                 {"INC-C", {"LOW", Equipment::Basic}},
                 {"INC-D", {"HIGH", Equipment::Basic}}};
    s.rules.emplace(v.id, v);
    return s;
}
Snapshot Snapshot::demo() {
    Snapshot s = empty();
    for (const auto &a : QVector<Ambulance::Data>{{"AMB-01", "N01", {}, Equipment::Specialized},
                                                  {"AMB-02", "N02", {}, Equipment::Basic},
                                                  {"AMB-03", "N04", {}, Equipment::Basic},
                                                  {"AMB-04", "N06", {}, Equipment::Specialized}})
        s.ambulances.emplace(a.id, Ambulance(a));
    for (const auto &h : QVector<Hospital::Data>{{"HOSP-01", "Hospital General Demo", "N05", 5},
                                                 {"HOSP-02", "Hospital Norte Demo", "N07", 3},
                                                 {"HOSP-03", "Posta Capacidad Mínima", "N03", 1}})
        s.hospitals.emplace(h.id, Hospital(h));
    for (int i = 1; i <= 3; ++i) {
        Emergency::Data e;
        e.id = QString("EMG-%1").arg(i, 5, 10, QChar('0'));
        e.node = QStringList{"N01", "N03", "N10"}[i - 1];
        e.category = QStringList{"INC-A", "INC-B", "INC-C"}[i - 1];
        e.description = "Emergencia de demostración";
        e.ruleVersion = "RUL-V01";
        const auto &r = s.rules.at(e.ruleVersion).entries.at(e.category);
        e.priority = r.priority;
        e.equipment = r.equipment;
        s.emergencies.emplace(e.id, Emergency(e));
    }
    s.nextAmbulance = 5;
    s.nextHospital = 4;
    s.nextEmergency = 4;
    s.validate();
    return s;
}
WeightedGraph<QString> Snapshot::graph() const {
    WeightedGraph<QString> g;
    for (const auto &n : nodes)
        g.addNode(n.id);
    for (const auto &e : edges)
        g.addEdge(e.from, e.to, e.cost);
    return g;
}
Route Snapshot::route(const QString &from, const QString &to) const {
    Route r;
    r.origin = from;
    r.destination = to;
    r.at = tick;
    auto p = graph().shortestPath(from, to);
    if (p) {
        r.exists = true;
        r.cost = p->cost;
        for (const auto &n : p->nodes)
            r.nodes << n;
    }
    return r;
}
QString Snapshot::activeScenario() const {
    for (const auto &[id, s] : scenarios)
        if (s.status == "ACTIVE")
            return id;
    return {};
}
QString Snapshot::activeRule() const {
    for (const auto &[id, r] : rules)
        if (r.active)
            return id;
    return {};
}
QString Snapshot::nodeName(const QString &id) const {
    for (const auto &n : nodes)
        if (n.id == id)
            return n.name;
    throw ValidationError("El nodo " + id + " no existe.");
}

void Snapshot::validate() const {
    require(tick >= 0, "Reloj negativo.");
    require(nodes.size() == 10, "La topología debe contener diez nodos.");
    std::set<QString> nodeIds;
    for (const auto &n : nodes) {
        require(n.id.size() == 3 && n.id.startsWith("N") && n.id.mid(1).toInt() >= 1 &&
                    n.id.mid(1).toInt() <= 10,
                "Identificador de nodo inválido.");
        require(nodeIds.insert(n.id).second, "Nodo duplicado.");
    }
    require(nextEmergency > 0 && nextAmbulance > 0 && nextHospital > 0 && nextReservation > 0 &&
                nextEvent > 0,
            "Secuencia inválida.");
    auto sequence = [&](const QString &id, const QString &prefix, qint64 next) {
        bool ok = false;
        auto n = id.mid(prefix.size()).toLongLong(&ok);
        require(id.startsWith(prefix) && ok && n > 0 && n < next,
                "Identificador o secuencia inconsistente: " + id);
    };
    int activeRules = 0, activeScenarios = 0;
    for (const auto &[id, r] : rules) {
        require(id == r.id, "Clave de reglas inconsistente.");
        activeRules += r.active;
        require(r.entries.size() == 4, "La versión debe clasificar las cuatro categorías.");
        for (auto category : {"INC-A", "INC-B", "INC-C", "INC-D"}) {
            require(r.entries.count(category), "Categoría de reglas ausente.");
            auto &rule = r.entries.at(category);
            require(QStringList{"HIGH", "MEDIUM", "LOW"}.contains(rule.priority) &&
                        int(rule.equipment) >= 0 && int(rule.equipment) <= 1,
                    "Regla inválida.");
        }
    }
    for (const auto &[id, sc] : scenarios) {
        require(id == sc.id && (sc.status == "ACTIVE" || sc.status == "COMPLETED"), "Escenario inválido.");
        activeScenarios += sc.status == "ACTIVE";
        require(sc.clock >= 0 && sc.clock <= tick, "Reloj de escenario inconsistente.");
    }
    require(activeRules == 1 && activeScenarios <= 1, "Reglas o escenarios activos inconsistentes.");
    auto g = graph();
    Q_UNUSED(g);
    auto checkRoute = [&](const Route &r) {
        if (!r.exists) {
            require(r.nodes.isEmpty(), "Ruta inexistente con nodos.");
            return;
        }
        require(!r.nodes.isEmpty() && r.origin == r.nodes.first() && r.destination == r.nodes.last() &&
                    r.at >= 0 && r.at <= tick,
                "Extremos de ruta inválidos.");
        qint64 cost = 0;
        for (const auto &node : r.nodes)
            nodeName(node);
        for (int i = 1; i < r.nodes.size(); ++i) {
            bool found = false;
            for (const auto &edge : edges)
                if ((edge.from == r.nodes[i - 1] && edge.to == r.nodes[i]) ||
                    (edge.to == r.nodes[i - 1] && edge.from == r.nodes[i])) {
                    cost += edge.cost;
                    found = true;
                    break;
                }
            require(found, "Segmento de ruta inexistente.");
        }
        require(cost == r.cost, "Costo histórico de ruta inconsistente.");
    };
    std::map<QString, int> reserved, occupied, reservationCount;
    for (const auto &[id, r] : reservations) {
        sequence(id, "RES-", nextReservation);
        require(id == r.id && emergencies.count(r.emergency) && hospitals.count(r.hospital),
                "Reserva huérfana.");
        require(r.status == "RESERVED" || r.status == "OCCUPIED" || r.status == "DISCHARGED",
                "Estado de reserva inválido.");
        const auto &d = emergencies.at(r.emergency).data();
        require(d.hospital == r.hospital && d.transport == r.reserved, "Reserva no vinculada al traslado.");
        require(++reservationCount[r.emergency] == 1, "Más de una reserva para la misma emergencia.");
        require(r.reserved >= 0 && r.reserved <= tick, "Tick de reserva inválido.");
        if (r.status == "RESERVED")
            require(d.state == EmergencyState::InTransport && r.occupied == Unset && r.discharged == Unset,
                    "Reserva activa inconsistente.");
        else {
            require(d.state == EmergencyState::Completed && r.occupied == d.completed &&
                        r.occupied >= r.reserved,
                    "Ocupación inconsistente.");
            if (r.status == "DISCHARGED")
                require(r.discharged == d.discharged && r.discharged >= r.occupied, "Alta inconsistente.");
            else
                require(r.discharged == Unset && d.discharged == Unset, "Alta inesperada.");
        }
        reserved[r.hospital] += r.status == "RESERVED";
        occupied[r.hospital] += r.status == "OCCUPIED";
    }
    for (const auto &[id, h] : hospitals) {
        sequence(id, "HOSP-", nextHospital);
        require(id == h.data().id, "Clave de hospital inconsistente.");
        nodeName(h.data().node);
        require(h.available() >= 0 && h.data().reserved == reserved[id] && h.data().occupied == occupied[id],
                "Invariante C=R+O+D incumplida.");
    }
    for (const auto &[id, a] : ambulances) {
        sequence(id, "AMB-", nextAmbulance);
        const auto &d = a.data();
        require(id == d.id && int(d.equipment) >= 0 && int(d.equipment) <= 1 && int(d.state) >= 0 &&
                    int(d.state) <= 3,
                "Ambulancia inválida.");
        nodeName(d.node);
        if (d.state != AmbulanceState::Available) {
            require(emergencies.count(d.emergency), "Ambulancia sin emergencia.");
            const auto &e = emergencies.at(d.emergency).data();
            require(e.ambulance == id && e.state != EmergencyState::Registered &&
                        e.state != EmergencyState::WaitingAmbulance && e.state != EmergencyState::Completed,
                    "Asignación incompatible.");
        }
    }
    for (const auto &[id, e] : emergencies) {
        sequence(id, "EMG-", nextEmergency);
        const auto &d = e.data();
        require(id == d.id && int(d.state) >= 0 && int(d.state) <= 6 && int(d.equipment) >= 0 &&
                    int(d.equipment) <= 1,
                "Emergencia inválida.");
        nodeName(d.node);
        require(rules.count(d.ruleVersion), "Versión histórica inexistente.");
        auto &r = rules.at(d.ruleVersion);
        require(r.entries.count(d.category), "Categoría histórica inexistente.");
        auto &classification = r.entries.at(d.category);
        require(d.priority == classification.priority && d.equipment == classification.equipment,
                "Clasificación histórica alterada.");
        require(d.registered >= 0 && d.registered <= tick, "Registro posterior al reloj global.");
        for (Tick t :
             {d.queued, d.assigned, d.incident, d.hospitalQueued, d.transport, d.completed, d.discharged})
            require(t == Unset || (t >= d.registered && t <= tick), "Marca de tiempo fuera de rango.");
        Tick previous = d.registered;
        for (Tick t :
             {d.queued, d.assigned, d.incident, d.hospitalQueued, d.transport, d.completed, d.discharged})
            if (t != Unset) {
                require(t >= previous, "Marcas de tiempo desordenadas.");
                previous = t;
            }
        checkRoute(d.legA);
        checkRoute(d.legB);
        bool active = d.state == EmergencyState::Assigned || d.state == EmergencyState::AtIncident ||
                      d.state == EmergencyState::WaitingHospital || d.state == EmergencyState::InTransport;
        if (active)
            require(ambulances.count(d.ambulance) && ambulances.at(d.ambulance).data().emergency == id,
                    "Emergencia activa sin ambulancia vinculada.");
        if (d.state == EmergencyState::Registered || d.state == EmergencyState::WaitingAmbulance)
            require(d.assigned == Unset && d.ambulance.isEmpty(), "Asignación inesperada.");
        else
            require(d.assigned != Unset && d.legA.exists && d.legA.destination == d.node,
                    "Falta asignación histórica.");
        if (d.state == EmergencyState::WaitingAmbulance)
            require(d.queued != Unset, "Falta entrada en cola.");
        if (d.state == EmergencyState::WaitingHospital)
            require(d.incident != Unset && d.hospitalQueued != Unset, "Falta entrada en cola hospitalaria.");
        if (d.state == EmergencyState::InTransport || d.state == EmergencyState::Completed)
            require(d.incident != Unset && d.transport != Unset && d.legB.exists && reservationCount[id] == 1,
                    "Traslado incompleto.");
        if (d.state == EmergencyState::Completed)
            require(d.completed != Unset, "Entrega incompleta.");
        if (active) {
            auto expected = d.state == EmergencyState::Assigned      ? AmbulanceState::Assigned
                            : d.state == EmergencyState::InTransport ? AmbulanceState::Transporting
                                                                     : AmbulanceState::AtIncident;
            require(ambulances.at(d.ambulance).data().state == expected,
                    "Estado de unidad y emergencia incompatible.");
        }
    }
    for (const auto &[id, e] : events) {
        sequence(id, "EVT-", nextEvent);
        require(id == e.id && scenarios.count(e.scenario) && e.at >= 0 && e.sequence > 0 &&
                    int(e.type) >= 0 && int(e.type) <= 3,
                "Evento inválido.");
        require(QStringList{"PENDING", "EXECUTED", "FAILED", "CANCELLED"}.contains(e.status),
                "Estado de evento inválido.");
        if (e.status == "EXECUTED" || e.status == "FAILED")
            require(e.at <= scenarios.at(e.scenario).clock, "Evento ejecutado en el futuro.");
    }
}

QVector<Candidate> eligibleAmbulances(const Snapshot &s, const Emergency &e) {
    QVector<Candidate> basic, special;
    for (const auto &[id, a] : s.ambulances) {
        if (a.data().state != AmbulanceState::Available)
            continue;
        if (e.data().equipment == Equipment::Specialized && a.data().equipment != Equipment::Specialized)
            continue;
        auto r = s.route(a.data().node, e.data().node);
        if (!r.exists)
            continue;
        (a.data().equipment == Equipment::Basic ? basic : special).push_back({id, r, false});
    }
    auto result = (e.data().equipment == Equipment::Specialized || basic.isEmpty()) ? special : basic;
    for (auto &c : result)
        c.supplemental = e.data().equipment == Equipment::Basic &&
                         s.ambulances.at(c.id).data().equipment == Equipment::Specialized;
    std::sort(result.begin(), result.end(), [](const Candidate &a, const Candidate &b) {
        return std::tie(a.route.cost, a.id) < std::tie(b.route.cost, b.id);
    });
    return result;
}
QVector<Candidate> eligibleHospitals(const Snapshot &s, const Emergency &e) {
    QVector<Candidate> result;
    for (const auto &[id, h] : s.hospitals) {
        if (!h.data().enabled || h.available() < 1)
            continue;
        auto r = s.route(e.data().node, h.data().node);
        if (r.exists)
            result.push_back({id, r, false});
    }
    std::sort(result.begin(), result.end(), [](const Candidate &a, const Candidate &b) {
        return std::tie(a.route.cost, a.id) < std::tie(b.route.cost, b.id);
    });
    return result;
}
static QVector<QString> queue(const Snapshot &s, bool hospital) {
    QVector<QString> result;
    for (const auto &[id, e] : s.emergencies)
        if (e.data().state == (hospital ? EmergencyState::WaitingHospital : EmergencyState::WaitingAmbulance))
            result << id;
    std::sort(result.begin(), result.end(), [&](const QString &a, const QString &b) {
        const auto &x = s.emergencies.at(a).data(), &y = s.emergencies.at(b).data();
        Tick tx = hospital ? x.hospitalQueued : x.queued, ty = hospital ? y.hospitalQueued : y.queued;
        return std::tie(tx, a) < std::tie(ty, b);
    });
    return result;
}
QVector<QString> ambulanceQueue(const Snapshot &s) {
    return queue(s, false);
}
QVector<QString> hospitalQueue(const Snapshot &s) {
    return queue(s, true);
}
} // namespace are
