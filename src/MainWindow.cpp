#include "MainWindow.h"
#include <QVBoxLayout>
#include <QMenuBar>
#include <QMenu>
#include <QAction>
#include <QMessageBox>
#include <QApplication>
#include <QHeaderView>
#include "Models/User.h"
#include "Models/Product.h"
#include "Models/Order.h"
#include "Models/OrderProduct.h"

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle("TinyOrmQtDemo");
    resize(1024, 768);

    setupPrinter();
    setupTabs();
    setupMenu();
    loadData();
}

void MainWindow::setupTabs()
{
    tabWidget = new QTabWidget(this);

    // Products tab
    productsTable = new QTableWidget();
    productsTable->setColumnCount(3);
    productsTable->setHorizontalHeaderLabels({"Product ID", "Product", "Price"});
    productsTable->horizontalHeader()->setStretchLastSection(true);
    productsTable->verticalHeader()->setVisible(false);

    // Orders tab
    ordersTable = new QTableWidget();
    ordersTable->setColumnCount(6);
    ordersTable->setHorizontalHeaderLabels({"Order ID", "Customer", "Product", "Total","Barcode","Print"});
    ordersTable->horizontalHeader()->setStretchLastSection(true);
    ordersTable->verticalHeader()->setVisible(false);

    // Users tab
    usersTable = new QTableWidget();
    usersTable->setColumnCount(3);
    usersTable->setHorizontalHeaderLabels({"User ID", "Name", "Email"});
    usersTable->horizontalHeader()->setStretchLastSection(true);
    usersTable->verticalHeader()->setVisible(false);

    tabWidget->addTab(productsTable, "Products");
    tabWidget->addTab(ordersTable, "Orders");
    tabWidget->addTab(usersTable, "Users");

    setCentralWidget(tabWidget);
}

void MainWindow::setupPrinter()
{
    QString jsonFilePath = ":/Configs/labelLayout.json"; // Assuming the JSON file is in resources
    labelPrinter = new LabelPrinter(jsonFilePath, this);

    if (!labelPrinter->isLayoutLoaded()) {
        QMessageBox::warning(this, "Label Printer", "Failed to load label layout from JSON.");
    }
}

void MainWindow::loadData()
{
    // Load users
    auto users = Models::User::all();
    usersTable->setRowCount(users.size());
    for (int i = 0; i < users.size(); ++i) {
        usersTable->setItem(i, 0, new QTableWidgetItem(users[i].getAttribute<QString>("id")));
        usersTable->setItem(i, 1, new QTableWidgetItem(users[i].getAttribute<QString>("name")));
        usersTable->setItem(i, 2, new QTableWidgetItem(users[i].getAttribute<QString>("email")));
    }

    // Load products
    auto products = Models::Product::all();
    productsTable->setRowCount(products.size());
    for (int i = 0; i < products.size(); ++i) {
        productsTable->setItem(i, 0, new QTableWidgetItem(products[i].getAttribute<QString>("id")));
        productsTable->setItem(i, 1, new QTableWidgetItem(products[i].getAttribute<QString>("name")));
        productsTable->setItem(i, 2, new QTableWidgetItem(QString::number(products[i].getAttribute<double>("price"))));
    }

    // Load orders
    auto orders = Models::Order::with({"user", "products"})->get();
    ordersTable->setRowCount(orders.size());
    int i = 0;

    for (auto &order : orders) {
        Models::User *user = order.getRelation<Models::User, Orm::One>("user");
        QString productsSummary;
        
        for (auto *product : order.getRelation<Models::Product>("products")) {
            auto quantity = product->getRelation<Models::OrderProduct, Orm::One>("pivot")
              ->getAttribute<unsigned char>("quantity");
            productsSummary += QString::number(quantity) + "x " + product->getAttribute<QString>("name") + "; ";
        }
        
        // ordersTable->setItem(i, 0, new QTableWidgetItem(QString::number(order.getAttribute<quint64>("id"))));
        // ordersTable->setItem(i, 1, new QTableWidgetItem(user->getAttribute<QString>("name")));
        // ordersTable->setItem(i, 2, new QTableWidgetItem(productsSummary)); 
        // ordersTable->setItem(i, 3, new QTableWidgetItem(QString::number(order.getAttribute<double>("total"), 'f', 2)));
        
        addOrderRowWithActions(i,
            QString::number(order.getAttribute<quint64>("id")),
            user->getAttribute<QString>("name"),
            productsSummary,
            QString::number(order.getAttribute<double>("total"), 'f', 2)
        );
        
        i++;
    }
}

