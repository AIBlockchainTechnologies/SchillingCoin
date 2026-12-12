// Copyright (c) 2019-2020, 2026 The SchillingCoin developers
// Distributed under the MIT software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.

#include "qt/schillingcoin/schillingcoingui.h"

#ifdef Q_OS_MAC
#include "macdockiconhandler.h"
#endif

#include "qt/guiutil.h"
#include "clientmodel.h"
#include "optionsmodel.h"
#include "networkstyle.h"
#include "notificator.h"
#include "walletcontroller.h"
#include "guiinterface.h"
#include "qt/schillingcoin/qtutils.h"
#include "qt/schillingcoin/defaultdialog.h"
#include "qt/schillingcoin/settings/settingsfaqwidget.h"

#include <QDesktopWidget>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QApplication>
#include <QColor>
#include <QShortcut>
#include <QKeySequence>
#include <QWindowStateChangeEvent>
#include <QMessageBox>

#include "util.h"

#include "init.h"
#include "wallet/wallet.h"

#include <QMetaObject>
#include <boost/signals2/connection.hpp>

#define BASE_WINDOW_WIDTH 1200
#define BASE_WINDOW_HEIGHT 740
#define BASE_WINDOW_MIN_HEIGHT 620
#define BASE_WINDOW_MIN_WIDTH 1100


const QString SchillingCoinGUI::DEFAULT_WALLET = "~Default";

SchillingCoinGUI::SchillingCoinGUI(const NetworkStyle* networkStyle, QWidget* parent) :
        QMainWindow(parent),
        clientModel(nullptr){

    /* Open CSS when configured */
    this->setStyleSheet(GUIUtil::loadStyleSheet());
    this->setMinimumSize(BASE_WINDOW_MIN_WIDTH, BASE_WINDOW_MIN_HEIGHT);


    // Adapt screen size
    QRect rec = QApplication::desktop()->screenGeometry();
    int adaptedHeight = (rec.height() < BASE_WINDOW_HEIGHT) ?  BASE_WINDOW_MIN_HEIGHT : BASE_WINDOW_HEIGHT;
    int adaptedWidth = (rec.width() < BASE_WINDOW_WIDTH) ?  BASE_WINDOW_MIN_WIDTH : BASE_WINDOW_WIDTH;
    GUIUtil::restoreWindowGeometry(
            "nWindow",
            QSize(adaptedWidth, adaptedHeight),
            this
    );

#ifdef ENABLE_WALLET
    /* if compiled with wallet support, -disablewallet can still disable the wallet */
    enableWallet = !gArgs.GetBoolArg("-disablewallet", false);
#else
    enableWallet = false;
#endif // ENABLE_WALLET

    QString windowTitle = tr("Schilling Coin") + " - ";
    windowTitle += ((enableWallet) ? tr("Wallet") : tr("Node"));
    windowTitle += " " + networkStyle->getTitleAddText();
    setWindowTitle(windowTitle);

#ifndef Q_OS_MAC
    QApplication::setWindowIcon(networkStyle->getAppIcon());
    setWindowIcon(networkStyle->getAppIcon());
#else
    MacDockIconHandler::instance()->setIcon(networkStyle->getAppIcon());
#endif

#ifdef ENABLE_WALLET
    // Create wallet frame
    if(enableWallet){

        QFrame* centralWidget = new QFrame(this);
        this->setMinimumWidth(BASE_WINDOW_MIN_WIDTH);
        this->setMinimumHeight(BASE_WINDOW_MIN_HEIGHT);
        QHBoxLayout* centralWidgetLayouot = new QHBoxLayout();
        centralWidget->setLayout(centralWidgetLayouot);
        centralWidgetLayouot->setContentsMargins(0,0,0,0);
        centralWidgetLayouot->setSpacing(0);

        centralWidget->setProperty("cssClass", "container");
        centralWidget->setStyleSheet("padding:0px; border:none; margin:0px;");

        // First the nav
        navMenu = new NavMenuWidget(this);
        centralWidgetLayouot->addWidget(navMenu);

        this->setCentralWidget(centralWidget);
        this->setContentsMargins(0,0,0,0);

        QFrame *container = new QFrame(centralWidget);
        container->setContentsMargins(0,0,0,0);
        centralWidgetLayouot->addWidget(container);

        // Then topbar + the stackedWidget
        QVBoxLayout *baseScreensContainer = new QVBoxLayout(this);
        baseScreensContainer->setMargin(0);
        baseScreensContainer->setSpacing(0);
        baseScreensContainer->setContentsMargins(0,0,0,0);
        container->setLayout(baseScreensContainer);

        // Insert the topbar
        topBar = new TopBar(this);
        topBar->setContentsMargins(0,0,0,0);
        baseScreensContainer->addWidget(topBar);

        // Now stacked widget
        stackedContainer = new QStackedWidget(this);
        QSizePolicy sizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
        stackedContainer->setSizePolicy(sizePolicy);
        stackedContainer->setContentsMargins(0,0,0,0);
        baseScreensContainer->addWidget(stackedContainer);

        // Init
        dashboard = new DashboardWidget(this);
        sendWidget = new SendWidget(this);
        receiveWidget = new ReceiveWidget(this);
        addressesWidget = new AddressesWidget(this);
        masterNodesWidget = new MasterNodesWidget(this);
        coldStakingWidget = new ColdStakingWidget(this);
        settingsWidget = new SettingsWidget(this);

        // Add to parent
        stackedContainer->addWidget(dashboard);
        stackedContainer->addWidget(sendWidget);
        stackedContainer->addWidget(receiveWidget);
        stackedContainer->addWidget(addressesWidget);
        stackedContainer->addWidget(masterNodesWidget);
        stackedContainer->addWidget(coldStakingWidget);
        stackedContainer->addWidget(settingsWidget);
        stackedContainer->setCurrentWidget(dashboard);

    } else
#endif
    {
        // When compiled without wallet or -disablewallet is provided,
        // the central widget is the rpc console.
        rpcConsole = new RPCConsole(enableWallet ? this : nullptr);
        setCentralWidget(rpcConsole);
    }

    // Create actions for the toolbar, menu bar and tray/dock icon
    createActions(networkStyle);

    // Create system tray icon and notification
    createTrayIcon(networkStyle);

    // Connect events
    connectActions();

    // TODO: Add event filter??
    // // Install event filter to be able to catch status tip events (QEvent::StatusTip)
    //    this->installEventFilter(this);

    // Subscribe to notifications from core
    subscribeToCoreSignals();

}

