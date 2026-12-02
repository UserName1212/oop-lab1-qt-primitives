#include "ui/MainWindow.h"

#include "domain/ShapeType.h"
#include "model/PrimitiveFilter.h"
#include "model/ShapeCountDelegate.h"

#include <QAbstractItemView>
#include <QButtonGroup>
#include <QComboBox>
#include <QFormLayout>
#include <QGraphicsView>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QItemSelectionModel>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPainter>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QSplitter>
#include <QSqlTableModel>
#include <QStatusBar>
#include <QTableView>
#include <QVBoxLayout>
#include <QWidget>

namespace oop_lab {

MainWindow::MainWindow(const QString& databasePath, QWidget* parent)
    : QMainWindow(parent)
{
    setWindowTitle(QStringLiteral("ООП Лабораторная работа — Графические примитивы и SQLite"));
    resize(1280, 780);

    if (!dbManager_.open(databasePath)) {
        QMessageBox::critical(this,
                              QStringLiteral("Ошибка базы данных"),
                              QStringLiteral("Не удалось открыть SQLite БД:\n%1")
                                  .arg(dbManager_.lastError()));
    }

    setupUi();
    setupModelAndView();
    connectSignals();
    loadSceneFromDatabase();
    refreshModelAndStats();
}

MainWindow::~MainWindow()
{
    if (scene_ != nullptr) {
        scene_->disconnect(this);
        scene_->clearDiagram();
    }
    if (tableView_ != nullptr && tableView_->selectionModel() != nullptr) {
        tableView_->selectionModel()->disconnect(this);
    }
    delete model_;
    model_ = nullptr;
    dbManager_.close();
}

DiagramScene* MainWindow::scene() const
{
    return scene_;
}

QSqlTableModel* MainWindow::model() const
{
    return model_;
}

QTableView* MainWindow::tableView() const
{
    return tableView_;
}

DatabaseManager& MainWindow::databaseManager()
{
    return dbManager_;
}

void MainWindow::setupUi()
{
    auto* central = new QWidget(this);
    auto* mainLayout = new QVBoxLayout(central);
    mainLayout->setContentsMargins(10, 10, 10, 10);
    mainLayout->setSpacing(8);

    auto* splitter = new QSplitter(Qt::Horizontal, central);

    // Left panel: controls + graphics scene
    auto* leftContainer = new QWidget(splitter);
    auto* leftLayout = new QVBoxLayout(leftContainer);
    leftLayout->setContentsMargins(0, 0, 0, 0);
    leftLayout->setSpacing(8);

    auto* controlsRow = new QHBoxLayout();
    controlsRow->setSpacing(8);

    // Mode group
    auto* modeBox = new QGroupBox(QStringLiteral("Режим сцены"), leftContainer);
    auto* modeLayout = new QHBoxLayout(modeBox);
    modeGroup_ = new QButtonGroup(this);
    modeGroup_->setExclusive(true);

    selectModeBtn_ = new QPushButton(QStringLiteral("Выбор / Перемещение"), modeBox);
    addModeBtn_ = new QPushButton(QStringLiteral("Добавить кликом"), modeBox);
    connectModeBtn_ = new QPushButton(QStringLiteral("Связать линией"), modeBox);

    for (QPushButton* btn : {selectModeBtn_, addModeBtn_, connectModeBtn_}) {
        btn->setCheckable(true);
        modeLayout->addWidget(btn);
    }
    modeGroup_->addButton(selectModeBtn_, static_cast<int>(DiagramScene::InteractionMode::SelectAndMove));
    modeGroup_->addButton(addModeBtn_, static_cast<int>(DiagramScene::InteractionMode::AddPrimitive));
    modeGroup_->addButton(connectModeBtn_, static_cast<int>(DiagramScene::InteractionMode::ConnectPrimitives));
    selectModeBtn_->setChecked(true);

    controlsRow->addWidget(modeBox);

    // Shape creation group
    auto* shapeBox = new QGroupBox(QStringLiteral("Параметры фигуры"), leftContainer);
    auto* shapeLayout = new QHBoxLayout(shapeBox);

    shapeCombo_ = new QComboBox(shapeBox);
    for (ShapeType type : allShapeTypes()) {
        shapeCombo_->addItem(shapeTypeToString(type), static_cast<int>(type));
    }

    widthSpin_ = new QSpinBox(shapeBox);
    widthSpin_->setRange(20, 400);
    widthSpin_->setValue(110);
    widthSpin_->setPrefix(QStringLiteral("Ш: "));

    heightSpin_ = new QSpinBox(shapeBox);
    heightSpin_->setRange(20, 400);
    heightSpin_->setValue(75);
    heightSpin_->setPrefix(QStringLiteral("В: "));

    sidesSpin_ = new QSpinBox(shapeBox);
    sidesSpin_->setRange(3, 12);
    sidesSpin_->setValue(5);
    sidesSpin_->setPrefix(QStringLiteral("Углы: "));
    sidesSpin_->setEnabled(false);

    addButton_ = new QPushButton(QStringLiteral("+ Добавить фигуру"), shapeBox);

    shapeLayout->addWidget(shapeCombo_);
    shapeLayout->addWidget(widthSpin_);
    shapeLayout->addWidget(heightSpin_);
    shapeLayout->addWidget(sidesSpin_);
    shapeLayout->addWidget(addButton_);

    controlsRow->addWidget(shapeBox, 1);
    leftLayout->addLayout(controlsRow);

    // Graphics scene and view
    scene_ = new DiagramScene(this);
    graphicsView_ = new QGraphicsView(scene_, leftContainer);
    graphicsView_->setRenderHint(QPainter::Antialiasing, true);
    graphicsView_->setViewportUpdateMode(QGraphicsView::FullViewportUpdate);
    leftLayout->addWidget(graphicsView_, 1);

    // Bottom scene actions (connect by ID + delete + clear)
    auto* sceneActionsBox = new QGroupBox(QStringLiteral("Управление связями и удалением"), leftContainer);
    auto* sceneActionsLayout = new QHBoxLayout(sceneActionsBox);

    connectSourceSpin_ = new QSpinBox(sceneActionsBox);
    connectSourceSpin_->setRange(1, 999999);
    connectSourceSpin_->setPrefix(QStringLiteral("Из #"));

    connectTargetSpin_ = new QSpinBox(sceneActionsBox);
    connectTargetSpin_->setRange(1, 999999);
    connectTargetSpin_->setPrefix(QStringLiteral("В #"));

    connectByIdBtn_ = new QPushButton(QStringLiteral("Связать по ID"), sceneActionsBox);
    deleteBtn_ = new QPushButton(QStringLiteral("Удалить выбранную"), sceneActionsBox);
    clearAllBtn_ = new QPushButton(QStringLiteral("Очистить сцену и БД"), sceneActionsBox);

    sceneActionsLayout->addWidget(connectSourceSpin_);
    sceneActionsLayout->addWidget(connectTargetSpin_);
    sceneActionsLayout->addWidget(connectByIdBtn_);
    sceneActionsLayout->addStretch();
    sceneActionsLayout->addWidget(deleteBtn_);
    sceneActionsLayout->addWidget(clearAllBtn_);
    leftLayout->addWidget(sceneActionsBox);

    // Right panel: filter + QTableView
    auto* rightContainer = new QWidget(splitter);
    auto* rightLayout = new QVBoxLayout(rightContainer);
    rightLayout->setContentsMargins(0, 0, 0, 0);
    rightLayout->setSpacing(8);

    auto* filterBox = new QGroupBox(QStringLiteral("Фильтрация (только отображение, без изменения БД)"), rightContainer);
    auto* filterForm = new QFormLayout(filterBox);

    idFilterEdit_ = new QLineEdit(filterBox);
    idFilterEdit_->setObjectName(QStringLiteral("idFilterEdit"));
    idFilterEdit_->setPlaceholderText(QStringLiteral("Напр.: 1, 3, 5-8"));
    idFilterEdit_->setClearButtonEnabled(true);

    typeFilterCombo_ = new QComboBox(filterBox);
    typeFilterCombo_->addItem(QStringLiteral("Все типы"), -1);
    for (ShapeType type : allShapeTypes()) {
        typeFilterCombo_->addItem(shapeTypeToString(type), static_cast<int>(type));
    }

    auto* countRow = new QHBoxLayout();
    countOpCombo_ = new QComboBox(filterBox);
    countOpCombo_->addItem(QStringLiteral("Любое"), static_cast<int>(PrimitiveFilter::CountOperator::Any));
    countOpCombo_->addItem(QStringLiteral("= Равно"), static_cast<int>(PrimitiveFilter::CountOperator::Equal));
    countOpCombo_->addItem(QStringLiteral(">= Не менее"), static_cast<int>(PrimitiveFilter::CountOperator::GreaterOrEqual));
    countOpCombo_->addItem(QStringLiteral("<= Не более"), static_cast<int>(PrimitiveFilter::CountOperator::LessOrEqual));

    countFilterSpin_ = new QSpinBox(filterBox);
    countFilterSpin_->setRange(1, 9999);
    countFilterSpin_->setValue(1);
    countFilterSpin_->setEnabled(false);

    resetFilterBtn_ = new QPushButton(QStringLiteral("Сбросить"), filterBox);

    countRow->addWidget(countOpCombo_, 1);
    countRow->addWidget(countFilterSpin_);
    countRow->addWidget(resetFilterBtn_);

    filterForm->addRow(QStringLiteral("Номера (ID):"), idFilterEdit_);
    filterForm->addRow(QStringLiteral("Тип фигуры:"), typeFilterCombo_);
    filterForm->addRow(QStringLiteral("Количество:"), countRow);
    rightLayout->addWidget(filterBox);

    tableView_ = new QTableView(rightContainer);
    tableView_->setSelectionBehavior(QAbstractItemView::SelectRows);
    tableView_->setSelectionMode(QAbstractItemView::SingleSelection);
    tableView_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    tableView_->setAlternatingRowColors(true);
    tableView_->verticalHeader()->setVisible(false);
    tableView_->verticalHeader()->setDefaultSectionSize(34);
    rightLayout->addWidget(tableView_, 1);

    statsLabel_ = new QLabel(rightContainer);
    rightLayout->addWidget(statsLabel_);

    splitter->addWidget(leftContainer);
    splitter->addWidget(rightContainer);
    splitter->setStretchFactor(0, 3);
    splitter->setStretchFactor(1, 2);

    mainLayout->addWidget(splitter);
    setCentralWidget(central);

    statusBar()->showMessage(QStringLiteral("Готово. Выберите режим добавления или нажмите «+ Добавить фигуру»."));
}

void MainWindow::setupModelAndView()
{
    model_ = new QSqlTableModel(this, dbManager_.database());
    model_->setTable(QStringLiteral("primitives"));
    model_->setEditStrategy(QSqlTableModel::OnManualSubmit);
    model_->setSort(DatabaseManager::ColId, Qt::AscendingOrder);

    model_->setHeaderData(DatabaseManager::ColId, Qt::Horizontal, QStringLiteral("ID"));
    model_->setHeaderData(DatabaseManager::ColShapeType, Qt::Horizontal, QStringLiteral("Тип фигуры"));
    model_->setHeaderData(DatabaseManager::ColConnectedIds, Qt::Horizontal, QStringLiteral("Связи (ID)"));
    model_->setHeaderData(DatabaseManager::ColTypeCount, Qt::Horizontal, QStringLiteral("Кол-во фигур"));

    tableView_->setModel(model_);
    tableView_->setItemDelegateForColumn(
        DatabaseManager::ColTypeCount,
        new ShapeCountDelegate(DatabaseManager::ColShapeType, tableView_));

    QHeaderView* header = tableView_->horizontalHeader();
    header->setSectionResizeMode(DatabaseManager::ColId, QHeaderView::ResizeToContents);
    header->setSectionResizeMode(DatabaseManager::ColShapeType, QHeaderView::ResizeToContents);
    header->setSectionResizeMode(DatabaseManager::ColConnectedIds, QHeaderView::Stretch);
    header->setSectionResizeMode(DatabaseManager::ColTypeCount, QHeaderView::ResizeToContents);
}

void MainWindow::connectSignals()
{
    connect(modeGroup_, &QButtonGroup::idClicked, this, [this](int id) {
        const auto mode = static_cast<DiagramScene::InteractionMode>(id);
        scene_->setInteractionMode(mode);
        switch (mode) {
        case DiagramScene::InteractionMode::SelectAndMove:
            statusBar()->showMessage(QStringLiteral("Режим: выбор и перемещение фигур."));
            break;
        case DiagramScene::InteractionMode::AddPrimitive:
            statusBar()->showMessage(QStringLiteral("Режим: кликните по сцене, чтобы добавить фигуру."));
            break;
        case DiagramScene::InteractionMode::ConnectPrimitives:
            statusBar()->showMessage(QStringLiteral("Режим связывания: выберите первую фигуру, затем вторую."));
            break;
        }
    });

    connect(shapeCombo_, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &MainWindow::onShapeComboChanged);
    connect(addButton_, &QPushButton::clicked, this, &MainWindow::createPrimitiveAtNextPosition);
    connect(connectByIdBtn_, &QPushButton::clicked, this, &MainWindow::onConnectByIdClicked);
    connect(deleteBtn_, &QPushButton::clicked, this, &MainWindow::deleteSelectedPrimitive);
    connect(clearAllBtn_, &QPushButton::clicked, this, &MainWindow::onClearAllClicked);

    connect(scene_, &DiagramScene::addPrimitiveRequested, this, &MainWindow::createPrimitiveAt);
    connect(scene_, &DiagramScene::connectionRequested, this, &MainWindow::connectPrimitives);
    connect(scene_, &DiagramScene::primitiveMoved, this, &MainWindow::onPrimitiveMoved);
    connect(scene_, &DiagramScene::primitiveSelectionChanged, this, &MainWindow::onSceneSelectionChanged);
    connect(scene_, &DiagramScene::deleteSelectedRequested, this, [this](int id) {
        scene_->selectPrimitive(id);
        deleteSelectedPrimitive();
    });

    connect(tableView_->selectionModel(), &QItemSelectionModel::selectionChanged,
            this, &MainWindow::onTableSelectionChanged);

    connect(idFilterEdit_, &QLineEdit::textChanged, this, &MainWindow::applyFilter);
    connect(typeFilterCombo_, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &MainWindow::applyFilter);
    connect(countOpCombo_, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, [this](int) {
                const auto op = static_cast<PrimitiveFilter::CountOperator>(countOpCombo_->currentData().toInt());
                countFilterSpin_->setEnabled(op != PrimitiveFilter::CountOperator::Any);
                applyFilter();
            });
    connect(countFilterSpin_, QOverload<int>::of(&QSpinBox::valueChanged),
            this, &MainWindow::applyFilter);
    connect(resetFilterBtn_, &QPushButton::clicked, this, &MainWindow::resetFilters);
}

void MainWindow::loadSceneFromDatabase()
{
    scene_->clearDiagram();

    const QList<PrimitiveRecord> records = dbManager_.allPrimitives();
    for (const PrimitiveRecord& record : records) {
        scene_->addPrimitiveRecord(record);
    }

    const QList<ConnectionRecord> connections = dbManager_.allConnections();
    for (const ConnectionRecord& conn : connections) {
        scene_->addConnection(conn.sourceId, conn.targetId);
    }
}

void MainWindow::createPrimitiveAtNextPosition()
{
    createPrimitiveAt(nextDefaultPosition());
}

void MainWindow::createPrimitiveAt(const QPointF& scenePos)
{
    PrimitiveSpec spec;
    spec.type = static_cast<ShapeType>(shapeCombo_->currentData().toInt());
    spec.width = static_cast<double>(widthSpin_->value());
    spec.height = static_cast<double>(heightSpin_->value());
    spec.sides = sidesSpin_->value();
    spec.position = scenePos;

    const auto created = dbManager_.addPrimitive(spec);
    if (!created.has_value()) {
        statusBar()->showMessage(QStringLiteral("Ошибка добавления: %1").arg(dbManager_.lastError()));
        return;
    }

    scene_->addPrimitiveRecord(*created);
    scene_->selectPrimitive(created->id);
    refreshModelAndStats();
    statusBar()->showMessage(QStringLiteral("Добавлена фигура #%1 (%2).")
                                 .arg(created->id)
                                 .arg(shapeTypeToString(created->type)));
}

void MainWindow::connectPrimitives(int firstId, int secondId)
{
    if (!dbManager_.addConnection(firstId, secondId)) {
        statusBar()->showMessage(dbManager_.lastError());
        return;
    }

    scene_->addConnection(firstId, secondId);
    refreshModelAndStats();
    statusBar()->showMessage(QStringLiteral("Создана связь между фигурами #%1 и #%2.")
                                 .arg(firstId)
                                 .arg(secondId));
}

void MainWindow::deleteSelectedPrimitive()
{
    const auto selectedId = currentSelectedId();
    if (!selectedId.has_value()) {
        statusBar()->showMessage(QStringLiteral("Выберите фигуру на сцене или в таблице для удаления."));
        return;
    }

    if (!dbManager_.removePrimitive(*selectedId)) {
        statusBar()->showMessage(QStringLiteral("Ошибка удаления: %1").arg(dbManager_.lastError()));
        return;
    }

    scene_->removePrimitiveItem(*selectedId);
    refreshModelAndStats();
    statusBar()->showMessage(QStringLiteral("Фигура #%1 и все её связи удалены.").arg(*selectedId));
}

void MainWindow::applyFilter()
{
    PrimitiveFilter filter;
    filter.idExpression = idFilterEdit_->text();
    const int typeData = typeFilterCombo_->currentData().toInt();
    if (typeData >= 0) {
        filter.shapeType = static_cast<ShapeType>(typeData);
    }
    filter.countOperator = static_cast<PrimitiveFilter::CountOperator>(countOpCombo_->currentData().toInt());
    filter.countValue = countFilterSpin_->value();

    idFilterEdit_->setStyleSheet(filter.hasValidIdExpression()
                                     ? QString()
                                     : QStringLiteral("border: 1px solid #DC2626;"));

    model_->setFilter(filter.toSqlWhereClause());
    refreshModelAndStats();
}

void MainWindow::resetFilters()
{
    const QSignalBlocker b1(idFilterEdit_);
    const QSignalBlocker b2(typeFilterCombo_);
    const QSignalBlocker b3(countOpCombo_);
    const QSignalBlocker b4(countFilterSpin_);

    idFilterEdit_->clear();
    idFilterEdit_->setStyleSheet(QString());
    typeFilterCombo_->setCurrentIndex(0);
    countOpCombo_->setCurrentIndex(0);
    countFilterSpin_->setValue(1);
    countFilterSpin_->setEnabled(false);

    model_->setFilter(QString());
    refreshModelAndStats();
}

void MainWindow::onShapeComboChanged(int /*index*/)
{
    const auto type = static_cast<ShapeType>(shapeCombo_->currentData().toInt());
    sidesSpin_->setEnabled(type == ShapeType::Polygon);
}

void MainWindow::onSceneSelectionChanged(std::optional<int> primitiveId)
{
    if (syncingSelection_) {
        return;
    }
    syncingSelection_ = true;

    tableView_->clearSelection();
    if (primitiveId.has_value()) {
        for (int row = 0; row < model_->rowCount(); ++row) {
            if (model_->index(row, DatabaseManager::ColId).data().toInt() == *primitiveId) {
                tableView_->selectRow(row);
                break;
            }
        }
    }

    syncingSelection_ = false;
}

void MainWindow::onTableSelectionChanged()
{
    if (syncingSelection_) {
        return;
    }
    syncingSelection_ = true;

    const QModelIndexList rows = tableView_->selectionModel()->selectedRows();
    if (rows.isEmpty()) {
        scene_->clearSelection();
    } else {
        const int id = model_->index(rows.first().row(), DatabaseManager::ColId).data().toInt();
        scene_->selectPrimitive(id);
    }

    syncingSelection_ = false;
}

void MainWindow::onPrimitiveMoved(int primitiveId, const QPointF& newPosition)
{
    dbManager_.updatePrimitivePosition(primitiveId, newPosition);
}

void MainWindow::onConnectByIdClicked()
{
    connectPrimitives(connectSourceSpin_->value(), connectTargetSpin_->value());
}

void MainWindow::onClearAllClicked()
{
    if (dbManager_.totalCount() == 0) {
        return;
    }

    const auto reply = QMessageBox::question(
        this,
        QStringLiteral("Подтверждение"),
        QStringLiteral("Удалить все фигуры и связи из сцены и базы данных?"));
    if (reply != QMessageBox::Yes) {
        return;
    }

    if (dbManager_.clearAll()) {
        scene_->clearDiagram();
        placementCounter_ = 0;
        refreshModelAndStats();
        statusBar()->showMessage(QStringLiteral("Сцена и база данных очищены."));
    }
}

void MainWindow::refreshModelAndStats()
{
    if (model_ == nullptr) {
        return;
    }

    const auto previouslySelected = currentSelectedId();
    model_->select();
    while (model_->canFetchMore()) {
        model_->fetchMore();
    }

    if (previouslySelected.has_value()) {
        onSceneSelectionChanged(previouslySelected);
    }

    const int shown = model_->rowCount();
    const int total = dbManager_.totalCount();
    statsLabel_->setText(
        QStringLiteral("Отображается записей: %1 из %2  |  Прямоуг.: %3, Эллипсы: %4, Многоуг.: %5")
            .arg(shown)
            .arg(total)
            .arg(dbManager_.countByType(ShapeType::Rectangle))
            .arg(dbManager_.countByType(ShapeType::Ellipse))
            .arg(dbManager_.countByType(ShapeType::Polygon)));
}

std::optional<int> MainWindow::currentSelectedId() const
{
    if (const auto sceneId = scene_->selectedPrimitiveId(); sceneId.has_value()) {
        return sceneId;
    }
    const QModelIndexList rows = tableView_->selectionModel()->selectedRows();
    if (!rows.isEmpty()) {
        return model_->index(rows.first().row(), DatabaseManager::ColId).data().toInt();
    }
    return std::nullopt;
}

QPointF MainWindow::nextDefaultPosition()
{
    const int index = placementCounter_++;
    const int col = index % 4;
    const int row = (index / 4) % 4;
    return QPointF(-210.0 + col * 140.0, -150.0 + row * 110.0);
}

} // namespace oop_lab
