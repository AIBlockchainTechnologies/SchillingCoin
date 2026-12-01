// Copyright (c) 2011-2014 The Bitcoin developers
// Copyright (c) 2014-2015 The Dash developers
// Copyright (c) 2015-2020 The PIVX developers
// Copyright (c) 2018-2020, 2026 The SchillingCoin developers
// Distributed under the MIT software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.

#include <qt/transactionrecord.h>

#include <interfaces/wallet.h>
#include <key_io.h>

#include <algorithm>
#include <cassert>
#include <cstdint>
#include <variant>
#include <vector>

#include <QDateTime>

bool TransactionRecord::showTransaction()
{
    return true;
}

/*
 * Decompose a wallet transaction snapshot into individual TransactionRecord
 * entries for use by the Qt transaction model.
 */
std::vector<TransactionRecord> TransactionRecord::decomposeTransaction(const interfaces::WalletTx& wtx)
{
    std::vector<TransactionRecord> parts;
    parts.reserve(4);

    if (!wtx.tx) {
        return parts;
    }

    const int64_t nTime{wtx.time};
    const CAmount nCredit{wtx.credit};
    const CAmount nDebit{wtx.debit};
    const CAmount nNet{nCredit - nDebit};
    const Txid hash{wtx.tx->GetHash()};
    const unsigned int tx_size{wtx.tx->GetTotalSize()};

    if (wtx.is_coinstake) {
        TransactionRecord sub(hash, nTime, tx_size);

        if (wtx.has_p2cs_outputs) {
            sub.credit = nCredit;
            sub.debit = -nDebit;
            loadHotOrColdStakeOrContract(wtx, sub);
            parts.push_back(sub);
            return parts;
        }

        if (wtx.tx->vout.size() > 1 && wtx.txout_is_mine.size() > 1 &&
            wtx.txout_is_mine[1]) {
            sub.idx = 1;
            sub.type = TransactionRecord::StakeMint;
            sub.credit = nNet;
            sub.involvesWatchAddress =
                wtx.txout_is_watch_only.size() > 1 &&
                wtx.txout_is_watch_only[1];

            if (wtx.txout_address.size() > 1 &&
                !std::holds_alternative<CNoDestination>(wtx.txout_address[1])) {
                sub.address = EncodeDestination(wtx.txout_address[1]);
            }

            parts.push_back(sub);
            return parts;
        }

        if (!wtx.tx->vout.empty()) {
            const std::size_t masternode_index{wtx.tx->vout.size() - 1};

            if (masternode_index < wtx.txout_is_mine.size() &&
                wtx.txout_is_mine[masternode_index]) {
                sub.idx = static_cast<int>(masternode_index);
                sub.type = TransactionRecord::MNReward;
                sub.credit = wtx.tx->vout[masternode_index].nValue;
                sub.involvesWatchAddress =
                    masternode_index < wtx.txout_is_watch_only.size() &&
                    wtx.txout_is_watch_only[masternode_index];

                if (masternode_index < wtx.txout_address.size() &&
                    !std::holds_alternative<CNoDestination>(
                        wtx.txout_address[masternode_index])) {
                    sub.address =
                        EncodeDestination(wtx.txout_address[masternode_index]);
                }

                parts.push_back(sub);
            }
        }

        return parts;
    }

    if (wtx.has_p2cs_outputs) {
        TransactionRecord sub(hash, nTime, tx_size);
        sub.credit = nCredit;
        sub.debit = -nDebit;
        loadHotOrColdStakeOrContract(wtx, sub, true);
        parts.push_back(sub);
        return parts;
    }

    if (wtx.has_p2cs_inputs) {
        TransactionRecord sub(hash, nTime, tx_size);
        loadUnlockColdStake(wtx, sub);
        parts.push_back(sub);
        return parts;
    }

    if (nNet > 0 || wtx.is_coinbase) {
        for (std::size_t output_index = 0;
             output_index < wtx.tx->vout.size();
             ++output_index) {
            if (output_index >= wtx.txout_is_mine.size() ||
                !wtx.txout_is_mine[output_index]) {
                continue;
            }

            const CTxOut& txout{wtx.tx->vout[output_index]};
            TransactionRecord sub(hash, nTime, tx_size);

            sub.idx = static_cast<int>(output_index);
            sub.credit = txout.nValue;
            sub.involvesWatchAddress =
                output_index < wtx.txout_is_watch_only.size() &&
                wtx.txout_is_watch_only[output_index];

            if (output_index < wtx.txout_address.size() &&
                output_index < wtx.txout_address_is_mine.size() &&
                wtx.txout_address_is_mine[output_index] &&
                !std::holds_alternative<CNoDestination>(
                    wtx.txout_address[output_index])) {
                sub.type = TransactionRecord::RecvWithAddress;
                sub.address =
                    EncodeDestination(wtx.txout_address[output_index]);
            } else {
                sub.type = TransactionRecord::RecvFromOther;
                sub.address = wtx.from.value_or("");
            }

            if (wtx.is_coinbase) {
                sub.type = TransactionRecord::Generated;
            }

            parts.push_back(sub);
        }

        return parts;
    }

    const bool all_from_me{
        !wtx.txin_is_mine.empty() &&
        std::all_of(
            wtx.txin_is_mine.begin(),
            wtx.txin_is_mine.end(),
            [](bool mine) { return mine; })};

    const bool all_to_me{
        !wtx.txout_is_mine.empty() &&
        std::all_of(
            wtx.txout_is_mine.begin(),
            wtx.txout_is_mine.end(),
            [](bool mine) { return mine; })};

    const bool involves_watch_address{
        std::any_of(
            wtx.txin_is_watch_only.begin(),
            wtx.txin_is_watch_only.end(),
            [](bool watch_only) { return watch_only; }) ||
        std::any_of(
            wtx.txout_is_watch_only.begin(),
            wtx.txout_is_watch_only.end(),
            [](bool watch_only) { return watch_only; })};

    if (all_from_me && all_to_me) {
        TransactionRecord sub(hash, nTime, tx_size);
        sub.type = TransactionRecord::SendToSelf;
        sub.debit = -(nDebit - wtx.change);
        sub.credit = nCredit - wtx.change;
        sub.involvesWatchAddress = involves_watch_address;

        if (!wtx.txout_address.empty() &&
            !std::holds_alternative<CNoDestination>(
                wtx.txout_address.front())) {
            sub.address = EncodeDestination(wtx.txout_address.front());
        }

        parts.push_back(sub);
        return parts;
    }

    if (all_from_me) {
        CAmount transaction_fee{nDebit - wtx.tx->GetValueOut()};

        for (std::size_t output_index = 0;
             output_index < wtx.tx->vout.size();
             ++output_index) {
            if (output_index < wtx.txout_is_change.size() &&
                wtx.txout_is_change[output_index]) {
                continue;
            }

            const CTxOut& txout{wtx.tx->vout[output_index]};
            TransactionRecord sub(hash, nTime, tx_size);

            sub.idx = static_cast<int>(output_index);
            sub.involvesWatchAddress = involves_watch_address;

            if (output_index < wtx.txout_address.size() &&
                !std::holds_alternative<CNoDestination>(
                    wtx.txout_address[output_index])) {
                sub.type = TransactionRecord::SendToAddress;
                sub.address =
                    EncodeDestination(wtx.txout_address[output_index]);
            } else {
                sub.type = TransactionRecord::SendToOther;
                sub.address = wtx.comment_to.value_or("");
            }

            CAmount value{txout.nValue};
            if (transaction_fee > 0) {
                value += transaction_fee;
                transaction_fee = 0;
            }

            sub.debit = -value;
            parts.push_back(sub);
        }

        return parts;
    }

    TransactionRecord sub(
        hash,
        nTime,
        tx_size,
        TransactionRecord::Other,
        "",
        nNet,
        0);
    sub.involvesWatchAddress = involves_watch_address;
    parts.push_back(sub);

    return parts;
}

