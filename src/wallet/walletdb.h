// Copyright (c) 2009-2010 Satoshi Nakamoto
// Copyright (c) 2009-2013 The Bitcoin developers
// Copyright (c) 2016-2020 The PIVX developers
// Copyright (c) 2018-2020, 2026 The SchillingCoin developers
// Distributed under the MIT/X11 software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.

#ifndef SCHILLINGCOIN_WALLETDB_H
#define SCHILLINGCOIN_WALLETDB_H

#include "addresstype.h"
#include "consensus/amount.h"
#include "key.h"
#include "keystore.h"
#include "stubs/legacy_zerocoin_consensus.h"
#include "wallet/bdb.h"
#include "wallet/db.h"
#include "wallet/hdchain.h"

#include <functional>
#include <list>
#include <stdint.h>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

class CAccount;
class CAccountingEntry;
struct CBlockLocator;
class CHDWalletDB;
class CKeyPool;
class CMasterKey;
class CScript;
class CWallet;
class CWalletTx;
class uint160;
class uint256;

/** Error statuses for the wallet database.
 * Values are ordered by severity. When multiple errors occur, the most
 * severe status, represented by the highest value, is returned.
 */
enum class DBErrors : int
{
    LOAD_OK = 0,
    NEED_RESCAN = 1,
    NEED_REWRITE = 2,
    NONCRITICAL_ERROR = 3,
    TOO_NEW = 4,
    LOAD_FAIL = 5,
    CORRUPT = 6,
};

namespace wallet {
struct WalletContext;

namespace DBKeys {

extern const std::string FLAGS;
extern const std::string MASTER_KEY;

extern const std::string PART_EXTACC;
extern const std::string PART_EXTKEY;
extern const std::string PART_EXTKEYNAMED;
extern const std::string PART_EXTKEYPACK;
extern const std::string PART_FLAG;
extern const std::string PART_LEXTKEYCK;
extern const std::string LOCKED_UTXO;
extern const std::string PART_LOCKEDBLINDOUTPUT;
extern const std::string PART_LOCKEDUTXO;
extern const std::string PART_STEALTHCHILDKEYPACK;
extern const std::string PART_SXADDR;
extern const std::string PART_SXADDRKEYPACK;
extern const std::string PART_SXKEYMETADATA;
extern const std::string PART_WALLETSETTING;

} // namespace DBKeys
} // namespace wallet

class CKeyMetadata
{
public:
    // Metadata versions
    static const int VERSION_BASIC = 1;
    static const int VERSION_WITH_KEY_ORIGIN = 12;
    static const int CURRENT_VERSION = VERSION_WITH_KEY_ORIGIN;

    int nVersion;
    int64_t nCreateTime; // 0 means unknown
    KeyOriginInfo key_origin; // Key origin information containing path and fingerprint
    bool has_key_origin;

    CKeyMetadata()
    {
        SetNull();
    }

    explicit CKeyMetadata(int64_t nCreateTime_)
    {
        SetNull();
        nCreateTime = nCreateTime_;
    }

    SERIALIZE_METHODS(CKeyMetadata, obj)
    {
        READWRITE(obj.nVersion);
        READWRITE(obj.nCreateTime);

        if (obj.nVersion >= VERSION_WITH_KEY_ORIGIN) {
            READWRITE(obj.key_origin);
            READWRITE(obj.has_key_origin);
        }
    }

    void SetNull()
    {
        nVersion = CKeyMetadata::CURRENT_VERSION;
        nCreateTime = 0;
        key_origin.clear();
        has_key_origin = false;
    }
};

struct DbTxnListener
{
    std::function<void()> on_commit;
    std::function<void()> on_abort;
};

/**
 * Access to the wallet database.
 *
 * This represents a single transaction at the database.
 * It will be committed when the object goes out of scope.
 * Optionally (on by default) it will flush to disk as well.
 */