void SchillingCoinGUI::createActions(const NetworkStyle* networkStyle){
    toggleHideAction = new QAction(networkStyle->getAppIcon(), tr("&Show / Hide"), this);
    toggleHideAction->setStatusTip(tr("Show or hide the main Window"));

    quitAction = new QAction(QIcon(":/icons/quit"), tr("E&xit"), this);
    quitAction->setStatusTip(tr("Quit application"));
    quitAction->setShortcut(QKeySequence(Qt::CTRL + Qt::Key_Q));
    quitAction->setMenuRole(QAction::QuitRole);

    connect(toggleHideAction, SIGNAL(triggered()), this, SLOT(toggleHidden()));
    connect(quitAction, SIGNAL(triggered()), qApp, SLOT(quit()));
}

/**
 * Here add every event connection
 */
void SchillingCoinGUI::connectActions() {
    QShortcut *consoleShort = new QShortcut(this);
    consoleShort->setKey(QKeySequence(SHORT_KEY + Qt::Key_C));
    connect(consoleShort, &QShortcut::activated, [this](){
        navMenu->selectSettings();
        settingsWidget->showDebugConsole();
        goToSettings();
    });
    connect(topBar, &TopBar::showHide, this, &SchillingCoinGUI::showHide);
    connect(topBar, &TopBar::themeChanged, this, &SchillingCoinGUI::changeTheme);
    connect(topBar, &TopBar::onShowHideColdStakingChanged, navMenu, &NavMenuWidget::onShowHideColdStakingChanged);
    connect(settingsWidget, &SettingsWidget::showHide, this, &SchillingCoinGUI::showHide);
    connect(sendWidget, &SendWidget::showHide, this, &SchillingCoinGUI::showHide);
    connect(receiveWidget, &ReceiveWidget::showHide, this, &SchillingCoinGUI::showHide);
    connect(addressesWidget, &AddressesWidget::showHide, this, &SchillingCoinGUI::showHide);
    connect(masterNodesWidget, &MasterNodesWidget::showHide, this, &SchillingCoinGUI::showHide);
    connect(masterNodesWidget, &MasterNodesWidget::execDialog, this, &SchillingCoinGUI::execDialog);
    connect(coldStakingWidget, &ColdStakingWidget::showHide, this, &SchillingCoinGUI::showHide);
    connect(coldStakingWidget, &ColdStakingWidget::execDialog, this, &SchillingCoinGUI::execDialog);
    connect(settingsWidget, &SettingsWidget::execDialog, this, &SchillingCoinGUI::execDialog);
}


