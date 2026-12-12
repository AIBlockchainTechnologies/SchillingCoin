// Copyright (c) 2011-2014 The Bitcoin developers
// Copyright (c) 2014-2015 The Dash developers
// Copyright (c) 2015-2020 The PIVX developers
// Copyright (c) 2018-2020, 2026 The SchillingCoin developers
// Distributed under the MIT/X11 software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.

#include "walletmodel.h"

#include "addresstablemodel.h"
#include "clientmodel.h"
#include "db.h"
#include "guiinterface.h"
#include "guiconstants.h"
#include "key_io.h"
#include "keystore.h"
#include "node/blockstorage.h"
#include "recentrequeststablemodel.h"
#include "sync.h"
#include "transactiontablemodel.h"
#include "validation.h"
#include "wallet/fees.h"
#include "wallet/wallet.h"
#include "wallet/walletdb.h"

#include <functional>
#include <iostream>
#include <memory>
#include <mutex>
#include <stdint.h>

#include <QDebug>
#include <QSet>
#include <QTimer>

extern CWallet* pwalletMain;

// Notification queue (thread-safe)
static std::mutex g_queueMutex;
static bool fQueueNotifications = false;
static std::vector<std::pair<uint256, ChangeType>> vQueueNotifications;

WalletModel::WalletModel(std::unique_ptr<interfaces::Wallet> wallet, ClientModel& client_model, const PlatformStyle* platformStyle, QObject* parent) :
    QObject(parent),
    m_wallet(std::move(wallet)),
    m_client_model(&client_model),
    m_platform_style(platformStyle),
    optionsModel(client_model.getOptionsModel()),
    addressTableModel(nullptr),
    transactionTableModel(nullptr),
    recentRequestsTableModel(nullptr),
    cachedBalance(0),
    cachedLockedBalance(0),
    cachedUnconfirmedBalance(0),
    cachedImmatureBalance(0),
    cachedEncryptionStatus(Unencrypted),
    cachedNumBlocks(0)
{
    CWallet* const wallet = m_wallet->wallet();

    fHaveWatchOnly = wallet->HaveWatchOnly();
    fHaveMultiSig = wallet->HaveMultiSig();
    fForceCheckBalanceChanged = false;

    addressTableModel = new AddressTableModel(wallet, this);
    transactionTableModel = new TransactionTableModel(wallet, this);
    recentRequestsTableModel = new RecentRequestsTableModel(wallet, this);

    // Poll balance periodically
    pollTimer = new QTimer(this);
    connect(pollTimer, &QTimer::timeout, this, &WalletModel::pollBalanceChanged);
    pollTimer->start(MODEL_UPDATE_DELAY);

    subscribeToCoreSignals();
}

WalletModel::~WalletModel()
{
    unsubscribeFromCoreSignals();
}

bool WalletModel::isTestNetwork() const
{
    return Params().NetworkID() == CBaseChainParams::TESTNET;
}

bool WalletModel::isRegTestNetwork() const
{
    return Params().IsRegTestNet();
}

// Single source of truth for cold staking runtime state
bool WalletModel::IsColdStakingEnabled() const
{
    return ::IsColdStakingEnabled();
}

bool WalletModel::isStakingStatusActive() const
{
    return wallet->pStakerStatus->IsActive();
}

CAmount WalletModel::getBalance(const CCoinControl* coinControl) const
{
    if (coinControl) {
        CAmount nBalance = 0;
        std::vector<COutput> vCoins;
        wallet->AvailableCoins(&vCoins, true, coinControl);
        for (const COutput& out : vCoins) {
            if (out.fSpendable)
                nBalance += out.tx->vout[out.i].nValue;
        }
        return nBalance;
    }
    return wallet->GetBalance();
}

CAmount WalletModel::getMinColdStakingAmount() const
{
    return MIN_COLDSTAKING_AMOUNT;
}

CAmount WalletModel::getUnconfirmedBalance() const
{
    return wallet->GetUnconfirmedBalance();
}

CAmount WalletModel::getImmatureBalance() const
{
    return wallet->GetImmatureBalance();
}

CAmount WalletModel::getLockedBalance() const
{
    return wallet->GetLockedCoins();
}

bool WalletModel::haveWatchOnly() const
{
    return fHaveWatchOnly;
}

CAmount WalletModel::getWatchBalance() const
{
    return wallet->GetWatchOnlyBalance();
}

CAmount WalletModel::getWatchUnconfirmedBalance() const
{
    return wallet->GetUnconfirmedWatchOnlyBalance();
}

CAmount WalletModel::getWatchImmatureBalance() const
{
    return wallet->GetImmatureWatchOnlyBalance();
}

CAmount WalletModel::getDelegatedBalance() const
{
    return wallet->GetDelegatedBalance();
}

