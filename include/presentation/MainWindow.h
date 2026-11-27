#pragma once
#include "Controller.h"
#include "TableModel.h"
#include <QMainWindow>
#include <QMap>
class QStackedWidget;
class QLabel;
class QComboBox;
class QLineEdit;
class QSpinBox;
class QGraphicsView;
class QTableView;
namespace are {
class MainWindow final : public QMainWindow {
  public:
    explicit MainWindow(Controller &controller, const QString &database, QWidget *parent = nullptr);
    void selectPage(int page);
    void verifyUi(const QString &directory);
    void capturePages(const QString &directory);

  private:
    Controller &controller;
    QString database;
    Snapshot state;
    QStackedWidget *pages;
    QLabel *clockLabel;
    QLabel *notice;
    QLabel *summary;
    QLabel *routeLabel;
    QMap<QString, TableModel *> models;
    QMap<QString, QTableView *> tables;
    QComboBox *emergencyFilter;
    QLineEdit *search;
    QComboBox *dispatchEmergency;
    QComboBox *reportState;
    QComboBox *reportPriority;
    QSpinBox *reportFrom;
    QSpinBox *reportTo;
    QComboBox *routeFrom;
    QComboBox *routeTo;
    QComboBox *scenario;
    QGraphicsView *graphView;
    QWidget *chart = nullptr;
    QStringList pageTitles;
    QWidget *page(const QString &title, const QString &description);
    QTableView *table(const QString &key, QWidget *parent);
    QString selected(const QString &key) const;
    void refresh();
    void refreshReports();
    void refreshCandidates();
    void drawGraph();
    void emergencyDialog();
    void ambulanceDialog(bool edit);
    void hospitalDialog(bool edit);
    void detailDialog();
    void rulesDialog();
    void scenarioDialog();
    void eventDialog();
    void exportCsv();
};
} // namespace are