void SchillingCoinGUI::createTrayIcon(const NetworkStyle* networkStyle) {
#ifndef Q_OS_MAC
    trayIcon = new QSystemTrayIcon(this);
    QString toolTip = tr("Schilling Coin client") + " " + networkStyle->getTitleAddText();
    trayIcon->setToolTip(toolTip);
    trayIcon->setIcon(networkStyle->getAppIcon());
    trayIcon->hide();
#endif
    notificator = new Notificator(QApplication::applicationName(), trayIcon, this);
}

//
SchillingCoinGUI::~SchillingCoinGUI() {
    // Unsubscribe from notifications from core
    unsubscribeFromCoreSignals();

    GUIUtil::saveWindowGeometry("nWindow", this);
    if (trayIcon) // Hide tray icon, as deleting will let it linger until quit (on Ubuntu)
        trayIcon->hide();
#ifdef Q_OS_MAC
    MacDockIconHandler::cleanup();
#endif
}


/** Get restart command-line parameters and request restart */
void SchillingCoinGUI::handleRestart(QStringList args){
    if (!ShutdownRequested())
        Q_EMIT requestedRestart(args);
}


void SchillingCoinGUI::setClientModel(ClientModel* clientModel) {
    this->clientModel = clientModel;
    if(this->clientModel) {

        // Create system tray menu (or setup the dock menu) that late to prevent users from calling actions,
        // while the client has not yet fully loaded
        createTrayIconMenu();

        topBar->setClientModel(clientModel);
        dashboard->setClientModel(clientModel);
        sendWidget->setClientModel(clientModel);
        settingsWidget->setClientModel(clientModel);

        // Receive and report messages from client model
        connect(clientModel, SIGNAL(message(QString, QString, unsigned int)), this, SLOT(message(QString, QString, unsigned int)));
        connect(topBar, SIGNAL(walletSynced(bool)), dashboard, SLOT(walletSynced(bool)));
        connect(topBar, SIGNAL(walletSynced(bool)), coldStakingWidget, SLOT(walletSynced(bool)));

        // Get restart command-line parameters and handle restart
        connect(settingsWidget, &SettingsWidget::handleRestart, [this](QStringList arg){handleRestart(arg);});

        if (rpcConsole) {
            rpcConsole->setClientModel(clientModel);
        }

        if (trayIcon) {
            trayIcon->show();
        }
    } else {
        // Disable possibility to show main window via action
        toggleHideAction->setEnabled(false);
        if (trayIconMenu) {
            // Disable context menu on tray icon
            trayIconMenu->clear();
        }
    }
}