CAmount WalletModel::getColdStakedBalance() const
{
    return wallet->GetColdStakingBalance();
}

bool WalletModel::isColdStaking() const
{
    return (getColdStakedBalance() > 0 || getDelegatedBalance() > 0);
}

void WalletModel::updateStatus()
{
    EncryptionStatus newStatus = getEncryptionStatus();
    if (cachedEncryptionStatus != newStatus)
        Q_EMIT encryptionStatusChanged(newStatus);
}

bool WalletModel::isWalletUnlocked() const
{
    EncryptionStatus status = getEncryptionStatus();
    return status == Unencrypted || status == Unlocked;
}

bool WalletModel::isWalletLocked(bool fFullUnlocked) const
{
    EncryptionStatus status = getEncryptionStatus();
    return (status == Locked || (!fFullUnlocked && status == UnlockedForStaking));
}

bool IsImportingOrReindexing()
{
    return node::fImporting || node::fReindex;
}

void WalletModel::pollBalanceChanged()
{
    // Wait a little bit more when the wallet is reindexing and/or importing, no need to lock cs_main so often.
    if (IsImportingOrReindexing()) {
        static uint8_t waitLonger = 0;
        waitLonger++;
        if (waitLonger < 10) // 10 seconds
            return;
        waitLonger = 0;
    }

    // Get required locks upfront. This avoids the GUI from getting stuck on
    // periodical polls if the core is holding the locks for a longer time -
    // for example, during a wallet rescan.
    TRY_LOCK(cs_main, lockMain);
    if (!lockMain)
        return;
    TRY_LOCK(wallet->cs_wallet, lockWallet);
    if (!lockWallet)
        return;

    // Don't continue processing if the chain tip time is less than the first
    // key creation time as there is no need to iterate over the transaction
    // table model in this case.
    auto tip = chainActive.Tip();
    if (tip->GetBlockTime() < getCreationTime())
        return;

    int chainHeight = tip->nHeight;
    if (fForceCheckBalanceChanged || chainHeight != cachedNumBlocks) {
        fForceCheckBalanceChanged = false;

        // Balance and number of transactions might have changed
        cachedNumBlocks = chainHeight;

        checkBalanceChanged();
        if (transactionTableModel) {
            transactionTableModel->updateConfirmations();
        }

        // Address in receive tab may have been used
        Q_EMIT notifyReceiveAddressChanged();
    }
}

void WalletModel::emitBalanceChanged()
{
    // TODO: Improve all of this..
    // Force update of UI elements even when no values have changed
    Q_EMIT balanceChanged(cachedBalance, cachedLockedBalance, cachedUnconfirmedBalance, cachedImmatureBalance,
                        cachedWatchOnlyBalance, cachedWatchUnconfBalance, cachedWatchImmatureBalance,
                        cachedDelegatedBalance, cachedColdStakedBalance);
}

void WalletModel::checkBalanceChanged()
{
    CAmount newBalance = getBalance();
    CAmount newLockedBalance = getLockedBalance();
    CAmount newUnconfirmedBalance = getUnconfirmedBalance();
    CAmount newImmatureBalance = getImmatureBalance();
    CAmount newWatchOnlyBalance = 0;
    CAmount newWatchUnconfBalance = 0;
    CAmount newWatchImmatureBalance = 0;
    // Cold staking
    CAmount newColdStakedBalance = getColdStakedBalance();
    CAmount newDelegatedBalance = getDelegatedBalance();

    if (haveWatchOnly()) {
        newWatchOnlyBalance = getWatchBalance();
        newWatchUnconfBalance = getWatchUnconfirmedBalance();
        newWatchImmatureBalance = getWatchImmatureBalance();
    }

    if (cachedBalance != newBalance || cachedLockedBalance != newLockedBalance || cachedUnconfirmedBalance != newUnconfirmedBalance || cachedImmatureBalance != newImmatureBalance ||
        cachedWatchOnlyBalance != newWatchOnlyBalance || cachedWatchUnconfBalance != newWatchUnconfBalance || cachedWatchImmatureBalance != newWatchImmatureBalance ||
        cachedDelegatedBalance != newDelegatedBalance || cachedColdStakedBalance != newColdStakedBalance) {
        cachedBalance = newBalance;
        cachedLockedBalance = newLockedBalance;
        cachedUnconfirmedBalance = newUnconfirmedBalance;
        cachedImmatureBalance = newImmatureBalance;
        cachedWatchOnlyBalance = newWatchOnlyBalance;
        cachedWatchUnconfBalance = newWatchUnconfBalance;
        cachedWatchImmatureBalance = newWatchImmatureBalance;
        cachedColdStakedBalance = newColdStakedBalance;
        cachedDelegatedBalance = newDelegatedBalance;
        Q_EMIT balanceChanged(newBalance, newLockedBalance, newUnconfirmedBalance, newImmatureBalance,
                            newWatchOnlyBalance, newWatchUnconfBalance, newWatchImmatureBalance,
                            newDelegatedBalance, newColdStakedBalance);
    }
}