// -----------------------------------------------------------------------------
/**
 * Classify a cold-stake unlock from the immutable wallet transaction snapshot.
 *
 * The wallet interface owns all CWallet and CWalletTx access. Qt consumes only
 * the ownership, watch-only, amount, and owner-destination values captured in
 * interfaces::WalletTx.
 */
void TransactionRecord::loadUnlockColdStake(
        const interfaces::WalletTx& wtx,
        TransactionRecord& record)
{
    record.involvesWatchAddress = false;

    std::size_t p2cs_input_index{wtx.txin_p2cs_owner_address.size()};

    for (std::size_t input_index = 0;
         input_index < wtx.txin_p2cs_owner_address.size();
         ++input_index) {
        if (!std::holds_alternative<CNoDestination>(
                wtx.txin_p2cs_owner_address[input_index])) {
            p2cs_input_index = input_index;
            break;
        }
    }

    const bool is_spendable{
        p2cs_input_index < wtx.txin_p2cs_is_spendable.size() &&
        wtx.txin_p2cs_is_spendable[p2cs_input_index]};

    record.involvesWatchAddress =
        p2cs_input_index < wtx.txin_is_watch_only.size() &&
        wtx.txin_is_watch_only[p2cs_input_index];

    if (is_spendable) {
        record.type = TransactionRecord::P2CSUnlockOwner;
        record.debit = -wtx.stake_delegation_debit;
        record.credit = wtx.credit;
    } else {
        record.type = TransactionRecord::P2CSUnlockStaker;
        record.debit = -wtx.cold_staking_debit;
        record.credit = -wtx.cold_staking_credit;
    }

    if (p2cs_input_index < wtx.txin_p2cs_owner_address.size()) {
        record.address =
            EncodeDestination(wtx.txin_p2cs_owner_address[p2cs_input_index]);
    }
}

