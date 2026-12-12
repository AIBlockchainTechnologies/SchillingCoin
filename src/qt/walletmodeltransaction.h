// Copyright (c) 2011-2013 The Bitcoin developers
// copyright (c) 2026 The SchillingCoin developers
// Distributed under the MIT/X11 software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.

#ifndef SCHILLINGCOIN_QT_WALLETMODELTRANSACTION_H
#define SCHILLINGCOIN_QT_WALLETMODELTRANSACTION_H

#include "consensus/amount.h"
#include "primitives/transaction.h"
#include "walletmodel.h"

#include <QObject>
#include <vector>

class SendCoinsRecipient;

/** Data model for a walletmodel transaction. */
class WalletModelTransaction
{
public:
    explicit WalletModelTransaction(const std::vector<SendCoinsRecipient>& recipients);

    std::vector<SendCoinsRecipient> getRecipients() const;

    CTransactionRef& getWtx();
    void setWtx(const CTransactionRef& newTx);
    unsigned int getTransactionSize();

    void setTransactionFee(const CAmount& newFee);
    CAmount getTransactionFee() const;

    CAmount getTotalTransactionAmount() const;

private:
    const std::vector<SendCoinsRecipient> recipients;
    CTransactionRef wtx;
    CAmount fee{0};
};

#endif // SCHILLINGCOIN_QT_WALLETMODELTRANSACTION_H