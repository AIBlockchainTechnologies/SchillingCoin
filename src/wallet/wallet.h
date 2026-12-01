// Copyright (c) 2009-2010 Satoshi Nakamoto
// Copyright (c) 2009-2014 The Bitcoin developers
// Copyright (c) 2014-2015 The Dash developers
// Copyright (c) 2015-2020 The PIVX developers
// Copyright (c) 2018-2020, 2026 The SchillingCoin developers
// Distributed under the MIT software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.

#ifndef SCHILLINGCOIN_WALLET_H
#define SCHILLINGCOIN_WALLET_H

#include "consensus/amount.h"
#include "consensus/tx_verify.h"
#include "crypter.h"
#include "kernel.h"
#include "key.h"
#include "key_io.h"
#include "keystore.h"
#include "operationresult.h"
#include "policy/feerate.h"
#include "primitives/block.h"
#include "primitives/transaction.h"
#include "script/ismine.h"
#include "util.h"
#include "util/memory.h"
#include "util/strencodings.h"
#include "util/string.h"
#include "util/ui_change_type.h"
#include "validation.h"
#include "validationinterface.h"
#include "wallet/scriptpubkeyman.h"
#include "wallet/transaction.h"
#include "wallet/types.h"
#include "wallet/walletdb.h"

#include <algorithm>
#include <atomic>
#include <cassert>
#include <functional>
#include <map>
#include <mutex>
#include <optional>
#include <set>
#include <stdexcept>
#include <stdint.h>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

/**
 * Settings
 */
extern CWallet* pwalletMain;

extern CFeeRate payTxFee;
extern CAmount maxTxFee;
extern unsigned int nTxConfirmTarget;
extern bool bSpendZeroConfChange;
extern bool bdisableSystemnotifications;
extern bool fSendFreeTransactions;
extern bool fPayAtLeastCustomFee;

//! -paytxfee default
static const CAmount DEFAULT_TRANSACTION_FEE = 0;

//! -paytxfee will warn if called with a higher fee than this amount (in satoshis) per KB
static const CAmount nHighTransactionFeeWarning = 0.1 * COIN;

//! -maxtxfee default
static const CAmount DEFAULT_TRANSACTION_MAXFEE = 1 * COIN;

//! -maxtxfee will warn if called with a higher fee than this amount (in satoshis)
static const CAmount nHighTransactionMaxFeeWarning = 100 * nHighTransactionFeeWarning;

//! Largest (in bytes) free transaction we're willing to create
static const unsigned int MAX_FREE_TRANSACTION_CREATE_SIZE = 1000;

//! if set, all keys will be derived by using BIP32
static const bool DEFAULT_USE_HD_WALLET = true;

//! if set, will show warning if the wallet is a hd wallet and is unencrypted
static const bool DEFAULT_ENABLE_WARN_ENCRYPTHD = false;

//! -txconfirmtarget default
static const unsigned int DEFAULT_TX_CONFIRM_TARGET = 1;

//! Default for -createwalletbackups
static const unsigned int DEFAULT_CREATEWALLETBACKUPS = 10;

//! -minstakesplit default
static const CAmount DEFAULT_MIN_STAKE_SPLIT_THRESHOLD = 1 * COIN;

//! Default for -spendzeroconfchange
static const bool DEFAULT_SPEND_ZEROCONF_CHANGE = true;

//! Default for -sendfreetransactions
static const bool DEFAULT_SEND_FREE_TRANSACTIONS = false;

//! Default for -staking
static const bool DEFAULT_STAKING = true;

//! Default for -coldstaking
static const bool DEFAULT_COLDSTAKING = true;

//! Defaults for -gen and -genproclimit
static const bool DEFAULT_GENERATE = false;
static const unsigned int DEFAULT_GENERATE_PROCLIMIT = 1;

namespace wallet {
//! Default for -disablewallet
static const bool DEFAULT_DISABLE_WALLET = false;
} // namespace wallet

//! Default for -flushwallet
static const bool DEFAULT_FLUSHWALLET = true;

extern const char * DEFAULT_WALLET_DAT;

class CAccountingEntry;
class CCoinControl;
class COutput;
class CReserveKey;
class CScript;
class CStakeableOutput;
class CWalletTx;
class Chainstate;
class WalletRescanReserver;

/** (client) version numbers for particular wallet features */
enum WalletFeature {
    FEATURE_BASE = 10500, // the earliest version new wallets supports (only useful for getinfo's clientversion output)

    FEATURE_WALLETCRYPT = 40000, // wallet encryption
    FEATURE_COMPRPUBKEY = 60000, // compressed public keys
    FEATURE_HD = 120200,    // Hierarchical key derivation after BIP32 (HD Wallet), BIP44 (multi-coin), BIP39 (mnemonic)
    // which uses on-the-fly private key derivation,change this to 4000000 once version changes are made

    FEATURE_PRE_SPLIT_KEYPOOL = 169900, // Upgraded to HD SPLIT and can have a pre-split keypool

    FEATURE_LATEST = FEATURE_PRE_SPLIT_KEYPOOL
};

enum AvailableCoinsType {
    ALL_COINS = 1,
    ONLY_DENOMINATED = 2,
    ONLY_NOT15000IFMN = 3,
    ONLY_NONDENOMINATED_NOT15000IFMN = 4,           // ONLY_NONDENOMINATED and not 15000 SCH at the same time
    ONLY_15000 = 5,                                 // find masternode outputs including locked ones (use with caution)
    STAKEABLE_COINS = 6                             // UTXO's that are valid for staking
};

/** Record info about last stake attempt:
 *  - tipBlock       index of the block on top of which last stake attempt was made
 *  - nTime          time slot of last attempt
 *  - nTries         number of UTXOs hashed during last attempt
 *  - nCoins         number of stakeable utxos during last attempt
**/
class CStakerStatus
{
private:
    const CBlockIndex* tipBlock{nullptr};
    int64_t nTime{0};
    int nTries{0};
    int nCoins{0};

public:
    // Get
    const CBlockIndex* GetLastTip() const { return tipBlock; }
    uint256 GetLastHash() const { return (GetLastTip() == nullptr ? UINT256_ZERO : GetLastTip()->GetBlockHash()); }
    int GetLastHeight() const { return (GetLastTip() == nullptr ? 0 : GetLastTip()->nHeight); }
    int GetLastCoins() const { return nCoins; }
    int GetLastTries() const { return nTries; }
    int64_t GetLastTime() const { return nTime; }
    // Set
    void SetLastCoins(const int coins) { nCoins = coins; }
    void SetLastTries(const int tries) { nTries = tries; }
    void SetLastTip(const CBlockIndex* lastTip) { tipBlock = lastTip; }
    void SetLastTime(const uint64_t lastTime) { nTime = lastTime; }
    void SetNull()
    {
        SetLastCoins(0);
        SetLastTries(0);
        SetLastTip(nullptr);
        SetLastTime(0);
    }
    // Check whether staking status is active (last attempt earlier than 30 seconds ago)
    bool IsActive() const { return (nTime + 30) >= GetTime(); }
};

