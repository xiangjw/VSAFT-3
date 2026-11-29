#include <QtTest/QtTest>
#include <QDoubleSpinBox>
#include <QPushButton>
#include "GridPanel.h"

class TstGridPanel : public QObject {
  Q_OBJECT
private slots:
  void createsGridWithMinimumSpacing() {
    GridPanel panel;
    const auto spacings = panel.findChildren<QDoubleSpinBox*>();
    QCOMPARE(spacings.size(), 3);
    for (auto* spacing : spacings) {
      QCOMPARE(spacing->minimum(), 0.001);
      spacing->setValue(0.001);
    }
    QSignalSpy created(&panel, &GridPanel::signalCreateGrid);
    for (auto* button : panel.findChildren<QPushButton*>()) {
      if (button->text() == "Create Grid") button->click();
    }
    QCOMPARE(created.count(), 1);
    const auto values = created.takeFirst();
    QCOMPARE(values[3].toDouble(), 0.001);
    QCOMPARE(values[4].toDouble(), 0.001);
    QCOMPARE(values[5].toDouble(), 0.001);
  }
};

QTEST_MAIN(TstGridPanel)
#include "tst_grid_panel.moc"
