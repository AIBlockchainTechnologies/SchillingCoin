// Copyright (c) 2009-2010 Satoshi Nakamoto
// Copyright (c) 2009-2018 The Bitcoin Core developers
// Copyright (c) 2017-2022 The Particl Core developers
// Copyright (c) 2026 The SchillingCoin developers
// Distributed under the MIT software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.

#ifndef SCHILLINGCOIN_SCRIPT_ISMINE_H
#define SCHILLINGCOIN_SCRIPT_ISMINE_H

#include <script/standard.h>
#include <wallet/ismine.h>

class CKeyStore;
class CScript;

wallet::isminetype IsMine(const CKeyStore& keystore, const CScript& script_pub_key);
wallet::isminetype IsMine(const CKeyStore& keystore, const CTxDestination& destination);

#endif // SCHILLINGCOIN_SCRIPT_ISMINE_H