void WalletModel::setWalletDefaultFee(CAmount fee)
{
    payTxFee = CFeeRate(fee);
}

bool WalletModel::hasWalletCustomFee()
{
    LOCK(wallet->cs_wallet);
    return wallet->fUseCustomFee;
}

bool WalletModel::getWalletCustomFee(CAmount& nFeeRet)
{
    LOCK(wallet->cs_wallet);
    nFeeRet = wallet->nCustomFee;
    return wallet->fUseCustomFee;
}

void WalletModel::setWalletCustomFee(bool fUseCustomFee, const CAmount nFee)
{
    LOCK(wallet->cs_wallet);

    WalletBatch batch(*wallet->database);

    if (wallet->fUseCustomFee != fUseCustomFee) {
        wallet->fUseCustomFee = fUseCustomFee;
        batch.WriteUseCustomFee(fUseCustomFee);
    }

    if (wallet->nCustomFee != nFee) {
        wallet->nCustomFee = nFee;
        batch.WriteCustomFeeValue(nFee);
    }
}

CAmount WalletModel::getNetMinFee()
{
    return GetRequiredFee(1000);
}

void WalletModel::updateTransaction()
{
    // Balance and number of transactions might have changed
    fForceCheckBalanceChanged = true;
}

void WalletModel::updateAddressBook(const QString& address, const QString& label, bool isMine, const QString& purpose, int status)
{
    try {
        if (addressTableModel)
            addressTableModel->updateEntry(address, label, isMine, purpose, status);
    } catch (...) {
        std::cout << "Exception updateAddressBook" << std::endl;
    }
}

void WalletModel::updateWatchOnlyFlag(bool fHaveWatchonly)
{
    fHaveWatchOnly = fHaveWatchonly;
    Q_EMIT notifyWatchonlyChanged(fHaveWatchonly);
}

void WalletModel::updateMultiSigFlag(bool fHaveMultiSig)
{
    this->fHaveMultiSig = fHaveMultiSig;
    Q_EMIT notifyMultiSigChanged(fHaveMultiSig);
}

bool WalletModel::validateAddress(const QString& address)
{
    bool isStaking = false;
    CTxDestination destination = DecodeDestination(address.toStdString(), isStaking);
    return IsValidDestination(destination);
}

bool WalletModel::validateAddress(const QString& address, bool fStaking)
{
    bool isStaking = false;
    CTxDestination destination = DecodeDestination(address.toStdString(), isStaking);
    return IsValidDestination(destination) && fStaking == isStaking;
}

bool WalletModel::updateAddressBookLabels(const CTxDestination& dest, const std::string& strName, const std::string& strPurpose)
{
    LOCK(wallet->cs_wallet);

    std::map<CTxDestination, AddressBook::CAddressBookData>::iterator mi = wallet->mapAddressBook.find(dest);

    // Check if we have a new address or an updated label
    if (mi == wallet->mapAddressBook.end()) {
        return wallet->SetAddressBook(dest, strName, strPurpose);
    } else if (mi->second.name != strName) {
        return wallet->SetAddressBook(dest, strName, ""); // "" means don't change purpose
    }
    return false;
}

bool WalletModel::addKeys(const CKey& key, const CPubKey& pubkey, WalletRescanReserver& reserver)
{
    {
        LOCK(wallet->cs_wallet);
        wallet->mapKeyMetadata[pubkey.GetID()].nCreateTime = 1;

        if (!wallet->AddKeyPubKey(key, pubkey)) {
            return false;
        }

        // whenever a key is imported, we need to scan the whole chain
        wallet->nTimeFirstKey = 1; // 0 would be considered 'no value'
    }

    CBlockIndex* pindexGenesis = WITH_LOCK(cs_main, return chainActive.Genesis(); );
    wallet->ScanForWalletTransactions(pindexGenesis, nullptr, reserver, true);
    return true;
}