class WalletBatch
{
    friend class ::CHDWalletDB;

private:
    template <typename K, typename T>
    bool WriteIC(const K& key, const T& value, bool fOverwrite = true)
    {
        if (!m_batch->Write(key, value, fOverwrite)) {
            return false;
        }

        m_database.IncrementUpdateCounter();
        return true;
    }

    template <typename K>
    bool EraseIC(const K& key)
    {
        if (!m_batch->Erase(key)) {
            return false;
        }

        m_database.IncrementUpdateCounter();
        return true;
    }

public:
    explicit WalletBatch(
        wallet::WalletDatabase& database,
        bool flush_on_close = true) :
        m_batch(database.MakeBatch(flush_on_close)),
        m_database(database)
    {
    }

    WalletBatch(const WalletBatch&) = delete;
    WalletBatch& operator=(const WalletBatch&) = delete;

    bool WriteName(const std::string& strAddress, const std::string& strName);
    bool EraseName(const std::string& strAddress);

    bool WritePurpose(const std::string& strAddress, const std::string& purpose);
    bool ErasePurpose(const std::string& strAddress);

    bool WriteTx(const CWalletTx& wtx);
    bool EraseTx(uint256 hash);

    bool WriteKey(const CPubKey& vchPubKey, const CPrivKey& vchPrivKey, const CKeyMetadata& keyMeta);
    bool WriteCryptedKey(const CPubKey& vchPubKey, const std::vector<unsigned char>& vchCryptedSecret, const CKeyMetadata& keyMeta);
    bool WriteMasterKey(unsigned int nID, const CMasterKey& kMasterKey);

    bool WriteCScript(const uint160& hash, const CScript& redeemScript);

    bool WriteWatchOnly(const CScript& script);
    bool EraseWatchOnly(const CScript& script);

    bool WriteMultiSig(const CScript& script);
    bool EraseMultiSig(const CScript& script);

    bool WriteBestBlock(const CBlockLocator& locator);
    bool ReadBestBlock(CBlockLocator& locator);

    bool WriteOrderPosNext(int64_t nOrderPosNext);

    bool WriteStakeSplitThreshold(CAmount nStakeSplitThreshold);
    bool WriteUseCustomFee(bool fUse);
    bool WriteCustomFeeValue(const CAmount& nCustomFee);
    bool WriteMultiSend(std::vector<std::pair<std::string, int> > vMultiSend);
    bool EraseMultiSend(std::vector<std::pair<std::string, int> > vMultiSend);
    bool WriteMSettings(bool fMultiSendStake, bool fMultiSendMasternode, int nLastMultiSendHeight);
    bool WriteMSDisabledAddresses(std::vector<std::string> vDisabledAddresses);
    bool EraseMSDisabledAddresses(std::vector<std::string> vDisabledAddresses);
    bool WriteAutoCombineSettings(bool fEnable, CAmount nCombineThreshold);

    bool ReadPool(int64_t nPool, CKeyPool& keypool);
    bool WritePool(int64_t nPool, const CKeyPool& keypool);
    bool ErasePool(int64_t nPool);

    bool WriteMinVersion(int nVersion);
    bool WriteWalletFlags(uint64_t flags);

    bool WriteLockedUTXO(const COutPoint& output);
    bool EraseLockedUTXO(const COutPoint& output);

    /// This writes directly to the database, and will not update the CWallet's cached accounting entries!
    /// Use wallet.AddAccountingEntry instead, to write *and* update its caches.
    bool WriteAccountingEntry_Backend(const CAccountingEntry& acentry);

    bool ReadAccount(const std::string& strAccount, CAccount& account);
    bool WriteAccount(const std::string& strAccount, const CAccount& account);

    /// Write destination data key,value tuple to database
    bool WriteDestData(const std::string& address, const std::string& key, const std::string& value);
    /// Erase destination data tuple from wallet database
    bool EraseDestData(const std::string& address, const std::string& key);
    /// Erase all destination data associated with an address.
    bool EraseAddressData(const CTxDestination& dest);

    CAmount GetAccountCreditDebit(const std::string& strAccount);
    void ListAccountCreditDebit(const std::string& strAccount, std::list<CAccountingEntry>& acentries);

