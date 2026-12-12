// Copyright (c) 2009-2014 The Bitcoin developers
// Copyright (c) 2017-2019 The PIVX developers
// Copyright (c) 2026 The SchillingCoin developers
// Distributed under the MIT software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.

#include "policy/policy.h"

#include "coins.h"
#include "consensus/tx_verify.h"
#include "evo/providertx.h"
#include "evo/sharedcollateral.h"
#include "evo/specialtx.h"
#include "protocol.h"

#include <vector>

bool fIsBareMultisigStd = DEFAULT_PERMIT_BAREMULTISIG;

CFeeRate dustRelayFee = CFeeRate(DUST_RELAY_TX_FEE);

CAmount GetDustThreshold(const CTxOut& txout, const CFeeRate& dustRelayFeeIn)
{
    if (txout.scriptPubKey.IsUnspendable())
        return 0;

    size_t nSize = GetSerializeSize(txout, SER_DISK, 0) + 148u;
    return dustRelayFeeIn.GetFee(nSize);
}

CAmount GetDustThreshold(const CFeeRate& dustRelayFeeIn)
{
    return dustRelayFeeIn.GetFee(182);
}

bool IsDust(const CTxOut& txout, const CFeeRate& dustRelayFeeIn)
{
    return txout.nValue < GetDustThreshold(txout, dustRelayFeeIn);
}

bool IsStandard(const CScript& scriptPubKey, const std::optional<unsigned>& max_datacarrier_bytes, TxoutType& whichType)
{
    std::vector<std::vector<unsigned char>> vSolutions;
    whichType = Solver(scriptPubKey, vSolutions);

    if (whichType == TxoutType::NONSTANDARD) {
        return false;
    } else if (whichType == TxoutType::MULTISIG) {
        const unsigned char m = vSolutions.front()[0];
        const unsigned char n = vSolutions.back()[0];
        // Support up to x-of-3 multisig txns as standard
        if (n < 1 || n > 3) {
            return false;
        }
        if (m < 1 || m > n) {
            return false;
        }
    } else if (whichType == TxoutType::NULL_DATA) {
        if (!max_datacarrier_bytes || scriptPubKey.size() > *max_datacarrier_bytes) {
            return false;
        }
    }

    return true;
}

bool IsStandardTx(const CTransaction& tx, const std::optional<unsigned>& max_datacarrier_bytes, bool permit_bare_multisig, const CFeeRate& dust_relay_fee, std::string& reason)
{
    if (tx.nVersion > TX_MAX_STANDARD_VERSION || tx.nVersion < 1) {
        reason = "version";
        return false;
    }

    // Extremely large transactions with lots of inputs can cost the network
    // almost as much to process as they cost the sender in fees, because
    // computing signature hashes is O(ninputs*txsize). Limiting transactions
    // to MAX_STANDARD_TX_SIZE mitigates CPU exhaustion attacks.
    const unsigned int size = ::GetSerializeSize(tx, SER_NETWORK, PROTOCOL_VERSION);
    if (size >= MAX_STANDARD_TX_SIZE) {
        reason = "tx-size";
        return false;
    }

    for (const CTxIn& txin : tx.vin) {
        if (txin.scriptSig.size() > MAX_STANDARD_SCRIPTSIG_SIZE) {
            reason = "scriptsig-size";
            return false;
        }
        if (!txin.scriptSig.IsPushOnly()) {
            reason = "scriptsig-not-pushonly";
            return false;
        }
    }

    unsigned int data_outputs{0};
    TxoutType which_type;
    for (uint32_t i = 0; i < tx.vout.size(); ++i) {
        const CTxOut& txout = tx.vout[i];
        if (!::IsStandard(txout.scriptPubKey, max_datacarrier_bytes, which_type)) {
            // The shared-collateral template is intentionally nonstandard everywhere except in the
            // one shape the consensus creation rule can accept: the declared collateral output of a
            // shared registration. A template output in any other shape can never be spent, so
            // relaying it would only propagate permanently frozen outputs.
            if (tx.IsSpecialTxVersion() && tx.nType == TRANSACTION_PROVIDER_REGISTER &&
                IsSharedCollateralScript(txout.scriptPubKey)) {
                if (const auto pro_reg_tx = GetTxPayload<CProRegTx>(tx);
                    pro_reg_tx && pro_reg_tx->IsShared() &&
                    pro_reg_tx->collateralOutpoint.hash.IsNull() &&
                    pro_reg_tx->collateralOutpoint.n == i) {
                    continue;
                }
            }
            reason = "scriptpubkey";
            return false;
        }

        if (which_type == TxoutType::NULL_DATA) {
            ++data_outputs;
        } else if (which_type == TxoutType::MULTISIG && !permit_bare_multisig) {
            reason = "bare-multisig";
            return false;
        } else if (IsDust(txout, dust_relay_fee)) {
            reason = "dust";
            return false;
        }
    }

    // Only one OP_RETURN output is permitted.
    if (data_outputs > 1) {
        reason = "multi-op-return";
        return false;
    }

    return true;
}