void SchillingCoinGUI::createTrayIconMenu() {
#ifndef Q_OS_MAC
    // return if trayIcon is unset (only on non-Mac OSes)
    if (!trayIcon)
        return;

    trayIconMenu = new QMenu(this);
    trayIcon->setContextMenu(trayIconMenu);

    connect(trayIcon, SIGNAL(activated(QSystemTrayIcon::ActivationReason)),
            this, SLOT(trayIconActivated(QSystemTrayIcon::ActivationReason)));
#else
    // Note: On Mac, the dock icon is used to provide the tray's functionality.
    MacDockIconHandler* dockIconHandler = MacDockIconHandler::instance();
    dockIconHandler->setMainWindow((QMainWindow*)this);
    trayIconMenu = dockIconHandler->dockMenu();
#endif

    // Configuration of the tray icon (or dock icon) icon menu
    trayIconMenu->addAction(toggleHideAction);
    trayIconMenu->addSeparator();

#ifndef Q_OS_MAC // This is built-in on Mac
    trayIconMenu->addSeparator();
    trayIconMenu->addAction(quitAction);
#endif
}

#ifndef Q_OS_MAC
void SchillingCoinGUI::trayIconActivated(QSystemTrayIcon::ActivationReason reason)
{
    if (reason == QSystemTrayIcon::Trigger) {
        // Click on system tray icon triggers show/hide of the main window
        toggleHidden();
    }
}
#endif

void SchillingCoinGUI::changeEvent(QEvent* e)
{
    QMainWindow::changeEvent(e);
#ifndef Q_OS_MAC // Ignored on Mac
    if (e->type() == QEvent::WindowStateChange) {
        if (clientModel && clientModel->getOptionsModel() && clientModel->getOptionsModel()->getMinimizeToTray()) {
            QWindowStateChangeEvent* wsevt = static_cast<QWindowStateChangeEvent*>(e);
            if (!(wsevt->oldState() & Qt::WindowMinimized) && isMinimized()) {
                QTimer::singleShot(0, this, SLOT(hide()));
                e->ignore();
            }
        }
    }
#endif
}

void SchillingCoinGUI::closeEvent(QCloseEvent* event)
{
#ifndef Q_OS_MAC // Ignored on Mac
    if (clientModel && clientModel->getOptionsModel()) {
        if (!clientModel->getOptionsModel()->getMinimizeOnClose()) {
            QApplication::quit();
        }
    }
#endif
    QMainWindow::closeEvent(event);
}


void SchillingCoinGUI::messageInfo(const QString& text){
    if(!this->snackBar) this->snackBar = new SnackBar(this, this);
    this->snackBar->setText(text);
    this->snackBar->resize(this->width(), snackBar->height());
    openDialog(this->snackBar, this);
}


void SchillingCoinGUI::message(const QString& title, const QString& message, unsigned int style, bool* ret) {
    QString strTitle =  tr("Schilling Coin"); // default title
    // Default to information icon
    int nNotifyIcon = Notificator::Information;

    QString msgType;

    // Prefer supplied title over style based title
    if (!title.isEmpty()) {
        msgType = title;
    } else {
        switch (style) {
            case CClientUIInterface::MSG_ERROR:
                msgType = tr("Error");
                break;
            case CClientUIInterface::MSG_WARNING:
                msgType = tr("Warning");
                break;
            case CClientUIInterface::MSG_INFORMATION:
                msgType = tr("Information");
                break;
            default:
                msgType = tr("System Message");
                break;
        }
    }

    // Check for error/warning icon
    if (style & CClientUIInterface::ICON_ERROR) {
        nNotifyIcon = Notificator::Critical;
    } else if (style & CClientUIInterface::ICON_WARNING) {
        nNotifyIcon = Notificator::Warning;
    }

    // Display message
    if (style & CClientUIInterface::MODAL) {
        // Check for buttons, use OK as default, if none was supplied
        int r = 0;
        showNormalIfMinimized();
        if(style & CClientUIInterface::BTN_MASK){
            r = openStandardDialog(
                    (title.isEmpty() ? strTitle : title), message, "OK", "CANCEL"
                );
        }else{
            r = openStandardDialog((title.isEmpty() ? strTitle : title), message, "OK");
        }
        if (ret != nullptr)
            *ret = r;
    } else if(style & CClientUIInterface::MSG_INFORMATION_SNACK){
        messageInfo(message);
    }else {
        // Append title to "SchillingCoin - "
        if (!msgType.isEmpty())
            strTitle += " - " + msgType;
        notificator->notify((Notificator::Class) nNotifyIcon, strTitle, message);
    }
}