/**
 * Classify a P2CS delegation, delegated stake, or hot stake from the immutable
 * wallet transaction snapshot.
 */
void TransactionRecord::loadHotOrColdStakeOrContract(
        const interfaces::WalletTx& wtx,
        TransactionRecord& record,
        bool isContract)
{
    record.involvesWatchAddress = false;

    std::size_t p2cs_output_index{wtx.txout_p2cs_owner_address.size()};

    for (std::size_t output_index = 0;
         output_index < wtx.txout_p2cs_owner_address.size();
         ++output_index) {
        if (!std::holds_alternative<CNoDestination>(
                wtx.txout_p2cs_owner_address[output_index])) {
            p2cs_output_index = output_index;
            break;
        }
    }

    const bool is_spendable{
        p2cs_output_index < wtx.txout_p2cs_is_spendable.size() &&
        wtx.txout_p2cs_is_spendable[p2cs_output_index]};

    record.involvesWatchAddress =
        p2cs_output_index < wtx.txout_is_watch_only.size() &&
        wtx.txout_is_watch_only[p2cs_output_index];

    if (isContract) {
        if (is_spendable && wtx.is_from_me) {
            record.type = TransactionRecord::P2CSDelegationSentOwner;
        } else if (wtx.is_from_me) {
            record.type = TransactionRecord::P2CSDelegationSent;
        } else {
            record.type = TransactionRecord::P2CSDelegation;
        }
    } else if (is_spendable) {
        record.type = TransactionRecord::StakeDelegated;
        record.credit = wtx.stake_delegation_credit;
        record.debit = -wtx.stake_delegation_debit;
    } else {
        record.type = TransactionRecord::StakeHot;
    }

    if (p2cs_output_index < wtx.txout_p2cs_owner_address.size()) {
        record.address =
            EncodeDestination(wtx.txout_p2cs_owner_address[p2cs_output_index]);
    }
}

