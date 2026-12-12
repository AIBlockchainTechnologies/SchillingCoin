# Copyright (c) 2013-2016 The Bitcoin Core developers
# Copyright (c) 2026 The SchillingCoin developers
# Distributed under the MIT software license, see the accompanying
# file COPYING or http://www.opensource.org/licenses/mit-license.php.

DIST_SUBDIRS = secp256k1 univalue

AM_LDFLAGS = $(PTHREAD_CFLAGS) $(LIBTOOL_LDFLAGS) $(HARDENED_LDFLAGS) $(GPROF_LDFLAGS) $(SANITIZER_LDFLAGS)

# Add the Qt compatibility flag here
AM_CXXFLAGS = $(DEBUG_CXXFLAGS) $(HARDENED_CXXFLAGS) $(WARN_CXXFLAGS) $(NOWARN_CXXFLAGS) \
  $(ERROR_CXXFLAGS) $(GPROF_CXXFLAGS) $(SANITIZER_CXXFLAGS) -Wno-deprecated-copy

AM_CPPFLAGS = $(DEBUG_CPPFLAGS) $(HARDENED_CPPFLAGS)
AM_LIBTOOLFLAGS = --preserve-dup-deps
EXTRA_LIBRARIES =

SCHILLINGCOIN_CONFIG_INCLUDES = -I$(builddir)/config
SCHILLINGCOIN_INCLUDES = -I$(builddir) -I$(builddir)/obj $(BDB_CPPFLAGS) $(BOOST_CPPFLAGS) \
  $(LEVELDB_CPPFLAGS) $(CRYPTO_CFLAGS) $(SSL_CFLAGS)

SCHILLINGCOIN_INCLUDES += -I$(srcdir)/secp256k1/include
SCHILLINGCOIN_INCLUDES += $(UNIVALUE_CFLAGS)
SCHILLINGCOIN_INCLUDES += -isystem$(srcdir)/dashbls/include -isystem$(srcdir)/dashbls/depends/relic/include -isystem$(srcdir)/dashbls/depends/minialloc/include
SCHILLINGCOIN_INCLUDES += -isystem$(srcdir)/immer

lib_LTLIBRARIES =
noinst_LTLIBRARIES =

LIBSCHILLINGCOIN_NODE = libschillingcoin_node.a
LIBSCHILLINGCOIN_COMMON = libschillingcoin_common.a
LIBSCHILLINGCOIN_CONSENSUS = libschillingcoin_consensus.a
LIBSCHILLINGCOIN_CLI = libschillingcoin_cli.a
LIBSCHILLINGCOIN_UTIL = libschillingcoin_util.a
LIBSCHILLINGCOIN_CRYPTO_BASE = crypto/libschillingcoin_crypto_base.la
LIBSCHILLINGCOIN_CRYPTO_SPH = crypto/libschillingcoin_crypto_sph.la
LIBSCHILLINGCOIN_BIGNUM = libbignum.a
LIBSCHILLINGCOINQT = qt/libbitcoinqt.a
LIBDASHBLS = dashbls/libdashbls.la
LIBSECP256K1 = secp256k1/libsecp256k1.la

LIBSCHILLINGCOIN_CRYPTO = $(LIBSCHILLINGCOIN_CRYPTO_BASE) $(LIBSCHILLINGCOIN_CRYPTO_SPH)

if ENABLE_SSE41
LIBSCHILLINGCOIN_CRYPTO_SSE41 = crypto/libschillingcoin_crypto_sse41.la
LIBSCHILLINGCOIN_CRYPTO += $(LIBSCHILLINGCOIN_CRYPTO_SSE41)
endif
if ENABLE_AVX2
LIBSCHILLINGCOIN_CRYPTO_AVX2 = crypto/libschillingcoin_crypto_avx2.la
LIBSCHILLINGCOIN_CRYPTO += $(LIBSCHILLINGCOIN_CRYPTO_AVX2)
endif
if ENABLE_X86_SHANI
LIBSCHILLINGCOIN_CRYPTO_X86_SHANI = crypto/libschillingcoin_crypto_x86_shani.la
LIBSCHILLINGCOIN_CRYPTO += $(LIBSCHILLINGCOIN_CRYPTO_X86_SHANI)
endif
if ENABLE_ARM_SHANI
LIBSCHILLINGCOIN_CRYPTO_ARM_SHANI = crypto/libschillingcoin_crypto_arm_shani.la
LIBSCHILLINGCOIN_CRYPTO += $(LIBSCHILLINGCOIN_CRYPTO_ARM_SHANI)
endif

noinst_LTLIBRARIES += $(LIBSCHILLINGCOIN_CRYPTO)

if ENABLE_ZMQ
LIBSCHILLINGCOIN_ZMQ = libschillingcoin_zmq.a
endif
if BUILD_SCHILLINGCOIN_LIBS
LIBSCHILLINGCOINCONSENSUS = libschillingcoinconsensus.la
endif
if ENABLE_WALLET
LIBSCHILLINGCOIN_WALLET = libschillingcoin_wallet.a
endif
if ENABLE_USBDEVICE
LIBSCHILLINGCOIN_USBDEVICE = libschillingcoin_usbdevice.a
endif

$(LIBDASHBLS):
	$(AM_V_at)$(MAKE) $(AM_MAKEFLAGS) -C $(@D)