namespace wallet {

inline std::string PurposeToString(AddressPurpose p)
{
    switch(p) {
    case AddressPurpose::RECEIVE: return "receive";
    case AddressPurpose::SEND: return "send";
    case AddressPurpose::REFUND: return "refund";
    case AddressPurpose::DELEGABLE: return "delegable";
    case AddressPurpose::DELEGATOR: return "delegator";
    case AddressPurpose::COLD_STAKING: return "coldstaking";
    case AddressPurpose::COLD_STAKING_SEND: return "coldstaking_send";
    } // no default case so the compiler will warn when a new enum as added
    assert(false);
}

inline std::optional<AddressPurpose> PurposeFromString(std::string_view s)
{
    if (s == "receive") return AddressPurpose::RECEIVE;
    else if (s == "send") return AddressPurpose::SEND;
    else if (s == "refund") return AddressPurpose::REFUND;
    else if (s == "delegable") return AddressPurpose::DELEGABLE;
    else if (s == "delegator") return AddressPurpose::DELEGATOR;
    else if (s == "coldstaking") return AddressPurpose::COLD_STAKING;
    else if (s == "coldstaking_send") return AddressPurpose::COLD_STAKING_SEND;
    return {};
}

/**
 * Address book data.
 */
struct CAddressBookData
{
public:
    /**
     * Address label which is always nullopt for change addresses. For sending
     * and receiving addresses, it will be set to an arbitrary label string
     * provided by the user, or to "", which is the default label. The presence
     * or absence of a label is used to distinguish change addresses from
     * non-change addresses by wallet transaction listing and fee bumping code.
     */
    std::optional<std::string> label;

    /**
     * Address purpose which was originally recorded for payment protocol
     * support but now serves as a cached IsMine value. Wallet code should
     * not rely on this field being set.
     */
    std::optional<AddressPurpose> purpose;

    /**
     * Whether coins with this address have previously been spent. Set when the
     * the wallet avoid_reuse option is enabled and this is an IsMine address
     * that has already received funds and spent them. This is used during coin
     * selection to increase privacy by not creating different transactions
     * that spend from the same addresses.
     */
    bool previously_spent{false};

    /**
     * Map containing data about previously generated receive requests
     * requesting funds to be sent to this address. Only present for IsMine
     * addresses. Map keys are decimal numbers uniquely identifying each
     * request, and map values are serialized RecentRequestEntry objects
     * containing BIP21 URI information including message and amount.
     */
    std::map<std::string, std::string> receive_requests{};

    bool fBech32{false}; // Particl: If address should be encoded in bech32
    std::vector<uint32_t> vPath; // Particl: Index to m is stored in first entry
    mutable uint8_t nOwned = 0; // Particl: 0 unknown, 1 yes, 2 no

    /**
     * Additional address metadata map that can currently hold two types of keys:
     *
     *   "used" keys with values always set to "1" or "p" if present. This is set on
     *       IsMine addresses that have already been spent from if the
     *       avoid_reuse option is enabled
     *
     *   "rr##" keys where ## is a decimal number, with serialized
     *       RecentRequestEntry objects as values
     */
    typedef std::map<std::string, std::string> StringMap;
    StringMap destdata;

    /** Accessor methods. */
    bool IsChange() const { return !label.has_value(); }
    std::string GetLabel() const { return label ? *label : std::string{}; }
    void SetLabel(std::string name) { label = std::move(name); }

    void SetLabel(const std::string& new_label, const std::optional<AddressPurpose>& new_purpose, const std::vector<uint32_t> &_vPath, bool _fBech32) {
        label = new_label;
        if (new_purpose) {
            purpose = new_purpose;
        }
        vPath = _vPath;
        fBech32 = _fBech32;
    }

    void Set(const CAddressBookData& data) {
        label = data.GetLabel();
        purpose = data.purpose;
        vPath = data.vPath;
        fBech32 = data.fBech32;
        destdata = data.destdata;
    }

    template <typename Stream>
    void Serialize(Stream& s) const
    {
        std::string str_label;
        std::string str_purpose;
        if (label) {
            str_label = *label;
        }
        s << str_label;
        if (purpose) {
            str_purpose = PurposeToString(*purpose);
        }
        s << str_purpose;
        s << vPath;
        s << destdata;
        s << fBech32;
    }

    template <typename Stream>
    void Unserialize(Stream& s)
    {
        std::string str_label;
        std::string str_purpose;
        s >> str_label;
        if (!str_label.empty()) {
            SetLabel(str_label);
        }
        s >> str_purpose;
        if (!str_purpose.empty()) {
            purpose = PurposeFromString(str_purpose);
        }
        s >> vPath;
        s >> destdata;
        try { s >> fBech32; } catch(std::exception &e) {
            // old format
        }
    }
};

struct CRecipient
{
    CScript scriptPubKey;
    CAmount nAmount;
    bool fSubtractFeeFromAmount;
};

/**
 * A CWallet is an extension of a keystore, which also maintains a set of transactions and balances,
 * and provides the ability to create new transactions.
 */
class CWallet : public CCryptoKeyStore, public CValidationInterface
{
private:
    std::atomic<bool> fAbortRescan{false};
    std::atomic<bool> fScanningWallet{false};
    std::mutex mutexScanning;

    friend class WalletRescanReserver;

    bool SelectCoins(const CAmount& nTargetValue, std::set<std::pair<const CWalletTx*, unsigned int> >& setCoinsRet, CAmount& nValueRet, const CCoinControl* coinControl = NULL, AvailableCoinsType coin_type = ALL_COINS, bool useIX = true, bool fIncludeColdStaking=false, bool fIncludeDelegated=true) const;
    //it was public bool SelectCoins(int64_t nTargetValue, std::set<std::pair<const CWalletTx*,unsigned int> >& setCoinsRet, int64_t& nValueRet, const CCoinControl *coinControl = NULL, AvailableCoinsType coin_type=ALL_COINS, bool useIX = true) const;

    WalletBatch* pwalletdbEncryption;

    //! keeps track of whether Unlock has run a thorough check before
    bool fDecryptionThoroughlyChecked{false};

    //! ScriptPubKey manager
    std::unique_ptr<ScriptPubKeyMan> m_spk_man = MakeUnique<ScriptPubKeyMan>(this);

    //! the current wallet version: clients below this version are not able to load the wallet
    int nWalletVersion;

    //! the maximum wallet format version: memory-only variable that specifies to what version this wallet may be upgraded
    int nWalletMaxVersion;

    int64_t nNextResend;
    int64_t nLastResend;

    /**
     * Used to keep track of spent outpoints, and
     * detect and report conflicts (double-spends or
     * mutated transactions where the mutant gets mined).
     */
    typedef std::multimap<COutPoint, uint256> TxSpends;
    TxSpends mapTxSpends;
    void AddToSpends(const COutPoint& outpoint, const uint256& wtxid, WalletBatch* batch = nullptr);
    virtual void AddToSpends(const CWalletTx& wtx, WalletBatch* batch = nullptr);

