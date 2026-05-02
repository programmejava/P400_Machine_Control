#pragma once
#include <QDialog>
#include <QLabel>
#include <QTableWidget>
#include <QComboBox>
#include <QDateTimeEdit>

class DatabaseManager;

/**
 * @brief 烧录统计报表对话框
 */
class StatisticsDialog : public QDialog
{
    Q_OBJECT
public:
    explicit StatisticsDialog(DatabaseManager* db, QWidget* parent = nullptr);

private slots:
    void refresh();

private:
    DatabaseManager* m_db{nullptr};

    QComboBox*     m_cmbChannel{nullptr};
    QDateTimeEdit* m_dtFrom{nullptr};
    QDateTimeEdit* m_dtTo{nullptr};

    QLabel* m_lblTotal{nullptr};
    QLabel* m_lblPass{nullptr};
    QLabel* m_lblFail{nullptr};
    QLabel* m_lblRate{nullptr};

    QTableWidget* m_table{nullptr};
};