$(LIBSECP256K1): $(wildcard secp256k1/src/*.h) $(wildcard secp256k1/src/*.c) $(wildcard secp256k1/include/*)
	$(AM_V_at)$(MAKE) $(AM_MAKEFLAGS) -C $(@D) $(@F)

# Make is not made aware of per-object dependencies to avoid limiting building parallelization
# But to build the less dependent modules first, we manually select their order here:
EXTRA_LIBRARIES += \
  $(LIBSCHILLINGCOIN_UTIL) \
  $(LIBSCHILLINGCOIN_COMMON) \
  $(LIBSCHILLINGCOIN_CONSENSUS) \
  $(LIBSCHILLINGCOIN_BIGNUM) \
  $(LIBSCHILLINGCOIN_NODE) \
  $(LIBSCHILLINGCOIN_CLI) \
  $(LIBSCHILLINGCOIN_WALLET) \
  $(LIBSCHILLINGCOIN_USBDEVICE) \
  $(LIBSCHILLINGCOIN_ZMQ)

lib_LTLIBRARIES += $(LIBSCHILLINGCOINCONSENSUS)
bin_PROGRAMS =
noinst_PROGRAMS =
TESTS =
BENCHMARKS =

if BUILD_SCHILLINGCOIND
  bin_PROGRAMS += schillingcoind
endif

if BUILD_SCHILLINGCOIN_UTILS
  bin_PROGRAMS += schillingcoin-cli schillingcoin-tx
endif

.PHONY: FORCE check-symbols check-security
# schillingcoin core #
SCHILLINGCOIN_CORE_H = \
  addressbook.h \
  addrdb.h \
  addrman.h \
  allocators.h \
  arith_uint256.h \
  attributes.h \
  base58.h \
  bech32.h \
  blob_uint256.h \
  bip324.h \
  bloom.h \
  blocksignature.h \
  chain.h \
  chainparams.h \
  chainparamsbase.h \
  cachemap.h \
  cachemultimap.h \
  chainparamsseeds.h \
  checkqueue.h \
  clientversion.h \
  cluster_linearize.h \
  coins.h \
  common/args.h \
  common/bloom.h \
  common/messages.h \
  common/run_command.h \
  common/settings.h \
  common/system.h \
  common/types.h \
  compat.h \
  compat/byteswap.h \
  compat/compat.h \
  compat/cpuid.h \
  compat/endian.h \
  compat/sanity.h \
  compressor.h \
  consensus/amount.h \
  consensus/consensus.h \
  consensus/merkle.h \
  consensus/params.h \
  consensus/tx_check.h \
  consensus/tx_verify.h \
  consensus/validation.h \
  context.h \
  core_io.h \
  core_memusage.h \
  cuckoocache.h \
  crypter.h \
  dbwrapper.h \
  deploymentinfo.h \
  deploymentstatus.h \
  evo/specialtx.h \
  external_signer.h \
  hash.h \
  httprpc.h \
  httpserver.h \
  i2p.h \
  index/addressindex.h \
  index/addressindex_types.h \
  index/addressindex_util.h \
  index/base.h \
  index/blockfilterindex.h \
  index/coinstatsindex.h \
  index/disktxpos.h \
  index/spentindex.h \
  index/spentindex_types.h \
  index/timestampindex.h \
  index/timestampindex_types.h \
  index/txindex.h \
  indirectmap.h \
  init.h \
  init/common.h \
  interfaces/chain.h \
  interfaces/echo.h \
  interfaces/handler.h \
  interfaces/init.h \
  interfaces/node.h \
  interfaces/providertx.h \
  interfaces/types.h \
  interfaces/wallet.h \
  kernel.h \
  kernel/blockmanager_opts.h \
  kernel/chainstatemanager_opts.h \
  kernel/checks.h \
  kernel/coinstats.h \
  kernel/context.h \
  kernel/cs_main.h \
  kernel/disconnected_transactions.h \
  kernel/mempool_entry.h \
  kernel/mempool_limits.h \
  kernel/mempool_options.h \
  kernel/mempool_persist.h \
  kernel/mempool_removal_reason.h \
  kernel/messagestartchars.h \
  kernel/notifications_interface.h \
  key.h \
  key/crypter.h \
  key/extkey.h \
  key/keyutil.h \
  key/stealth.h \
  key/types.h \
  key_io.h \
  kernel/warning.h \
  keystore.h \
  legacy/stakemodifier.h \
  limitedmap.h \
  logging/categories.h \
  logging.h \
  logging/timer.h \
  mapport.h \
  masternode/utils.h \
  memusage.h \
  masternode-payments.h \
  merkleblock.h \
  messagesigner.h \
  mruset.h \
  net.h \
  netaddress.h\
  netbase.h \
  netgroup.h \
  node/abort.h \
  node/blockstorage.h \
  node/chainstate.h \
  node/chainstatemanager_args.h \
  node/coin.h \
  node/context.h \
  node/kernel_notifications.h \
  node/miner.h \
  node/warnings.h \
  node/minisketchwrapper.h \
  node/psbt.h \
  node/sync_manager.h \
  node/transaction.h \
  node/types.h \
  pos/kernel.h \
  pos/miner.h \
  node/utxo_snapshot.h \
  noui.h \
  optional.h \
  operationresult.h \
  policy/feerate.h \
  policy/fees.h \
  policy/packages.h \
  policy/policy.h \
  pow.h \
  prevector.h \
  primitives/block.h \
  primitives/transaction.h \
  primitives/transaction_identifier.h \
  protocol.h \
  psbt.h \
  pubkey.h \
  random.h \
  randomenv.h \
  reverselock.h \
  reverse_iterate.h \
  rpc/client.h \
  rpc/json_help.h \
  rpc/mempool.h \
  rpc/mining.h \
  rpc/protocol.h \
  rpc/register.h \
  rpc/request.h \
  rpc/server.h \
  rpc/server_util.h \
  scheduler.h \
  script/ismine.h \
  script/script_error.h \
  script/interpreter.h \
  script/keyorigin.h \
  script/script.h \
  script/sigcache.h \
  script/sign.h \
  script/signingprovider.h \
  script/standard.h \
  serialize.h \
  span.h \
  stacktraces.h \
  stakeinput.h \
  streams.h \
  stubs/legacy_zerocoin_consensus.h \
  support/allocators/secure.h \
  support/allocators/zeroafterfree.h \
  support/cleanse.h \
  support/events.h \
  support/lockedpool.h \
  sync.h \
  threadsafety.h \
  timedata.h \
  tinyformat.h \
  torcontrol.h \
  txdb.h \
  txgraph.h \
  txmempool.h \
  util/threadinterrupt.h \
  guiinterface.h \
  guiinterfaceutil.h \
  uint256.h \
  undo.h \
  util.h \
  utilmoneystr.h \
  utilstrencodings.h \
  utiltime.h \
  util/any.h \
  util/asmap.h \
  util/bitset.h \
  util/edge.h \
  util/exception.h \
  util/fastrange.h \
  util/feefrac.h \
  util/fees.h \
  util/fs.h \
  util/insert.h \
  util/macros.h \
  util/memory.h \
  util/overflow.h \
  util/readwritefile.h \
  util/serfloat.h \
  util/settings.h \
  util/btcsignals.h \
  util/signalinterrupt.h \
  util/sock.h \
  util/stdmutex.h \
  util/string.h \
  util/subprocess.hpp \
  util/system.h \
  util/thread.h \
  util/threadnames.h \
  util/threadpool.h \
  util/tokenpipe.h \
  util/chaintype.h \
  util/types.h \
  util/vecdeque.h \
  util/wpipe.h \
  validation.h \
  validationinterface.h \
  version.h \
  warnings.h \
  wallet/bdb.h \
  wallet/bip39.h \
  wallet/bip39_english.h \
  wallet/coincontrol.h \
  wallet/coinselection.h \
  wallet/context.h \
  wallet/db.h \
  wallet/dump.h \
  wallet/external_signer_scriptpubkeyman.h \
  wallet/fees.h \
  wallet/hdchain.h \
  wallet/hdwallet.h \
  wallet/hdwalletdb.h \
  wallet/hdwallettypes.h \
  wallet/init.h \
  wallet/ismine.h \
  wallet/load.h \
  wallet/receive.h \
  wallet/rpc/util.h \
  wallet/rpc/wallet.h \
  wallet/salvage.h \
  wallet/rpchdwallet.h \
  wallet/scriptpubkeyman.h \
  wallet/spend.h \
  wallet/sqlite.h \
  wallet/transaction.h \
  wallet/types.h \
  wallet/wallet.h \
  wallet/walletdb.h \
  wallet/walletutil.h \
  zmq/zmqabstractnotifier.h \
  zmq/zmqconfig.h \
  zmq/zmqnotificationinterface.h \
  zmq/zmqpublishnotifier.h \
  zmq/zmqrpc.h \
  zmq/zmqutil.h

obj/build.h: FORCE
	@$(MKDIR_P) $(builddir)/obj
	@$(top_srcdir)/share/genbuild.sh "$(abs_top_builddir)/src/obj/build.h" \
	  "$(abs_top_srcdir)"
libschillingcoin_util_a-clientversion.$(OBJEXT): obj/build.h

# node: shared between schillingcoind and schillingcoin-qt
libschillingcoin_node_a_CPPFLAGS = $(AM_CPPFLAGS) $(SCHILLINGCOIN_INCLUDES) $(MINIUPNPC_CPPFLAGS) $(EVENT_CFLAGS) $(EVENT_PTHREADS_CFLAGS)
libschillingcoin_node_a_CXXFLAGS = $(AM_CXXFLAGS) $(PIE_FLAGS)
libschillingcoin_node_a_SOURCES = \
  active/context.cpp \
  active/dkgsession.cpp \
  active/dkgsessionhandler.cpp \
  active/masternode.cpp \
  addrdb.cpp \
  addrman.cpp \
  banman.cpp \
  batchedlogger.cpp \
  bip324.cpp \
  blockencodings.cpp \
  blockfilter.cpp \
  blocksignature.cpp \
  chain.cpp \
  legacy/stakemodifier.cpp \
  chainlock/chainlock.cpp \
  chainlock/clsig.cpp \
  chainlock/handler.cpp \
  chainlock/signing.cpp \
  consensus/tx_verify.cpp \
  dbwrapper.cpp \
  deploymentstatus.cpp \
  dsnotificationinterface.cpp \
  evo/cbtx.cpp \
  evo/chainhelper.cpp \
  evo/deterministicmns.cpp \
  evo/dmnstate.cpp \
  evo/evodb.cpp \
  evo/mnauth.cpp \
  evo/mnhftx.cpp \
  evo/providertx.cpp \
  evo/providertx_service.cpp \
  evo/simplifiedmns.cpp \
  evo/smldiff.cpp \
  evo/snapshot.cpp \
  evo/specialtx.cpp \
  evo/specialtx_filter.cpp \
  evo/specialtxman.cpp \
  addresstype.cpp \
  flatfile.cpp \
  gsl/assert.cpp \
  httprpc.cpp \
  httpserver.cpp \
  i2p.cpp \
  index/addressindex.cpp \
  index/addressindex_util.cpp \
  index/base.cpp \
  index/blockfilterindex.cpp \
  index/coinstatsindex.cpp \
  index/spentindex.cpp \
  index/timestampindex.cpp \
  index/txindex.cpp \
  init/common.cpp \
  init.cpp \
  instantsend/db.cpp \
  instantsend/instantsend.cpp \
  instantsend/lock.cpp \
  instantsend/net_instantsend.cpp \
  instantsend/signing.cpp \
  kernel/chain.cpp \
  kernel/checks.cpp \
  kernel/coinstats.cpp \
  kernel/context.cpp \
  kernel/cs_main.cpp \
  kernel/mempool_persist.cpp \
  kernel/mempool_removal_reason.cpp \
  llmq/blockprocessor.cpp \
  llmq/commitment.cpp \
  llmq/context.cpp \
  llmq/debug.cpp \
  llmq/dkgsession.cpp \
  llmq/dkgsessionhandler.cpp \
  llmq/dkgsessionmgr.cpp \
  llmq/ehf_signals.cpp \
  llmq/net_dkg.cpp \
  llmq/net_quorum.cpp \
  llmq/net_signing.cpp \
  llmq/observer.cpp \
  llmq/options.cpp \
  llmq/quorumproofs.cpp \
  llmq/quorums.cpp \
  llmq/quorumsman.cpp \
  llmq/signhash.cpp \
  llmq/signing.cpp \
  llmq/signing_shares.cpp \
  llmq/snapshot.cpp \
  llmq/utils.cpp \
  mapport.cpp \
  masternode/meta.cpp \
  masternode/payments.cpp \
  masternode/sync.cpp \
  masternode/utils.cpp \
  net.cpp \
  net_processing.cpp \
  netfulfilledman.cpp \
  netgroup.cpp \
  node/abort.cpp \
  node/blockstorage.cpp \
  node/caches.cpp \
  node/chainstate.cpp \
  node/chainstatemanager_args.cpp \
  node/coin.cpp \
  node/connection_types.cpp \
  node/context.cpp \
  node/eviction.cpp \
  node/interface_ui.cpp \
  node/warnings.cpp \
  node/interfaces.cpp \
  node/kernel_notifications.cpp \
  node/mempool_args.cpp \
  node/mempool_persist_args.cpp \
  node/miner.cpp \
  node/minisketchwrapper.cpp \
  node/psbt.cpp \
  node/sync_manager.cpp \
  node/transaction.cpp \
  node/txreconciliation.cpp \
  node/utxo_snapshot.cpp \
  node/validation_cache_args.cpp \
  noui.cpp \
  policy/fees.cpp \
  policy/fees_args.cpp \
  policy/packages.cpp \
  policy/policy.cpp \
  policy/settings.cpp \
  pos/kernel.cpp \
  pow.cpp \
  rest.cpp \
  rpc/blockchain.cpp \
  rpc/external_signer.cpp \
  rpc/fees.cpp \
  rpc/json_help.cpp \
  rpc/masternode.cpp \
  rpc/mempool.cpp \
  rpc/mining.cpp \
  rpc/misc.cpp \
  rpc/net.cpp \
  rpc/node.cpp \
  rpc/rawtransaction.cpp \
  rpc/server.cpp \
  rpc/server_util.cpp \
  rpc/signmessage.cpp \
  rpc/txoutproof.cpp \
  script/sigcache.cpp \
  shutdown.cpp \
  stats/client.cpp \
  stats/rawsender.cpp \
  timedata.cpp \
  torcontrol.cpp \
  txdb.cpp \
  txgraph.cpp \
  txmempool.cpp \
  txorphanage.cpp \
  txrequest.cpp \
  validation.cpp \
  validationinterface.cpp \
  versionbits.cpp \
  $(SCHILLINGCOIN_CORE_H)

if ENABLE_WALLET
libschillingcoin_node_a_SOURCES += wallet/init.cpp
libschillingcoin_node_a_CPPFLAGS += $(BDB_CPPFLAGS)
endif

if !ENABLE_WALLET
libschillingcoin_node_a_SOURCES += dummywallet.cpp
endif

if ENABLE_ZMQ
libschillingcoin_zmq_a_CPPFLAGS = $(AM_CPPFLAGS) $(SCHILLINGCOIN_INCLUDES) $(BOOST_CPPFLAGS) $(ZMQ_CFLAGS)
libschillingcoin_zmq_a_CXXFLAGS = $(AM_CXXFLAGS) $(PIE_FLAGS)
libschillingcoin_zmq_a_SOURCES = \
  zmq/zmqabstractnotifier.cpp \
  zmq/zmqnotificationinterface.cpp \
  zmq/zmqpublishnotifier.cpp \
  zmq/zmqrpc.cpp \
  zmq/zmqutil.cpp
endif

# usbdevice: native hardware-wallet support
if ENABLE_USBDEVICE
libschillingcoin_usbdevice_a_CPPFLAGS = $(SCHILLINGCOIN_INCLUDES) $(AM_CPPFLAGS) $(PROTOBUF_CFLAGS)
libschillingcoin_usbdevice_a_CXXFLAGS = $(AM_CXXFLAGS) $(PIE_FLAGS)
libschillingcoin_usbdevice_a_CFLAGS = -DHAVE_HIDAPI $(AM_CFLAGS) $(PIE_FLAGS)
libschillingcoin_usbdevice_a_SOURCES = \
  usbdevice/usbwrapper.cpp \
  usbdevice/usbwrapper.h \
  usbdevice/ledger/btchipApdu.h \
  usbdevice/ledger/ledgerLayer.h \
  usbdevice/ledger/ledgerLayer.c \
  usbdevice/ledger/dongleCommHidHidapi.h \
  usbdevice/ledger/dongleCommHidHidapi.c \
  usbdevice/usbdevice.cpp \
  usbdevice/usbdevice.h \
  usbdevice/debugdevice.h \
  usbdevice/debugdevice.cpp \
  usbdevice/ledgerdevice.h \
  usbdevice/ledgerdevice.cpp \
  usbdevice/trezor/messages.proto \
  usbdevice/trezor/messages-common.proto \
  usbdevice/trezor/messages-management.proto \
  usbdevice/trezor/messages-bitcoin.proto \
  usbdevice/trezordevice.h \
  usbdevice/trezordevice.cpp \
  usbdevice/rpcusbdevice.h \
  usbdevice/rpcusbdevice.cpp

nodist_libschillingcoin_usbdevice_a_SOURCES = \
  usbdevice/trezor/messages.pb.h \
  usbdevice/trezor/messages.pb.cc \
  usbdevice/trezor/messages-common.pb.h \
  usbdevice/trezor/messages-common.pb.cc \
  usbdevice/trezor/messages-management.pb.h \
  usbdevice/trezor/messages-management.pb.cc \
  usbdevice/trezor/messages-bitcoin.pb.h \
  usbdevice/trezor/messages-bitcoin.pb.cc

BUILT_SOURCES = $(nodist_libschillingcoin_usbdevice_a_SOURCES)
endif

# wallet: shared between schillingcoind and schillingcoin-qt, but only linked
# when wallet enabled
libschillingcoin_wallet_a_CPPFLAGS = $(AM_CPPFLAGS) $(SCHILLINGCOIN_INCLUDES) $(SQLITE_CFLAGS)
libschillingcoin_wallet_a_CXXFLAGS = $(AM_CXXFLAGS) $(PIE_FLAGS)
libschillingcoin_wallet_a_SOURCES = \
  addressbook.cpp \
  wallet/crypter.cpp \
  masternode-payments.cpp \
  messagesigner.cpp \
  kernel.cpp \
  wallet/coincontrol.cpp \
  wallet/coinselection.cpp \
  wallet/context.cpp \
  wallet/db.cpp \
  wallet/dump.cpp \
  wallet/external_signer_scriptpubkeyman.cpp \
  wallet/feebumper.cpp \
  wallet/fees.cpp \
  wallet/hdchain.cpp \
  wallet/interfaces.cpp \
  wallet/hdwallet.cpp \
  wallet/hdwalletdb.cpp \
  wallet/hdwallettypes.cpp \
  wallet/load.cpp \
  wallet/receive.cpp \
  wallet/rpc/addresses.cpp \
  wallet/rpc/backup.cpp \
  wallet/rpc/coins.cpp \
  wallet/rpc/encrypt.cpp \
  wallet/rpc/signmessage.cpp \
  wallet/rpc/spend.cpp \
  wallet/rpc/transactions.cpp \
  wallet/rpc/util.cpp \
  wallet/rpc/wallet.cpp \
  wallet/rpchdwallet.cpp \
  wallet/rpcdump.cpp \
  wallet/rpcwallet.cpp \
  wallet/scriptpubkeyman.cpp \
  wallet/spend.cpp \
  wallet/transaction.cpp \
  wallet/wallet.cpp \
  wallet/walletdb.cpp \
  wallet/walletutil.cpp \
  pos/miner.cpp \
  stakeinput.cpp \
  $(SCHILLINGCOIN_CORE_H)

if USE_SQLITE
libschillingcoin_wallet_a_SOURCES += wallet/sqlite.cpp
endif

if USE_BDB
libschillingcoin_wallet_a_SOURCES += wallet/bdb.cpp wallet/salvage.cpp
endif

# crypto primitives library
# Portable crypto base. CPU-specific SHA256 implementations are linked
# separately below and selected at runtime by SHA256AutoDetect().
crypto_libschillingcoin_crypto_base_la_CXXFLAGS = $(AM_CXXFLAGS) $(PIE_FLAGS) $(PIC_FLAGS) -static
crypto_libschillingcoin_crypto_base_la_LDFLAGS = $(AM_LDFLAGS) -static
crypto_libschillingcoin_crypto_base_la_SOURCES = \
  crypto/aes.cpp \
  crypto/aes.h \
  crypto/chacha20.cpp \
  crypto/chacha20.h \
  crypto/chacha20poly1305.cpp \
  crypto/chacha20poly1305.h \
  crypto/common.h \
  crypto/hex_base.cpp \
  crypto/hex_base.h \
  crypto/hkdf_sha256_32.cpp \
  crypto/hkdf_sha256_32.h \
  crypto/hmac_sha256.cpp \
  crypto/hmac_sha256.h \
  crypto/hmac_sha512.cpp \
  crypto/hmac_sha512.h \
  crypto/muhash.cpp \
  crypto/muhash.h \
  crypto/poly1305.cpp \
  crypto/poly1305.h \
  crypto/rfc6979_hmac_sha256.cpp \
  crypto/rfc6979_hmac_sha256.h \
  crypto/ripemd160.cpp \
  crypto/ripemd160.h \
  crypto/scrypt.cpp \
  crypto/scrypt.h \
  crypto/sha1.cpp \
  crypto/sha1.h \
  crypto/sha256.cpp \
  crypto/sha256.h \
  crypto/sha3.cpp \
  crypto/sha512.cpp \
  crypto/sha512.h \
  crypto/siphash.cpp \
  crypto/siphash.h

if USE_ASM
crypto_libschillingcoin_crypto_base_la_SOURCES += crypto/sha256_sse4.cpp
endif

# SCH historical SPH hash family. These sources are consensus-sensitive and
# remain unchanged; only their build ownership is modernized.
crypto_libschillingcoin_crypto_sph_la_CXXFLAGS = $(AM_CXXFLAGS) $(PIE_FLAGS) $(PIC_FLAGS) -static
crypto_libschillingcoin_crypto_sph_la_CFLAGS = $(AM_CFLAGS) $(PIC_FLAGS)
crypto_libschillingcoin_crypto_sph_la_LDFLAGS = $(AM_LDFLAGS) -static
crypto_libschillingcoin_crypto_sph_la_CPPFLAGS = $(AM_CPPFLAGS)
crypto_libschillingcoin_crypto_sph_la_SOURCES = \
  crypto/sph_md_helper.c \
  crypto/sph_sha2big.c \
  crypto/aes_helper.c \
  crypto/blake.c \
  crypto/bmw.c \
  crypto/groestl.c \
  crypto/jh.c \
  crypto/luffa.c \
  crypto/keccak.c \
  crypto/skein.c \
  crypto/cubehash.c \
  crypto/shavite.c \
  crypto/shabal.c \
  crypto/simd.c \
  crypto/echo.c \
  crypto/whirlpool.c \
  crypto/haval.c \
  crypto/haval_helper.c \
  crypto/hamsi.c \
  crypto/hamsi_helper.c \
  crypto/fugue.c \
  crypto/sha2.c \
  crypto/sph_blake.h \
  crypto/sph_bmw.h \
  crypto/sph_groestl.h \
  crypto/sph_jh.h \
  crypto/sph_keccak.h \
  crypto/sph_luffa.h \
  crypto/sph_shavite.h \
  crypto/sph_hamsi.h \
  crypto/sph_cubehash.h \
  crypto/sph_skein.h \
  crypto/sph_simd.h \
  crypto/sph_fugue.h \
  crypto/sph_echo.h \
  crypto/sph_shabal.h \
  crypto/sph_whirlpool.h \
  crypto/sph_sha2.h \
  crypto/sph_haval.h \
  crypto/sph_types.h

crypto_libschillingcoin_crypto_sse41_la_LDFLAGS = $(AM_LDFLAGS) -static
crypto_libschillingcoin_crypto_sse41_la_CXXFLAGS = $(AM_CXXFLAGS) $(PIE_FLAGS) -static
crypto_libschillingcoin_crypto_sse41_la_CPPFLAGS = $(AM_CPPFLAGS)
crypto_libschillingcoin_crypto_sse41_la_CXXFLAGS += $(SSE41_CXXFLAGS)
crypto_libschillingcoin_crypto_sse41_la_CPPFLAGS += -DENABLE_SSE41
crypto_libschillingcoin_crypto_sse41_la_SOURCES = crypto/sha256_sse41.cpp

crypto_libschillingcoin_crypto_avx2_la_LDFLAGS = $(AM_LDFLAGS) -static
crypto_libschillingcoin_crypto_avx2_la_CXXFLAGS = $(AM_CXXFLAGS) $(PIE_FLAGS) -static
crypto_libschillingcoin_crypto_avx2_la_CPPFLAGS = $(AM_CPPFLAGS)
crypto_libschillingcoin_crypto_avx2_la_CXXFLAGS += $(AVX2_CXXFLAGS)
crypto_libschillingcoin_crypto_avx2_la_CPPFLAGS += -DENABLE_AVX2
crypto_libschillingcoin_crypto_avx2_la_SOURCES = crypto/sha256_avx2.cpp

crypto_libschillingcoin_crypto_x86_shani_la_LDFLAGS = $(AM_LDFLAGS) -static
crypto_libschillingcoin_crypto_x86_shani_la_CXXFLAGS = $(AM_CXXFLAGS) $(PIE_FLAGS) -static
crypto_libschillingcoin_crypto_x86_shani_la_CPPFLAGS = $(AM_CPPFLAGS)
crypto_libschillingcoin_crypto_x86_shani_la_CXXFLAGS += $(X86_SHANI_CXXFLAGS)
crypto_libschillingcoin_crypto_x86_shani_la_CPPFLAGS += -DENABLE_SSE41 -DENABLE_X86_SHANI
crypto_libschillingcoin_crypto_x86_shani_la_SOURCES = crypto/sha256_x86_shani.cpp

crypto_libschillingcoin_crypto_arm_shani_la_LDFLAGS = $(AM_LDFLAGS) -static
crypto_libschillingcoin_crypto_arm_shani_la_CXXFLAGS = $(AM_CXXFLAGS) $(PIE_FLAGS) -static
crypto_libschillingcoin_crypto_arm_shani_la_CPPFLAGS = $(AM_CPPFLAGS)
crypto_libschillingcoin_crypto_arm_shani_la_CXXFLAGS += $(ARM_SHANI_CXXFLAGS)
crypto_libschillingcoin_crypto_arm_shani_la_CPPFLAGS += -DENABLE_ARM_SHANI
crypto_libschillingcoin_crypto_arm_shani_la_SOURCES = crypto/sha256_arm_shani.cpp

# bignum library
libbignum_a_CPPFLAGS = $(AM_CPPFLAGS) $(BOOST_CPPFLAGS)
libbignum_a_CXXFLAGS = $(AM_CXXFLAGS) $(PIE_FLAGS)
libbignum_a_SOURCES = \
  bignum/bignum.h \
  bignum/bignum.cpp

if USE_NUM_GMP
  libbignum_a_SOURCES += bignum/bignum_gmp.cpp
endif

if USE_NUM_OPENSSL
  libbignum_a_SOURCES += bignum/bignum_openssl.cpp
endif

# common: shared between schillingcoind, schillingcoin-qt and non-server tools
libschillingcoin_common_a_CPPFLAGS = $(AM_CPPFLAGS) $(SCHILLINGCOIN_INCLUDES)
libschillingcoin_common_a_CXXFLAGS = $(AM_CXXFLAGS) $(PIE_FLAGS)
libschillingcoin_common_a_SOURCES = \
  allocators.cpp \
  base58.cpp \
  bech32.cpp \
  wallet/bip39.cpp \
  chainparams.cpp \
  coins.cpp \
  common/args.cpp \
  common/bloom.cpp \
  common/config.cpp \
  common/init.cpp \
  common/interfaces.cpp \
  common/messages.cpp \
  common/run_command.cpp \
  common/settings.cpp \
  common/system.cpp \
  common/url.cpp \
  compressor.cpp \
  consensus/merkle.cpp \
  core_read.cpp \
  core_write.cpp \
  deploymentinfo.cpp \
  evo/core_write.cpp \
  evo/netinfo.cpp \
  evo/providertx_util.cpp \
  evo/specialtx.cpp \
  external_signer.cpp \
  hash.cpp \
  wallet/hdchain.cpp \
  kernel/chainparams.cpp \
  key.cpp \
  key/crypter.cpp \
  key/extkey.cpp \
  key/keyutil.cpp \
  key/stealth.cpp \
  key_io.cpp \
  keystore.cpp \
  llmq/core_write.cpp \
  merkleblock.cpp \
  net_permissions.cpp \
  net_types.cpp \
  netaddress.cpp \
  netbase.cpp \
  netgroup.cpp \
  outputtype.cpp \
  policy/feerate.cpp \
  primitives/block.cpp \
  primitives/transaction.cpp \
  protocol.cpp \
  psbt.cpp \
  pubkey.cpp \
  rpc/rawtransaction_util.cpp \
  rpc/request.cpp \
  rpc/util.cpp \
  saltedhasher.cpp \
  scheduler.cpp \
  script/descriptor.cpp \
  script/interpreter.cpp \
  script/ismine.cpp \
  script/miniscript.cpp \
  script/script.cpp \
  script/sign.cpp \
  script/signingprovider.cpp \
  script/solver.cpp \
  script/standard.cpp \
  script/script_error.cpp \
  warnings.cpp \
  $(SCHILLINGCOIN_CORE_H)

# util: shared between all executables.
# This library *must* be included to make sure that the glibc
# backward-compatibility objects and their sanity checks are linked.
libschillingcoin_util_a_CPPFLAGS = $(AM_CPPFLAGS) $(SCHILLINGCOIN_INCLUDES)
libschillingcoin_util_a_CXXFLAGS = $(AM_CXXFLAGS) $(PIE_FLAGS)
libschillingcoin_util_a_SOURCES = \
  allocators.cpp \
  arith_uint256.cpp \
  blob_uint256.cpp \
  bls/bls_ies.cpp \
  bls/bls_worker.cpp \
  chainparamsbase.cpp \
  clientversion.cpp \
  compat/glibc_sanity.cpp \
  compat/glibcxx_sanity.cpp \
  compat/strnlen.cpp \
  logging.cpp \
  random.cpp \
  randomenv.cpp \
  stacktraces.cpp \
  support/cleanse.cpp \
  support/lockedpool.cpp \
  streams.cpp \
  sync.cpp \
  uint256.cpp \
  util.cpp \
  utilmoneystr.cpp \
  utilstrencodings.cpp \
  utiltime.cpp \
  util/asmap.cpp \
  util/bip32.cpp \
  util/bytevectorhash.cpp \
  util/chaintype.cpp \
  util/check.cpp \
  util/edge.cpp \
  util/error.cpp \
  util/exception.cpp \
  util/expected.cpp \
  util/fees.cpp \
  util/fs.cpp \
  util/fs_helpers.cpp \
  util/getuniquepath.cpp \
  util/hasher.cpp \
  util/message.cpp \
  util/moneystr.cpp \
  util/ranges_set.cpp \
  util/rbf.cpp \
  util/readwritefile.cpp \
  util/serfloat.cpp \
  util/settings.cpp \
  util/signalinterrupt.cpp \
  util/sock.cpp \
  util/spanparsing.cpp \
  util/string.cpp \
  util/syserror.cpp \
  util/system.cpp \
  util/thread.cpp \
  util/threadinterrupt.cpp \
  util/threadnames.cpp \
  util/time.cpp \
  util/tokenpipe.cpp \
  util/wpipe.cpp \
  $(SCHILLINGCOIN_CORE_H)

if GLIBC_BACK_COMPAT
libschillingcoin_util_a_SOURCES += compat/glibc_compat.cpp
AM_LDFLAGS += $(COMPAT_LDFLAGS)
endif

#
# consensus #
libschillingcoin_consensus_a_CPPFLAGS = $(AM_CPPFLAGS) $(SCHILLINGCOIN_INCLUDES) $(BOOST_CPPFLAGS)
libschillingcoin_consensus_a_CXXFLAGS = $(AM_CXXFLAGS) $(PIE_FLAGS)
libschillingcoin_consensus_a_SOURCES = \
  arith_uint256.cpp \
  arith_uint256.h \
  bls/bls.cpp \
  bls/bls.h \
  consensus/amount.h \
  consensus/merkle.cpp \
  consensus/merkle.h \
  consensus/params.h \
  consensus/tx_check.cpp \
  consensus/tx_check.h \
  consensus/validation.h \
  hash.cpp \
  hash.h \
  prevector.h \
  primitives/block.cpp \
  primitives/block.h \
  primitives/transaction.cpp \
  primitives/transaction.h \
  pubkey.cpp \
  pubkey.h \
  script/schillingcoinconsensus.cpp \
  script/interpreter.cpp \
  script/interpreter.h \
  script/script.cpp \
  script/script.h \
  script/script_error.cpp \
  script/script_error.h \
  serialize.h \
  span.h \
  streams.h \
  tinyformat.h \
  uint256.cpp \
  uint256.h \
  util/strencodings.cpp \
  util/strencodings.h \
  util/string.cpp \
  util/string.h \
  version.h
#

# cli: shared between schillingcoin-cli and schillingcoin-qt
libschillingcoin_cli_a_CPPFLAGS = $(AM_CPPFLAGS) $(SCHILLINGCOIN_INCLUDES)
libschillingcoin_cli_a_CXXFLAGS = $(AM_CXXFLAGS) $(PIE_FLAGS)
libschillingcoin_cli_a_SOURCES = \
  rpc/client.cpp \
  $(SCHILLINGCOIN_CORE_H)

nodist_libschillingcoin_util_a_SOURCES = $(srcdir)/obj/build.h
#

# schillingcoind binary #
schillingcoind_SOURCES = schillingcoind.cpp init/schillingcoind.cpp
schillingcoind_CPPFLAGS = $(AM_CPPFLAGS) $(SCHILLINGCOIN_INCLUDES)
schillingcoind_CXXFLAGS = $(AM_CXXFLAGS) $(PIE_FLAGS)
schillingcoind_LDFLAGS = $(RELDFLAGS) $(AM_LDFLAGS) $(LIBTOOL_APP_LDFLAGS)

if TARGET_WINDOWS
schillingcoind_SOURCES += schillingcoind-res.rc
endif
schillingcoind_LDADD = \
  $(LIBSCHILLINGCOIN_NODE) \
  $(LIBSCHILLINGCOIN_WALLET) \
  $(LIBSCHILLINGCOIN_USBDEVICE) \
  $(LIBSCHILLINGCOIN_COMMON) \
  $(LIBUNIVALUE) \
  $(LIBSCHILLINGCOIN_BIGNUM) \
  $(LIBSCHILLINGCOIN_UTIL) \
  $(LIBSCHILLINGCOIN_ZMQ) \
  $(LIBSCHILLINGCOIN_CONSENSUS) \
  $(LIBSCHILLINGCOIN_CRYPTO) \
  $(LIBDASHBLS) \
  $(LIBLEVELDB) \
  $(LIBMEMENV) \
  $(LIBSECP256K1)

schillingcoind_LDADD += $(BOOST_LIBS) $(BDB_LIBS) $(SQLITE_LIBS) $(SSL_LIBS) $(CRYPTO_LIBS) $(MINIUPNPC_LIBS) $(EVENT_PTHREADS_LIBS) $(EVENT_LIBS) $(ZMQ_LIBS) $(USB_LIBS) $(HIDAPI_LIBS) $(PROTOBUF_LIBS)

# schillingcoin-cli binary #
schillingcoin_cli_SOURCES = schillingcoin-cli.cpp
schillingcoin_cli_CPPFLAGS = $(AM_CPPFLAGS) $(SCHILLINGCOIN_INCLUDES) $(EVENT_CFLAGS)
schillingcoin_cli_CXXFLAGS = $(AM_CXXFLAGS) $(PIE_FLAGS)
schillingcoin_cli_LDFLAGS = $(RELDFLAGS) $(AM_LDFLAGS) $(LIBTOOL_APP_LDFLAGS)

if TARGET_WINDOWS
schillingcoin_cli_SOURCES += schillingcoin-cli-res.rc
endif

schillingcoin_cli_LDADD = \
  $(LIBSCHILLINGCOIN_CLI) \
  $(LIBUNIVALUE) \
  $(LIBSCHILLINGCOIN_UTIL) \
  $(LIBSCHILLINGCOIN_CRYPTO)

schillingcoin_cli_LDADD += $(BOOST_LIBS) $(SSL_LIBS) $(CRYPTO_LIBS) $(EVENT_LIBS)
#

# schillingcoin-tx binary #
schillingcoin_tx_SOURCES = schillingcoin-tx.cpp
schillingcoin_tx_CPPFLAGS = $(AM_CPPFLAGS) $(SCHILLINGCOIN_INCLUDES)
schillingcoin_tx_CXXFLAGS = $(AM_CXXFLAGS) $(PIE_FLAGS)
schillingcoin_tx_LDFLAGS = $(RELDFLAGS) $(AM_LDFLAGS) $(LIBTOOL_APP_LDFLAGS)

if TARGET_WINDOWS
schillingcoin_tx_SOURCES += schillingcoin-tx-res.rc
endif

schillingcoin_tx_LDADD = \
  $(LIBUNIVALUE) \
  $(LIBSCHILLINGCOIN_COMMON) \
  $(LIBSCHILLINGCOIN_BIGNUM) \
  $(LIBSCHILLINGCOIN_UTIL) \
  $(LIBSCHILLINGCOIN_CONSENSUS) \
  $(LIBSCHILLINGCOIN_CRYPTO) \
  $(LIBSECP256K1)

schillingcoin_tx_LDADD += $(BOOST_LIBS) $(CRYPTO_LIBS)
#

# schillingcoinconsensus library #
if BUILD_SCHILLINGCOIN_LIBS
include_HEADERS = script/schillingcoinconsensus.h
libschillingcoinconsensus_la_SOURCES = \
  allocators.cpp \
  arith_uint256.cpp \
  blob_uint256.cpp \
  primitives/transaction.cpp \
  crypto/hmac_sha512.cpp \
  crypto/scrypt.cpp \
  crypto/sha1.cpp \
  crypto/sha256.cpp \
  crypto/sha512.cpp \
  crypto/ripemd160.cpp \
  hash.cpp \
  pubkey.cpp \
  script/script.cpp \
  script/interpreter.cpp \
  script/schillingcoinconsensus.cpp \
  uint256.cpp \
  utilstrencodings.cpp

if GLIBC_BACK_COMPAT
  libschillingcoinconsensus_la_SOURCES += compat/glibc_compat.cpp
endif

libschillingcoinconsensus_la_LDFLAGS = $(AM_LDFLAGS) -no-undefined $(RELDFLAGS)
libschillingcoinconsensus_la_LIBADD = $(LIBSECP256K1)
libschillingcoinconsensus_la_CPPFLAGS = $(AM_CPPFLAGS) -I$(builddir)/obj -I$(srcdir)/secp256k1/include -DBUILD_SCHILLINGCOIN_INTERNAL
libschillingcoinconsensus_la_CXXFLAGS = $(AM_CXXFLAGS) $(PIE_FLAGS)

endif
#

CLEANFILES = $(EXTRA_LIBRARIES)

CLEANFILES += *.gcda *.gcno
CLEANFILES += compat/*.gcda compat/*.gcno
CLEANFILES += consensus/*.gcda consensus/*.gcno
CLEANFILES += crypto/*.gcda crypto/*.gcno
CLEANFILES += bignum/*.gcda bignum/*.gcno
CLEANFILES += primitives/*.gcda primitives/*.gcno
CLEANFILES += rpc/*.gcda rpc/*.gcno
CLEANFILES += script/*.gcda script/*.gcno
CLEANFILES += support/*.gcda support/*.gcno
CLEANFILES += univalue/*.gcda univalue/*.gcno
CLEANFILES += wallet/*.gcda wallet/*.gcno
CLEANFILES += wallet/test/*.gcda wallet/test/*.gcno
CLEANFILES += zmq/*.gcda zmq/*.gcno
CLEANFILES += zsch/*.gcda zsch/*.gcno
CLEANFILES += obj/build.h

CTAES_DIST =  crypto/ctaes/bench.c
CTAES_DIST += crypto/ctaes/ctaes.c
CTAES_DIST += crypto/ctaes/ctaes.h
CTAES_DIST += crypto/ctaes/README.md
CTAES_DIST += crypto/ctaes/test.c

EXTRA_DIST = $(CTAES_DIST)


config/schillingcoin-config.h: config/stamp-h1
	@$(MAKE) -C $(top_builddir) $(subdir)/$(@)
config/stamp-h1: $(top_srcdir)/$(subdir)/config/schillingcoin-config.h.in $(top_builddir)/config.status
	$(AM_V_at)$(MAKE) -C $(top_builddir) $(subdir)/$(@)
$(top_srcdir)/$(subdir)/config/schillingcoin-config.h.in:  $(am__configure_deps)
	$(AM_V_at)$(MAKE) -C $(top_srcdir) $(subdir)/config/schillingcoin-config.h.in

clean-local:
	-$(MAKE) -C secp256k1 clean
	-$(MAKE) -C univalue clean
	-rm -f leveldb/*/*.gcda leveldb/*/*.gcno leveldb/helpers/memenv/*.gcda leveldb/helpers/memenv/*.gcno
	-rm -f config.h
	-rm -rf test/__pycache__

.rc.o:
	@test -f $(WINDRES)
	## FIXME: How to get the appropriate modulename_CPPFLAGS in here?
	$(AM_V_GEN) $(WINDRES) $(DEFS) $(DEFAULT_INCLUDES) $(INCLUDES) $(CPPFLAGS) -DWINDRES_PREPROC -i $< -o $@

if ENABLE_USBDEVICE
%.pb.cc %.pb.h: %.proto
	@test -f $(PROTOC)
	$(AM_V_GEN) $(PROTOC) --cpp_out=$(@D) --proto_path=$(<D) $<
endif

check-symbols: $(bin_PROGRAMS)
if GLIBC_BACK_COMPAT
	@echo "Checking glibc back compat..."
	$(AM_V_at) READELF=$(READELF) CPPFILT=$(CPPFILT) $(PYTHON) $(top_srcdir)/contrib/devtools/symbol-check.py < $(bin_PROGRAMS)
endif

check-security: $(bin_PROGRAMS)
if HARDEN
	@echo "Checking binary security..."
	$(AM_V_at) READELF=$(READELF) OBJDUMP=$(OBJDUMP) $(PYTHON) $(top_srcdir)/contrib/devtools/security-check.py < $(bin_PROGRAMS)
endif

include Makefile.crc32c.include
include Makefile.leveldb.include

if ENABLE_TESTS
include Makefile.test.include
endif

if ENABLE_QT
include Makefile.qt.include
endif

if ENABLE_QT_TESTS
include Makefile.qttest.include
endif

include Makefile.univalue.include