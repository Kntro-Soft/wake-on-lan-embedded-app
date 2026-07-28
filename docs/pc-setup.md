# Guide: preparing the target PC

This guide walks you through the three values and settings the firmware needs
from the PC you want to power on: its **MAC address**, a **stable IP**, and the
Wake-on-LAN options in BIOS and Windows.

---

## What the firmware needs, and why

| Value    | Used by   | What happens if it is wrong                                   |
|----------|-----------|---------------------------------------------------------------|
| `PC_MAC` | `/on`     | The magic packet goes nowhere: the PC never wakes up.          |
| `PC_IP`  | `/status` | `/status` reports the wrong machine (or always "OFF").         |

The magic packet is a **broadcast**: it reaches every device on the LAN, and only
the network card whose MAC matches wakes the machine. That is why `/on` does not
need the IP at all — the MAC is the real address here, and it never changes.

The IP is only used to ping the PC and answer `/status`. It still matters that it
stays stable, which is what most of this guide is about.

---

## 1. Find the Ethernet MAC address

> ⚠️ It must be the **Ethernet (cable)** adapter, not WiFi. Wake-on-LAN over
> WiFi is not supported by most consumer hardware, and the ESP32 sends the packet
> to the wired broadcast domain.

Open PowerShell and run:

```powershell
Get-NetAdapter -Physical | Select-Object Name, InterfaceDescription, Status, MacAddress
```

You will get something like:

```
Name       InterfaceDescription                     Status       MacAddress
----       --------------------                     ------       ----------
Ethernet   Intel(R) Ethernet Connection (14) I219-V Up           A8-A1-59-88-E9-B0
Wi-Fi      Intel(R) Wi-Fi 6 AX201 160MHz            Disconnected 3C-58-C2-11-22-33
```

Take the `MacAddress` of the **Ethernet** row.

The classic alternative also works:

```powershell
ipconfig /all
```

Look for the "Ethernet adapter" block and read its **Physical Address**.

### Format

Windows shows the MAC with dashes (`A8-A1-59-88-E9-B0`); most documentation uses
colons (`A8:A1:59:88:E9:B0`). **The firmware accepts both** — `parseMac()` treats
`:` and `-` as valid separators, so you can paste it either way into your `.env`.

What it does *not* accept: lowercase is fine, but no spaces, and exactly 6 groups
of 2 hex digits. `AABBCCDDEEFF` (no separators) is rejected.

---

## 2. Find the current IP

```powershell
Get-NetIPAddress -AddressFamily IPv4 | Where-Object InterfaceAlias -eq "Ethernet"
```

Or read the `IPv4 Address` line from `ipconfig`. You will also want the
**default gateway** (your router's IP) for the next step:

```powershell
Get-NetRoute -DestinationPrefix 0.0.0.0/0 | Select-Object NextHop
```

---

## 3. Make the IP stable

By default your router hands out IPs by DHCP, and the lease can change — after a
long power-off, a router reboot, or when another device takes the address first.
If that happens, `/status` starts reporting on whichever machine now holds the
old IP.

There are two ways to fix it. **Prefer option A.**

### Option A — DHCP reservation on the router (recommended)

You tell the router: "this MAC always gets this IP". The PC keeps using DHCP and
knows nothing about it.

1. Open your router's admin page (usually the default gateway from step 2, e.g.
   `http://192.168.1.1`).
2. Find the section named **DHCP Reservation**, **Address Reservation**,
   **Static DHCP** or **Bind IP to MAC** (the name varies by vendor).
3. Add an entry with your Ethernet **MAC** and the **IP** you want.
4. Reboot the PC (or run `ipconfig /renew`) so it picks up the reserved address.

Choose an IP **inside your subnet but outside the router's dynamic pool** if the
router lets you see the pool range — that avoids the router handing the same
address to a guest device before your PC boots.

### Option B — Static IP configured in Windows

```powershell
# Run as Administrator. Adjust the values to your network.
New-NetIPAddress -InterfaceAlias "Ethernet" -IPAddress 192.168.1.50 `
                 -PrefixLength 24 -DefaultGateway 192.168.1.1