    /** Mark a transaction (and its in-wallet descendants) as conflicting with a particular block. */
    virtual void MarkConflicted(const uint256& hashBlock, int conflicting_height, const uint256& hashTx);

    enum class TxUpdate { UNCHANGED, CHANGED, NOTIFY_CHANGED };

    using TryUpdatingStateFn = std::function<TxUpdate(CWalletTx& wtx)>;

    /** Mark a transaction (and its in-wallet descendants) as a particular tx state. */
    void RecursiveUpdateTxState(const uint256& tx_hash, const TryUpdatingStateFn& try_updating_state) EXCLUSIVE_LOCKS_REQUIRED(cs_wallet);
    void RecursiveUpdateTxState(WalletBatch* batch, const uint256& tx_hash, const TryUpdatingStateFn& try_updating_state) EXCLUSIVE_LOCKS_REQUIRED(cs_wallet);

    /** Mark a transaction's inputs dirty, thus forcing the outputs to be recomputed */
    void MarkInputsDirty(const CTransactionRef& tx) EXCLUSIVE_LOCKS_REQUIRED(cs_wallet);

    virtual void SyncMetaData(std::pair<TxSpends::iterator, TxSpends::iterator>) EXCLUSIVE_LOCKS_REQUIRED(cs_wallet);

    /* HD derive new child key (on internal or external chain) */
    void DeriveNewChildKey(CKeyMetadata& metadata, CKey& secretRet, uint32_t nAccountIndex, bool fInternal /*= false*/);

public:

    static const CAmount DEFAULT_STAKE_SPLIT_THRESHOLD = 500 * COIN;

    //! Initialize ScriptPubKey manager
    bool SetupSPKM(bool newKeypool = true);

    //! Get ScriptPubKey manager
    ScriptPubKeyMan* GetScriptPubKeyMan() const;

    /* SPKM Helpers */
    const CKeyingMaterial& GetEncryptionKey() const;
    bool HasEncryptionKeys() const;

    //TODO move to private after createwalletfromfile has been backported
    void MarkPreSplitKeys();

    bool StakeableCoins(std::vector<CStakeableOutput>* pCoins = nullptr);
    bool IsCollateralAmount(CAmount nInputAmount) const;

    /**
     * Main wallet lock.
     * This lock protects all the fields added by CWallet.
     */
    mutable RecursiveMutex cs_wallet;

    bool fFileBacked;
    bool fWalletUnlockStaking;

    /** Interface for accessing chain state. */
    interfaces::Chain* m_chain;

    /** Wallet name: relative directory name or "" for default wallet. */
    std::string m_name;

    /** Internal database handle. */
    std::unique_ptr<WalletDatabase> m_database;

    /**
     * The following is used to keep track of how far behind the wallet is
     * from the chain sync, and to allow clients to block on us being caught up.
     *
     * Processed hash is a pointer on node's tip and doesn't imply that the wallet
     * has scanned sequentially all blocks up to this one.
     */
    uint256 m_last_block_processed GUARDED_BY(cs_wallet);

    /**
     * Height of last block processed is used by wallet to know depth of transactions
     * without relying on Chain interface beyond asynchronous updates. For safety, we
     * initialize it to -1. Height is a pointer on node's tip and doesn't imply
     * that the wallet has scanned sequentially all blocks up to this one.
     */
    int m_last_block_processed_height GUARDED_BY(cs_wallet) = -1;

    void LoadKeyPool(int nIndex, const CKeyPool &keypool)
    {
        if (keypool.fInternal) {
            setInternalKeyPool.insert(nIndex);
        } else {
            setExternalKeyPool.insert(nIndex);
        }

        // If no metadata exists yet, create a default with the pool key's
        // creation time. Note that this may be overwritten by actually
        // stored metadata for that key later, which is fine.
        CKeyID keyid = keypool.vchPubKey.GetID();
        if (mapKeyMetadata.count(keyid) == 0)
            mapKeyMetadata[keyid] = CKeyMetadata(keypool.nTime);
    }

    std::set<int64_t> setInternalKeyPool;
    std::set<int64_t> setExternalKeyPool;
    std::set<int64_t> set_pre_split_keypool;
    std::map<CKeyID, CKeyMetadata> mapKeyMetadata;

    typedef std::map<unsigned int, CMasterKey> MasterKeyMap;
    MasterKeyMap mapMasterKeys;
    unsigned int nMasterKeyMaxID;

    // Stake split threshold
    CAmount nStakeSplitThreshold;
    // minimum value allowed for nStakeSplitThreshold (customizable with -minstakesplit flag)
    static CAmount minStakeSplitThreshold;
    // Staker status (last hashed block and time)
    CStakerStatus* pStakerStatus = nullptr;

    // User-defined transaction fee per kilobyte
    bool fUseCustomFee;
    CAmount nCustomFee;

    //MultiSend
    std::vector<std::pair<std::string, int> > vMultiSend;
    bool fMultiSendStake;
    bool fMultiSendMasternodeReward;
    bool fMultiSendNotify;
    std::string strMultiSendChangeAddress;
    int nLastMultiSendHeight;
    std::vector<std::string> vDisabledAddresses;

    //Auto Combine Inputs
    bool fCombineDust;
    CAmount nAutoCombineThreshold;

    WalletDatabase& GetDatabase() const
    {
        assert(static_cast<bool>(m_database));
        return *m_database;
    }

    /** Get a name for this wallet for logging/debugging purposes.
     */
    const std::string& GetName() const { return m_name; }

    /** Construct wallet with specified name and database implementation. */
    CWallet(interfaces::Chain* chain, const std::string& name, std::unique_ptr<WalletDatabase> database)
        : m_chain(chain),
          m_name(name),
          m_database(std::move(database))
    {
        SetNull();
        fFileBacked = true;
    }

    ~CWallet();

    /** Interface to assert chain access */
    bool HaveChain() const { return m_chain ? true : false; }

    interfaces::Chain& chain() const
    {
        assert(m_chain);
        return *m_chain;
    }

    /** Get last block processed height */
    int GetLastBlockHeight() const EXCLUSIVE_LOCKS_REQUIRED(cs_wallet)
    {
        AssertLockHeld(cs_wallet);
        assert(m_last_block_processed_height >= 0);
        return m_last_block_processed_height;
    }

    uint256 GetLastBlockHash() const EXCLUSIVE_LOCKS_REQUIRED(cs_wallet)
    {
        AssertLockHeld(cs_wallet);
        assert(m_last_block_processed_height >= 0);
        return m_last_block_processed;
    }

    /** Set last block processed height */
    void SetLastBlockProcessed(int block_height, uint256 block_hash) EXCLUSIVE_LOCKS_REQUIRED(cs_wallet)
    {
        AssertLockHeld(cs_wallet);
        m_last_block_processed_height = block_height;
        m_last_block_processed = block_hash;
    }

