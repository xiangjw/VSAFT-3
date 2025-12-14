#include "BCManagerPanel.h"
#include <QPushButton>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QVBoxLayout>
#include <QGroupBox>
#include <QListWidget>
#include <QLabel>
#include <QHBoxLayout>

BCManagerPanel::BCManagerPanel(QWidget* parent) : QWidget(parent) {
    auto layout = new QVBoxLayout(this);

    auto faceBox = new QGroupBox("Face BCs");
    auto faceLayout = new QVBoxLayout(faceBox);
    faceTypeCombo_ = new QComboBox;
    faceTypeCombo_->addItems({"Flux (Recharge)", "No-Flow", "Dirichlet Head"});
    faceValueSpin_ = new QDoubleSpinBox; faceValueSpin_->setRange(-1e6, 1e6); faceValueSpin_->setDecimals(6);
    pickFaceBtn_ = new QPushButton("Pick Faces");
    faceList_ = new QListWidget;

    auto grpRow1 = new QHBoxLayout;
    grpTopBtn_    = new QPushButton("Select Top");
    grpBottomBtn_ = new QPushButton("Select Bottom");
    grpRow1->addWidget(grpTopBtn_); grpRow1->addWidget(grpBottomBtn_);

    auto grpRow2 = new QHBoxLayout;
    grpXMinBtn_ = new QPushButton("Select Xmin");
    grpXMaxBtn_ = new QPushButton("Select Xmax");
    grpRow2->addWidget(grpXMinBtn_); grpRow2->addWidget(grpXMaxBtn_);

    auto grpRow3 = new QHBoxLayout;
    grpYMinBtn_ = new QPushButton("Select Ymin");
    grpYMaxBtn_ = new QPushButton("Select Ymax");
    grpRow3->addWidget(grpYMinBtn_); grpRow3->addWidget(grpYMaxBtn_);

    faceLayout->addWidget(new QLabel("Type:"));
    faceLayout->addWidget(faceTypeCombo_);
    faceLayout->addWidget(new QLabel("Value (m/s for flux, m for head):"));
    faceLayout->addWidget(faceValueSpin_);
    faceLayout->addWidget(pickFaceBtn_);
    faceLayout->addLayout(grpRow1);
    faceLayout->addLayout(grpRow2);
    faceLayout->addLayout(grpRow3);
    faceLayout->addWidget(new QLabel("Selected face IDs:"));
    faceLayout->addWidget(faceList_);

    auto nodeBox = new QGroupBox("Node BCs");
    auto nodeLayout = new QVBoxLayout(nodeBox);
    nodeTypeCombo_ = new QComboBox;
    nodeTypeCombo_->addItems({"Constant Head", "Pumping Well (rate)"});
    nodeValueSpin_ = new QDoubleSpinBox; nodeValueSpin_->setRange(-1e6, 1e6); nodeValueSpin_->setDecimals(6);
    pickNodeBtn_ = new QPushButton("Pick Nodes");
    nodeList_ = new QListWidget;
    nodeLayout->addWidget(new QLabel("Type:"));
    nodeLayout->addWidget(nodeTypeCombo_);
    nodeLayout->addWidget(new QLabel("Value (m or m^3/s):"));
    nodeLayout->addWidget(nodeValueSpin_);
    nodeLayout->addWidget(pickNodeBtn_);
    nodeLayout->addWidget(new QLabel("Selected node IDs:"));
    nodeLayout->addWidget(nodeList_);

    layout->addWidget(faceBox);
    layout->addWidget(nodeBox);
    layout->addStretch();

    connect(pickFaceBtn_, &QPushButton::clicked, this, [this]() { emit signalStartFacePicking(); });
    connect(pickNodeBtn_, &QPushButton::clicked, this, [this]() { emit signalStartNodePicking(); });

    connect(faceTypeCombo_, &QComboBox::currentTextChanged, this, [this](const QString& s) {
        if (s.contains("Flux")) currentFaceBC_.type = BCType::Flux;
        else if (s.contains("No-Flow")) currentFaceBC_.type = BCType::NoFlow;
        else currentFaceBC_.type = BCType::DirichletHead;
    });
    connect(faceValueSpin_, qOverload<double>(&QDoubleSpinBox::valueChanged),
            this, [this](double v) { currentFaceBC_.value = v; });

    connect(nodeTypeCombo_, &QComboBox::currentTextChanged, this, [this](const QString& s) {
        if (s.contains("Pumping")) currentNodeBC_.type = BCType::PumpingWell;
        else currentNodeBC_.type = BCType::DirichletHead;
    });
    connect(nodeValueSpin_, qOverload<double>(&QDoubleSpinBox::valueChanged),
            this, [this](double v) { currentNodeBC_.value = v; });

    connect(grpTopBtn_,    &QPushButton::clicked, this, [this]() { emit signalSelectFaceGroup(FaceGroup::Top); });
    connect(grpBottomBtn_, &QPushButton::clicked, this, [this]() { emit signalSelectFaceGroup(FaceGroup::Bottom); });
    connect(grpXMinBtn_,   &QPushButton::clicked, this, [this]() { emit signalSelectFaceGroup(FaceGroup::XMin); });
    connect(grpXMaxBtn_,   &QPushButton::clicked, this, [this]() { emit signalSelectFaceGroup(FaceGroup::XMax); });
    connect(grpYMinBtn_,   &QPushButton::clicked, this, [this]() { emit signalSelectFaceGroup(FaceGroup::YMin); });
    connect(grpYMaxBtn_,   &QPushButton::clicked, this, [this]() { emit signalSelectFaceGroup(FaceGroup::YMax); });
}

void BCManagerPanel::onFacePicked(long, long surfaceCellId) {
    currentFaceBC_.surfaceFaceIds.push_back(surfaceCellId);
    rebuildLists();
}
void BCManagerPanel::onNodePicked(long pointId) {
    currentNodeBC_.nodeIds.push_back(pointId);
    rebuildLists();
}
void BCManagerPanel::rebuildLists() {
    faceList_->clear();
    for (auto id : currentFaceBC_.surfaceFaceIds) faceList_->addItem(QString::number(id));
    nodeList_->clear();
    for (auto id : currentNodeBC_.nodeIds) nodeList_->addItem(QString::number(id));
}
