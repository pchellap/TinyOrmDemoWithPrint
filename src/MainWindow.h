#pragma once
#include <QMainWindow>
#include <QTabWidget>
#include <QTableWidget>
#include <QPushButton>
#include "LabelPrinter.h"

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);

private slots:
    void showAbout();
    void logout();
    void quitApp();

private:
    void setupPrinter();
    void setupTabs();
    void setupMenu();
    void loadData();
    void addOrderRowWithActions(const int row,const QString& orderId, const QString& customerName, 
                                const QString& productName, const QString& total);

    QTabWidget *tabWidget;
    QTableWidget *productsTable;
    QTableWidget *ordersTable;
    QTableWidget *usersTable;
    LabelPrinter *labelPrinter;
};