    /**
     * Return transaction depth in the active chain:
     * <0  conflicts with a transaction this deep in the active chain
     *  0  unconfirmed or inactive
     * >=1 confirmed this many blocks deep
     */
    int GetTxDepthInMainChain(const CWalletTx& wtx) const EXCLUSIVE_LOCKS_REQUIRED(cs_wallet);

    bool IsTxInMainChain(const CWalletTx& wtx) const EXCLUSIVE_LOCKS_REQUIRED(cs_wallet)
    {
        AssertLockHeld(cs_wallet);
        return GetTxDepthInMainChain(wtx) > 0;
    }

    bool IsTxLockedByInstantSend(const CWalletTx& wtx) const EXCLUSIVE_LOCKS_REQUIRED(cs_wallet);
    bool IsTxChainLocked(const CWalletTx& wtx) const EXCLUSIVE_LOCKS_REQUIRED(cs_wallet);

    /**
     * Return the number of blocks remaining before a generated transaction
     * is mature. SCH applies the same historical maturity rule to coinbase
     * and coinstake transactions.
     */
    int GetTxBlocksToMaturity(const CWalletTx& wtx) const EXCLUSIVE_LOCKS_REQUIRED(cs_wallet);

    bool IsTxImmatureCoinBase(const CWalletTx& wtx) const EXCLUSIVE_LOCKS_REQUIRED(cs_wallet);

    bool IsTxImmature(const CWalletTx& wtx) const EXCLUSIVE_LOCKS_REQUIRED(cs_wallet)
    {
        AssertLockHeld(cs_wallet);
        return GetTxBlocksToMaturity(wtx) > 0;
    }

    void SetNull();
    bool isMultiSendEnabled();
    void setMultiSendDisabled();
    std::map<uint256, CWalletTx> mapWallet;
    std::list<CAccountingEntry> laccentries;
    typedef std::multimap<int64_t, CWalletTx*> TxItems;
    TxItems wtxOrdered;
    int64_t nOrderPosNext;
    std::map<uint256, int> mapRequestCount;
    std::map<CTxDestination, CAddressBookData> m_address_book;
    const CAddressBookData* FindAddressBookEntry(const CTxDestination&, bool allow_change = false) const EXCLUSIVE_LOCKS_REQUIRED(cs_wallet);
    std::set<COutPoint> setLockedCoins;
    int64_t nTimeFirstKey;
    std::map<CKeyID, CHDPubKey> mapHdPubKeys; //!< memory map of HD extended pubkeys
    const CWalletTx* GetWalletTx(const uint256& hash) const;
    std::vector<CWalletTx> getWalletTxs();
    std::string GetUniqueWalletBackupName() const;
    WalletDatabase* GetDBHandlePtr() const
    {
        return m_database.get();
    }
    WalletDatabase& GetDBHandle() const
    {
        return GetDatabase();
    }
    //! check whether we are allowed to upgrade (or already support) to the named feature
    bool CanSupportFeature(enum WalletFeature wf);

    bool AvailableCoins(std::vector<COutput>* pCoins, bool fOnlyConfirmed = true, const CCoinControl* coinControl = NULL, bool fIncludeZeroValue = false, AvailableCoinsType nCoinType = ALL_COINS, bool fUseIX = false, int nWatchonlyConfig = 1, bool fIncludeColdStaking=false, bool fIncludeDelegated=true) const;

    // Get available p2cs utxo
    void GetAvailableP2CSCoins(std::vector<COutput>& vCoins) const;

    std::map<CTxDestination, std::vector<COutput> > AvailableCoinsByAddress(bool fConfirmed = true, CAmount maxCoinValue = 0);
    bool SelectCoinsMinConf(const CAmount& nTargetValue, int nConfMine, int nConfTheirs, std::vector<COutput> vCoins, std::set<std::pair<const CWalletTx*, unsigned int> >& setCoinsRet, CAmount& nValueRet) const;

    /// Get 15000 SCH output and keys which can be used for the Masternode
    bool GetMasternodeVinAndKeys(CTxIn& txinRet, CPubKey& pubKeyRet, CKey& keyRet, std::string strTxHash = "", std::string strOutputIndex = "");
    /// Extract txin information and keys from output
    bool GetVinAndKeysFromOutput(COutput out, CTxIn& txinRet, CPubKey& pubKeyRet, CKey& keyRet, bool fColdStake = false);

    bool IsSpent(const COutPoint& outpoint) const;

    bool IsLockedCoin(const COutPoint& output) const EXCLUSIVE_LOCKS_REQUIRED(cs_wallet);
    bool LockCoin(const COutPoint& output, WalletBatch* batch = nullptr) EXCLUSIVE_LOCKS_REQUIRED(cs_wallet);
    bool UnlockCoin(const COutPoint& output, WalletBatch* batch = nullptr) EXCLUSIVE_LOCKS_REQUIRED(cs_wallet);
    bool UnlockAllCoins() EXCLUSIVE_LOCKS_REQUIRED(cs_wallet);
    void ListLockedCoins(std::vector<COutPoint>& vOutpts) const EXCLUSIVE_LOCKS_REQUIRED(cs_wallet);

    void AbortRescan()
    {
        fAbortRescan = true;
    }

    bool IsAbortingRescan() const
    {
        return fAbortRescan;
    }

    bool IsScanning() const
    {
        return fScanningWallet;
    }

    //  keystore implementation

    // Generate a new key
    CPubKey GenerateNewKey(uint32_t nAccountIndex, bool fInternal /*= false*/);
    //! HaveKey implementation that also checks the mapHdPubKeys
    bool HaveKey(const CKeyID& address) const;
    //! GetPubKey implementation that also checks the mapHdPubKeys
    bool GetPubKey(const CKeyID& address, CPubKey& vchPubKeyOut) const;
    //! GetKey implementation that can derive a HD private key on the fly
    bool GetKey(const CKeyID& address, CKey& keyOut) const;
    //! Sign a message using the private key belonging to the supplied public-key hash.
    SigningResult SignMessage(const std::string& message, const PKHash& pkhash, std::string& signature) const;
    //! Returns BIP32 key origin metadata if available
    bool GetKeyOrigin(const CKeyID& keyID, KeyOriginInfo& info) const;
    //! Adds a HDPubKey into the wallet(database)
    bool AddHDPubKey(const CExtPubKey &extPubKey, bool fInternal);
    //! loads a HDPubKey into the wallets memory
    bool LoadHDPubKey(const CHDPubKey &hdPubKey);
    CallResult<CTxDestination> getNewAddress(const std::string& addressLabel, const std::string purpose, const CChainParams::Base58Type addrType = CChainParams::PUBKEY_ADDRESS);
    CallResult<CTxDestination> getNewAddress(const std::string& label);
    CallResult<CTxDestination> getNewStakingAddress(const std::string& label);
    int64_t GetKeyCreationTime(CPubKey pubkey);
    int64_t GetKeyCreationTime(const CTxDestination& address);