/**
 * Check transaction inputs to mitigate two
 * potential denial-of-service attacks:
 *
 * 1. scriptSigs with extra data stuffed into them,
 *    not consumed by scriptPubKey (or P2SH script)
 * 2. P2SH scripts with a crazy number of expensive
 *    CHECKSIG/CHECKMULTISIG operations
 *
 * Why bother? To avoid denial-of-service attacks; an attacker
 * can submit a standard HASH... OP_EQUAL transaction, which
 * will get accepted into blocks. The redemption script can be
 * anything; an attacker could use a very expensive-to-check-upon-redemption
 * script containing many CHECKSIG or CHECKMULTISIG operations.
 */
bool AreInputsStandard(const CTransaction& tx, const CCoinsViewCache& mapInputs)
{
    if (tx.IsCoinBase()) {
        return true;
    }

    for (unsigned int i = 0; i < tx.vin.size(); ++i) {
        const Coin& coin = mapInputs.AccessCoin(tx.vin[i].prevout);
        if (coin.IsSpent()) {
            return false;
        }

        const CTxOut& prev = coin.out;
        std::vector<std::vector<unsigned char>> solutions;
        const TxoutType which_type = Solver(prev.scriptPubKey, solutions);

        if (which_type == TxoutType::NONSTANDARD) {
            // A ProDisTx spends the nonstandard shared-collateral template with an empty
            // scriptSig. Consensus pins every other property of the spend.
            if (tx.IsSpecialTxVersion() &&
                tx.nType == TRANSACTION_PROVIDER_DISSOLVE &&
                IsSharedCollateralScript(prev.scriptPubKey)) {
                continue;
            }
            return false;
        }

        if (which_type == TxoutType::SCRIPTHASH) {
            std::vector<std::vector<unsigned char>> stack;
            if (!EvalScript(
                    stack,
                    tx.vin[i].scriptSig,
                    SCRIPT_VERIFY_NONE,
                    BaseSignatureChecker(),
                    SigVersion::BASE)) {
                return false;
            }
            if (stack.empty()) {
                return false;
            }

            const CScript subscript(stack.back().begin(), stack.back().end());
            if (subscript.GetSigOpCount(true) > MAX_P2SH_SIGOPS) {
                return false;
            }
        }
    }

    return true;
}

int64_t GetSigOpsAdjustedWeight(int64_t weight, int64_t sigop_cost, unsigned int bytes_per_sigop)
{
    return std::max(weight, sigop_cost * bytes_per_sigop);
}

int64_t GetVirtualTransactionSize(int64_t nWeight, int64_t nSigOpCost, unsigned int bytes_per_sigop)
{
    return (GetSigOpsAdjustedWeight(nWeight, nSigOpCost, bytes_per_sigop) + WITNESS_SCALE_FACTOR - 1) / WITNESS_SCALE_FACTOR;
}

int64_t GetVirtualTransactionSize(const CTransaction& tx, int64_t nSigOpCost, unsigned int bytes_per_sigop)
{
    return GetVirtualTransactionSize(GetTransactionWeight(tx), nSigOpCost, bytes_per_sigop);
}