#include "presentation/MainWindow.h"
#include <QtWidgets>
#include <algorithm>
#include <cstdio>
namespace are {
namespace {
QString tickText(Tick t) {
    return t == Unset ? QStringLiteral("—") : QString::number(t);
}
QString routeText(const Route &r) {
    return r.exists ? r.nodes.join(" → ") + QString("  |  costo %1  |  tick %2").arg(r.cost).arg(r.at)
                    : QStringLiteral("Sin recorrido registrado");
}
QPushButton *button(QVBoxLayout *l, const QString &text, const std::function<void()> &fn) {
    auto *b = new QPushButton(text);
    QObject::connect(b, &QPushButton::clicked, b, fn);
    l->addWidget(b);
    return b;
}
void actionRow(QVBoxLayout *l, const QVector<QPair<QString, std::function<void()>>> &items) {
    auto *row = new QHBoxLayout;
    for (const auto &i : items) {
        auto *b = new QPushButton(i.first);
        QObject::connect(b, &QPushButton::clicked, b, i.second);
        row->addWidget(b);
    }
    row->addStretch();
    l->addLayout(row);
}
QComboBox *nodes(const Snapshot &s, const QString &selected = {}) {
    auto *c = new QComboBox;
    for (const auto &n : s.nodes)
        c->addItem(n.id + " · " + n.name, n.id);
    if (!selected.isEmpty())
        c->setCurrentIndex(c->findData(selected));
    return c;
}
QComboBox *equipment(Equipment selected = Equipment::Basic) {
    auto *c = new QComboBox;
    c->addItem("Básica", 0);
    c->addItem("Especializada", 1);
    c->setCurrentIndex(int(selected));
    return c;
}
QDialogButtonBox *finish(QDialog &d, QFormLayout *f) {
    auto *b = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel);
    b->button(QDialogButtonBox::Save)->setText("Guardar");
    b->button(QDialogButtonBox::Cancel)->setText("Cancelar");
    QObject::connect(b, &QDialogButtonBox::accepted, &d, &QDialog::accept);
    QObject::connect(b, &QDialogButtonBox::rejected, &d, &QDialog::reject);
    f->addRow(b);
    return b;
}
void setCombo(QComboBox *c, const QVector<QPair<QString, QString>> &items) {
    QString current = c->currentData().toString();
    QSignalBlocker block(c);
    c->clear();
    for (auto &i : items)
        c->addItem(i.first, i.second);
    if (c->findData(current) >= 0)
        c->setCurrentIndex(c->findData(current));
}
class StateChart : public QWidget {
  public:
    QVector<QPair<QString, int>> values;
    explicit StateChart(QWidget *p = nullptr) : QWidget(p) {
        setMinimumHeight(235);
    }