    //! Adds a key to the store, and saves it to disk.
    bool AddKeyPubKey(const CKey& key, const CPubKey& pubkey);
    //! Adds a key to the store, without saving it to disk (used by LoadWallet)
    bool LoadKey(const CKey& key, const CPubKey& pubkey) { return CCryptoKeyStore::AddKeyPubKey(key, pubkey); }
    //! Load metadata (used by LoadWallet)
    bool LoadKeyMetadata(const CPubKey& pubkey, const CKeyMetadata& metadata);

    bool LoadMinVersion(int nVersion);

    //! Adds an encrypted key to the store, and saves it to disk.
    bool AddCryptedKey(const CPubKey& vchPubKey, const std::vector<unsigned char>& vchCryptedSecret);
    //! Adds an encrypted key to the store, without saving it to disk (used by LoadWallet)
    bool LoadCryptedKey(const CPubKey& vchPubKey, const std::vector<unsigned char>& vchCryptedSecret);
    bool AddCScript(const CScript& redeemScript);
    bool LoadCScript(const CScript& redeemScript);

    //! Adds a destination data tuple to the store, and saves it to disk
    bool AddDestData(const CTxDestination& dest, const std::string& key, const std::string& value);
    //! Erases a destination data tuple in the store and on disk
    bool EraseDestData(const CTxDestination& dest, const std::string& key);
    //! Adds a destination data tuple to the store, without saving it to disk
    bool LoadDestData(const CTxDestination& dest, const std::string& key, const std::string& value);

    //! Adds a watch-only address to the store, and saves it to disk.
    bool AddWatchOnly(const CScript& dest);
    bool RemoveWatchOnly(const CScript& dest);
    //! Adds a watch-only address to the store, without saving it to disk (used by LoadWallet)
    bool LoadWatchOnly(const CScript& dest);

    //! Adds a MultiSig address to the store, and saves it to disk.
    bool AddMultiSig(const CScript& dest);
    bool RemoveMultiSig(const CScript& dest);
    //! Adds a MultiSig address to the store, without saving it to disk (used by LoadWallet)
    bool LoadMultiSig(const CScript& dest);

    //! Lock Wallet
    bool Lock();
    bool Unlock(const SecureString& strWalletPassphrase, bool anonimizeOnly = false);
    bool Unlock(const CKeyingMaterial& vMasterKeyIn);
    bool ChangeWalletPassphrase(const SecureString& strOldWalletPassphrase, const SecureString& strNewWalletPassphrase);
    bool EncryptWallet(const SecureString& strWalletPassphrase);

    std::vector<CKeyID> GetAffectedKeys(const CScript& spk);
    void GetKeyBirthTimes(std::map<CKeyID, int64_t>& mapKeyBirth) const;

    /**
     * Increment the next transaction order id
     * @return next transaction order id
     */
    int64_t IncOrderPosNext(WalletBatch* batch = nullptr);

    void MarkDirty();

    bool AddToWallet(const CWalletTx& wtxIn,
    bool fFromLoadWallet, WalletBatch* batch);

    void SyncTransaction(const CTransactionRef& tx, const SyncTxState& state, bool update_tx = true, bool rescanning_old_block = false) EXCLUSIVE_LOCKS_REQUIRED(cs_wallet);
    virtual bool AddToWalletIfInvolvingMe(const CTransactionRef& tx, const SyncTxState& state, bool fUpdate, bool rescanning_old_block) EXCLUSIVE_LOCKS_REQUIRED(cs_wallet);
    void EraseFromWallet(const uint256& hash);

    /**
     * Scan the blockchain for wallet transactions.
     * Returns nullptr on successful completion, otherwise the
     * block where scanning stopped or failed.
     */
    CBlockIndex* ScanForWalletTransactions(
        CBlockIndex* pindexStart,
        CBlockIndex* pindexStop,
        const WalletRescanReserver& reserver,
        bool fUpdate = false,
        bool fromStartup = false);

    void ReacceptWalletTransactions(bool fFirstLoad = false);
    void ResendWalletTransactions();

    CAmount loopTxsBalance(std::function<void(const uint256&, const CWalletTx&, CAmount&)>method) const;
    CAmount GetBalance() const;
    CAmount GetColdStakingBalance() const;  // delegated coins for which we have the staking key
    CAmount GetImmatureColdStakingBalance() const;
    CAmount GetStakingBalance(const bool fIncludeColdStaking = true) const;
    CAmount GetDelegatedBalance() const;    // delegated coins for which we have the spending key
    CAmount GetImmatureDelegatedBalance() const;
    CAmount GetLockedCoins() const;
    CAmount GetUnlockedCoins() const;
    CAmount GetUnconfirmedBalance() const;
    CAmount GetImmatureBalance() const;
    CAmount GetWatchOnlyBalance() const;
    CAmount GetUnconfirmedWatchOnlyBalance() const;
    CAmount GetImmatureWatchOnlyBalance() const;
    CAmount GetLockedWatchOnlyBalance() const;
    bool CreateTransaction(const std::vector<std::pair<CScript, CAmount> >& vecSend, CWalletTx& wtxNew, CReserveKey& reservekey, CAmount& nFeeRet, std::string& strFailReason, const CCoinControl* coinControl = NULL, AvailableCoinsType coin_type = ALL_COINS, bool useIX = false, CAmount nFeePay = 0, bool fIncludeDelegated = false);
    bool CreateTransaction(CScript scriptPubKey, const CAmount& nValue, CWalletTx& wtxNew, CReserveKey& reservekey, CAmount& nFeeRet, std::string& strFailReason, const CCoinControl* coinControl = NULL, AvailableCoinsType coin_type = ALL_COINS, bool useIX = false, CAmount nFeePay = 0, bool fIncludeDelegated = false);
    bool CommitTransaction(CWalletTx& wtxNew, CReserveKey& reservekey, std::string strCommand = "tx");
    bool AddAccountingEntry(const CAccountingEntry&, WalletBatch& batch);
    bool CreateCoinStake(Chainstate& chainstate, const CBlockIndex* pindexPrev, unsigned int nBits, CMutableTransaction& txNew, int64_t& nTxNewTime, std::vector<CStakeableOutput>* availableCoins, bool stopOnNewBlock);
    bool SignCoinStake(CMutableTransaction& txNew) const;
    bool MultiSend();
    void AutoCombineDust();

    static CFeeRate minTxFee;

    size_t KeypoolCountExternalKeys();
    size_t KeypoolCountInternalKeys();
    bool TopUpKeyPool(unsigned int kpSize = 0);
    void ReserveKeyFromKeyPool(int64_t& nIndex, CKeyPool& keypool, bool fInternal);
    void KeepKey(int64_t nIndex);
    void ReturnKey(int64_t nIndex, bool fInternal);
    bool GetKeyFromPool(CPubKey &key, bool fInternal /*= false*/);
    int64_t GetOldestKeyPoolTime();
    void GetAllReserveKeys(std::set<CKeyID>& setAddress) const;

    std::set<std::set<CTxDestination> > GetAddressGroupings();
    std::map<CTxDestination, CAmount> GetAddressBalances();

