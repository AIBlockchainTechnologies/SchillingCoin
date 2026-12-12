// Copyright (c) 2009-2010 Satoshi Nakamoto
// Copyright (c) 2009-2021 The Bitcoin Core developers
// Copyright (c) 2026 The SchillingCoin developers
// Distributed under the MIT software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.

#ifndef SCHILLINGCOIN_WALLET_ISMINE_H
#define SCHILLINGCOIN_WALLET_ISMINE_H

#include <consensus/amount.h>

#include <bitset>
#include <type_traits>

namespace wallet {

/**
 * IsMine() return codes.
 *
 * SCH preserves its historical multisig and P2CS classifications together
 * with the Particl-derived used-address, hardware-device, and
 * watch-cold-stake flags.
 */
enum isminetype : unsigned int {
    ISMINE_NO                    = 0,
    ISMINE_WATCH_ONLY_           = 1U << 0,
    ISMINE_MULTISIG              = 1U << 1,
    ISMINE_SPENDABLE             = 1U << 2,

    //! The wallet owns the staking key of a P2CS output.
    ISMINE_COLD                  = 1U << 3,

    //! The wallet owns the spending key of a P2CS output.
    ISMINE_SPENDABLE_DELEGATED   = 1U << 4,

    ISMINE_USED                  = 1U << 5,
    ISMINE_HARDWARE_DEVICE       = 1U << 6,

    //! Watch-only P2CS ownership.
    ISMINE_WATCH_COLDSTAKE       = 1U << 7,

    ISMINE_WATCH_ONLY =
        ISMINE_WATCH_ONLY_ | ISMINE_WATCH_COLDSTAKE,

    ISMINE_SPENDABLE_ALL =
        ISMINE_SPENDABLE | ISMINE_SPENDABLE_DELEGATED,

    ISMINE_SPENDABLE_STAKEABLE =
        ISMINE_COLD | ISMINE_SPENDABLE_DELEGATED,

    ISMINE_ALL =
        ISMINE_WATCH_ONLY |
        ISMINE_MULTISIG |
        ISMINE_SPENDABLE |
        ISMINE_COLD |
        ISMINE_SPENDABLE_DELEGATED,

    ISMINE_ALL_USED = ISMINE_ALL | ISMINE_USED,

    //! Exclusive upper bound for numeric isminetype cache indexes.
    ISMINE_ENUM_ELEMENTS,
};

/** Used for bit flags composed from isminetype values. */
using isminefilter = std::underlying_type_t<isminetype>;

/**
 * Cachable amount subdivided into watch-only and spendable parts.
 */
struct CachableAmount
{
    // NO and ALL are never supposed to be cached.
    std::bitset<ISMINE_ENUM_ELEMENTS> m_cached;
    CAmount m_value[ISMINE_ENUM_ELEMENTS]{};

    void Reset()
    {
        m_cached.reset();
    }

    void Set(const isminefilter filter, const CAmount value)
    {
        m_cached.set(filter);
        m_value[filter] = value;
    }
};

static_assert(ISMINE_WATCH_ONLY_ == 1);
static_assert(ISMINE_MULTISIG == 2);
static_assert(ISMINE_SPENDABLE == 4);
static_assert(ISMINE_COLD == 8);
static_assert(ISMINE_SPENDABLE_DELEGATED == 16);
static_assert(ISMINE_USED == 32);
static_assert(ISMINE_HARDWARE_DEVICE == 64);
static_assert(ISMINE_WATCH_COLDSTAKE == 128);
static_assert(ISMINE_ENUM_ELEMENTS == 192);

} // namespace wallet

#endif // SCHILLINGCOIN_WALLET_ISMINE_H