bool SchillingCoinGUI::openStandardDialog(QString title, QString body, QString okBtn, QString cancelBtn){
    DefaultDialog *dialog;
    if (isVisible()) {
        showHide(true);
        dialog = new DefaultDialog(this);
        dialog->setText(title, body, okBtn, cancelBtn);
        dialog->adjustSize();
        openDialogWithOpaqueBackground(dialog, this);
    } else {
        dialog = new DefaultDialog();
        dialog->setText(title, body, okBtn);
        dialog->setWindowTitle(tr("Schilling Coin"));
        dialog->adjustSize();
        dialog->raise();
        dialog->exec();
    }
    bool ret = dialog->isOk;
    dialog->deleteLater();
    return ret;
}


void SchillingCoinGUI::showNormalIfMinimized(bool fToggleHidden) {
    if (!clientModel)
        return;
    // activateWindow() (sometimes) helps with keyboard focus on Windows
    if (isHidden()) {
        show();
        activateWindow();
    } else if (isMinimized()) {
        showNormal();
        activateWindow();
    } else if (GUIUtil::isObscured(this)) {
        raise();
        activateWindow();
    } else if (fToggleHidden)
        hide();
}

void SchillingCoinGUI::toggleHidden() {
    showNormalIfMinimized(true);
}

void SchillingCoinGUI::detectShutdown() {
    if (ShutdownRequested()) {
        if (rpcConsole)
            rpcConsole->hide();
        qApp->quit();
    }
}

void SchillingCoinGUI::goToDashboard(){
    if(stackedContainer->currentWidget() != dashboard){
        stackedContainer->setCurrentWidget(dashboard);
        topBar->showBottom();
    }
}

void SchillingCoinGUI::goToSend(){
    showTop(sendWidget);
}

void SchillingCoinGUI::goToAddresses(){
    showTop(addressesWidget);
}

void SchillingCoinGUI::goToMasterNodes(){
    showTop(masterNodesWidget);
}

void SchillingCoinGUI::goToColdStaking(){
    showTop(coldStakingWidget);
}

void SchillingCoinGUI::goToSettings(){
    showTop(settingsWidget);
}

void SchillingCoinGUI::goToSettingsInfo()
{
    navMenu->selectSettings();
    settingsWidget->showInformation();
    goToSettings();
}

void SchillingCoinGUI::goToReceive(){
    showTop(receiveWidget);
}

void SchillingCoinGUI::openNetworkMonitor()
{
    settingsWidget->openNetworkMonitor();
}

void SchillingCoinGUI::showTop(QWidget* view){
    if(stackedContainer->currentWidget() != view){
        stackedContainer->setCurrentWidget(view);
        topBar->showTop();
    }
}

void SchillingCoinGUI::changeTheme(bool isLightTheme){

    QString css = GUIUtil::loadStyleSheet();
    this->setStyleSheet(css);

    // Notify
    Q_EMIT themeChanged(isLightTheme, css);

    // Update style
    updateStyle(this);
}

void SchillingCoinGUI::resizeEvent(QResizeEvent* event){
    // Parent..
    QMainWindow::resizeEvent(event);
    // background
    showHide(opEnabled);
    // Notify
    Q_EMIT windowResizeEvent(event);
}

bool SchillingCoinGUI::execDialog(QDialog *dialog, int xDiv, int yDiv){
    return openDialogWithOpaqueBackgroundY(dialog, this);
}

void SchillingCoinGUI::showHide(bool show){
    if(!op) op = new QLabel(this);
    if(!show){
        op->setVisible(false);
        opEnabled = false;
    }else{
        QColor bg("#000000");
        bg.setAlpha(200);
        if(!isLightTheme()){
            bg = QColor("#00000000");
            bg.setAlpha(150);
        }

        QPalette palette;
        palette.setColor(QPalette::Window, bg);
        op->setAutoFillBackground(true);
        op->setPalette(palette);
        op->setWindowFlags(Qt::CustomizeWindowHint);
        op->move(0,0);
        op->show();
        op->activateWindow();
        op->resize(width(), height());
        op->setVisible(true);
        opEnabled = true;
    }
}