    std::set<CTxDestination> GetAccountAddresses(std::string strAccount) const;

    bool IsUsed(const CTxDestination address) const;

    isminetype IsMine(const CTxIn& txin) const;
    CAmount GetDebit(const CTxIn& txin, const isminefilter& filter) const;
    isminetype IsMine(const CTxOut& txout) const;
    CAmount GetCredit(const CTxOut& txout, const isminefilter& filter) const;
    bool IsChange(const CTxOut& txout) const;
    CAmount GetChange(const CTxOut& txout) const;
    bool IsMine(const CTransaction& tx) const;
    /** should probably be renamed to IsRelevantToMe */
    bool IsFromMe(const CTransaction& tx) const;
    CAmount GetDebit(const CTransaction& tx, const isminefilter& filter) const;
    CAmount GetCredit(const CTransaction& tx, const isminefilter& filter, const bool fUnspent = false) const;
    CAmount GetChange(const CTransaction& tx) const;
    void SetBestChain(const CBlockLocator& loc);

    DBErrors LoadWallet(bool& fFirstRunRet);
    DBErrors ZapWalletTx(std::vector<CWalletTx>& vWtx);

    static std::string ParseIntoAddress(const CTxDestination& dest, const std::string& purpose);

    bool SetAddressBook(const CTxDestination& address, const std::string& strName, const std::string& purpose);
    bool DelAddressBook(const CTxDestination& address, const CChainParams::Base58Type addrType = CChainParams::PUBKEY_ADDRESS);
    bool HasAddressBook(const CTxDestination& address) const;
    bool HasDelegator(const CTxOut& out) const;

    std::string purposeForAddress(const CTxDestination& address) const;

    bool NewKeyPool();
    bool UpdatedTransaction(const uint256& hashTx);

    void Inventory(const uint256& hash);

    unsigned int GetKeyPoolSize();

    //! signify that a particular wallet feature is now used. this may change nWalletVersion and nWalletMaxVersion if those are lower
    bool SetMinVersion(enum WalletFeature, WalletBatch* batchIn = nullptr, bool fExplicit = false);

    //! change which version we're allowed to upgrade to (note that this does not immediately imply upgrading to that format)
    bool SetMaxVersion(int nVersion);

    //! get the current wallet format (the oldest client version guaranteed to understand this wallet)
    int GetVersion();

    /**
     * HD Wallet Functions
     */

    /* Returns true if HD is enabled */
    bool IsHDEnabled();
    /* Generates a new HD chain */
    void GenerateNewHDChain(const std::string& words, const SecureString& strWalletPassphrase = std::string().c_str());
    void GenerateNewHDChain(const std::vector<std::string>& words, const SecureString& strWalletPassphrase = std::string().c_str());
    /* Set the HD chain model (chain child index counters) */
    bool SetHDChain(const CHDChain& chain, bool memonly);
    bool UpgradeHdChainEncrypted(const SecureString& strWalletPassphrase, const CHDChain& chain);
    bool SetCryptedHDChain(const CHDChain& chain, bool memonly);
    bool GetDecryptedHDChain(CHDChain& hdChainRet);

    //! Get wallet transactions that conflict with given transaction (spend same outputs)
    std::set<uint256> GetConflicts(const uint256& txid) const EXCLUSIVE_LOCKS_REQUIRED(cs_wallet);

    //! Get wallet transactions that conflict with the given wallet transaction.
    std::set<uint256> GetTxConflicts(const CWalletTx& wtx) const EXCLUSIVE_LOCKS_REQUIRED(cs_wallet);

    //! Flush the wallet database.
    void Flush(bool shutdown = false);

    /* Mark a transaction (and it in-wallet descendants) as abandoned so its inputs may be respent. */
    bool AbandonTransaction(const uint256& hashTx);

    /* Initializes the wallet, returns a new CWallet instance or a null pointer in case of an error */
    static CWallet* CreateWalletFromFile(const std::string& walletFile, const fs::path& walletPath);

    /* Restores a new wallet from a validated recovery phrase. */
    static CWallet* RestoreWalletFromMnemonic(const std::string& walletFile, const fs::path& walletPath, const std::vector<std::string>& words);

    /**
     * Creates a wallet backup in strDest path.
     */
    bool BackupWallet(const std::string& strDest);

    /**
     * Address book entry changed.
     * @note called with lock cs_wallet held.
     */
    boost::signals2::signal<void(CWallet* wallet, const CTxDestination& address, const std::string& label, bool isMine, const std::string& purpose, ChangeType status)> NotifyAddressBookChanged;

    /**
     * Wallet transaction added, removed or updated.
     * @note called with lock cs_wallet held.
     */
    boost::signals2::signal<void(CWallet* wallet, const uint256& hashTx, ChangeType status)> NotifyTransactionChanged;

    /** Show progress e.g. for rescan */
    boost::signals2::signal<void(const std::string& title, int nProgress)> ShowProgress;

    /** Watch-only address added */
    boost::signals2::signal<void(bool fHaveWatchOnly)> NotifyWatchonlyChanged;

    /** Wallet lock/encryption status changed */
    boost::signals2::signal<void(CWallet* wallet)> NotifyStatusChanged;

    /** MultiSig state changed */
    boost::signals2::signal<void(bool fHaveMultiSig)> NotifyMultiSigChanged;

    /** Receive address changed */
    boost::signals2::signal<void()> NotifyReceiveAddressChanged;
};

/** A key allocated from the key pool. */
class CReserveKey
{
protected:
    CWallet* pwallet;
    int64_t nIndex;
    bool internal{false};
    CPubKey vchPubKey;
    bool fInternal;

public:
    CReserveKey(CWallet* pwalletIn)
    {
        nIndex = -1;
        pwallet = pwalletIn;
        fInternal = false;
    }

    ~CReserveKey()
    {
        ReturnKey();
    }

    void ReturnKey();
    bool GetReservedKey(CPubKey &pubkey, bool fInternalIn = false);
    void KeepKey();
};

typedef std::map<std::string, std::string> mapValue_t;

static void ReadOrderPos(int64_t& nOrderPos, mapValue_t& mapValue)
{
    if (!mapValue.count("n")) {
        nOrderPos = -1; // TODO: calculate elsewhere
        return;
    }
    nOrderPos = LocaleIndependentAtoi<int64_t>(mapValue["n"]);
}

static void WriteOrderPos(const int64_t& nOrderPos, mapValue_t& mapValue)
{
    if (nOrderPos == -1)
        return;
    mapValue["n"] = util::ToString(nOrderPos);
}

/**
 * A transaction with a bunch of additional info that only the owner cares about.
 * It includes any unrecorded transactions needed to link it back to the block chain.
 */
class CWalletTx : public CMerkleTx
{
private:
    const CWallet* pwallet;

public:
    mapValue_t mapValue;
    std::vector<std::pair<std::string, std::string> > vOrderForm;
    unsigned int fTimeReceivedIsTxTime;
    unsigned int nTimeReceived; //! time received by this node
    /**
     * Stable timestamp representing the block time, for a transaction included in a block,
     * or else the time when the transaction was received if it isn't yet part of a block.
     */
    unsigned int nTimeSmart;
    char fFromMe;
    std::string strFromAccount;
    int64_t nOrderPos; //! position in ordered transaction list

