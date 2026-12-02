#pragma once

#include "database/DatabaseManager.h"
#include "domain/PrimitiveRecord.h"
#include "graphics/DiagramScene.h"

#include <QMainWindow>
#include <QPointF>
#include <QString>
#include <optional>

class QButtonGroup;
class QComboBox;
class QGraphicsView;
class QLabel;
class QLineEdit;
class QPushButton;
class QSpinBox;
class QSqlTableModel;
class QTableView;

namespace oop_lab {

/**
 * @brief Main application window uniting the graphics scene, controls, filter bar, and SQLite table view.
 */
class MainWindow final : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(const QString& databasePath = QStringLiteral("primitives.db"),
                        QWidget* parent = nullptr);
    ~MainWindow() override;

    DiagramScene* scene() const;
    QSqlTableModel* model() const;
    QTableView* tableView() const;
    DatabaseManager& databaseManager();

public slots:
    void createPrimitiveAt(const QPointF& scenePos);
    void createPrimitiveAtNextPosition();
    void connectPrimitives(int firstId, int secondId);
    void deleteSelectedPrimitive();
    void applyFilter();
    void resetFilters();

private slots:
    void onShapeComboChanged(int index);
    void onSceneSelectionChanged(std::optional<int> primitiveId);
    void onTableSelectionChanged();
    void onPrimitiveMoved(int primitiveId, const QPointF& newPosition);
    void onConnectByIdClicked();
    void onClearAllClicked();

private:
    void setupUi();
    void setupModelAndView();
    void connectSignals();
    void loadSceneFromDatabase();
    void refreshModelAndStats();
    std::optional<int> currentSelectedId() const;
    QPointF nextDefaultPosition();

    DatabaseManager dbManager_;
    QSqlTableModel* model_ = nullptr;
    DiagramScene* scene_ = nullptr;
    QGraphicsView* graphicsView_ = nullptr;
    QTableView* tableView_ = nullptr;

    QButtonGroup* modeGroup_ = nullptr;
    QPushButton* selectModeBtn_ = nullptr;
    QPushButton* addModeBtn_ = nullptr;
    QPushButton* connectModeBtn_ = nullptr;

    QComboBox* shapeCombo_ = nullptr;
    QSpinBox* widthSpin_ = nullptr;
    QSpinBox* heightSpin_ = nullptr;
    QSpinBox* sidesSpin_ = nullptr;
    QPushButton* addButton_ = nullptr;

    QSpinBox* connectSourceSpin_ = nullptr;
    QSpinBox* connectTargetSpin_ = nullptr;
    QPushButton* connectByIdBtn_ = nullptr;
    QPushButton* deleteBtn_ = nullptr;
    QPushButton* clearAllBtn_ = nullptr;

    QLineEdit* idFilterEdit_ = nullptr;
    QComboBox* typeFilterCombo_ = nullptr;
    QComboBox* countOpCombo_ = nullptr;
    QSpinBox* countFilterSpin_ = nullptr;
    QPushButton* resetFilterBtn_ = nullptr;
    QLabel* statsLabel_ = nullptr;

    int placementCounter_ = 0;
    bool syncingSelection_ = false;
};

} // namespace oop_lab
