#include "application/Verification.h"
#include "application/Service.h"
#include "infrastructure/SqliteRepository.h"
#include <QJsonDocument>
#include <QTemporaryDir>
#include <QTextStream>
#include <atomic>
#include <future>
#include <thread>
namespace are {
int verify() {
    QTextStream out(stdout);
    int passed = 0, failed = 0;
    auto check = [&](const QString &name, const std::function<void()> &test) {
        try {
            test();
            ++passed;
            out << "OK  " << name << Qt::endl;
        } catch (const std::exception &e) {
            ++failed;
            out << "FAIL " << name << ": " << e.what() << Qt::endl;
        }
    };
    auto expect = [](bool value) { require(value, "Resultado inesperado."); };
    auto rejects = [&](const std::function<void()> &action) {
        bool rejected = false;
        try {
            action();
        } catch (const ValidationError &) {
            rejected = true;
        }
        expect(rejected);
    };
    QTemporaryDir dir;
    require(dir.isValid(), "No se pudo crear carpeta temporal.");
    check("Dijkstra: costo, desempate, origen=destino y nodo aislado", [&] {
        auto s = Snapshot::demo();
        expect(s.route("N01", "N06").cost == 5);
        expect(s.route("N10", "N10").cost == 0);
        expect(!s.route("N01", "N10").exists);
        expect(s.route("N01", "N03").nodes == QStringList({"N01", "N02", "N03"}));
    });
    check("Serialización completa sin pérdida", [&] {
        auto s = Snapshot::demo();
        auto bytes = QJsonDocument(s.toJson()).toJson();
        expect(QJsonDocument(Snapshot::fromJson(s.toJson()).toJson()).toJson() == bytes);
    });
    check("Esquema desconocido se rechaza", [&] {
        auto j = Snapshot::demo().toJson();
        j["schema"] = 99;
        rejects([&] { Snapshot::fromJson(j); });
    });
    check("Preservación de especializadas y compatibilidad", [&] {
        auto s = Snapshot::demo();
        auto c = eligibleAmbulances(s, s.emergencies.at("EMG-00002"));
        expect(c.size() == 2 && c.first().id == "AMB-03");
        for (auto &a : c)
            expect(s.ambulances.at(a.id).data().equipment == Equipment::Basic);
        for (auto &a : eligibleAmbulances(s, s.emergencies.at("EMG-00001")))
            expect(s.ambulances.at(a.id).data().equipment == Equipment::Specialized);
    });
    check("Flujo completo, reloj, rutas, entrega e idempotencia", [&] {
        SqliteRepository r(dir.path() + "/flow.db");
        Service s(r);
        s.dispatch("EMG-00001");
        s.advanceClock(2);
        s.arrive("EMG-00001");
        s.advanceClock(3);
        s.deliver("EMG-00001");
        s.deliver("EMG-00001");
        auto state = s.snapshot();
        auto &d = state.emergencies.at("EMG-00001").data();
        expect(d.state == EmergencyState::Completed && d.incident == 2 && d.completed == 5 && d.legA.exists &&
               d.legB.exists);
        expect(state.ambulances.at(d.ambulance).data().state == AmbulanceState::Available);
        expect(state.hospitals.at(d.hospital).data().occupied == 1);
        s.discharge("RES-00001");
        s.discharge("RES-00001");
        expect(s.snapshot().hospitals.at(d.hospital).data().occupied == 0);
        expect(s.snapshot().reservations.at("RES-00001").status == "DISCHARGED");
        expect(calculateMetrics(s.snapshot()).at(1).value == "2.00 ticks");
        SqliteRepository reopened(dir.path() + "/flow.db");
        expect(reopened.load().tick == 5);
    });
    check("Selección supervisada inválida no cambia recursos y queda auditada", [&] {
        SqliteRepository r(dir.path() + "/supervised.db");
        Service s(r);
        rejects([&] { s.dispatch("EMG-00001", "AMB-02"); });
        auto state = s.snapshot();
        expect(state.emergencies.at("EMG-00001").data().state == EmergencyState::Registered);
        expect(state.operations.size() == 1 && state.operations.first().result.startsWith("REJECTED"));
    });
    check("Sin ruta ingresa a cola y conserva tick FIFO", [&] {
        SqliteRepository r(dir.path() + "/queue.db");
        Service s(r);
        s.dispatch("EMG-00003");
        s.advanceClock(4);
        s.evaluateQueues();
        auto state = s.snapshot();
        expect(state.emergencies.at("EMG-00003").data().queued == 0);
        expect(ambulanceQueue(state) == QVector<QString>{"EMG-00003"});
        expect(state.emergencies.at("EMG-00003").data().lastOutcome == "NO_ROUTE");
    });
    check("Cola FIFO y reserva de última cama tras alta", [&] {
        SqliteRepository r(dir.path() + "/hospital.db", false);
        Service s(r);
        s.saveAmbulance({}, "N01", Equipment::Basic);
        s.saveAmbulance({}, "N01", Equipment::Basic);
        s.saveHospital({}, "Único hospital", "N01", 1, true);
        auto e1 = s.registerEmergency("N01", "INC-B", {}).id, e2 = s.registerEmergency("N01", "INC-B", {}).id;
        s.dispatch(e1);
        s.dispatch(e2);
        s.arrive(e1);
        s.arrive(e2);
        expect(s.snapshot().emergencies.at(e2).data().state == EmergencyState::WaitingHospital);
        s.deliver(e1);
        s.advanceClock(2);
        s.discharge("RES-00001");
        expect(s.snapshot().emergencies.at(e2).data().state == EmergencyState::InTransport);
        s.evaluateQueues();
        auto state = s.snapshot();
        expect(state.emergencies.at(e2).data().state == EmergencyState::InTransport);
        expect(state.hospitals.at("HOSP-01").available() == 0);
        expect(calculateMetrics(state).last().value == "1.00 ticks");
        state.validate();
    });
    check("Concurrencia: una ambulancia, dos solicitudes", [&] {
        SqliteRepository r(dir.path() + "/race-a.db", false);
        Service s(r);
        s.saveAmbulance({}, "N01", Equipment::Basic);
        auto a = s.registerEmergency("N01", "INC-B", {}).id, b = s.registerEmergency("N01", "INC-B", {}).id;
        std::atomic<bool> go{false};
        auto fn = [&](QString id) {
            while (!go.load())
                std::this_thread::yield();
            Service worker(r);
            return worker.dispatch(id).outcome;
        };
        auto first = std::async(std::launch::async, fn, a), second = std::async(std::launch::async, fn, b);
        go = true;
        auto x = first.get(), y = second.get();
        expect((x == "ASSIGNED") + (y == "ASSIGNED") == 1);
        auto state = r.load();
        state.validate();
        expect(ambulanceQueue(state).size() == 1);
    });
    check("Concurrencia: dos reservas sobre una cama", [&] {
        SqliteRepository r(dir.path() + "/race-h.db", false);
        Service s(r);
        for (int i = 0; i < 2; ++i)
            s.saveAmbulance({}, "N01", Equipment::Basic);
        s.saveHospital({}, "Una cama", "N01", 1, true);
        auto a = s.registerEmergency("N01", "INC-B", {}).id, b = s.registerEmergency("N01", "INC-B", {}).id;
        s.dispatch(a);
        s.dispatch(b);
        auto fn = [&](QString id) {
            Service worker(r);
            return worker.arrive(id).outcome;
        };
        auto first = std::async(std::launch::async, fn, a), second = std::async(std::launch::async, fn, b);
        auto x = first.get(), y = second.get();
        expect((x == "IN_TRANSPORT") + (y == "IN_TRANSPORT") == 1);
        auto state = r.load();
        state.validate();
        expect(state.hospitals.at("HOSP-01").data().reserved == 1 && hospitalQueue(state).size() == 1);
    });
    check("Cola preserva especializada para su grupo aunque BASIC ingresó antes", [&] {
        SqliteRepository r(dir.path() + "/group.db", false);
        Service service(r);
        auto basic = service.registerEmergency("N01", "INC-B", {}).id;
        service.dispatch(basic);
        service.advanceClock(1);
        auto special = service.registerEmergency("N01", "INC-A", {}).id;
        service.dispatch(special);
        service.saveAmbulance({}, "N01", Equipment::Specialized);
        service.evaluateQueues();
        auto state = service.snapshot();
        expect(state.emergencies.at(special).data().state == EmergencyState::Assigned);
        expect(state.emergencies.at(basic).data().state == EmergencyState::WaitingAmbulance);
    });
    check("Cola usa básica alcanzable aunque especializada tenga ID menor", [&] {
        SqliteRepository r(dir.path() + "/basic-preserve.db", false);
        Service service(r);
        auto id = service.registerEmergency("N01", "INC-B", {}).id;
        service.dispatch(id);
        service.saveAmbulance({}, "N01", Equipment::Specialized);
        service.saveAmbulance({}, "N01", Equipment::Basic);
        service.evaluateQueues();
        auto state = service.snapshot();
        expect(state.emergencies.at(id).data().ambulance == "AMB-02");
        expect(state.ambulances.at("AMB-01").data().state == AmbulanceState::Available);
    });
    check("Entrega reevalúa automáticamente la ambulancia liberada", [&] {
        SqliteRepository r(dir.path() + "/release.db", false);
        Service service(r);
        service.saveAmbulance({}, "N01", Equipment::Basic);
        service.saveHospital({}, "Hospital", "N01", 2, true);
        auto first = service.registerEmergency("N01", "INC-B", {}).id,
             second = service.registerEmergency("N01", "INC-B", {}).id;
        service.dispatch(first);
        service.dispatch(second);
        service.arrive(first);
        service.deliver(first);
        auto state = service.snapshot();
        expect(state.emergencies.at(second).data().state == EmergencyState::Assigned);
        expect(state.ambulances.at("AMB-01").data().emergency == second);
    });
    check("Rollback revierte modificaciones parciales", [&] {
        SqliteRepository r(dir.path() + "/rollback.db");
        auto before = QJsonDocument(r.load().toJson()).toJson();
        rejects([&] {
            r.transact([](Snapshot &s) -> Result {
                s.tick = 100;
                throw ValidationError("Error inducido.");
            });
        });
        expect(QJsonDocument(r.load().toJson()).toJson() == before);
    });
    check("Guardas de catálogo y capacidad comprometida", [&] {
        SqliteRepository r(dir.path() + "/guard.db");
        Service s(r);
        s.dispatch("EMG-00001");
        rejects([&] { s.saveAmbulance("AMB-01", "N02", Equipment::Basic); });
        s.arrive("EMG-00001");
        auto state = s.snapshot();
        auto hid = state.emergencies.at("EMG-00001").data().hospital;
        rejects([&] { s.saveHospital(hid, "Hospital", "N05", 0, true); });
        s.createScenario("Guardas");
        rejects([&] { s.saveHospital({}, "Hospital", "N01", 2, true); });
    });
    check("Reglas nuevas no reescriben clasificación histórica", [&] {
        SqliteRepository r(dir.path() + "/rules.db");
        Service s(r);
        auto entries = s.snapshot().rules.at("RUL-V01").entries;
        entries.at("INC-A") = {"LOW", Equipment::Basic};
        s.publishRules("Segunda versión", entries);
        auto id = s.registerEmergency("N01", "INC-A", {}).id;
        auto state = s.snapshot();
        expect(state.emergencies.at(id).data().priority == "LOW");
        expect(state.emergencies.at("EMG-00001").data().priority == "HIGH");
    });
    check("Eventos: orden, fallo atómico, reloj persistido y cancelación", [&] {
        SqliteRepository r(dir.path() + "/events.db");
        Service s(r);
        auto id = s.createScenario("Orden").id;
        auto marker = s.schedule(id, EventType::EmergencyRegistration, 2, "EMG-00001", {}).id;
        auto bad = s.schedule(id, EventType::ResourceRelease, 2, "EMG-00001", {}).id;
        s.advanceScenario(id);
        auto state = s.snapshot();
        expect(state.events.at(bad).status == "FAILED" && state.events.at(marker).status == "PENDING" &&
               state.tick == 2);
        expect(state.emergencies.at("EMG-00001").data().state == EmergencyState::Registered);
        s.advanceScenario(id);
        expect(s.snapshot().events.at(marker).status == "EXECUTED");
        s.schedule(id, EventType::QueueEvaluation, 3, {}, {});
        s.completeScenario(id);
        expect(s.snapshot().events.rbegin()->second.status == "CANCELLED");
    });
    check("CSV: BOM, 18 columnas y filtros", [&] {
        auto state = Snapshot::demo();
        auto csv = traceCsv(state, "REGISTERED", "HIGH", 0, 0);
        expect(csv.startsWith(QByteArray("\xEF\xBB\xBF")));
        auto lines = csv.split('\n');
        expect(lines.size() == 3);
        expect(lines[0].count(',') == 17);
        expect(lines[1].contains("EMG-00001"));
        expect(!csv.contains("EMG-00002"));
    });
    out << "RESULTADO " << passed << " correctas, " << failed << " fallidas" << Qt::endl;
    return failed ? 1 : 0;
}
} // namespace are
