#include "ThemeLoader.h"
#include <QApplication>
#include <QGroupBox>
#include <QFormLayout>
#include <QHeaderView>
#include <QLabel>
#include <QStyledItemDelegate>
#include <QPointer>
#include <memory>
#include <QFile>
#include <QMessageBox>
#include <QIcon>
#include <QPainter>
#include <QStyle>
#include <QTextStream>
#include <QWidget>

namespace {

class SwatchDelegate : public QStyledItemDelegate {
public:
  using QStyledItemDelegate::QStyledItemDelegate;

  void paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const override {
    QStyleOptionViewItem item(option);
    initStyleOption(&item, index);
    const QIcon icon = item.icon;
    item.icon = QIcon();
    item.features &= ~QStyleOptionViewItem::HasDecoration;
    item.widget->style()->drawControl(QStyle::CE_ItemViewItem, &item, painter, item.widget);
    const QRect swatch = QStyle::alignedRect(option.direction, Qt::AlignCenter, item.decorationSize, option.rect);
    icon.paint(painter, swatch);
  }
};

// Empty when the sheet is applied; otherwise the status message to show
QString loadStyleSheet(const QString& resourcePath, QWidget* parent) {
  QFile file(resourcePath);

  if (!file.exists()) {
    qApp->setStyleSheet("");
    return QString("Theme file not found: %1 - Using default theme").arg(resourcePath);
  }

  if (!file.open(QFile::ReadOnly | QFile::Text)) {
    QMessageBox::warning(parent, "Theme Error",
                         QString("Could not load theme file: %1\n%2").arg(resourcePath, file.errorString()));
    qApp->setStyleSheet("");
    return "Failed to load theme - using default";
  }

  QTextStream stream(&file);
  QString styleSheet = stream.readAll();
  file.close();

  qApp->setStyleSheet(styleSheet);

  if (qApp->style()) {
    qApp->style()->unpolish(qApp);
    qApp->style()->polish(qApp);
  }
  return {};
}

} // namespace

namespace Theme {

QString apply(const QString& themeName, QWidget* parent) {
  QString qssFile;
  if (themeName == "default") {
    qssFile = ":/styles/default.qss";
  } else if (themeName == "dark") {
    qssFile = ":/styles/dark.qss";
  } else if (themeName == "blue") {
    qssFile = ":/styles/blue.qss";
  }

  if (qssFile.isEmpty()) {
    return {};
  }
  return loadStyleSheet(qssFile, parent);
}

void setRole(QWidget* widget, const char* role) {
  widget->setProperty("role", role);
  if (widget->style()) {
    widget->style()->unpolish(widget);
    widget->style()->polish(widget);
  }
}

QColor iconInk(const Ink ink) {
  static constexpr const char* roles[] = {"iconInk", "iconInkDisabled", "iconInkChecked"};
  QLabel probe;
  setRole(&probe, roles[static_cast<int>(ink)]);
  probe.ensurePolished();
  return probe.palette().color(QPalette::WindowText);
}

QIcon colorSwatch(const QColor& color) {
  QPixmap pixmap(colorSwatchSize * 2, colorSwatchSize * 2);
  pixmap.setDevicePixelRatio(2);
  pixmap.fill(Qt::transparent);
  QPainter painter(&pixmap);
  painter.setRenderHint(QPainter::Antialiasing);
  painter.setPen(QColor("#555"));
  painter.setBrush(color);
  painter.drawRoundedRect(QRectF(0.5, 0.5, colorSwatchSize - 1, colorSwatchSize - 1), 3, 3);
  painter.end();
  QIcon icon;
  icon.addPixmap(pixmap);
  icon.addPixmap(pixmap, QIcon::Selected);
  return icon;
}

SidebarTable::SidebarTable(QWidget* parent, const int swatchColumn) : QTableWidget(parent) {
  setRole(this, "sidebarTable");
  setRole(horizontalHeader(), "sidebarHeader");
  setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
  setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
  setVerticalScrollMode(QAbstractItemView::ScrollPerItem);
  horizontalHeader()->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
  verticalHeader()->hide();
  verticalHeader()->setSectionResizeMode(QHeaderView::Fixed);
  verticalHeader()->setDefaultSectionSize(24);
  if (swatchColumn >= 0) {
    setIconSize(QSize(colorSwatchSize, colorSwatchSize));
    setItemDelegateForColumn(swatchColumn, new SwatchDelegate(this));
  }
  connect(model(), &QAbstractItemModel::rowsInserted, this, &QWidget::updateGeometry);
  connect(model(), &QAbstractItemModel::rowsRemoved, this, &QWidget::updateGeometry);
}

QSize SidebarTable::sizeHint() const {
  const int rows = qBound(1, rowCount(), 4);
  const auto* header = horizontalHeader();
  const int headerHeight = qBound(header->minimumHeight(), header->sizeHint().height(), header->maximumHeight());
  const int height = headerHeight + rows * verticalHeader()->defaultSectionSize() + 2 * frameWidth();
  return QSize(QTableWidget::sizeHint().width(), height);
}

QSize SidebarTable::minimumSizeHint() const {
  return QSize(QTableWidget::minimumSizeHint().width(), sizeHint().height());
}

void makeCollapsible(QGroupBox* group, const bool initiallyExpanded) {
  if (group->isCheckable()) return;
  setRole(group, "sidebarSection");
  if (group->layout()) group->layout()->setContentsMargins(0, 3, 0, 3);
  group->setCheckable(true);
  group->setChecked(true);
  auto hidden = std::make_shared<QList<QPointer<QWidget>>>();
  QObject::connect(group, &QGroupBox::toggled, group, [group, hidden](const bool expanded) {
    // A collapsed section is just its header row: drop the content padding too
    if (group->layout()) group->layout()->setContentsMargins(0, expanded ? 3 : 0, 0, expanded ? 3 : 0);
    // Cap the height so leftover layout spacing can't make one collapsed band taller than another
    group->setMaximumHeight(expanded ? QWIDGETSIZE_MAX : group->fontMetrics().height() + 4);
    if (expanded) {
      for (const auto& w : *hidden) {
        if (w) w->show();
      }
      hidden->clear();
      return;
    }
    for (auto* w : group->findChildren<QWidget*>(QString(), Qt::FindDirectChildrenOnly)) {
      if (w->isVisibleTo(group)) {
        w->hide();
        hidden->append(w);
      }
    }
  });
  group->setChecked(initiallyExpanded);
}

void alignSidebarForm(QFormLayout* form, const int labelWidth) {
  form->setHorizontalSpacing(sidebarFieldSpacing);
  form->setVerticalSpacing(sidebarRowSpacing);
  form->setLabelAlignment(Qt::AlignLeft);
  form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
  for (int row = 0; row < form->rowCount(); ++row) {
    if (auto* label = form->itemAt(row, QFormLayout::LabelRole))
      label->widget()->setFixedWidth(labelWidth);
  }
}

void addSidebarHeading(QVBoxLayout* layout, const QString& text) {
  auto* heading = new QLabel(text);
  setRole(heading, "sidebarHeading");
  layout->addWidget(heading);
}

} // namespace Theme