WalletModel::SendCoinsReturn WalletModel::prepareTransaction(WalletModelTransaction& transaction, const CCoinControl* coinControl)
{
    CAmount total = 0;
    std::vector<SendCoinsRecipient> recipients = transaction.getRecipients();
    std::vector<std::pair<CScript, CAmount> > vecSend;

    if (recipients.empty()) {
        return OK;
    }

    if (isStakingOnlyUnlocked()) {
        return StakingOnlyUnlocked;
    }

    QSet<QString> setAddress;
    int nAddresses = 0;

    for (const SendCoinsRecipient& rcp : recipients) {
        if (!validateAddress(rcp.address)) {
            return InvalidAddress;
        }
        if (rcp.amount <= 0) {
            return InvalidAmount;
        }

        setAddress.insert(rcp.address);
        ++nAddresses;

        CScript scriptPubKey;
        CTxDestination out = DecodeDestination(rcp.address.toStdString());

        if (rcp.isP2CS) {
            CTxDestination ownerAddress;
            if (rcp.ownerAddress.isEmpty()) {
                CallResult<CTxDestination> addressResult = getNewAddress();

                if (!addressResult)
                    return CannotCreateInternalAddress;

                const Optional<CTxDestination>& destination = addressResult.getObjResult();

                if (!destination)
                    return CannotCreateInternalAddress;

                ownerAddress = *destination;
            } else {
                ownerAddress = DecodeDestination(rcp.ownerAddress.toStdString());
            }

            const CKeyID* stakerId = boost::get<CKeyID>(&out);
            const CKeyID* ownerId = boost::get<CKeyID>(&ownerAddress);
            if (!stakerId || !ownerId) {
                return InvalidAddress;
            }

            scriptPubKey = GetScriptForStakeDelegation(*stakerId, *ownerId);
        } else {
            scriptPubKey = GetScriptForDestination(out);
        }

        vecSend.push_back(std::pair<CScript, CAmount>(scriptPubKey, rcp.amount));
        total += rcp.amount;
    }

    if (setAddress.size() != nAddresses) {
        return DuplicateAddress;
    }

    CAmount nBalance = getBalance(coinControl);

    if (total > nBalance) {
        return AmountExceedsBalance;
    }

    {
        LOCK2(cs_main, wallet->cs_wallet);

        transaction.newPossibleKeyChange(wallet);
        CAmount nFeeRequired = 0;
        std::string strFailReason;

        CWalletTx* newTx = transaction.getTransaction();
        CReserveKey* keyChange = transaction.getPossibleKeyChange();

        bool fCreated = wallet->CreateTransaction(vecSend,
                                                  *newTx,
                                                  *keyChange,
                                                  nFeeRequired,
                                                  strFailReason,
                                                  coinControl,
                                                  recipients[0].inputType,
                                                  false,
                                                  0,
                                                  true);

        transaction.setTransactionFee(nFeeRequired);

        if (!fCreated) {
            if ((total + nFeeRequired) > nBalance) {
                return SendCoinsReturn(AmountWithFeeExceedsBalance);
            }

            Q_EMIT message(tr("Send Coins"), tr("Transaction creation failed!\n%1").arg(
                    strFailReason == "Transaction too large" ?
                            tr("The size of the transaction is too big.\nSelect fewer inputs with Coin Control.") :
                            QString::fromStdString(strFailReason)),
                    CClientUIInterface::MSG_ERROR);
            return TransactionCreationFailed;
        }

        if (nFeeRequired > ::minRelayTxFee.GetFee(transaction.getTransactionSize()) * 10000)
            return InsaneFee;
    }

    return SendCoinsReturn(OK);
}

WalletModel::SendCoinsReturn WalletModel::sendCoins(WalletModelTransaction& transaction)
{
    QByteArray transaction_array;

    if (isStakingOnlyUnlocked()) {
        return StakingOnlyUnlocked;
    }

    bool fColdStakingActive = IsColdStakingEnabled();

    CValidationState state;
    if (!CheckTransaction(*transaction.getTransaction(), true, state, fColdStakingActive)) {
        return TransactionCommitFailed;
    }

    {
        LOCK2(cs_main, wallet->cs_wallet);
        CWalletTx* newTx = transaction.getTransaction();
        std::vector<SendCoinsRecipient> recipients = transaction.getRecipients();

        if (recipients.empty()) {
            return TransactionCommitFailed;
        }

        for (const SendCoinsRecipient& rcp : recipients) {
            if (!rcp.message.isEmpty()) {
                newTx->vOrderForm.push_back(std::make_pair("Message", rcp.message.toStdString()));
            }
        }

        CReserveKey* keyChange = transaction.getPossibleKeyChange();
        if (!wallet->CommitTransaction(*newTx, *keyChange, "tx"))
            return TransactionCommitFailed;

        CTransaction* t = (CTransaction*)newTx;
        CDataStream ssTx(SER_NETWORK, PROTOCOL_VERSION);
        ssTx << *t;

        {
            std::vector<unsigned char> tmp;
            tmp.resize(ssTx.size());

            if (!tmp.empty()) {
                std::copy(ssTx.begin(), ssTx.end(), tmp.begin());
                transaction_array = QByteArray(
                    reinterpret_cast<const char*>(tmp.data()),
                    tmp.size());
            } else {
                transaction_array.clear();
            }
        }
    }

    for (const SendCoinsRecipient& rcp : transaction.getRecipients()) {
        bool isStaking = false;
        CTxDestination address = DecodeDestination(rcp.address.toStdString(), isStaking);
        std::string purpose = isStaking
            ? AddressBook::AddressBookPurpose::COLD_STAKING_SEND
            : AddressBook::AddressBookPurpose::SEND;
        std::string strLabel = rcp.label.toStdString();
        updateAddressBookLabels(address, strLabel, purpose);

        Q_EMIT coinsSent(wallet, rcp, transaction_array);
    }

    checkBalanceChanged();

    return SendCoinsReturn(OK);
}