  protected:
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.fillRect(rect(), Qt::white);
        int max = 1;
        for (auto &v : values)
            max = std::max(max, v.second);
        int y = 18;
        for (auto &v : values) {
            p.setPen(QColor("#344054"));
            p.drawText(10, y + 17, v.first);
            int w = int((width() - 230) * double(v.second) / max);
            p.setPen(Qt::NoPen);
            p.setBrush(QColor("#087f8c"));
            p.drawRoundedRect(185, y, std::max(2, w), 22, 4, 4);
            p.setPen(QColor("#102a43"));
            p.drawText(195 + w, y + 17, QString::number(v.second));
            y += 29;
        }
    }
};
} // namespace
QWidget *MainWindow::page(const QString &title, const QString &description) {
    auto *w = new QWidget;
    auto *l = new QVBoxLayout(w);
    l->setContentsMargins(26, 20, 26, 18);
    l->setSpacing(12);
    auto *h = new QLabel(title);
    h->setObjectName("pageTitle");
    l->addWidget(h);
    auto *d = new QLabel(description);
    d->setWordWrap(true);
    d->setObjectName("muted");
    l->addWidget(d);
    pages->addWidget(w);
    pageTitles << title;
    return w;
}
QTableView *MainWindow::table(const QString &key, QWidget *parent) {
    auto *t = new QTableView(parent);
    auto *m = new TableModel(t);
    models[key] = m;
    tables[key] = t;
    t->setModel(m);
    t->setSelectionBehavior(QAbstractItemView::SelectRows);
    t->setSelectionMode(QAbstractItemView::SingleSelection);
    t->setAlternatingRowColors(true);
    t->setShowGrid(false);
    t->verticalHeader()->hide();
    t->horizontalHeader()->setStretchLastSection(true);
    t->horizontalHeader()->setMinimumSectionSize(75);
    t->setEditTriggers(QAbstractItemView::NoEditTriggers);
    t->setMinimumHeight(135);
    return t;
}
QString MainWindow::selected(const QString &key) const {
    return models.value(key)->value(tables.value(key)->currentIndex().row());
}
MainWindow::MainWindow(Controller &c, const QString &db, QWidget *parent)
    : QMainWindow(parent), controller(c), database(db) {
    setWindowTitle("ARE · Arequipa RescUE | Laboratorio 10 · C++ / Qt");
    resize(1480, 940);
    setMinimumSize(1060, 720);
    auto *root = new QWidget;
    auto *layout = new QHBoxLayout(root);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    auto *side = new QWidget;
    side->setObjectName("sidebar");
    side->setFixedWidth(215);
    auto *sl = new QVBoxLayout(side);
    sl->setContentsMargins(16, 24, 16, 20);
    auto *brand = new QLabel("ARE\nArequipa RescUE");
    brand->setObjectName("brand");
    brand->setWordWrap(true);
    sl->addWidget(brand);
    auto *tag = new QLabel("SIMULADOR ACADÉMICO\nC++17 · Qt Widgets");
    tag->setObjectName("sideCaption");
    sl->addWidget(tag);
    sl->addSpacing(22);
    auto *nav = new QListWidget;
    nav->setObjectName("navigation");
    nav->addItems({"Inicio", "Emergencias", "Ambulancias", "Hospitales", "Despacho", "Cola hospitalaria",
                   "Simulación", "Reportes", "Topología", "Reglas de triage"});
    sl->addWidget(nav);
    auto *small = new QLabel("Laboratorio 10\nTecnología de Objetos · UNSA");
    small->setObjectName("sideCaption");
    small->setWordWrap(true);
    sl->addWidget(small);
    layout->addWidget(side);
    auto *content = new QWidget;
    auto *cl = new QVBoxLayout(content);
    cl->setContentsMargins(0, 0, 0, 0);
    auto *bar = new QWidget;
    bar->setObjectName("topbar");
    auto *bl = new QHBoxLayout(bar);
    clockLabel = new QLabel;
    bl->addWidget(clockLabel);
    bl->addStretch();
    auto *advance = new QPushButton("Avanzar 1 tick");
    connect(advance, &QPushButton::clicked, this,
            [&] { controller.run([](Service &s) { return s.advanceClock(1); }); });
    bl->addWidget(advance);
    auto *reload = new QPushButton("Actualizar");
    connect(reload, &QPushButton::clicked, this, [&] { refresh(); });
    bl->addWidget(reload);
    cl->addWidget(bar);
    notice = new QLabel("Listo. Seleccione una fila para ejecutar sus acciones.");
    notice->setWordWrap(true);
    notice->setObjectName("notice");
    cl->addWidget(notice);
    pages = new QStackedWidget;
    cl->addWidget(pages, 1);
    layout->addWidget(content, 1);
    setCentralWidget(root);
    auto *w = page("Centro de operaciones", "Recursos y atenciones del simulador. Los ticks son unidades "
                                            "lógicas; los costos de ruta no son minutos reales.");
    auto *l = qobject_cast<QVBoxLayout *>(w->layout());
    summary = new QLabel;
    summary->setObjectName("summary");
    summary->setWordWrap(true);
    l->addWidget(summary);
    l->addWidget(table("metrics", w), 1);
    chart = new StateChart(w);
    l->addWidget(chart);
    auto *pathLabel = new QLabel("Datos locales: " + database);
    pathLabel->setWordWrap(true);
    pathLabel->setObjectName("muted");
    l->addWidget(pathLabel);
    w = page("Emergencias", "Registro, clasificación histórica y seguimiento de siete estados. La llegada al "
                            "incidente intenta reservar hospital automáticamente.");
    l = qobject_cast<QVBoxLayout *>(w->layout());
    auto *filters = new QHBoxLayout;
    emergencyFilter = new QComboBox;
    emergencyFilter->addItem("Todos los estados", "");
    for (int i = 0; i < 7; ++i)
        emergencyFilter->addItem(label(EmergencyState(i)), code(EmergencyState(i)));
    search = new QLineEdit;
    search->setPlaceholderText("Buscar identificador, categoría, nodo o descripción");
    filters->addWidget(emergencyFilter);
    filters->addWidget(search, 1);
    l->addLayout(filters);
    actionRow(l, {{"Registrar", [&] { emergencyDialog(); }},
                  {"Ver detalle", [&] { detailDialog(); }},
                  {"Llegada al incidente",
                   [&] {
                       auto id = selected("emergencies");
                       controller.run([=](Service &s) { return s.arrive(id); });
                   }},
                  {"Entregar paciente", [&] {
                       auto id = selected("emergencies");
                       controller.run([=](Service &s) { return s.deliver(id); });
                   }}});
    l->addWidget(table("emergencies", w), 1);
    connect(tables["emergencies"], &QTableView::doubleClicked, this, [&] { detailDialog(); });
    connect(emergencyFilter, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [&] { refresh(); });
    connect(search, &QLineEdit::textChanged, this, [&] { refresh(); });
    w = page("Flota de ambulancias", "Una unidad solo puede tener una emergencia activa. Las básicas se "
                                     "prefieren para preservar las especializadas.");
    l = qobject_cast<QVBoxLayout *>(w->layout());
    actionRow(l, {{"Agregar ambulancia", [&] { ambulanceDialog(false); }},
                  {"Editar seleccionada", [&] { ambulanceDialog(true); }}});
    l->addWidget(table("ambulances", w), 1);
    w = page("Capacidad hospitalaria", "Invariante: capacidad = reservadas + ocupadas + disponibles. Una "
                                       "entrega libera la ambulancia; el alta libera la cama.");
    l = qobject_cast<QVBoxLayout *>(w->layout());
    actionRow(l, {{"Agregar hospital", [&] { hospitalDialog(false); }},
                  {"Editar seleccionado", [&] { hospitalDialog(true); }}});
    l->addWidget(table("hospitals", w), 1);
    w = page("Despacho y cola de ambulancias",
             "Elegibilidad por equipamiento, disponibilidad y ruta Dijkstra. La selección supervisada se "
             "vuelve a validar al guardar.");
    l = qobject_cast<QVBoxLayout *>(w->layout());
    dispatchEmergency = new QComboBox;
    l->addWidget(dispatchEmergency);
    connect(dispatchEmergency, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
            [&] { refreshCandidates(); });
    actionRow(l, {{"Despacho automático",
                   [&] {
                       auto id = dispatchEmergency->currentData().toString();
                       controller.run([=](Service &s) { return s.dispatch(id); });
                   }},
                  {"Asignar unidad seleccionada",
                   [&] {
                       auto id = dispatchEmergency->currentData().toString(), a = selected("candidates");
                       if (a.isEmpty()) {
                           notice->setText("Seleccione una ambulancia elegible.");
                           return;
                       }
                       controller.run([=](Service &s) { return s.dispatch(id, a); });
                   }},
                  {"Reevaluar ambas colas",
                   [&] { controller.run([](Service &s) { return s.evaluateQueues(); }); }}});
    l->addWidget(table("candidates", w), 1);
    l->addWidget(new QLabel("Cola FIFO de ambulancias · tick de entrada e identificador"));
    l->addWidget(table("ambulanceQueue", w), 1);
    w = page("Cola hospitalaria y reservas", "La reserva confirma una plaza antes del traslado. Seleccione "
                                             "una reserva ocupada para registrar el alta.");
    l = qobject_cast<QVBoxLayout *>(w->layout());
    actionRow(l, {{"Reevaluar colas", [&] { controller.run([](Service &s) { return s.evaluateQueues(); }); }},
                  {"Alta de reserva seleccionada", [&] {
                       auto id = selected("reservations");
                       controller.run([=](Service &s) { return s.discharge(id); });
                   }}});
    l->addWidget(new QLabel("Emergencias en espera · FIFO"));
    l->addWidget(table("hospitalQueue", w), 1);
    l->addWidget(new QLabel("Historial de reservas y ocupación"));
    l->addWidget(table("reservations", w), 2);
    w = page("Simulación por eventos discretos",
             "Un escenario activo. Orden: tick, liberación, llegada, evaluación de colas, marcador de "
             "registro y secuencia. No se usa tiempo real.");
    l = qobject_cast<QVBoxLayout *>(w->layout());
    scenario = new QComboBox;
    l->addWidget(scenario);
    actionRow(l, {{"Crear escenario", [&] { scenarioDialog(); }},
                  {"Programar evento", [&] { eventDialog(); }},
                  {"Ejecutar siguiente",
                   [&] {
                       auto id = scenario->currentData().toString();
                       controller.run([=](Service &s) { return s.advanceScenario(id); });
                   }},
                  {"Completar escenario", [&] {
                       auto id = scenario->currentData().toString();
                       controller.run([=](Service &s) { return s.completeScenario(id); });
                   }}});
    l->addWidget(new QLabel("Completar cancela los eventos pendientes. El reloj global nunca retrocede. "
                            "Catálogos y reglas se bloquean mientras hay escenario activo."));
    l->addWidget(table("events", w), 1);
    connect(scenario, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [&] { refresh(); });
    w = page("Reportes y trazabilidad", "Métricas sobre marcas persistidas. CSV UTF-8 con BOM, 18 columnas y "
                                        "el mismo filtro de la tabla; rango inclusivo por tick de registro.");
    l = qobject_cast<QVBoxLayout *>(w->layout());
    auto *rf = new QHBoxLayout;
    reportState = new QComboBox;
    reportState->addItem("Todos los estados", "");
    for (int i = 0; i < 7; ++i)
        reportState->addItem(label(EmergencyState(i)), code(EmergencyState(i)));
    reportPriority = new QComboBox;
    reportPriority->addItem("Toda prioridad", "");
    for (auto p : {"HIGH", "MEDIUM", "LOW"})
        reportPriority->addItem(p, p);
    reportFrom = new QSpinBox;
    reportTo = new QSpinBox;
    for (auto *x : {reportFrom, reportTo}) {
        x->setRange(-1, 1000000000);
        x->setSpecialValueText("Sin límite");
        x->setValue(-1);
    }
    rf->addWidget(reportState);
    rf->addWidget(reportPriority);
    rf->addWidget(new QLabel("Desde:"));
    rf->addWidget(reportFrom);
    rf->addWidget(new QLabel("Hasta:"));
    rf->addWidget(reportTo);
    l->addLayout(rf);
    actionRow(l, {{"Exportar CSV", [&] { exportCsv(); }}});
    auto *reportTabs = new QTabWidget;
    auto *traceTab = new QWidget;
    auto *traceLayout = new QVBoxLayout(traceTab);
    traceLayout->addWidget(table("trace", traceTab));
    reportTabs->addTab(traceTab, "Trazabilidad");
    auto *summaryTab = new QWidget;
    auto *summaryLayout = new QVBoxLayout(summaryTab);
    summaryLayout->addWidget(
        new QLabel("Distribución por prioridad y categoría · activas frente a completadas"));
    summaryLayout->addWidget(table("distributions", summaryTab), 2);
    summaryLayout->addWidget(new QLabel("Capacidad hospitalaria global y resultados de operaciones"));
    summaryLayout->addWidget(table("supplementary", summaryTab), 1);
    reportTabs->addTab(summaryTab, "Resumen experimental");
    auto *auditTab = new QWidget;
    auto *auditLayout = new QVBoxLayout(auditTab);
    auditLayout->addWidget(
        new QLabel("Últimas 200 operaciones. Los intentos por emergencia se consultan en Ver detalle."));
    auditLayout->addWidget(table("audit", auditTab));
    reportTabs->addTab(auditTab, "Auditoría");
    l->addWidget(reportTabs, 1);
    for (auto *c : {reportState, reportPriority})
        connect(c, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [&] { refreshReports(); });
    for (auto *spin : {reportFrom, reportTo})
        connect(spin, QOverload<int>::of(&QSpinBox::valueChanged), this, [&] { refreshReports(); });
    w = page("Topología y rutas Dijkstra",
             "Grafo académico de 10 nodos y 12 aristas no dirigidas. N10 es un caso aislado intencional; la "
             "geometría no representa calles reales.");
    l = qobject_cast<QVBoxLayout *>(w->layout());
    auto *routeBar = new QHBoxLayout;
    state = controller.snapshot();
    routeFrom = nodes(state, "N01");
    routeTo = nodes(state, "N06");
    routeBar->addWidget(routeFrom);
    routeBar->addWidget(new QLabel("→"));
    routeBar->addWidget(routeTo);
    l->addLayout(routeBar);
    routeLabel = new QLabel;
    routeLabel->setWordWrap(true);
    l->addWidget(routeLabel);
    graphView = new QGraphicsView;
    graphView->setRenderHint(QPainter::Antialiasing);
    l->addWidget(graphView, 1);
    for (auto *c : {routeFrom, routeTo})
        connect(c, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [&] { drawGraph(); });
    w = page("Reglas versionadas de triage", "Cada emergencia conserva la versión aplicada en su registro. "
                                             "Publicar una versión nueva solo afecta registros posteriores.");
    l = qobject_cast<QVBoxLayout *>(w->layout());
    button(l, "Publicar nueva versión", [&] { rulesDialog(); });
    l->addWidget(table("rules", w), 1);
    connect(nav, &QListWidget::currentRowChanged, pages, &QStackedWidget::setCurrentIndex);
    connect(&controller, &Controller::changed, this, [&] { refresh(); });
    connect(&controller, &Controller::message, this, [&](const QString &text, bool error) {
        notice->setText((error ? "No se completó la operación: " : "✓ ") + text);
        notice->setProperty("error", error);
        notice->style()->unpolish(notice);
        notice->style()->polish(notice);
        if (error)
            QApplication::beep();
    });
    nav->setCurrentRow(0);
    refresh();
}
void MainWindow::selectPage(int page) {
    auto *nav = findChild<QListWidget *>("navigation");
    nav->setCurrentRow(page);
}
void MainWindow::refresh() {
    try {
        state = controller.snapshot();
    } catch (const std::exception &e) {
        notice->setText(QString::fromUtf8(e.what()));
        return;
    }
    clockLabel->setText(
        QString("RELOJ GLOBAL  %1 ticks     ·     Reglas %2").arg(state.tick).arg(state.activeRule()));
    summary->setText(
        QString("%1 emergencias     |     %2 ambulancias     |     %3 hospitales     |     %4 + %5 en espera")
            .arg(state.emergencies.size())
            .arg(state.ambulances.size())
            .arg(state.hospitals.size())
            .arg(ambulanceQueue(state).size())
            .arg(hospitalQueue(state).size()));
    QVector<QStringList> rows;
    for (const auto &m : calculateMetrics(state))
        rows << QStringList{m.id, m.name, m.value, m.detail};
    models["metrics"]->replace({"Indicador", "Métrica", "Resultado", "Definición y alcance"}, rows);
    rows.clear();
    QString sf = emergencyFilter->currentData().toString(), query = search->text();
    for (const auto &[id, e] : state.emergencies) {
        auto &d = e.data();
        if (!sf.isEmpty() && code(d.state) != sf)
            continue;
        QString text = id + " " + d.category + " " + d.node + " " + d.description;
        if (!text.contains(query, Qt::CaseInsensitive))
            continue;
        rows << QStringList{id,     d.category,  d.priority, label(d.equipment), label(d.state),
                            d.node, d.ambulance, d.hospital, d.ruleVersion};
    }
    models["emergencies"]->replace({"Emergencia", "Categoría", "Prioridad", "Equipamiento", "Estado", "Nodo",
                                    "Ambulancia", "Hospital", "Reglas"},
                                   rows);
    rows.clear();
    for (const auto &[id, a] : state.ambulances) {
        auto &d = a.data();
        rows << QStringList{id, label(d.equipment), d.node, code(d.state), d.emergency};
    }
    models["ambulances"]->replace({"Unidad", "Equipamiento", "Ubicación", "Estado", "Emergencia activa"},
                                  rows);
    rows.clear();
    for (const auto &[id, h] : state.hospitals) {
        auto &d = h.data();
        rows << QStringList{id,
                            d.name,
                            d.node,
                            QString::number(d.capacity),
                            QString::number(d.reserved),
                            QString::number(d.occupied),
                            QString::number(h.available()),
                            d.enabled ? "Habilitado" : "Deshabilitado"};
    }
    models["hospitals"]->replace(
        {"Hospital", "Nombre", "Nodo", "Capacidad", "Reservadas", "Ocupadas", "Disponibles", "Servicio"},
        rows);
    QVector<QPair<QString, QString>> items;
    for (const auto &[id, e] : state.emergencies)
        if (e.data().state == EmergencyState::Registered ||
            e.data().state == EmergencyState::WaitingAmbulance)
            items.push_back({id + " · " + e.data().category + " · " + e.data().node, id});
    setCombo(dispatchEmergency, items);
    refreshCandidates();
    for (bool hospital : {false, true}) {
        rows.clear();
        auto queue = hospital ? hospitalQueue(state) : ambulanceQueue(state);
        int position = 0;
        for (const auto &id : queue) {
            auto &d = state.emergencies.at(id).data();
            rows << QStringList{id,
                                QString::number(++position),
                                tickText(hospital ? d.hospitalQueued : d.queued),
                                d.priority,
                                d.node,
                                d.lastOutcome};
        }
        models[hospital ? "hospitalQueue" : "ambulanceQueue"]->replace(
            {"Emergencia", "Posición", "Entrada", "Prioridad", "Nodo", "Resultado"}, rows);
    }
    rows.clear();
    for (const auto &[id, r] : state.reservations)
        rows << QStringList{id,
                            r.emergency,
                            r.hospital,
                            r.status,
                            tickText(r.reserved),
                            tickText(r.occupied),
                            tickText(r.discharged)};
    models["reservations"]->replace(
        {"Reserva", "Emergencia", "Hospital", "Estado", "Reserva tick", "Entrega tick", "Alta tick"}, rows);
    items.clear();
    for (const auto &[id, sc] : state.scenarios)
        items.push_back(
            {id + " · " + sc.name + " · " + sc.status + QString(" · local %1").arg(sc.clock), id});
    setCombo(scenario, items);
    rows.clear();
    QVector<Event> ev;
    for (const auto &[id, e] : state.events) {
        Q_UNUSED(id);
        if (e.scenario == scenario->currentData().toString())
            ev << e;
    }
    std::sort(ev.begin(), ev.end(), [](const Event &a, const Event &b) {
        return std::tie(a.at, a.type, a.sequence) < std::tie(b.at, b.type, b.sequence);
    });
    for (const auto &e : ev)
        rows << QStringList{e.id, tickText(e.at), code(e.type), e.subject, e.status, e.note};
    models["events"]->replace({"Evento", "Tick local", "Tipo", "Sujeto", "Estado", "Resultado"}, rows);
    rows.clear();
    for (const auto &[id, v] : state.rules)
        for (const auto &[category, r] : v.entries)
            rows << QStringList{id,       v.name,     v.active ? "ACTIVA" : "Histórica",
                                category, r.priority, label(r.equipment)};
    models["rules"]->replace({"Versión", "Nombre", "Estado", "Categoría", "Prioridad", "Equipamiento"}, rows);
    auto *bars = static_cast<StateChart *>(chart);
    bars->values.clear();
    for (int i = 0; i < 7; ++i) {
        int count = 0;
        for (const auto &[id, e] : state.emergencies) {
            Q_UNUSED(id);
            count += int(e.data().state) == i;
        }
        bars->values.push_back({label(EmergencyState(i)), count});
    }
    bars->update();
    refreshReports();
    drawGraph();
    for (auto *t : tables) {
        t->resizeColumnsToContents();
        for (int i = 0; i < t->model()->columnCount(); ++i)
            if (t->columnWidth(i) > 420)
                t->setColumnWidth(i, 420);
    }
}
void MainWindow::refreshCandidates() {
    if (!models.contains("candidates"))
        return;
    QVector<QStringList> rows;
    auto it = state.emergencies.find(dispatchEmergency->currentData().toString());
    if (it != state.emergencies.end())
        for (const auto &c : eligibleAmbulances(state, it->second))
            rows << QStringList{c.id, label(state.ambulances.at(c.id).data().equipment),
                                QString::number(c.route.cost), c.route.nodes.join(" → "),
                                c.supplemental ? "Complemento especializado" : "Preferida"};
    models["candidates"]->replace(
        {"Ambulancia", "Equipamiento", "Costo", "Ruta al incidente", "Preservación"}, rows);
}
void MainWindow::refreshReports() {
    if (!models.contains("trace"))
        return;
    QVector<QStringList> rows;
    auto filter = reportState->currentData().toString(), priority = reportPriority->currentData().toString();
    Tick from = reportFrom->value(), to = reportTo->value();
    for (const auto &[id, e] : state.emergencies) {
        auto &d = e.data();
        if (!filter.isEmpty() && code(d.state) != filter)
            continue;
        if (!priority.isEmpty() && d.priority != priority)
            continue;
        if (from != Unset && d.registered < from)
            continue;
        if (to != Unset && d.registered > to)
            continue;
        rows << QStringList{id,
                            d.priority,
                            label(d.state),
                            tickText(d.registered),
                            tickText(d.assigned),
                            tickText(d.incident),
                            tickText(d.transport),
                            tickText(d.completed),
                            d.ruleVersion};
    }
    models["trace"]->replace({"Emergencia", "Prioridad", "Estado", "Registro", "Asignación", "Incidente",
                              "Traslado", "Entrega", "Reglas"},
                             rows);
    rows.clear();
    for (int i = std::max(0, int(state.operations.size()) - 200); i < state.operations.size(); ++i) {
        auto &o = state.operations.at(i);
        rows << QStringList{o.id,
                            o.emergency,
                            o.kind,
                            o.result,
                            QString::number(o.attempts),
                            QString::number(o.retries),
                            tickText(o.at)};
    }
    models["audit"]->replace({"Operación", "Sujeto", "Tipo", "Resultado", "Intentos", "Reintentos", "Tick"},
                             rows);
    rows.clear();
    for (bool category : {false, true})
        for (const auto &key : (category ? QStringList{"INC-A", "INC-B", "INC-C", "INC-D"}
                                         : QStringList{"HIGH", "MEDIUM", "LOW"})) {
            int active = 0, complete = 0;
            for (const auto &[id, e] : state.emergencies) {
                Q_UNUSED(id);
                const auto &d = e.data();
                if ((category ? d.category : d.priority) != key)
                    continue;
                if (d.state == EmergencyState::Completed)
                    ++complete;
                else
                    ++active;
            }
            rows << QStringList{category ? "Categoría" : "Prioridad", key, QString::number(active),
                                QString::number(complete), QString::number(active + complete)};
        }
    models["distributions"]->replace({"Agrupación", "Valor", "Activas", "Completadas", "Total"}, rows);
    int capacity = 0, reserved = 0, occupied = 0, enabled = 0, enabledAvailable = 0;
    for (const auto &[id, h] : state.hospitals) {
        Q_UNUSED(id);
        auto &d = h.data();
        capacity += d.capacity;
        reserved += d.reserved;
        occupied += d.occupied;
        enabled += d.enabled;
        if (d.enabled)
            enabledAvailable += h.available();
    }
    int success = 0, deferred = 0, rejected = 0;
    for (const auto &o : state.operations) {
        success += QStringList{"ASSIGNED", "IN_TRANSPORT", "COMPLETED", "DISCHARGED"}.contains(o.result);
        deferred += o.result.startsWith("NO_");
        rejected += o.result.startsWith("REJECTED");
    }
    rows = {{"Capacidad total", QString::number(capacity), "Reservadas", QString::number(reserved)},
            {"Plazas ocupadas", QString::number(occupied), "Disponibles",
             QString::number(capacity - reserved - occupied)},
            {"Hospitales habilitados", QString::number(enabled), "Disponibles habilitadas",
             QString::number(enabledAvailable)},
            {"Operaciones exitosas", QString::number(success), "Diferidas / rechazadas",
             QString::number(deferred) + " / " + QString::number(rejected)}};
    models["supplementary"]->replace({"Indicador", "Valor", "Indicador", "Valor"}, rows);
}
void MainWindow::drawGraph() {
    if (!graphView)
        return;
    auto *scene = new QGraphicsScene(graphView);
    if (auto *old = graphView->scene())
        old->deleteLater();
    graphView->setScene(scene);
    QVector<QPointF> points = {{340, 230}, {210, 160}, {320, 65},  {485, 90},  {440, 350},
                               {620, 310}, {585, 190}, {320, 440}, {160, 320}, {780, 95}};
    auto pos = [&](const QString &id) { return points.at(id.mid(1).toInt() - 1); };
    auto route = state.route(routeFrom->currentData().toString(), routeTo->currentData().toString());
    routeLabel->setText(route.exists ? routeText(route) : "Sin conexión entre los nodos seleccionados.");
    for (auto &e : state.edges) {
        bool highlighted = false;
        for (int i = 1; i < route.nodes.size(); ++i)
            highlighted |= (e.from == route.nodes[i - 1] && e.to == route.nodes[i]) ||
                           (e.to == route.nodes[i - 1] && e.from == route.nodes[i]);
        scene->addLine(QLineF(pos(e.from), pos(e.to)),
                       QPen(QColor(highlighted ? "#ef8b2c" : "#b9c8d6"), highlighted ? 5 : 2));
        auto *text = scene->addText(QString::number(e.cost));
        text->setDefaultTextColor(QColor("#344054"));
        text->setPos((pos(e.from) + pos(e.to)) / 2);
    }
    for (auto &n : state.nodes) {
        QPointF p = pos(n.id);
        scene->addEllipse(QRectF(p - QPointF(24, 24), QSizeF(48, 48)), QPen(Qt::white, 2),
                          QBrush(QColor(n.id == "N10" ? "#b42318" : "#102f4b")));
        auto *id = scene->addText(n.id);
        id->setDefaultTextColor(Qt::white);
        id->setPos(p - QPointF(20, 14));
        auto *name = scene->addText(n.name);
        name->setPos(p + QPointF(-50, 26));
    }
    scene->setSceneRect(50, 15, 840, 510);
    graphView->fitInView(scene->sceneRect(), Qt::KeepAspectRatio);
}
void MainWindow::emergencyDialog() {
    QDialog d(this);
    d.setWindowTitle("Registrar emergencia");
    d.resize(510, 260);
    auto *f = new QFormLayout(&d);
    auto *n = nodes(state);
    auto *c = new QComboBox;
    for (auto category : {"INC-A", "INC-B", "INC-C", "INC-D"}) {
        auto &r = state.rules.at(state.activeRule()).entries.at(category);
        c->addItem(QString(category) + " · " + r.priority + " · " + label(r.equipment), category);
    }
    auto *text = new QPlainTextEdit;
    text->setPlaceholderText("Descripción opcional, hasta 500 caracteres");
    f->addRow("Ubicación", n);
    f->addRow("Categoría", c);
    f->addRow("Descripción", text);
    finish(d, f);
    if (d.exec() == QDialog::Accepted) {
        auto node = n->currentData().toString(), category = c->currentData().toString(),
             description = text->toPlainText();
        controller.run([=](Service &s) { return s.registerEmergency(node, category, description); });
    }
}
void MainWindow::ambulanceDialog(bool edit) {
    QString id = edit ? selected("ambulances") : QString{};
    if (edit && id.isEmpty()) {
        notice->setText("Seleccione una ambulancia.");
        return;
    }
    Ambulance::Data data;
    if (edit)
        data = state.ambulances.at(id).data();
    QDialog d(this);
    d.setWindowTitle(edit ? "Editar " + id : "Nueva ambulancia");
    auto *f = new QFormLayout(&d);
    auto *n = nodes(state, data.node);
    auto *e = equipment(data.equipment);
    f->addRow("Ubicación", n);
    f->addRow("Equipamiento", e);
    finish(d, f);
    if (d.exec() == QDialog::Accepted) {
        auto node = n->currentData().toString();
        auto eq = Equipment(e->currentData().toInt());
        controller.run([=](Service &s) { return s.saveAmbulance(id, node, eq); });
    }
}
void MainWindow::hospitalDialog(bool edit) {
    QString id = edit ? selected("hospitals") : QString{};
    if (edit && id.isEmpty()) {
        notice->setText("Seleccione un hospital.");
        return;
    }
    Hospital::Data data;
    if (edit)
        data = state.hospitals.at(id).data();
    QDialog d(this);
    d.setWindowTitle(edit ? "Editar " + id : "Nuevo hospital");
    auto *f = new QFormLayout(&d);
    auto *name = new QLineEdit(data.name);
    name->setMaxLength(200);
    auto *n = nodes(state, data.node);
    auto *capacity = new QSpinBox;
    capacity->setRange(0, 100000);
    capacity->setValue(data.capacity);
    auto *enabled = new QCheckBox("Acepta nuevas reservas");
    enabled->setChecked(data.enabled);
    f->addRow("Nombre", name);
    f->addRow("Nodo", n);
    f->addRow("Capacidad", capacity);
    f->addRow(enabled);
    finish(d, f);
    if (d.exec() == QDialog::Accepted) {
        auto nm = name->text(), node = n->currentData().toString();
        int cap = capacity->value();
        bool en = enabled->isChecked();
        controller.run([=](Service &s) { return s.saveHospital(id, nm, node, cap, en); });
    }
}
void MainWindow::detailDialog() {
    auto id = selected("emergencies");
    if (id.isEmpty()) {
        notice->setText("Seleccione una emergencia.");
        return;
    }
    auto &v = state.emergencies.at(id).data();
    QDialog d(this);
    d.setWindowTitle("Trazabilidad · " + id);
    d.resize(900, 640);
    auto *l = new QVBoxLayout(&d);
    auto *t = new QPlainTextEdit;
    t->setReadOnly(true);
    QString text =
        id + " · " + label(v.state) + "\nCategoría " + v.category + " / " + v.priority + " / " +
        label(v.equipment) + " / reglas " + v.ruleVersion + "\nDescripción: " + v.description +
        "\nResultado: " + v.lastOutcome + "\n\nRUTA A · unidad → incidente\n" + routeText(v.legA) +
        "\n\nRUTA B · incidente → hospital\n" + routeText(v.legB) +
        "\n\nRegistro / cola / asignación / incidente / cola hospital / traslado / entrega / alta\n";
    for (Tick tick : {v.registered, v.queued, v.assigned, v.incident, v.hospitalQueued, v.transport,
                      v.completed, v.discharged})
        text += tickText(tick) + "  |  ";
    text += "\n\nAUDITORÍA DE INTENTOS\n";
    for (const auto &a : state.attempts)
        if (a.emergency == id)
            text +=
                QString("tick %1 · %2 · intento %3 · %4\n").arg(a.at).arg(a.kind).arg(a.number).arg(a.result);
    t->setPlainText(text);
    l->addWidget(t);
    auto *b = new QPushButton("Cerrar");
    connect(b, &QPushButton::clicked, &d, &QDialog::accept);
    l->addWidget(b);
    d.exec();
}
void MainWindow::rulesDialog() {
    QDialog d(this);
    d.setWindowTitle("Nueva versión de reglas");
    auto *f = new QFormLayout(&d);
    auto *name = new QLineEdit;
    name->setMaxLength(120);
    f->addRow("Nombre", name);
    QMap<QString, QComboBox *> priorities, equipments;
    for (auto category : {"INC-A", "INC-B", "INC-C", "INC-D"}) {
        auto r = state.rules.at(state.activeRule()).entries.at(category);
        auto *p = new QComboBox;
        p->addItems({"HIGH", "MEDIUM", "LOW"});
        p->setCurrentText(r.priority);
        auto *e = equipment(r.equipment);
        priorities[category] = p;
        equipments[category] = e;
        auto *row = new QHBoxLayout;
        row->addWidget(p);
        row->addWidget(e);
        f->addRow(category, row);
    }
    finish(d, f);
    if (d.exec() == QDialog::Accepted) {
        std::map<QString, Rule> entries;
        for (auto i = priorities.begin(); i != priorities.end(); ++i)
            entries.emplace(i.key(), Rule{i.value()->currentText(),
                                          Equipment(equipments[i.key()]->currentData().toInt())});
        auto nm = name->text();
        controller.run([=](Service &s) { return s.publishRules(nm, entries); });
    }
}
void MainWindow::scenarioDialog() {
    bool ok;
    auto name = QInputDialog::getText(this, "Crear escenario", "Nombre", QLineEdit::Normal,
                                      "Demostración Lab 10", &ok);
    if (ok)
        controller.run([=](Service &s) { return s.createScenario(name); });
}
void MainWindow::eventDialog() {
    auto id = scenario->currentData().toString();
    if (id.isEmpty()) {
        notice->setText("Primero cree un escenario.");
        return;
    }
    QDialog d(this);
    d.setWindowTitle("Programar evento · " + id);
    auto *f = new QFormLayout(&d);
    auto *type = new QComboBox;
    for (int i = 0; i < 4; ++i)
        type->addItem(code(EventType(i)), i);
    auto *at = new QSpinBox;
    at->setRange(0, 1000000000);
    at->setValue(int(state.scenarios.at(id).clock));
    auto *subject = new QLineEdit;
    subject->setPlaceholderText("EMG-00001, RES-00001, AMB-01 o HOSP-01");
    subject->setMaxLength(120);
    auto *description = new QLineEdit;
    description->setMaxLength(500);
    f->addRow("Tipo", type);
    f->addRow("Tick local", at);
    f->addRow("Sujeto", subject);
    f->addRow("Descripción", description);
    auto *help =
        new QLabel("Evaluación de colas: sujeto vacío. Llegada: EMG-. Liberación: EMG- entrega, RES- alta; "
                   "AMB-/HOSP- reevalúan recursos. Registro: marcador de una emergencia existente.");
    help->setWordWrap(true);
    f->addRow(help);
    finish(d, f);
    if (d.exec() == QDialog::Accepted) {
        auto kind = EventType(type->currentData().toInt());
        Tick tick = at->value();
        auto sub = subject->text(), desc = description->text();
        controller.run([=](Service &s) { return s.schedule(id, kind, tick, sub, desc); });
    }
}
void MainWindow::exportCsv() {
    if (reportFrom->value() != -1 && reportTo->value() != -1 && reportFrom->value() > reportTo->value()) {
        notice->setText("El tick inicial no puede superar al final.");
        return;
    }
    auto path =
        QFileDialog::getSaveFileName(this, "Exportar trazabilidad", "ARE_trazabilidad.csv", "CSV (*.csv)");
    if (path.isEmpty())
        return;
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        notice->setText("No se pudo abrir el destino.");
        return;
    }
    auto bytes = traceCsv(state, reportState->currentData().toString(),
                          reportPriority->currentData().toString(), reportFrom->value(), reportTo->value());
    if (file.write(bytes) != bytes.size() || !file.commit()) {
        notice->setText("No se pudo completar la exportación.");
        return;
    }
    notice->setText("CSV guardado: " + path);
}
void MainWindow::capturePages(const QString &directory) {
    QDir().mkpath(directory);
    for (int i = 0; i < pages->count(); ++i) {
        selectPage(i);
        QApplication::processEvents();
        grab().save(directory + QString("/vista-%1.png").arg(i, 2, 10, QChar('0')));
    }
    selectPage(0);
}
void MainWindow::verifyUi(const QString &directory) {
    require(state.emergencies.size() == 3 && state.tick == 0,
            "La comprobación visual requiere una base demo nueva.");
    QDir().mkpath(directory);
    auto click = [&](const QString &text) {
        QPushButton *found = nullptr;
        for (auto *b : findChildren<QPushButton *>())
            if (b->text() == text) {
                found = b;
                break;
            }
        require(found, "Botón no encontrado: " + text);
        found->click();
        QApplication::processEvents();
    };
    auto choose = [&](const QString &key, const QString &id) {
        for (int row = 0; row < models[key]->rowCount(); ++row)
            if (models[key]->value(row) == id) {
                tables[key]->selectRow(row);
                return;
            }
        throw ValidationError("Fila no encontrada: " + id);
    };
    selectPage(1);
    QTimer::singleShot(0, [] {
        auto *d = qobject_cast<QDialog *>(QApplication::activeModalWidget());
        if (!d)
            return;
        auto combos = d->findChildren<QComboBox *>();
        combos[0]->setCurrentIndex(combos[0]->findData("N01"));
        combos[1]->setCurrentIndex(combos[1]->findData("INC-A"));
        d->findChild<QPlainTextEdit *>()->setPlainText("Caso ficticio de demostración nativa");
        d->findChild<QDialogButtonBox *>()->button(QDialogButtonBox::Save)->click();
    });
    click("Registrar");
    require(state.emergencies.count("EMG-00004"), "No se guardó el formulario.");
    selectPage(4);
    dispatchEmergency->setCurrentIndex(dispatchEmergency->findData("EMG-00004"));
    click("Despacho automático");
    require(state.emergencies.at("EMG-00004").data().state == EmergencyState::Assigned,
            "Falló el botón de despacho.");
    click("Avanzar 1 tick");
    click("Avanzar 1 tick");
    selectPage(1);
    choose("emergencies", "EMG-00004");
    click("Llegada al incidente");
    require(state.emergencies.at("EMG-00004").data().state == EmergencyState::InTransport,
            "No se reservó hospital desde la interfaz.");
    grab().save(directory + "/01-traslado.png");
    for (int i = 0; i < 3; ++i)
        click("Avanzar 1 tick");
    choose("emergencies", "EMG-00004");
    click("Entregar paciente");
    require(state.emergencies.at("EMG-00004").data().state == EmergencyState::Completed,
            "No se registró la entrega.");
    selectPage(5);
    choose("reservations", "RES-00001");
    click("Alta de reserva seleccionada");
    require(state.reservations.at("RES-00001").status == "DISCHARGED", "No se registró el alta.");
    grab().save(directory + "/02-alta.png");
    selectPage(7);
    QString csv = directory + "/trazabilidad-demo.csv";
    QTimer::singleShot(0, [csv] {
        auto *d = qobject_cast<QFileDialog *>(QApplication::activeModalWidget());
        if (!d)
            return;
        d->selectFile(csv);
        QMetaObject::invokeMethod(d, "accept", Qt::DirectConnection);
    });
    click("Exportar CSV");
    QFile file(csv);
    require(file.open(QIODevice::ReadOnly) && file.readAll().contains("EMG-00004"),
            "Falló la exportación desde la interfaz.");
    grab().save(directory + "/03-reportes.png");
    selectPage(8);
    routeTo->setCurrentIndex(routeTo->findData("N10"));
    require(routeLabel->text().contains("Sin conexión"), "La interfaz no informa el nodo aislado.");
    grab().save(directory + "/04-sin-ruta.png");
    capturePages(directory + "/vistas");
    std::fprintf(stdout,
                 "UI OK: registro, despacho, reloj, llegada, reserva, entrega, alta, CSV y ruta aislada.\n");
}
} // namespace are