    // memory only
    mutable bool fDebitCached;
    mutable bool fCreditCached;
    mutable bool fImmatureCreditCached;
    mutable bool fAvailableCreditCached;
    mutable bool fWatchDebitCached;
    mutable bool fWatchCreditCached;
    mutable bool fImmatureWatchCreditCached;
    mutable bool fAvailableWatchCreditCached;
    mutable bool fChangeCached;
    mutable bool fColdDebitCached;
    mutable bool fColdCreditCached;
    mutable bool fDelegatedDebitCached;
    mutable bool fDelegatedCreditCached;
    mutable bool fStakeDelegationVoided;
    mutable CAmount nDebitCached;
    mutable CAmount nCreditCached;
    mutable CAmount nImmatureCreditCached;
    mutable CAmount nAvailableCreditCached;
    mutable CAmount nWatchDebitCached;
    mutable CAmount nWatchCreditCached;
    mutable CAmount nImmatureWatchCreditCached;
    mutable CAmount nAvailableWatchCreditCached;
    mutable CAmount nChangeCached;
    mutable CAmount nColdDebitCached;
    mutable CAmount nColdCreditCached;
    mutable CAmount nDelegatedDebitCached;
    mutable CAmount nDelegatedCreditCached;

    CWalletTx();
    CWalletTx(const CWallet* pwalletIn);
    CWalletTx(const CWallet* pwalletIn, const CMerkleTx& txIn);
    CWalletTx(const CWallet* pwalletIn, const CTransaction& txIn);
    void Init(const CWallet* pwalletIn);

    SERIALIZE_METHODS(CWalletTx, obj)
    {
        SER_READ(obj,
            obj.Init(NULL);
        );

        char fSpent = false;
        mapValue_t mapValue = obj.mapValue;

        SER_WRITE(obj,
            mapValue["fromaccount"] = obj.strFromAccount;

            WriteOrderPos(obj.nOrderPos, mapValue);

            if (obj.nTimeSmart) {
                mapValue["timesmart"] = strprintf("%u", obj.nTimeSmart);
            }
        );

        READWRITE(AsBase<CMerkleTx>(obj));

        std::vector<CMerkleTx> vUnused; //! Used to be vtxPrev

        READWRITE(
            vUnused,
            mapValue,
            obj.vOrderForm,
            obj.fTimeReceivedIsTxTime,
            obj.nTimeReceived,
            obj.fFromMe,
            fSpent);

        SER_READ(obj,
            obj.strFromAccount = mapValue["fromaccount"];

            ReadOrderPos(obj.nOrderPos, mapValue);

            obj.nTimeSmart =
                mapValue.count("timesmart")
                    ? static_cast<unsigned int>(LocaleIndependentAtoi<int64_t>(mapValue["timesmart"]))
                    : 0;
        );

        mapValue.erase("fromaccount");
        mapValue.erase("version");
        mapValue.erase("spent");
        mapValue.erase("n");
        mapValue.erase("timesmart");

        SER_READ(obj,
            obj.mapValue = std::move(mapValue);
        );
    }

    //! make sure balances are recalculated
    void MarkDirty();

    void BindWallet(CWallet* pwalletIn);
    //! checks whether a tx has P2CS inputs or not
    bool HasP2CSInputs() const;

    int GetDepthAndMempool(bool& fConflicted) const;

    //! filter decides which addresses will count towards the debit
    CAmount GetDebit(const isminefilter& filter) const;
    CAmount GetCredit(const isminefilter& filter) const;
    CAmount GetUnspentCredit(const isminefilter& filter) const;
    CAmount GetImmatureCredit(bool fUseCache = true, const isminefilter& filter = ISMINE_SPENDABLE_ALL) const;
    CAmount GetAvailableCredit(bool fUseCache = true) const;
    // Return sum of unlocked coins
    CAmount GetUnlockedCredit() const;
    // Return sum of unlocked coins
    CAmount GetLockedCredit() const;
    CAmount GetImmatureWatchOnlyCredit(const bool& fUseCache = true) const;
    CAmount GetAvailableWatchOnlyCredit(const bool& fUseCache = true) const;
    CAmount GetLockedWatchOnlyCredit() const;
    CAmount GetChange() const;

    // Cold staking contracts credit/debit
    CAmount GetColdStakingCredit(bool fUseCache = true) const;
    CAmount GetColdStakingDebit(bool fUseCache = true) const;
    CAmount GetStakeDelegationCredit(bool fUseCache = true) const;
    CAmount GetStakeDelegationDebit(bool fUseCache = true) const;

    // Helper method to update the amount and cacheFlag.
    CAmount UpdateAmount(CAmount& amountToUpdate, bool& cacheFlagToUpdate, bool fUseCache, isminetype mimeType, bool fCredit = true) const;

    void GetAmounts(std::list<COutputEntry>& listReceived,
        std::list<COutputEntry>& listSent,
        CAmount& nFee,
        std::string& strSentAccount,
        const isminefilter& filter) const;

    void GetAccountAmounts(const std::string& strAccount, CAmount& nReceived, CAmount& nSent, CAmount& nFee, const isminefilter& filter) const;

    bool IsFromMe(const isminefilter& filter) const;

    bool InMempool() const;

    // True if only scriptSigs are different
    bool IsEquivalentTo(const CWalletTx& tx) const;

    bool IsTrusted() const;
    bool IsTrusted(int& nDepth, bool& fConflicted) const;

    bool WriteToDisk(WalletBatch* batch);

    int64_t GetTxTime() const;
    void UpdateTimeSmart();
    int GetRequestCount() const;
    void RelayWalletTransaction(std::string strCommand = "tx");
    std::set<uint256> GetConflicts() const;
};

class CStakeableOutput
{
public:
    const CWalletTx* tx;
    int i;
    const CBlockIndex* pindex;

    CStakeableOutput(
        const CWalletTx* txIn,
        int iIn,
        const CBlockIndex* pindexIn)
        : tx(txIn),
          i(iIn),
          pindex(pindexIn)
    {
    }
};

/** Private key that includes an expiration date in case it never gets used. */
class CWalletKey
{
public:
    CPrivKey vchPrivKey;
    int64_t nTimeCreated;
    int64_t nTimeExpires;
    std::string strComment;
    //! todo: add something to note what created it (user, getnewaddress, change)
    //!   maybe should have a map<string, string> property map

    CWalletKey(int64_t nExpires = 0);

    SERIALIZE_METHODS(CWalletKey, obj)
    {
        int nVersion = s.GetVersion();

        if (!(s.GetType() & SER_GETHASH))
            READWRITE(nVersion);

        READWRITE(
            obj.vchPrivKey,
            obj.nTimeCreated,
            obj.nTimeExpires,
            LIMITED_STRING(obj.strComment, 65536));
    }
};

/**
 * Account information.
 * Stored in wallet with key "acc"+string account name.
 */
class CAccount
{
public:
    CPubKey vchPubKey;

