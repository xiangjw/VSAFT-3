#include "LegendPanel.h"
#include "MaterialLegendPanel.h"
#include "BoundaryLegendPanel.h"
#include "WellLegendPanel.h"
#include <QVBoxLayout>
#include <QSplitter>

LegendPanel::LegendPanel(QWidget* parent) : QWidget(parent) {
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);
    
    // Use splitter to allow resizing between legend sections
    auto* splitter = new QSplitter(Qt::Vertical, this);
    
    // Create legend panels
    materialLegend_ = new MaterialLegendPanel(this);
    bcLegend_ = new BoundaryLegendPanel(this);
    wellLegend_ = new WellLegendPanel(this);
    
    splitter->addWidget(materialLegend_);
    splitter->addWidget(bcLegend_);
    splitter->addWidget(wellLegend_);
    
    // Set initial sizes (equal distribution)
    splitter->setSizes({100, 100, 100});
    
    mainLayout->addWidget(splitter);
    
    // Connect signals
    connect(materialLegend_, &MaterialLegendPanel::materialColorChanged,
            this, &LegendPanel::signalMaterialColorChanged);
    connect(materialLegend_, &MaterialLegendPanel::materialVisibilityChanged,
            this, &LegendPanel::signalMaterialVisibilityChanged);
    
    connect(bcLegend_, &BoundaryLegendPanel::bcColorChanged,
            this, &LegendPanel::signalBCColorChanged);
    connect(bcLegend_, &BoundaryLegendPanel::bcVisibilityChanged,
            this, &LegendPanel::signalBCVisibilityChanged);
    
    connect(wellLegend_, &WellLegendPanel::categoryVisibilityChanged,
            this, &LegendPanel::signalWellCategoryVisibilityChanged);
}

void LegendPanel::setMaterials(const std::vector<MaterialDef>& materials) {
    materialLegend_->setMaterials(materials);
}

void LegendPanel::setBoundaryConditions(const std::vector<Model::BoundaryConditionDefinition>& bcs) {
    bcLegend_->setBoundaryConditions(bcs);
}

void LegendPanel::updateWellCounts(int notUsed, int pumpingOnly, int monitoringOnly, int both) {
    wellLegend_->updateCounts(notUsed, pumpingOnly, monitoringOnly, both);
}