const CWalletTx* WalletModel::getTx(uint256 id)
{
    return wallet->GetWalletTx(id);
}

OptionsModel* WalletModel::getOptionsModel()
{
    return optionsModel;
}

AddressTableModel* WalletModel::getAddressTableModel()
{
    return addressTableModel;
}

TransactionTableModel* WalletModel::getTransactionTableModel()
{
    return transactionTableModel;
}

RecentRequestsTableModel* WalletModel::getRecentRequestsTableModel()
{
    return recentRequestsTableModel;
}

WalletModel::EncryptionStatus WalletModel::getEncryptionStatus() const
{
    if (!wallet->IsCrypted()) {
        return Unencrypted;
    } else if (wallet->fWalletUnlockStaking) {
        return UnlockedForStaking;
    } else if (wallet->IsLocked()) {
        return Locked;
    } else {
        return Unlocked;
    }
}

bool WalletModel::setWalletEncrypted(bool encrypted, const SecureString& passphrase)
{
    if (encrypted) {
        return wallet->EncryptWallet(passphrase);
    } else {
        return false;
    }
}

bool WalletModel::setWalletLocked(bool locked, const SecureString& passPhrase, bool stakingOnly)
{
    if (locked) {
        wallet->fWalletUnlockStaking = false;
        return wallet->Lock();
    } else {
        return wallet->Unlock(passPhrase, stakingOnly);
    }
}

bool WalletModel::lockForStakingOnly(const SecureString& passPhrase)
{
    if (!wallet->IsLocked()) {
        wallet->fWalletUnlockStaking = true;
        return true;
    } else {
        return setWalletLocked(false, passPhrase, true);
    }
}

bool WalletModel::isStakingOnlyUnlocked()
{
    return wallet->fWalletUnlockStaking;
}

bool WalletModel::changePassphrase(const SecureString& oldPass, const SecureString& newPass)
{
    if (!wallet->IsCrypted()) return false;
    bool retval;
    {
        LOCK(wallet->cs_wallet);
        wallet->Lock();
        retval = wallet->ChangeWalletPassphrase(oldPass, newPass);
    }
    return retval;
}

bool WalletModel::backupWallet(const QString& filename)
{
    if (!wallet->BackupWallet(filename.toLocal8Bit().data())) {
        return error("ERROR: Failed to backup wallet!");
    }

    return true;
}

// Handlers for core signals
static void NotifyKeyStoreStatusChanged(WalletModel* walletmodel, CCryptoKeyStore* wallet)
{
    qDebug() << "NotifyKeyStoreStatusChanged";
    QMetaObject::invokeMethod(walletmodel, "updateStatus", Qt::QueuedConnection);
}

static void NotifyAddressBookChanged(WalletModel* walletmodel, CWallet* wallet, const CTxDestination& address, const std::string& label, bool isMine, const std::string& purpose, ChangeType status)
{
    QString strAddress = QString::fromStdString(wallet->ParseIntoAddress(address, purpose));
    QString strLabel = QString::fromStdString(label);
    QString strPurpose = QString::fromStdString(purpose);
    qDebug() << "NotifyAddressBookChanged : " + strAddress + " " + strLabel + " isMine=" + QString::number(isMine) + " purpose=" + strPurpose + " status=" + QString::number(status);
    QMetaObject::invokeMethod(walletmodel, "updateAddressBook", Qt::QueuedConnection,
        Q_ARG(QString, strAddress),
        Q_ARG(QString, strLabel),
        Q_ARG(bool, isMine),
        Q_ARG(QString, strPurpose),
        Q_ARG(int, status));
}

