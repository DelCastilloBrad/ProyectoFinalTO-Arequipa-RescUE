#include "domain/Domain.h"
namespace are {
namespace {
struct Duration {
    double sum = 0;
    int closed = 0, open = 0;
    void add(Tick start, Tick end, Tick now) {
        if (start == Unset)
            return;
        if (end == Unset) {
            ++open;
            return;
        }
        sum += end - start;
        ++closed;
        Q_UNUSED(now);
    }
    QString value() const {
        return closed ? QString::number(sum / closed, 'f', 2) + " ticks" : "Sin cierres";
    }
};
QString mark(Tick t) {
    return t == Unset ? QString{} : QString::number(t);
}
QString csvCell(QString text) {
    if (!text.isEmpty() && QString("=+-@\t\r").contains(text.front()))
        text.prepend('\'');
    text.replace('"', "\"\"");
    return '"' + text + '"';
}
} // namespace
QVector<Metric> calculateMetrics(const Snapshot &s) {
    Duration wait, response, care, hospital;
    int completed = 0;
    double busy = 0;
    for (const auto &[id, e] : s.emergencies) {
        Q_UNUSED(id);
        auto &d = e.data();
        wait.add(d.queued == Unset ? d.registered : d.queued, d.assigned, s.tick);
        response.add(d.registered, d.incident, s.tick);
        care.add(d.incident, d.completed, s.tick);
        if (d.transport != Unset)
            hospital.add(d.hospitalQueued == Unset ? d.transport : d.hospitalQueued, d.transport, s.tick);
        else if (d.state == EmergencyState::WaitingHospital)
            hospital.add(d.hospitalQueued, Unset, s.tick);
        completed += d.state == EmergencyState::Completed;
        if (d.assigned != Unset)
            busy += (d.completed == Unset ? s.tick : d.completed) - d.assigned;
    }
    int conflicts = 0, retries = 0, dispatch = 0;
    for (const auto &o : s.operations)
        if (o.kind == "AUTO_DISPATCH" || o.kind == "SUPERVISED_DISPATCH" || o.kind == "ARRIVAL_RESERVATION" ||
            o.kind == "QUEUE_DISPATCH" || o.kind == "QUEUE_RESERVATION") {
            conflicts += o.retries;
            retries += o.retries;
            ++dispatch;
        }
    QVector<Metric> m;
    m << Metric{"MET-01",
                "Espera de ambulancia",
                wait.value(),
                "Promedio cerrado: asignación − entrada en cola (o registro). Abiertas: " +
                    QString::number(wait.open),
                wait.closed,
                wait.open};
    m << Metric{"MET-02",         "Tiempo de respuesta",
                response.value(), "Llegada al incidente − registro; solo llegadas registradas.",
                response.closed,  response.open};
    m << Metric{"MET-03",     "Tiempo de atención",
                care.value(), "Entrega − llegada al incidente; incluye espera hospitalaria.",
                care.closed,  care.open};
    m << Metric{
        "MET-04",
        "Atenciones completadas",
        QString::number(completed),
        QString("%1 activas / %2 totales").arg(s.emergencies.size() - completed).arg(s.emergencies.size()),
        completed,
        int(s.emergencies.size()) - completed};
    QString utilization =
        (s.tick > 0 && !s.ambulances.empty())
            ? QString::number(100.0 * busy / (double(s.tick) * s.ambulances.size()), 'f', 2) + " %"
            : "Sin horizonte";
    m << Metric{
        "MET-05",
        "Utilización de flota",
        utilization,
        "Suma de ticks ocupados / (reloj global × ambulancias actuales). Incluye asignaciones abiertas.",
        0,
        0};
    m << Metric{"MET-06",
                "Conflictos y reintentos",
                QString::number(conflicts) + " / " + QString::number(retries),
                QString("%1 operaciones de despacho/reserva; conflictos transitorios que terminaron "
                        "persistidos. Fallos terminales se informan al usuario.")
                    .arg(dispatch),
                dispatch,
                0};
    m << Metric{"MET-07",
                "Espera de hospital",
                hospital.value(),
                "Inicio de traslado − entrada en cola hospitalaria; las reservas directas aportan cero.",
                hospital.closed,
                hospital.open};
    return m;
}
QByteArray traceCsv(const Snapshot &s, const QString &state, const QString &priority, Tick from, Tick to) {
    QStringList lines;
    QStringList headers = {"emergency_id",
                           "state",
                           "priority",
                           "category",
                           "rule_version_id",
                           "assigned_ambulance_id",
                           "hospital_id",
                           "last_outcome_reason",
                           "registered_at_t",
                           "queue_entered_at_t",
                           "assigned_at_t",
                           "at_incident_at_t",
                           "hospital_queue_entered_at_t",
                           "in_transport_at_t",
                           "completed_at_t",
                           "discharged_at_t",
                           "final_operations_count",
                           "attempt_logs_count"};
    QStringList h;
    for (auto &x : headers)
        h << csvCell(x);
    lines << h.join(',');
    for (const auto &[id, e] : s.emergencies) {
        auto &d = e.data();
        if (!state.isEmpty() && code(d.state) != state)
            continue;
        if (!priority.isEmpty() && d.priority != priority)
            continue;
        if (from != Unset && d.registered < from)
            continue;
        if (to != Unset && d.registered > to)
            continue;
        int operationCount = 0, attemptCount = 0;
        for (const auto &o : s.operations)
            operationCount += o.emergency == id;
        for (const auto &a : s.attempts)
            attemptCount += a.emergency == id;
        QStringList row = {id,
                           code(d.state),
                           d.priority,
                           d.category,
                           d.ruleVersion,
                           d.ambulance,
                           d.hospital,
                           d.lastOutcome,
                           mark(d.registered),
                           mark(d.queued),
                           mark(d.assigned),
                           mark(d.incident),
                           mark(d.hospitalQueued),
                           mark(d.transport),
                           mark(d.completed),
                           mark(d.discharged),
                           QString::number(operationCount),
                           QString::number(attemptCount)};
        QStringList escaped;
        for (auto &cell : row)
            escaped << csvCell(cell);
        lines << escaped.join(',');
    }
    return QByteArray("\xEF\xBB\xBF") + (lines.join("\r\n") + "\r\n").toUtf8();
}
} // namespace are