void MainWindow::addOrderRowWithActions(const int row,const QString& orderId, const QString& customerName, 
                            const QString& productName, const QString& total)
{
    ordersTable->insertRow(row);

    // --- 1. Construct the Code 39 Compatible String ---

    // 1. Sanitize Customer Name: Use only the first initial and last name (or a simple customer ID)
    //    and convert to uppercase to maximize Code 39 compatibility.
    //    For this example, we'll just simplify the name.
    QString sanitizedCustomer = customerName.simplified().replace(" ", "-").toUpper();
    
    // 2. Sanitize Total: Remove the decimal point for easier Code 39 encoding and prepend 'T'.
    QString sanitizedTotal = total.toUpper();
    sanitizedTotal.remove('.'); // Remove decimal point
    sanitizedTotal.remove(','); // Remove comma if any
    sanitizedTotal = "T" + sanitizedTotal; // Prepend 'T' to indicate
    // 3. Combine the fields using a hyphen (-) separator
    QString barcodeContentString = QString("%1-%2-%3")
                                     .arg(orderId.toUpper())
                                     .arg(sanitizedCustomer)
                                     .arg(sanitizedTotal);
    
    // Example: "O1234-ALICE-SMITH-T15099" (depending on how you sanitize the name)
    // For simplicity and strict Code 39 compliance, often only the Order ID is used:
    // QString barcodeContentString = orderId.toUpper(); 

    // --- 2. Set Standard QTableWidgetItems ---
    
    ordersTable->setItem(row, 0, new QTableWidgetItem(orderId));
    ordersTable->setItem(row, 1, new QTableWidgetItem(customerName));
    ordersTable->setItem(row, 2, new QTableWidgetItem(productName));
    ordersTable->setItem(row, 3, new QTableWidgetItem(total));

    // --- 3. Column 5: Barcode Content String ---
    // Store the generated string in the table cell
    QTableWidgetItem* barcodeItem = new QTableWidgetItem(barcodeContentString);
    ordersTable->setItem(row, 4, barcodeItem); 

    // --- 4. Column 6: Print Button (Widget) ---
    QPushButton* printButton = new QPushButton("Print");
    
    QObject::connect(printButton, &QPushButton::clicked, [=]() {
        qDebug() << "Preparing to print order:" << orderId;
        qDebug() << "Barcode Data for Printing:" << barcodeContentString;
        // Call your actual printing logic here, passing the orderId and barcodeContentString
        labelPrinter->printLabel({
            {"orderId", orderId},
            {"customerName", customerName},
            {"productName", productName},
            {"total", total},
            {"barcodeContentString", barcodeContentString}
        }, tabWidget);

    });

    ordersTable->setCellWidget(row, 5, printButton);

    ordersTable->setRowHeight(row, printButton->sizeHint().height() + 5);
}

void MainWindow::setupMenu()
{
    auto *fileMenu = menuBar()->addMenu("&File");

    QAction *aboutAction = new QAction("&About", this);
    QAction *logoutAction = new QAction("&Logout", this);
    QAction *quitAction = new QAction("&Quit", this);

    fileMenu->addAction(aboutAction);
    fileMenu->addAction(logoutAction);
    fileMenu->addSeparator();
    fileMenu->addAction(quitAction);

    connect(aboutAction, &QAction::triggered, this, &MainWindow::showAbout);
    connect(logoutAction, &QAction::triggered, this, &MainWindow::logout);
    connect(quitAction, &QAction::triggered, this, &MainWindow::quitApp);
}

void MainWindow::showAbout()
{
    QMessageBox aboutBox;
    aboutBox.setWindowTitle("About");
    aboutBox.setTextFormat(Qt::RichText);
    aboutBox.setText(R"(
    <b>TinyOrmQtDemo</b><br>
    © 2025<br><br>
    This application uses the Qt framework.<br>
    © The Qt Company Ltd.<br>
    Licensed under the GNU Lesser General Public License (LGPL) version 3.<br><br>
    You may obtain the Qt source code from:<br>
    <a href="https://www.qt.io/download">https://www.qt.io/download</a>
    )");
    aboutBox.exec();
}

void MainWindow::logout()
{
    QMessageBox::information(this, "Logout", "Logging out...");
    // Add logout logic here
}

void MainWindow::quitApp()
{
    QApplication::quit();
}