static void NotifyTransactionChanged(WalletModel* walletmodel, CWallet* wallet, const uint256& hash, ChangeType status)
{
    {
        std::lock_guard<std::mutex> lock(g_queueMutex);
        if (fQueueNotifications) {
            vQueueNotifications.emplace_back(hash, status);
            return;
        }
    }

    QString strHash = QString::fromStdString(hash.GetHex());

    qDebug() << "NotifyTransactionChanged : " + strHash + " status= " + QString::number(status);
    QMetaObject::invokeMethod(walletmodel, "updateTransaction", Qt::QueuedConnection /*,
                              Q_ARG(QString, strHash),
                              Q_ARG(int, status)*/);
}

static void ShowProgress(WalletModel* walletmodel, const std::string& title, int nProgress)
{
    QMetaObject::invokeMethod(walletmodel, "showProgress", Qt::QueuedConnection,
        Q_ARG(QString, QString::fromStdString(title)),
        Q_ARG(int, nProgress));
}

static void NotifyWatchonlyChanged(WalletModel* walletmodel, bool fHaveWatchonly)
{
    QMetaObject::invokeMethod(walletmodel, "updateWatchOnlyFlag", Qt::QueuedConnection,
        Q_ARG(bool, fHaveWatchonly));
}

static void NotifyMultiSigChanged(WalletModel* walletmodel, bool fHaveMultiSig)
{
    QMetaObject::invokeMethod(walletmodel, "updateMultiSigFlag", Qt::QueuedConnection,
                              Q_ARG(bool, fHaveMultiSig));
}

void WalletModel::subscribeToCoreSignals()
{
    // KeyStore status changed
    wallet->NotifyStatusChanged.connect(
        [this](CCryptoKeyStore* /*wallet*/) {
            QMetaObject::invokeMethod(this, "updateStatus", Qt::QueuedConnection);
        });

    // Address book changed
    wallet->NotifyAddressBookChanged.connect(
        [this](CWallet* walletIn,
               const CTxDestination& address,
               const std::string& label,
               bool isMine,
               const std::string& purpose,
               ChangeType status)
        {
            QString strAddress = QString::fromStdString(
                walletIn->ParseIntoAddress(address, purpose));
            QString strLabel = QString::fromStdString(label);
            QString strPurpose = QString::fromStdString(purpose);

            QMetaObject::invokeMethod(this, "updateAddressBook", Qt::QueuedConnection,
                                      Q_ARG(QString, strAddress),
                                      Q_ARG(QString, strLabel),
                                      Q_ARG(bool, isMine),
                                      Q_ARG(QString, strPurpose),
                                      Q_ARG(int, status));
        });

    // Transaction changed
    wallet->NotifyTransactionChanged.connect(
        [this](CWallet* /*walletIn*/, const uint256& hash, ChangeType status)
        {
            {
                std::lock_guard<std::mutex> lock(g_queueMutex);
                if (fQueueNotifications) {
                    vQueueNotifications.emplace_back(hash, status);
                    return;
                }
            }

            QString strHash = QString::fromStdString(hash.GetHex());
            QMetaObject::invokeMethod(this, "updateTransaction", Qt::QueuedConnection,
                                      Q_ARG(QString, strHash),
                                      Q_ARG(int, status),
                                      Q_ARG(bool, true));
        });

    // Show progress
    wallet->ShowProgress.connect(
        [this](const std::string& title, int nProgress)
        {
            QMetaObject::invokeMethod(this, "showProgress", Qt::QueuedConnection,
                                      Q_ARG(QString, QString::fromStdString(title)),
                                      Q_ARG(int, nProgress));
        });

    // Watch-only changed
    wallet->NotifyWatchonlyChanged.connect(
        [this](bool fHaveWatchonly)
        {
            QMetaObject::invokeMethod(this, "updateWatchOnlyFlag", Qt::QueuedConnection,
                                      Q_ARG(bool, fHaveWatchonly));
        });

    // MultiSig changed
    wallet->NotifyMultiSigChanged.connect(
        [this](bool fHaveMultiSig)
        {
            QMetaObject::invokeMethod(this, "updateMultiSigFlag", Qt::QueuedConnection,
                                      Q_ARG(bool, fHaveMultiSig));
        });
}

void WalletModel::unsubscribeFromCoreSignals()
{
    wallet->NotifyStatusChanged.disconnect_all_slots();
    wallet->NotifyAddressBookChanged.disconnect_all_slots();
    wallet->NotifyTransactionChanged.disconnect_all_slots();
    wallet->ShowProgress.disconnect_all_slots();
    wallet->NotifyWatchonlyChanged.disconnect_all_slots();
    wallet->NotifyMultiSigChanged.disconnect_all_slots();
}

// WalletModel::UnlockContext implementation
WalletModel::UnlockContext WalletModel::requestUnlock()
{
    const WalletModel::EncryptionStatus status_before = getEncryptionStatus();
    if (status_before == Locked || status_before == UnlockedForStaking)
        Q_EMIT requireUnlock();

    bool valid = isWalletUnlocked();
    return UnlockContext(this, valid, status_before);
}

