// Copyright (c) 2018-2021 The Bitcoin Core developers
// Copyright (c) 2026 The SchillingCoin developers
// Distributed under the MIT software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.

#include "wallet/coincontrol.h"

#include "util/system.h"

CCoinControl::CCoinControl()
{
    SetNull();
}

void CCoinControl::SetNull()
{
    destChange = CNoDestination();

    m_selected.clear();

    fSplitBlock = false;
    nSplitBlock = 1;

    fAllowOtherInputs = false;
    fRequireAllInputs = true;
    fAllowWatchOnly = false;

    nMinimumTotalFee = 0;
    fOverrideFeeRate = false;

    m_feerate = nullopt;
    m_discard_feerate = nullopt;
    m_confirm_target = nullopt;

    m_avoid_partial_spends =
        gArgs.GetBoolArg("-avoidpartialspends", DEFAULT_AVOIDPARTIALSPENDS);
    m_avoid_address_reuse = false;

    m_fee_mode = FeeEstimateMode::UNSET;

    m_min_depth = DEFAULT_MIN_DEPTH;
    m_max_depth = DEFAULT_MAX_DEPTH;
}

bool CCoinControl::HasSelected() const
{
    return !m_selected.empty();
}

bool CCoinControl::IsSelected(const COutPoint& output) const
{
    return m_selected.count(output) > 0;
}

bool CCoinControl::IsExternalSelected(const COutPoint& output) const
{
    return m_external_txouts.count(output) > 0;
}

std::optional<CTxOut> CCoinControl::GetExternalOutput(const COutPoint& outpoint) const
{
    const auto it = m_external_txouts.find(outpoint);
    if (it == m_external_txouts.end()) {
        return std::nullopt;
    }
    return it->second;
}

void CCoinControl::Select(const COutPoint& output)
{
    m_selected.insert(output);
}

void CCoinControl::SelectExternal(const COutPoint& outpoint, const CTxOut& txout)
{
    m_selected.insert(outpoint);
    m_external_txouts.emplace(outpoint, txout);
}

void CCoinControl::UnSelect(const COutPoint& output)
{
    m_selected.erase(output);
    m_external_txouts.erase(output);
    m_input_weights.erase(output);
}

void CCoinControl::UnSelectAll()
{
    m_selected.clear();
    m_external_txouts.clear();
    m_input_weights.clear();
}

void CCoinControl::ListSelected(std::vector<COutPoint>& outpoints) const
{
    outpoints.assign(m_selected.begin(), m_selected.end());
}

unsigned int CCoinControl::QuantitySelected() const
{
    return m_selected.size();
}

void CCoinControl::SetSelection(const std::set<COutPoint>& selected)
{
    m_selected = selected;
}

void CCoinControl::SetInputWeight(const COutPoint& outpoint, int64_t weight)
{
    m_input_weights[outpoint] = weight;
}

bool CCoinControl::HasInputWeight(const COutPoint& outpoint) const
{
    return m_input_weights.count(outpoint) > 0;
}

int64_t CCoinControl::GetInputWeight(const COutPoint& outpoint) const
{
    const auto it = m_input_weights.find(outpoint);
    assert(it != m_input_weights.end());
    return it->second;
}