int SchillingCoinGUI::getNavWidth(){
    return this->navMenu->width();
}

void SchillingCoinGUI::openFAQ(int section){
    showHide(true);
    SettingsFaqWidget* dialog = new SettingsFaqWidget(this);
    if (section > 0) dialog->setSection(section);
    openDialogWithOpaqueBackgroundFullScreen(dialog, this);
    dialog->deleteLater();
}

#ifdef ENABLE_WALLET
void SchillingCoinGUI::setWalletController(WalletController* walletController, bool showLoadingMinimized)
{
    assert(!m_wallet_controller);
    assert(walletController);

    m_wallet_controller = walletController;

    connect(walletController, &WalletController::walletAdded, this, [this](WalletModel* walletModel) {
        addWallet(DEFAULT_WALLET, walletModel);
        setCurrentWallet(DEFAULT_WALLET);
    });
    connect(walletController, &WalletController::walletRemoved, this, [this](WalletModel*) {
        removeAllWallets();
    });
    connect(walletController, &WalletController::destroyed, this, [this] {
        m_wallet_controller = nullptr;
    });

    auto activity = new LoadWalletsActivity(m_wallet_controller, this);
    activity->load(showLoadingMinimized);
}

bool SchillingCoinGUI::addWallet(const QString& name, WalletModel* walletModel)
{
    // Single wallet supported for now..
    if(!stackedContainer || !clientModel || !walletModel)
        return false;

    // set the model for every view
    navMenu->setWalletModel(walletModel);
    dashboard->setWalletModel(walletModel);
    topBar->setWalletModel(walletModel);
    receiveWidget->setWalletModel(walletModel);
    sendWidget->setWalletModel(walletModel);
    addressesWidget->setWalletModel(walletModel);
    masterNodesWidget->setWalletModel(walletModel);
    coldStakingWidget->setWalletModel(walletModel);
    settingsWidget->setWalletModel(walletModel);

    // Connect actions..
    connect(walletModel, &WalletModel::message, this, &SchillingCoinGUI::message);
    connect(masterNodesWidget, &MasterNodesWidget::message, this, &SchillingCoinGUI::message);
    connect(coldStakingWidget, &MasterNodesWidget::message, this, &SchillingCoinGUI::message);
    connect(topBar, &TopBar::message, this, &SchillingCoinGUI::message);
    connect(sendWidget, &SendWidget::message,this, &SchillingCoinGUI::message);
    connect(receiveWidget, &ReceiveWidget::message,this, &SchillingCoinGUI::message);
    connect(addressesWidget, &AddressesWidget::message,this, &SchillingCoinGUI::message);
    connect(settingsWidget, &SettingsWidget::message, this, &SchillingCoinGUI::message);

    // Pass through transaction notifications
    connect(dashboard, SIGNAL(incomingTransaction(QString, int, CAmount, QString, QString)), this, SLOT(incomingTransaction(QString, int, CAmount, QString, QString)));

    return true;
}

bool SchillingCoinGUI::setCurrentWallet(const QString& name) {
    // Single wallet supported.
    return true;
}

void SchillingCoinGUI::removeAllWallets() {
    // Single wallet supported.
}

void SchillingCoinGUI::incomingTransaction(const QString& date, int unit, const CAmount& amount, const QString& type, const QString& address) {
    // Only send notifications when not disabled
    if(!bdisableSystemnotifications){
        // On new transaction, make an info balloon
        message((amount) < 0 ? tr("Sent transaction") : tr("Incoming transaction"),
            tr("Date: %1\n"
               "Amount: %2\n"
               "Type: %3\n"
               "Address: %4\n")
                .arg(date)
                .arg(BitcoinUnits::formatWithUnit(unit, amount, true))
                .arg(type)
                .arg(address),
            CClientUIInterface::MSG_INFORMATION);

        pwalletMain->fMultiSendNotify = false;
    }
}

