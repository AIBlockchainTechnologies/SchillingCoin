// Copyright (c) 2018-2021 The Particl Core developers
// Copyright (c) 2026 The SchillingCoin developers
// Distributed under the MIT/X11 software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.

#ifndef SCHILLINGCOIN_USBDEVICE_RPCUSBDEVICE_H
#define SCHILLINGCOIN_USBDEVICE_RPCUSBDEVICE_H

class CRPCCommand;
class CRPCTable;

Span<const CRPCCommand> GetDeviceWalletRPCCommands();

void RegisterUSBDeviceRPC(CRPCTable &t);

#endif // SCHILLINGCOIN_USBDEVICE_RPCUSBDEVICE_H