WalletModel::UnlockContext::UnlockContext(WalletModel* _wallet, bool _valid, const WalletModel::EncryptionStatus& status_before) :
    wallet(_wallet),
    valid(_valid),
    was_status(status_before),
    relock(status_before == Locked || status_before == UnlockedForStaking)
{
}

WalletModel::UnlockContext::~UnlockContext()
{
    if (valid && relock && wallet) {
        if (was_status == Locked)
            wallet->setWalletLocked(true);
        else if (was_status == UnlockedForStaking)
            wallet->lockForStakingOnly();

        wallet->updateStatus();
    }
}

void WalletModel::UnlockContext::CopyFrom(UnlockContext&& rhs)
{
    *this = std::move(rhs);
    rhs.relock = false;
}

bool WalletModel::getPubKey(const CKeyID& address, CPubKey& vchPubKeyOut) const
{
    return wallet->GetPubKey(address, vchPubKeyOut);
}

int64_t WalletModel::getCreationTime() const
{
    return wallet->nTimeFirstKey;
}

int64_t WalletModel::getKeyCreationTime(const CPubKey& key)
{
    return pwalletMain->GetKeyCreationTime(key);
}

int64_t WalletModel::getKeyCreationTime(const CTxDestination& address)
{
    if (this->isMine(address))
        return pwalletMain->GetKeyCreationTime(address);
    return 0;
}
CallResult<CTxDestination> WalletModel::getNewAddress(const std::string& label) const
{
    return wallet->getNewAddress(label);
}
CallResult<CTxDestination> WalletModel::getNewStakingAddress(const std::string& label) const
{
    return wallet->getNewStakingAddress(label);
}
bool WalletModel::whitelistAddressFromColdStaking(const QString& addressStr)
{
    return updateAddressBookPurpose(addressStr, AddressBook::AddressBookPurpose::DELEGATOR);
}
bool WalletModel::blacklistAddressFromColdStaking(const QString& addressStr)
{
    return updateAddressBookPurpose(addressStr, AddressBook::AddressBookPurpose::DELEGABLE);
}
bool WalletModel::updateAddressBookPurpose(const QString& addressStr, const std::string& purpose)
{
    bool isStaking = false;
    const CTxDestination address =
        DecodeDestination(addressStr.toStdString(), isStaking);

    if (isStaking)
        return error("Invalid SchillingCoin address, cold staking address");

    CKeyID keyID;
    if (!getKeyId(address, keyID))
        return false;

    return pwalletMain->SetAddressBook(
        keyID,
        getLabelForAddress(address),
        purpose);
}
bool WalletModel::getKeyId(const CTxDestination& address, CKeyID& keyID)
{
    if (!IsValidDestination(address))
        return error("Invalid SchillingCoin address");

    const CKeyID* keyIDPtr = boost::get<CKeyID>(&address);
    if (!keyIDPtr)
        return error("Unable to get KeyID from SchillingCoin address");

    keyID = *keyIDPtr;
    return true;
}
std::string WalletModel::getLabelForAddress(const CTxDestination& address)
{
    std::string label;
    {
        LOCK(wallet->cs_wallet);
        auto mi = wallet->mapAddressBook.find(address);
        if (mi != wallet->mapAddressBook.end()) {
            label = mi->second.name;
        }
    }
    return label;
}

// returns a list of COutputs from COutPoints
void WalletModel::getOutputs(const std::vector<COutPoint>& vOutpoints, std::vector<COutput>& vOutputs)
{
    LOCK2(cs_main, wallet->cs_wallet);
    for (const COutPoint& outpoint : vOutpoints) {
        auto it = wallet->mapWallet.find(outpoint.hash);
        if (it == wallet->mapWallet.end()) continue;
        const CWalletTx& wtx = it->second;
        bool fConflicted;
        const int nDepth = wtx.GetDepthAndMempool(fConflicted);
        if (nDepth < 0 || fConflicted) continue;
        if (outpoint.n >= wtx.vout.size()) continue;
        COutput out(&wtx, outpoint.n, nDepth, true);
        vOutputs.push_back(out);
    }
}

// returns a COutPoint of 15000 SCH if found
bool WalletModel::getMNCollateralCandidate(COutPoint& outPoint)
{
    std::vector<COutput> vCoins;
    wallet->AvailableCoins(&vCoins, true, nullptr, false, ONLY_15000);
    for (const COutput& out : vCoins) {
        const COutPoint candidate(
            Txid::FromUint256(out.tx->GetHash()),
            out.i);

        if (!isLockedCoin(candidate)) {
            outPoint = candidate;
            return true;
        }
    }
    return false;
}