```

> ⚠️ Check your current DNS before touching it. If `Get-NetIPConfiguration`
> reports loopback resolvers (`127.0.0.x`), a local DNS filter or VPN client is
> handling name resolution, and pointing DNS at the router would break it.
> Setting only the IP as above leaves DNS untouched, which is what you want.
> Add this line **only** if you were using the router as your DNS server:
>
> ```powershell
> Set-DnsClientServerAddress -InterfaceAlias "Ethernet" -ServerAddresses 192.168.1.1
> ```

To go back to DHCP at any time:

```powershell
Set-NetIPInterface -InterfaceAlias "Ethernet" -Dhcp Enabled
```

### Which one to pick

| | DHCP reservation | Static in Windows |
|---|---|---|
| Where it lives | Router | The PC |
| Survives OS reinstall | ✅ Yes | ❌ No, reconfigure |
| Risk of IP conflict | Low (router is aware) | Higher (router may lease it away) |
| Works if you swap the NIC | ❌ No (MAC changed) | ✅ Yes |
| Setup effort | A few clicks | Needs admin, DNS too |

DHCP reservation is the better default: the router stays the single source of
truth about who owns which address, so nothing else on the network can take it.

---

## 4. Allow ping through the Windows firewall

**This is the most common reason `/status` says the PC is off while it is clearly
on.** Windows Defender Firewall blocks incoming ICMP echo requests by default, so
the PC simply does not answer the ESP32's ping.

Run PowerShell **as Administrator**:

```powershell
Enable-NetFirewallRule -Name FPS-ICMP4-ERQ-In
```

If that rule name is not present on your system, create one explicitly:

```powershell
New-NetFirewallRule -DisplayName "Allow ICMPv4 Echo Request" `
                    -Protocol ICMPv4 -IcmpType 8 -Direction Inbound -Action Allow
```

Verify from another machine on the same LAN:

```powershell
ping 192.168.1.50
```

If you get replies, `/status` will work.

> Note: your network profile matters. If the connection is set to **Public**,
> Windows applies stricter rules. Setting the home LAN to **Private** is both
> safer for this and more accurate.

---

## 5. Enable Wake-on-LAN

### In the BIOS/UEFI

Reboot into the BIOS setup and enable the option, usually under Power or
Advanced. The name varies by vendor:

- "Wake on LAN"
- "Power On by PCI-E / PCIe Device"
- "Resume by LAN" / "PME Event Wake Up"

### In Windows (network adapter)

1. Open **Device Manager** → **Network adapters** → your Ethernet adapter →
   **Properties**.
2. In the **Advanced** tab, enable:
   - **Wake on Magic Packet** → Enabled
   - **Wake on Pattern Match** → optional
3. In the **Power Management** tab, check:
   - *Allow this device to wake the computer*
   - *Only allow a magic packet to wake the computer*

### Disable Fast Startup

Windows "Fast Startup" makes a shutdown behave like a hibernation, and in that
state many NICs stop listening for magic packets.

**Control Panel → Power Options → Choose what the power buttons do →
Change settings that are currently unavailable →** uncheck **Turn on fast startup**.

You can confirm which wake sources the system accepts:

```powershell
powercfg /devicequery wake_armed
```

Your Ethernet adapter should be listed.

---

## 6. Verify before flashing the ESP32

A quick sanity check: the Ethernet port's LED should stay lit (or blinking) with
the PC powered off. That means the NIC is still powered and listening — the
precondition for Wake-on-LAN to work at all.

Then fill in your `.env`:

```dotenv
PC_MAC=A8:A1:59:88:E9:B0
PC_IP=192.168.1.50
```

---

## Troubleshooting

| Symptom | Likely cause |
|---|---|
| `/on` does nothing, PC never wakes | WoL disabled in BIOS, or Fast Startup still on. |
| Worked from sleep, not from full shutdown | Fast Startup, or the BIOS only wakes from S3. |
| `/status` always says OFF, but the PC is on | Firewall blocking ICMP (see step 4). |
| `/status` says ON when the PC is off | The IP was reassigned to another device — fix the reservation (step 3). Send `/setip <new-ip>` for an immediate workaround. |
| Ethernet LED off when PC is shut down | The NIC is not powered in S5; check BIOS "Deep Sleep" / ErP settings and disable them. |
| Nothing works after moving the ESP32 | The ESP32 must be on the **same subnet**: broadcasts do not cross routers. |

---

Once this is done, continue with [telegram-setup.md](telegram-setup.md) to create
the bot, then build and flash the firmware (see the [README](../README.md)).