    CAccount()
    {
        SetNull();
    }

    void SetNull()
    {
        vchPubKey = CPubKey();
    }

    SERIALIZE_METHODS(CAccount, obj)
    {
        int nVersion = s.GetVersion();

        if (!(s.GetType() & SER_GETHASH))
            READWRITE(nVersion);

        READWRITE(obj.vchPubKey);
    }
};

/**
 * Internal transfers.
 * Database key is acentry<account><counter>.
 */
class CAccountingEntry
{
public:
    std::string strAccount;
    CAmount nCreditDebit;
    int64_t nTime;
    std::string strOtherAccount;
    std::string strComment;
    mapValue_t mapValue;
    int64_t nOrderPos; //! position in ordered transaction list
    uint64_t nEntryNo;

    CAccountingEntry()
    {
        SetNull();
    }

    void SetNull()
    {
        nCreditDebit = 0;
        nTime = 0;
        strAccount.clear();
        strOtherAccount.clear();
        strComment.clear();
        nOrderPos = -1;
        nEntryNo = 0;
    }

    SERIALIZE_METHODS(CAccountingEntry, obj)
    {
        int nVersion = s.GetVersion();

        if (!(s.GetType() & SER_GETHASH)) {
            READWRITE(nVersion);
        }

        READWRITE(
            obj.nCreditDebit,
            obj.nTime,
            LIMITED_STRING(obj.strOtherAccount, 65536));

        mapValue_t mapValue = obj.mapValue;
        std::string strComment = obj.strComment;

        SER_WRITE(obj,
            WriteOrderPos(obj.nOrderPos, mapValue);

            if (!(mapValue.empty() && obj._ssExtra.empty())) {
                CDataStream ss(s.GetType(), s.GetVersion());
                const std::byte separator{0};
                ss.write(Span{&separator, 1});
                ss << mapValue;
                if (!obj._ssExtra.empty()) {
                    ss.write(MakeByteSpan(obj._ssExtra));
                }
                strComment.append(ss.str());
            }
        );

        READWRITE(LIMITED_STRING(strComment, 65536));

        const size_t nSepPos = strComment.find("\0", 0, 1);

        SER_READ(obj,
            mapValue.clear();

            if (std::string::npos != nSepPos) {
                const Span<const uint8_t> metadata(
                    reinterpret_cast<const uint8_t*>(strComment.data() + nSepPos + 1),
                    strComment.size() - nSepPos - 1);

                CDataStream ss(metadata, s.GetType(), s.GetVersion());

                ss >> mapValue;
                obj._ssExtra.assign(
                    reinterpret_cast<const char*>(ss.data()),
                    reinterpret_cast<const char*>(ss.data() + ss.size()));
            }

            ReadOrderPos(obj.nOrderPos, mapValue);
        );

        if (std::string::npos != nSepPos) {
            strComment.erase(nSepPos);
        }

        mapValue.erase("n");

        SER_READ(obj,
            obj.strComment = std::move(strComment);
            obj.mapValue = std::move(mapValue);
        );
    }

private:
    std::vector<char> _ssExtra;
};

/** RAII object to check and reserve a wallet rescan */
class WalletRescanReserver
{
private:
    CWallet* m_wallet;
    bool m_could_reserve;

public:
    explicit WalletRescanReserver(CWallet* wallet)
        : m_wallet(wallet), m_could_reserve(false)
    {
        assert(m_wallet);
    }

    WalletRescanReserver(const WalletRescanReserver&) = delete;
    WalletRescanReserver& operator=(const WalletRescanReserver&) = delete;

    WalletRescanReserver(WalletRescanReserver&& other) noexcept
        : m_wallet(other.m_wallet),
          m_could_reserve(other.m_could_reserve)
    {
        other.m_wallet = nullptr;
        other.m_could_reserve = false;
    }

    WalletRescanReserver& operator=(WalletRescanReserver&&) = delete;

    bool reserve()
    {
        assert(m_wallet);
        assert(!m_could_reserve);

        std::lock_guard<std::mutex> lock(m_wallet->mutexScanning);

        if (m_wallet->fScanningWallet) {
            return false;
        }

        m_wallet->fAbortRescan = false;
        m_wallet->fScanningWallet = true;
        m_could_reserve = true;
        return true;
    }

    bool isReserved() const
    {
        return m_wallet &&
               m_could_reserve &&
               m_wallet->fScanningWallet;
    }

    ~WalletRescanReserver()
    {
        if (!m_wallet || !m_could_reserve) {
            return;
        }

        std::lock_guard<std::mutex> lock(m_wallet->mutexScanning);
        m_wallet->fScanningWallet = false;
    }
};

//! Explicitly delete the wallet.
//! Blocks the current thread until the wallet is destructed.
void WaitForDeleteWallet(std::shared_ptr<CWallet>&& wallet);

bool AddWallet(WalletContext& context, const std::shared_ptr<CWallet>& wallet);
bool RemoveWallet(WalletContext& context, const std::shared_ptr<CWallet>& wallet, std::optional<bool> load_on_start, std::vector<bilingual_str>& warnings);
bool RemoveWallet(WalletContext& context, const std::shared_ptr<CWallet>& wallet, std::optional<bool> load_on_start);
std::vector<std::shared_ptr<CWallet>> GetWallets(WalletContext& context);
std::shared_ptr<CWallet> GetDefaultWallet(WalletContext& context, size_t& count);
std::shared_ptr<CWallet> GetWallet(WalletContext& context, const std::string& name);
std::shared_ptr<CWallet> LoadWallet(WalletContext& context, const std::string& name, std::optional<bool> load_on_start, const DatabaseOptions& options, DatabaseStatus& status, bilingual_str& error, std::vector<bilingual_str>& warnings);
std::shared_ptr<CWallet> CreateWallet(WalletContext& context, const std::string& name, std::optional<bool> load_on_start, DatabaseOptions& options, DatabaseStatus& status, bilingual_str& error, std::vector<bilingual_str>& warnings);
std::shared_ptr<CWallet> RestoreWallet(WalletContext& context, const fs::path& backup_file, const std::string& wallet_name, std::optional<bool> load_on_start, DatabaseStatus& status, bilingual_str& error, std::vector<bilingual_str>& warnings, bool load_after_restore = true, bool allow_unnamed = false);
std::unique_ptr<interfaces::Handler> HandleLoadWallet(WalletContext& context, LoadWalletFn load_wallet);
void NotifyWalletLoaded(WalletContext& context, const std::shared_ptr<CWallet>& wallet);
std::unique_ptr<WalletDatabase> MakeWalletDatabase(const std::string& name, const DatabaseOptions& options, DatabaseStatus& status, bilingual_str& error);

} // namespace wallet

#endif // SCHILLINGCOIN_WALLET_H