// Copyright (c) 2011-2014 The Bitcoin developers
// Copyright (c) 2014-2016 The Dash developers
// Copyright (c) 2016-2020 The PIVX developers
// Copyright (c) 2018-2020, 2026 The SchillingCoin developers
// Distributed under the MIT/X11 software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.

#ifndef SCHILLINGCOIN_QT_TRANSACTIONRECORD_H
#define SCHILLINGCOIN_QT_TRANSACTIONRECORD_H

#include <consensus/amount.h>
#include <interfaces/wallet.h>
#include <primitives/transaction_identifier.h>
#include <script/script.h>
#include <uint256.h>

#include <QString>

#include <string>
#include <vector>

/** UI model for transaction status. The transaction status is the part of a transaction that will change over time.
 */
struct TransactionStatus
{
    enum Status {
        Confirmed, /**< Have 6 or more confirmations (normal tx) or fully mature (mined tx) **/
        /// Normal (sent/received) transactions
        OpenUntilDate,  /**< Transaction not yet final, waiting for date */
        OpenUntilBlock, /**< Transaction not yet final, waiting for block */
        Offline,        /**< Not sent to any other nodes **/
        Unconfirmed,    /**< Not yet mined into a block **/
        Confirming,     /**< Confirmed, but waiting for the recommended number of confirmations **/
        Conflicted,     /**< Conflicts with other transaction or mempool **/
        Abandoned,      /**< Abandoned from the wallet **/
        /// Generated (mined) transactions
        Immature,       /**< Mined but waiting for maturity */
        MaturesWarning, /**< Transaction will likely not mature because no nodes have confirmed */
        NotAccepted     /**< Mined but not accepted */
    };

    /// Transaction counts towards available balance
    bool countsForBalance{false};
    /// Sorting key based on status
    std::string sortKey;

    /** @name Generated (mined) transactions
       @{*/
    int matures_in{0};
    /**@}*/

    /** @name Reported status
       @{*/
    Status status{Unconfirmed};
    qint64 depth{0};
    qint64 open_for{0}; /**< Timestamp if status==OpenUntilDate, otherwise number
                         of additional blocks that need to be mined before
                         finalization */
    /**@}*/

    /** Current block hash (to know whether cached status is still valid) */
    uint256 m_cur_block_hash{};

    bool needsUpdate{false};
};

/** UI model for a transaction. A core transaction can be represented by multiple UI transactions if it has
    multiple outputs.
 */
class TransactionRecord
{
public:
    enum Type {
        Other,
        Generated,
        StakeMint,
        SendToAddress,
        SendToOther,
        RecvWithAddress,
        MNReward,
        RecvFromOther,
        SendToSelf,
        RecvWithObfuscation,
        ObfuscationDenominate,
        ObfuscationCollateralPayment,
        ObfuscationMakeCollaterals,
        ObfuscationCreateDenominations,
        Obfuscated,
        StakeDelegated, // Received cold stake (owner)
        StakeHot, // Staked via a delegated P2CS.
        P2CSDelegation, // Non-spendable P2CS, staker side.
        P2CSDelegationSent, // Non-spendable P2CS delegated utxo. (coin-owner transferred ownership to external wallet)
        P2CSDelegationSentOwner, // Spendable P2CS delegated utxo. (coin-owner)
        P2CSUnlockOwner, // Coin-owner spent the delegated utxo
        P2CSUnlockStaker // Staker watching the owner spent the delegated utxo
    };

    /** Number of confirmation recommended for accepting a transaction */
    static constexpr int RecommendedNumConfirmations{6};

    explicit TransactionRecord(unsigned int size) : hash(), time(0), type(Other), address(""), debit(0), credit(0), size(size), idx(0)
    {
    }

    TransactionRecord(Txid hash, qint64 time, unsigned int size) : hash(hash), time(time), type(Other), address(""), debit(0),
                                                   credit(0), size(size), idx(0)
    {
    }

    TransactionRecord(Txid hash, qint64 time, unsigned int size, Type type, const std::string& address, const CAmount& debit, const CAmount& credit) : hash(hash), time(time), type(type), address(address), debit(debit), credit(credit),
                                                                                                                                       size(size), idx(0)
    {
    }

    /** Decompose wallet transaction snapshot to model transaction records.
     */
    static bool showTransaction();
    static std::vector<TransactionRecord> decomposeTransaction(const interfaces::WalletTx& wtx);

    /// Helpers
    static void loadHotOrColdStakeOrContract(const interfaces::WalletTx& wtx,
                                            TransactionRecord& record, bool isContract = false);
    static void loadUnlockColdStake(const interfaces::WalletTx& wtx, TransactionRecord& record);

    /** @name Immutable transaction attributes
      @{*/
    Txid hash;
    qint64 time;
    Type type;
    std::string address;
    CAmount debit;
    CAmount credit;
    unsigned int size;
    /**@}*/

    /** Subtransaction index, for sort key */
    int idx;

    /** Status: can change with block chain update */
    TransactionStatus status;

    /** Whether the transaction was sent/received with a watch-only address */
    bool involvesWatchAddress;

    /** Return the unique identifier for this transaction (part) */
    QString getTxID() const;

    /** Return the output index of the subtransaction  */
    int getOutputIndex() const;

    /** Update status from core wallet tx.
     */
    void updateStatus(const interfaces::WalletTxStatus& wtx, const uint256& block_hash, int numBlocks, int64_t block_time);

    /** Return whether a status update is needed.
     */
    bool statusUpdateNeeded(const uint256& block_hash) const;

    /** Return transaction status
     */
    std::string statusToString();

    /** Return true if the tx is a coinstake
     */
    bool isCoinStake() const;

    /** Return true if the tx is a any cold staking type tx.
     */
    bool isAnyColdStakingType() const;

    /** Return true if the tx is a masternode reward
     */
    bool isMasternodeReward() const;

    /** Return true if the tx hash is null and/or if the size is 0
     */
    bool isNull() const;

};

#endif // SCHILLINGCOIN_QT_TRANSACTIONRECORD_H
