// Copyright (c) 2017 The Bitcoin Core developers
// Copyright (c) 2026 The SchillingCoin developers
// Distributed under the MIT software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.

#ifndef SCHILLINGCOIN_WALLET_WALLETUTIL_H
#define SCHILLINGCOIN_WALLET_WALLETUTIL_H

#include "operationresult.h"
#include "util/fs.h"

#include <cstdint>

namespace wallet {

enum WalletFlags : uint64_t {
    // Unknown flags in the lower 32 bits are tolerated. Unknown flags in the
    // upper 32 bits prevent the wallet from being opened.

    // Track address reuse and distinguish clean and reused coins.
    WALLET_FLAG_AVOID_REUSE = (1ULL << 0),

    // Indicates that legacy key metadata contains key origin information.
    WALLET_FLAG_KEY_ORIGIN_METADATA = (1ULL << 1),

    // Prevent this wallet from containing private keys.
    WALLET_FLAG_DISABLE_PRIVATE_KEYS = (1ULL << 32),

    // Indicates that the wallet intentionally contains no keys or HD seed.
    WALLET_FLAG_BLANK_WALLET = (1ULL << 33),
};

} // namespace wallet

//! Get the path of the wallet directory.
fs::path GetWalletDir();
//! Verify the wallet db's path
OperationResult VerifyWalletPath(const std::string& walletFile);

#endif // SCHILLINGCOIN_WALLET_WALLETUTIL_H