void TransactionRecord::updateStatus(
        const interfaces::WalletTxStatus& wtx,
        const uint256& block_hash,
        int numBlocks,
        int64_t block_time)
{
    status.sortKey = strprintf(
        "%010d-%01d-%010u-%03d",
        wtx.block_height,
        (wtx.is_coinbase || wtx.is_coinstake) ? 1 : 0,
        wtx.time_received,
        idx);

    status.countsForBalance =
        wtx.is_trusted && !(wtx.blocks_to_maturity > 0);
    status.depth = wtx.depth_in_main_chain;
    status.m_cur_block_hash = block_hash;
    status.open_for = 0;

    const bool is_offline{
        QDateTime::currentSecsSinceEpoch() -
                static_cast<int64_t>(wtx.time_received) >
            2 * 60 &&
        wtx.request_count == 0};

    if (wtx.lock_time != 0 &&
        (wtx.lock_time < LOCKTIME_THRESHOLD
             ? wtx.lock_time >= static_cast<uint32_t>(numBlocks + 1)
             : wtx.lock_time >= static_cast<uint32_t>(block_time))) {
        if (wtx.lock_time < LOCKTIME_THRESHOLD) {
            status.status = TransactionStatus::OpenUntilBlock;
            status.open_for =
                static_cast<qint64>(wtx.lock_time) - numBlocks;
        } else {
            status.status = TransactionStatus::OpenUntilDate;
            status.open_for = wtx.lock_time;
        }
    } else if (
        type == TransactionRecord::Generated ||
        type == TransactionRecord::StakeMint ||
        type == TransactionRecord::MNReward ||
        type == TransactionRecord::StakeDelegated ||
        type == TransactionRecord::StakeHot) {
        if (wtx.blocks_to_maturity > 0) {
            status.status = TransactionStatus::Immature;
            status.matures_in = wtx.blocks_to_maturity;

            if (!wtx.is_in_main_chain || status.depth < 0) {
                status.status = TransactionStatus::NotAccepted;
            } else if (is_offline) {
                status.status = TransactionStatus::MaturesWarning;
            }
        } else {
            status.status = TransactionStatus::Confirmed;
            status.matures_in = 0;
        }
    } else if (status.depth < 0) {
        status.status = TransactionStatus::Conflicted;
    } else if (status.depth == 0) {
        status.status = wtx.is_abandoned
            ? TransactionStatus::Abandoned
            : is_offline
                ? TransactionStatus::Offline
                : TransactionStatus::Unconfirmed;
    } else if (status.depth < RecommendedNumConfirmations) {
        status.status = TransactionStatus::Confirming;
    } else {
        status.status = TransactionStatus::Confirmed;
    }

    status.needsUpdate = false;
}

bool TransactionRecord::statusUpdateNeeded(
        const uint256& block_hash) const
{
    assert(!block_hash.IsNull());
    return status.m_cur_block_hash != block_hash ||
           status.needsUpdate;
}

QString TransactionRecord::getTxID() const
{
    return QString::fromStdString(hash.ToString());
}

int TransactionRecord::getOutputIndex() const
{
    return idx;
}

bool TransactionRecord::isCoinStake() const
{
    return (type == TransactionRecord::StakeMint || type == TransactionRecord::Generated);
}

bool TransactionRecord::isAnyColdStakingType() const
{
    return (type == TransactionRecord::P2CSDelegation || type == TransactionRecord::P2CSDelegationSent
            || type == TransactionRecord::P2CSDelegationSentOwner
            || type == TransactionRecord::StakeDelegated || type == TransactionRecord::StakeHot
            || type == TransactionRecord::P2CSUnlockOwner || type == TransactionRecord::P2CSUnlockStaker);
}

bool TransactionRecord::isMasternodeReward() const
{
    return type == TransactionRecord::MNReward;
}

bool TransactionRecord::isNull() const
{
    return hash.IsNull() || size == 0;
}

std::string TransactionRecord::statusToString(){
    switch (status.status){
        case TransactionStatus::MaturesWarning:
            return "Abandoned (not mature because no nodes have confirmed)";
        case TransactionStatus::Confirmed:
            return "Confirmed";
        case TransactionStatus::OpenUntilDate:
            return "OpenUntilDate";
        case TransactionStatus::OpenUntilBlock:
            return "OpenUntilBlock";
        case TransactionStatus::Unconfirmed:
            return "Unconfirmed";
        case TransactionStatus::Confirming:
            return "Confirming";
        case TransactionStatus::Conflicted:
            return "Conflicted";
        case TransactionStatus::Immature:
            return "Immature";
        case TransactionStatus::NotAccepted:
            return "Not Accepted";
        default:
            return "No status";
    }
}