#endif // ENABLE_WALLET

static bool ThreadSafeMessageBox(SchillingCoinGUI* gui, const std::string& message, const std::string& caption, unsigned int style)
{
    bool modal = (style & CClientUIInterface::MODAL);
    // The SECURE flag has no effect in the Qt GUI.
    // bool secure = (style & CClientUIInterface::SECURE);
    style &= ~CClientUIInterface::SECURE;
    bool ret = false;
    std::cout << "thread safe box: " << message << std::endl;
    // In case of modal message, use blocking connection to wait for user to click a button
    QMetaObject::invokeMethod(gui, "message",
              modal ? GUIUtil::blockingGUIThreadConnection() : Qt::QueuedConnection,
              Q_ARG(QString, QString::fromStdString(caption)),
              Q_ARG(QString, QString::fromStdString(message)),
              Q_ARG(unsigned int, style),
              Q_ARG(bool*, &ret));
    return ret;
}

void SchillingCoinGUI::subscribeToCoreSignals()
{
    // Connect signals to client using lambdas and store the returned connections in the instance members.

    // ThreadSafeMessageBox: signature (const std::string& message, const std::string& caption, unsigned int style)
    // The signal expects a bool return value, so the lambda must return bool.
    m_connThreadSafeMessageBox = uiInterface.ThreadSafeMessageBox.connect(
        [this](const std::string& message, const std::string& caption, unsigned int style) -> bool {
            // Reuse the existing helper which already marshals to the GUI thread and returns the modal result.
            return ThreadSafeMessageBox(this, message, caption, style);
        }
    );

    // InitMessage: signature (const std::string& message)
    m_connInitMessage = uiInterface.InitMessage.connect(
        [this](const std::string& msg) {
            QMetaObject::invokeMethod(this, "handleInitMessage", Qt::QueuedConnection,
                Q_ARG(QString, QString::fromStdString(msg)));
        }
    );

    // NotifyNumConnectionsChanged: signature (int)
    m_connNotifyNumConnectionsChanged = uiInterface.NotifyNumConnectionsChanged.connect(
        [this](int newNumConnections) {
            QMetaObject::invokeMethod(this, "setNumConnections", Qt::QueuedConnection,
                Q_ARG(int, newNumConnections));
        }
    );

    // Add other uiInterface connections here following the same pattern,
    // storing each returned boost::signals2::connection in a member variable.
}

void SchillingCoinGUI::unsubscribeFromCoreSignals()
{
    // Disconnect signals from client using stored connections.
    if (m_connThreadSafeMessageBox.connected()) m_connThreadSafeMessageBox.disconnect();
    if (m_connInitMessage.connected()) m_connInitMessage.disconnect();
    if (m_connNotifyNumConnectionsChanged.connected()) m_connNotifyNumConnectionsChanged.disconnect();

    // Disconnect any other stored connections similarly.
}

// Slot implementations to receive marshalled notifications on the Qt thread
void SchillingCoinGUI::handleInitMessage(const QString& initMsg)
{
    // Forward the init message to the GUI message handler on this object.
    // Use a different parameter name to avoid shadowing the member function name.
    this->message(QString(), initMsg, CClientUIInterface::MSG_INFORMATION);
}

void SchillingCoinGUI::handleThreadSafeMessageBox(const QString& message, const QString& caption, unsigned int style)
{
    // This slot is provided for completeness if you prefer to marshal to a dedicated slot.
    // Map style to QMessageBox flags and show message on GUI thread.
    if (style & CClientUIInterface::MODAL) {
        // For modal messages, show a blocking dialog
        openStandardDialog(caption, message, "OK");
    } else {
        // Non-modal: use notificator or information box depending on style
        if (style & CClientUIInterface::ICON_ERROR) {
            QMessageBox::critical(this, caption, message);
        } else if (style & CClientUIInterface::ICON_WARNING) {
            QMessageBox::warning(this, caption, message);
        } else {
            QMessageBox::information(this, caption, message);
        }
    }
}