bool WalletModel::isSpent(const COutPoint& outpoint) const
{
    LOCK2(cs_main, wallet->cs_wallet);
    return wallet->IsSpent(outpoint);
}

void WalletModel::listCoins(std::map<QString, std::vector<COutput> >& mapCoins) const
{
    std::vector<COutput> vCoins;
    wallet->AvailableCoins(&vCoins);

    LOCK2(cs_main, wallet->cs_wallet);
    std::vector<COutPoint> vLockedCoins;
    wallet->ListLockedCoins(vLockedCoins);

    for (const COutPoint& outpoint : vLockedCoins) {
        auto it = wallet->mapWallet.find(outpoint.hash);
        if (it == wallet->mapWallet.end()) continue;
        const CWalletTx& wtx = it->second;
        bool fConflicted;
        int nDepth = wtx.GetDepthAndMempool(fConflicted);
        if (nDepth < 0 || fConflicted) continue;
        if (outpoint.n >= wtx.vout.size()) continue;

        if ((wallet->IsMine(wtx.vout[outpoint.n]) & ISMINE_SPENDABLE_ALL) != ISMINE_NO) {
            COutput out(&wtx, outpoint.n, nDepth, true);
            vCoins.push_back(out);
        }
    }

    for (const COutput& out : vCoins) {
        COutput cout = out;

        while (true) {
            if (!cout.tx) break;
            if (cout.i >= cout.tx->vout.size()) break;

            const CTxOut& txout = cout.tx->vout[cout.i];
            if (!wallet->IsChange(txout)) break;
            if (cout.tx->vin.empty()) break;

            const COutPoint& prev = cout.tx->vin[0].prevout;

            auto itParent = wallet->mapWallet.find(prev.hash);
            if (itParent == wallet->mapWallet.end()) break;

            const CWalletTx& parentWtx = itParent->second;
            if (prev.n >= parentWtx.vout.size()) break;

            if ((wallet->IsMine(parentWtx.vout[prev.n]) & ISMINE_SPENDABLE_ALL) == ISMINE_NO)
                break;

            cout = COutput(&parentWtx, prev.n, 0, true);
        }

        CTxDestination address;
        if (!out.fSpendable) continue;
        if (!cout.tx) continue;
        if (!ExtractDestination(cout.tx->vout[cout.i].scriptPubKey, address)) continue;

        QString qaddr = QString::fromStdString(EncodeDestination(address));
        mapCoins[qaddr].push_back(out);
    }
}

bool WalletModel::isLockedCoin(const COutPoint& output) const
{
    LOCK2(cs_main, wallet->cs_wallet);
    return wallet->IsLockedCoin(output);
}

void WalletModel::lockCoin(COutPoint& output)
{
    LOCK2(cs_main, wallet->cs_wallet);
    wallet->LockCoin(output);
}

void WalletModel::unlockCoin(COutPoint& output)
{
    LOCK2(cs_main, wallet->cs_wallet);
    wallet->UnlockCoin(output);
}

void WalletModel::listLockedCoins(std::vector<COutPoint>& vOutpts)
{
    LOCK2(cs_main, wallet->cs_wallet);
    wallet->ListLockedCoins(vOutpts);
}

void WalletModel::loadReceiveRequests(std::vector<std::string>& vReceiveRequests)
{
    LOCK(wallet->cs_wallet);
    for (const PAIRTYPE(CTxDestination, AddressBook::CAddressBookData)& item : wallet->mapAddressBook) {
        for (const PAIRTYPE(std::string, std::string)& item2 : item.second.destdata) {
            if (item2.first.size() > 2 && item2.first.substr(0, 2) == "rr")
                vReceiveRequests.push_back(item2.second);
        }
    }
}

bool WalletModel::saveReceiveRequest(const std::string& sAddress, const int64_t nId, const std::string& sRequest)
{
    const CTxDestination dest = DecodeDestination(sAddress);
    if (!IsValidDestination(dest))
        return false;

    const std::string strKey = "rr" + std::to_string(nId);

    LOCK(wallet->cs_wallet);

    if (sRequest.empty())
        return wallet->EraseDestData(dest, strKey);

    return wallet->AddDestData(dest, strKey, sRequest);
}

bool WalletModel::isMine(const CTxDestination& address)
{
    return IsMine(*wallet, address);
}

bool WalletModel::hdEnabled() const
{
    return wallet->IsHDEnabled();
}

bool WalletModel::isMine(const QString& addressStr)
{
    const CTxDestination address =
        DecodeDestination(addressStr.toStdString());

    return IsValidDestination(address) &&
           IsMine(*wallet, address) != ISMINE_NO;
}

bool WalletModel::isUsed(const CTxDestination& address)
{
    return wallet->IsUsed(address);
}