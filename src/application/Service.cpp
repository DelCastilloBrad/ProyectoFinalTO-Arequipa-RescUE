#include "application/Service.h"
#include <QUuid>
#include <algorithm>
#include <limits>
namespace are {
namespace {
template <class M> auto &find(M &m, const QString &id, const QString &name) {
    auto i = m.find(id);
    require(i != m.end(), name + " no encontrado: " + id);
    return i->second;
}
QString nextId(const QString &prefix, qint64 &sequence, int width) {
    require(sequence > 0 && sequence < std::numeric_limits<qint64>::max(), "Secuencia agotada.");
    return prefix + QString::number(sequence++).rightJustified(width, '0');
}
void catalogGuard(const Snapshot &s) {
    require(s.activeScenario().isEmpty(),
            "Complete el escenario activo antes de editar catálogos o publicar reglas.");
}
void audit(Snapshot &s, const QString &operation, const QString &subject, const QString &kind,
           const QString &outcome, int attempts) {
    s.operations.push_back({operation, subject, kind, outcome, attempts, attempts - 1, s.tick});
    for (int n = 1; n <= attempts; ++n)
        s.attempts.push_back({operation, subject, kind, n == attempts ? outcome : "STORAGE_CONFLICT", n,
                              s.tick, n != attempts});
}
} // namespace
Result Service::audited(const QString &kind, const QString &subject, int limit,
                        const std::function<Result(Snapshot &)> &action) {
    QString operation = QUuid::createUuid().toString(QUuid::WithoutBraces);
    for (int n = 1;; ++n) {
        try {
            return repository.transact([&](Snapshot &s) {
                auto result = action(s);
                audit(s, operation, subject.isEmpty() ? result.id : subject, kind, result.outcome, n);
                return result;
            });
        } catch (const StorageConflict &) {
            if (n >= limit)
                throw;
        } catch (const ValidationError &e) {
            QString message = QString::fromUtf8(e.what());
            repository.transact([&](Snapshot &s) {
                audit(s, operation, subject, kind, "REJECTED: " + message, n);
                return Result{};
            });
            throw;
        }
    }
}
Result Service::registerEmergency(const QString &node, const QString &category, const QString &description) {
    return audited("REGISTER", {}, 1, [&](Snapshot &s) {
        s.nodeName(node);
        require(description.trimmed().size() <= 500, "Descripción demasiado extensa.");
        auto &v = s.rules.at(s.activeRule());
        auto r = v.entries.find(category);
        require(r != v.entries.end(), "Categoría inválida.");
        Emergency::Data d;
        d.id = nextId("EMG-", s.nextEmergency, 5);
        d.node = node;
        d.category = category;
        d.description = description.trimmed();
        d.registered = s.tick;
        d.ruleVersion = v.id;
        d.priority = r->second.priority;
        d.equipment = r->second.equipment;
        s.emergencies.emplace(d.id, Emergency(d));
        return Result{"Emergencia registrada y clasificada.", d.id, "REGISTERED"};
    });
}
Result Service::saveAmbulance(const QString &id, const QString &node, Equipment equipment) {
    return audited("AMBULANCE", id, 1, [&](Snapshot &s) {
        catalogGuard(s);
        s.nodeName(node);
        QString key = id;
        if (key.isEmpty()) {
            key = nextId("AMB-", s.nextAmbulance, 2);
            s.ambulances.emplace(key, Ambulance({key, node, {}, equipment}));
        } else
            find(s.ambulances, key, "Ambulancia").configure(equipment, node);
        return Result{"Ambulancia guardada.", key, "SAVED"};
    });
}
Result Service::saveHospital(const QString &id, const QString &name, const QString &node, int capacity,
                             bool enabled) {
    return audited("HOSPITAL", id, 1, [&](Snapshot &s) {
        catalogGuard(s);
        s.nodeName(node);
        require(capacity >= 0 && capacity <= 100000, "Capacidad fuera de rango.");
        QString key = id;
        if (key.isEmpty()) {
            key = nextId("HOSP-", s.nextHospital, 2);
            Hospital h({key, name.trimmed(), node, capacity, 0, 0, enabled});
            h.configure(name, node, capacity, enabled);
            s.hospitals.emplace(key, h);
        } else
            find(s.hospitals, key, "Hospital").configure(name, node, capacity, enabled);
        return Result{"Hospital guardado.", key, "SAVED"};
    });
}
Result Service::assign(Snapshot &s, const QString &id, const QString &selected) {
    auto &e = find(s.emergencies, id, "Emergencia");
    require(e.data().state == EmergencyState::Registered ||
                e.data().state == EmergencyState::WaitingAmbulance,
            "La emergencia ya fue asignada o completada.");
    auto candidates = eligibleAmbulances(s, e);
    if (candidates.isEmpty()) {
        require(selected.isEmpty(), "La unidad seleccionada ya no es elegible.");
        bool route = false, equipped = false;
        for (const auto &[aid, a] : s.ambulances) {
            Q_UNUSED(aid);
            if (a.data().equipment == Equipment::Specialized || e.data().equipment == Equipment::Basic) {
                equipped = true;
                if (s.route(a.data().node, e.data().node).exists)
                    route = true;
            }
        }
        QString reason = !equipped ? "NO_COMPATIBLE_EQUIPMENT"
                         : !route  ? "NO_ROUTE"
                                   : "NO_AVAILABLE_AMBULANCE";
        e.waitAmbulance(s.tick, reason);
        return {"Emergencia en cola de ambulancias: " + reason, id, reason};
    }
    auto chosen = candidates.begin();
    if (!selected.isEmpty()) {
        chosen = std::find_if(candidates.begin(), candidates.end(),
                              [&](const Candidate &c) { return c.id == selected; });
        require(chosen != candidates.end(), "La unidad seleccionada ya no es elegible (equipamiento, reserva "
                                            "de especializadas, ruta o disponibilidad).");
    }
    auto &a = s.ambulances.at(chosen->id);
    a.assign(id);
    e.assign(chosen->id, chosen->route, s.tick);
    return {"Ambulancia " + chosen->id + " asignada a " + id + ".", id, "ASSIGNED"};
}
Result Service::dispatch(const QString &id, const QString &ambulance) {
    return audited(ambulance.isEmpty() ? "AUTO_DISPATCH" : "SUPERVISED_DISPATCH", id,
                   ambulance.isEmpty() ? 4 : 1, [&](Snapshot &s) { return assign(s, id, ambulance); });
}
Result Service::reserve(Snapshot &s, const QString &id) {
    auto &e = find(s.emergencies, id, "Emergencia");
    auto candidates = eligibleHospitals(s, e);
    if (candidates.isEmpty()) {
        bool route = false;
        for (const auto &[hid, h] : s.hospitals) {
            Q_UNUSED(hid);
            if (h.data().enabled && s.route(e.data().node, h.data().node).exists)
                route = true;
        }
        QString outcome = route ? "NO_HOSPITAL_CAPACITY" : "NO_HOSPITAL_ROUTE";
        e.waitHospital(s.tick, outcome);
        return {"Emergencia en cola hospitalaria: " + outcome, id, outcome};
    }
    auto c = candidates.first();
    s.hospitals.at(c.id).reserve();
    Reservation r;
    r.id = nextId("RES-", s.nextReservation, 5);
    r.emergency = id;
    r.hospital = c.id;
    r.reserved = s.tick;
    s.reservations.emplace(r.id, r);
    e.transportTo(c.id, c.route, s.tick);
    s.ambulances.at(e.data().ambulance).transport();
    return {"Plaza reservada en " + c.id + ". Inició el traslado.", id, "IN_TRANSPORT"};
}
Result Service::arrival(Snapshot &s, const QString &id) {
    auto &e = find(s.emergencies, id, "Emergencia");
    e.arrive(s.tick);
    s.ambulances.at(e.data().ambulance).arrive(e.data().node);
    return reserve(s, id);
}
Result Service::arrive(const QString &id) {
    return audited("ARRIVAL_RESERVATION", id, 3, [&](Snapshot &s) { return arrival(s, id); });
}
Result Service::delivery(Snapshot &s, const QString &id) {
    auto &e = find(s.emergencies, id, "Emergencia");
    if (e.data().state == EmergencyState::Completed)
        return {"La entrega ya estaba registrada.", id, "ALREADY_COMPLETED"};
    require(e.data().state == EmergencyState::InTransport, "La emergencia no está en traslado.");
    auto it = std::find_if(s.reservations.begin(), s.reservations.end(), [&](const auto &p) {
        return p.second.emergency == id && p.second.status == "RESERVED";
    });
    require(it != s.reservations.end(), "No se encontró la reserva.");
    auto &r = it->second;
    auto &h = s.hospitals.at(r.hospital);
    h.occupy();
    r.status = "OCCUPIED";
    r.occupied = s.tick;
    e.complete(s.tick);
    QString released = e.data().ambulance;
    s.ambulances.at(released).release(h.data().node);
    ambulanceQueues(s, released);
    return {"Paciente entregado; ambulancia liberada. La cama permanece ocupada.", id, "COMPLETED"};
}
Result Service::deliver(const QString &id) {
    return audited("DELIVERY", id, 3, [&](Snapshot &s) { return delivery(s, id); });
}
Result Service::release(Snapshot &s, const QString &id) {
    auto &r = find(s.reservations, id, "Reserva");
    if (r.status == "DISCHARGED")
        return {"El alta ya estaba registrada.", id, "ALREADY_DISCHARGED"};
    require(r.status == "OCCUPIED", "Solo se da de alta una plaza ocupada.");
    s.hospitals.at(r.hospital).discharge();
    s.emergencies.at(r.emergency).discharge(s.tick);
    r.status = "DISCHARGED";
    r.discharged = s.tick;
    hospitalQueues(s);
    return {"Alta registrada; plaza liberada.", id, "DISCHARGED"};
}
Result Service::discharge(const QString &id) {
    return audited("DISCHARGE", id, 3, [&](Snapshot &s) { return release(s, id); });
}
int Service::ambulanceQueues(Snapshot &s, const QString &only) {
    int assigned = 0;
    for (auto &[aid, a] : s.ambulances) {
        if ((!only.isEmpty() && aid != only) || a.data().state != AmbulanceState::Available)
            continue;
        auto waiting = ambulanceQueue(s);
        QString selected;
        // Una especializada atiende primero el grupo especializado. FIFO dentro de cada grupo.
        QVector<Equipment> groups = a.data().equipment == Equipment::Specialized
                                        ? QVector<Equipment>{Equipment::Specialized, Equipment::Basic}
                                        : QVector<Equipment>{Equipment::Basic};
        for (auto group : groups) {
            for (const auto &id : waiting) {
                const auto &e = s.emergencies.at(id);
                if (e.data().equipment != group)
                    continue;
                if (s.route(a.data().node, e.data().node).exists) {
                    selected = id;
                    break;
                }
            }
            if (!selected.isEmpty())
                break;
        }
        if (selected.isEmpty())
            continue;
        auto &e = s.emergencies.at(selected);
        // La selección FIFO no sustituye la preservación del conjunto elegible.
        auto candidates = eligibleAmbulances(s, e);
        if (candidates.isEmpty())
            continue;
        auto chosen = std::find_if(candidates.begin(), candidates.end(),
                                   [&](const Candidate &c) { return c.id == aid; });
        if (chosen == candidates.end())
            chosen = candidates.begin();
        auto &target = s.ambulances.at(chosen->id);
        target.assign(selected);
        e.assign(chosen->id, chosen->route, s.tick);
        ++assigned;
        audit(s, QUuid::createUuid().toString(QUuid::WithoutBraces), selected, "QUEUE_DISPATCH", "ASSIGNED",
              1);
    }
    return assigned;
}
int Service::hospitalQueues(Snapshot &s) {
    int reserved = 0;
    for (const auto &id : hospitalQueue(s)) {
        auto result = reserve(s, id);
        reserved += result.outcome == "IN_TRANSPORT";
        audit(s, QUuid::createUuid().toString(QUuid::WithoutBraces), id, "QUEUE_RESERVATION", result.outcome,
              1);
    }
    return reserved;
}
Result Service::queues(Snapshot &s) {
    int assigned = ambulanceQueues(s), reserved = hospitalQueues(s);
    return {QString("Colas evaluadas: %1 asignaciones y %2 reservas.").arg(assigned).arg(reserved),
            {},
            "QUEUES_EVALUATED"};
}
Result Service::evaluateQueues() {
    return audited("QUEUE_EVALUATION", {}, 4, [&](Snapshot &s) { return queues(s); });
}
Result Service::advanceClock(Tick amount) {
    return audited("CLOCK", {}, 1, [&](Snapshot &s) {
        require(amount > 0 && amount <= 1000000 && s.tick <= std::numeric_limits<Tick>::max() - amount,
                "Incremento de reloj inválido.");
        s.tick += amount;
        return Result{"Reloj global actualizado.", {}, "CLOCK_ADVANCED"};
    });
}
Result Service::publishRules(const QString &name, const std::map<QString, Rule> &entries) {
    return audited("RULE_PUBLICATION", {}, 1, [&](Snapshot &s) {
        catalogGuard(s);
        require(!name.trimmed().isEmpty() && name.size() <= 120,
                "Indique un nombre de versión (hasta 120 caracteres).");
        require(entries.size() == 4, "Se requieren cuatro categorías.");
        for (auto key : {"INC-A", "INC-B", "INC-C", "INC-D"}) {
            require(entries.count(key), "Falta una categoría.");
            require(QStringList{"HIGH", "MEDIUM", "LOW"}.contains(entries.at(key).priority),
                    "Prioridad inválida.");
        }
        for (auto &[id, v] : s.rules) {
            Q_UNUSED(id);
            v.active = false;
        }
        RuleVersion v;
        v.id = QString("RUL-V%1").arg(s.rules.size() + 1, 2, 10, QChar('0'));
        v.name = name.trimmed();
        v.active = true;
        v.entries = entries;
        s.rules.emplace(v.id, v);
        return Result{"Nueva versión publicada. Las emergencias previas conservan su clasificación.", v.id,
                      "RULES_PUBLISHED"};
    });
}
Result Service::createScenario(const QString &name) {
    return audited("SCENARIO", {}, 1, [&](Snapshot &s) {
        require(s.activeScenario().isEmpty(), "Ya existe un escenario activo.");
        require(!name.trimmed().isEmpty() && name.size() <= 120, "Indique un nombre válido.");
        Scenario sc;
        sc.id = QString("SCN-%1").arg(s.scenarios.size() + 1, 3, 10, QChar('0'));
        sc.name = name.trimmed();
        s.scenarios.emplace(sc.id, sc);
        return Result{"Escenario creado; reloj local 0.", sc.id, "SCENARIO_CREATED"};
    });
}
Result Service::schedule(const QString &id, EventType type, Tick at, const QString &subject,
                         const QString &description) {
    return audited("EVENT_SCHEDULE", id, 1, [&](Snapshot &s) {
        auto &sc = find(s.scenarios, id, "Escenario");
        require(sc.status == "ACTIVE", "El escenario no está activo.");
        require(at >= sc.clock && at <= 1000000000,
                "El evento no puede estar en el pasado o fuera de rango.");
        int pending = 0;
        for (const auto &[eid, e] : s.events) {
            Q_UNUSED(eid);
            pending += e.scenario == id && e.status == "PENDING";
        }
        require(pending < 64, "Máximo de 64 eventos pendientes por escenario.");
        require(description.size() <= 500 && subject.size() <= 120, "Evento demasiado extenso.");
        Event e;
        e.sequence = s.nextEvent;
        e.id = nextId("EVT-", s.nextEvent, 5);
        e.scenario = id;
        e.type = type;
        e.at = at;
        e.subject = subject.trimmed();
        e.description = description.trimmed();
        s.events.emplace(e.id, e);
        return Result{"Evento programado.", e.id, "EVENT_SCHEDULED"};
    });
}
Result Service::advanceScenario(const QString &id) {
    return audited("EVENT_EXECUTION", id, 4, [&](Snapshot &s) {
        auto &sc = find(s.scenarios, id, "Escenario");
        require(sc.status == "ACTIVE", "El escenario no está activo.");
        Event *next = nullptr;
        for (auto &[eid, e] : s.events) {
            Q_UNUSED(eid);
            if (e.scenario != id || e.status != "PENDING")
                continue;
            if (!next || std::tie(e.at, e.type, e.sequence) < std::tie(next->at, next->type, next->sequence))
                next = &e;
        }
        require(next, "No hay eventos pendientes.");
        QString eventId = next->id;
        sc.clock = next->at;
        s.tick = std::max(s.tick, next->at);
        auto before = s;
        QString note;
        bool success = true;
        try {
            switch (next->type) {
            case EventType::AmbulanceArrival:
                note = arrival(s, next->subject).message;
                break;
            case EventType::QueueEvaluation:
                note = queues(s).message;
                break;
            case EventType::EmergencyRegistration:
                require(s.emergencies.count(next->subject),
                        "El marcador requiere una emergencia ya registrada.");
                note = "Marcador de registro observado; no se duplica la emergencia.";
                break;
            case EventType::ResourceRelease:
                if (next->subject.startsWith("RES-"))
                    note = release(s, next->subject).message;
                else if (next->subject.startsWith("EMG-"))
                    note = delivery(s, next->subject).message;
                else if (next->subject.startsWith("AMB-")) {
                    find(s.ambulances, next->subject, "Ambulancia");
                    note = QString("%1 asignaciones al evaluar la unidad.")
                               .arg(ambulanceQueues(s, next->subject));
                } else if (next->subject.startsWith("HOSP-")) {
                    find(s.hospitals, next->subject, "Hospital");
                    note = QString("%1 reservas al evaluar hospitales.").arg(hospitalQueues(s));
                } else
                    throw ValidationError("Recurso inválido: use EMG-, RES-, AMB- o HOSP-.");
                break;
            }
        } catch (const ValidationError &e) {
            s = before;
            success = false;
            note = QString::fromUtf8(e.what());
        }
        auto &e = s.events.at(eventId);
        e.status = success ? "EXECUTED" : "FAILED";
        e.note = note;
        return Result{e.id + ": " + note, e.id, e.status};
    });
}
Result Service::completeScenario(const QString &id) {
    return audited("SCENARIO_COMPLETE", id, 1, [&](Snapshot &s) {
        auto &sc = find(s.scenarios, id, "Escenario");
        require(sc.status == "ACTIVE", "El escenario no está activo.");
        for (auto &[eid, e] : s.events) {
            Q_UNUSED(eid);
            if (e.scenario == id && e.status == "PENDING") {
                e.status = "CANCELLED";
                e.note = "Escenario completado antes de ejecutar este evento.";
            }
        }
        sc.status = "COMPLETED";
        return Result{"Escenario completado; eventos pendientes cancelados explícitamente.", id,
                      "SCENARIO_COMPLETED"};
    });
}
} // namespace are