    DBErrors ReorderTransactions(CWallet* pwallet);
    DBErrors LoadWallet(CWallet* pwallet);
    DBErrors FindWalletTx(CWallet* pwallet, std::vector<uint256>& vTxHash, std::vector<CWalletTx>& vWtx);
    DBErrors ZapWalletTx(CWallet* pwallet, std::vector<CWalletTx>& vWtx);
    /* Try to carefully recover the wallet database with an optional key filter. */
    static bool Recover(
        const fs::path& wallet_path,
        void* callbackDataIn,
        bool (*recoverKVcallback)(
            void* callbackData,
            CDataStream ssKey,
            CDataStream ssValue),
        std::string& out_backup_filename);

    /* Recover the complete wallet database without a key filter. */
    static bool Recover(
        const fs::path& wallet_path,
        std::string& out_backup_filename);

    /* Recovery filter that retains cryptographic key records only. */
    static bool RecoverKeysOnlyFilter(
        void* callbackData,
        CDataStream ssKey,
        CDataStream ssValue);

    /* Determine whether a record type contains cryptographic key data. */
    static bool IsKeyType(
        const std::string& strType);

    /* Verify the wallet database environment. */
    static bool VerifyEnvironment(
        const fs::path& wallet_path,
        std::string& errorStr);

    /* Verify the wallet database file. */
    static bool VerifyDatabaseFile(
        const fs::path& wallet_path,
        std::string& warningStr,
        std::string& errorStr);

    //! Begin a new transaction
    bool TxnBegin();

    //! Commit current transaction
    bool TxnCommit();

    //! Abort current transaction
    bool TxnAbort();

    bool HasActiveTxn() { return m_batch->HasActiveTxn(); }

    //! Registers db txn callback functions
    void RegisterTxnListener(const DbTxnListener& l);

    //! Read wallet version
    bool ReadVersion(int& nVersion);

    //! Write wallet version
    bool WriteVersion(int nVersion);

    //! write the hdchain model (external chain child index counter)
    bool WriteHDChain(const CHDChain& chain);
    bool WriteCryptedHDChain(const CHDChain& chain);
    bool WriteHDPubKey(const CHDPubKey& hdPubKey, const CKeyMetadata& keyMeta);
    bool WriteCurrentSeedHash(const uint256& hashSeed);
    bool ReadCurrentSeedHash(uint256& hashSeed);
    bool WriteZSCHSeed(const uint256& hashSeed, const std::vector<unsigned char>& seed);
    bool ReadZSCHSeed(const uint256& hashSeed, std::vector<unsigned char>& seed);
    bool EraseZSCHSeed();
    bool EraseZSCHSeed_deprecated();

protected:
    std::unique_ptr<wallet::DatabaseBatch> m_batch;
    wallet::WalletDatabase& m_database;

private:
    bool WriteAccountingEntry(const uint64_t nAccEntryNum, const CAccountingEntry& acentry);

    // External functions listening to the current db txn outcome.
    // Listeners are cleared at the end of the transaction.
    std::vector<DbTxnListener> m_txn_listeners;
};

/**
 * Executes the provided function within a wallet database transaction.
 *
 * Database changes are committed atomically when the function succeeds and
 * rolled back when it fails.
 */
bool RunWithinTxn(wallet::WalletDatabase& database, std::string_view process_desc, const std::function<bool(WalletBatch&)>& func);

//! Called during init: Automatic backups
bool AutoBackupWallet(CWallet& wallet, std::string& strBackupWarning, std::string& strBackupError);

//! Compacts BDB state so that wallet.dat is self-contained (if there are changes)
void MaybeCompactWalletDB(wallet::WalletContext& context);

namespace wallet {

/** Return an object providing access to a temporary in-memory BDB database. */
std::unique_ptr<WalletDatabase> CreateMockWalletDatabaseBDB();

} // namespace wallet

#endif // SCHILLINGCOIN_WALLETDB_H