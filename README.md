# akira-ip4p

**akira-ip4p 是运行在 Nintendo Switch 上的 PlayStation Remote Play 客户端。** 它基于 [chiaki-ng/akira](https://github.com/chiaki-ng/akira)，新增 WireGuard NATMap IP4P Endpoint 支持：即使 Switch 没有 IPv6 地址，也能通过 IPv4 DNS 查询域名的 AAAA 记录，自动获得 WireGuard 服务器的公网 IPv4 地址和端口。GitHub Actions 会自动同步上游、运行测试并发布可安装的 NRO；这里发布的版本不是上游官方版本。

![HOS-Supported](https://img.shields.io/badge/HOS_Version-23.1.0-green) ![Atmosphere](https://img.shields.io/badge/Atmosphere-1.12.1-cyan) ![libnx](https://img.shields.io/badge/libnx-4.12.0-magenta) [![chiaki-ng discord](https://img.shields.io/badge/dynamic/json?url=https%3A%2F%2Fdiscord.com%2Fapi%2Fv10%2Finvites%2FtAMbRuwXDH%3Fwith_counts%3Dtrue&query=%24.approximate_member_count&label=chiaki-ng%20discord&logo=discord&color=5865F2)](https://discord.gg/tAMbRuwXDH)

## 下载与安装

1. 打开[最新正式版](https://github.com/KingboChen/akira-ip4p/releases/latest)，或直接下载 [akira-ip4p.nro](https://github.com/KingboChen/akira-ip4p/releases/latest/download/akira-ip4p.nro)。
2. 同时可下载 [SHA256SUMS](https://github.com/KingboChen/akira-ip4p/releases/latest/download/SHA256SUMS) 核对文件完整性；每个 Release 正文也列出了 NRO 的 SHA-256。
3. 将 NRO 复制到 Switch TF 卡的 `/switch/` 目录或已有的 Akira 目录，通过 hbmenu 启动。升级前建议备份 `/switch/akira/wg0.conf`。

## 此分支的修改

- **支持 IP4P 域名**：从 WireGuard `Endpoint` 域名的 AAAA 记录读取 NATMap IP4P 数据，自动得到公网 IPv4 地址和端口。
- **Switch 无需 IPv6 网络**：通过系统当前配置的 IPv4 DNS 服务器查询 AAAA 记录；Switch 没有 IPv6 地址或 IPv6 路由也可以使用。
- **支持 IP4P 字面量**：可以直接填写符合 NATMap 格式的 IPv6 地址。
- **动态更新映射**：使用 IP4P 时，每次发起 WireGuard 连接都会重新解析，以获取最新的 NAT 映射。
- **锁屏与 Wi-Fi 自动恢复**：锁屏恢复、网络重新就绪或 IP/网关/DNS 变化时，自动重建仍处于启用状态的 WireGuard 隧道；未设置 SSID 绕过时，手动断开后保持断开。
- **按 Wi-Fi SSID 绕过**：可指定一个不使用 WireGuard 的 Wi-Fi 名称；命中时自动断开并禁止手动连接，切换到其他 SSID 后自动连接。名称精确匹配且区分大小写，留空则关闭按 SSID 自动连接。
- **首页连接按钮**：首页直接显示 WireGuard 状态、当前 Wi-Fi 和连接/断开按钮，与设置页共用同一状态。
- **DDNS 自动跟踪**：每 30 秒在后台检查 Endpoint 的实际解析结果，DDNS 或 IP4P 映射变化后自动重建隧道；查询失败时保留当前隧道。
- **游戏内重新连接**：会话菜单新增“重新连接”和“重建 WireGuard 并重新连接”，用于处理锁屏后画面冻结或隧道更新后的串流恢复。
- **保持原有用法**：普通 IPv4、IPv6、域名的 `host:port` Endpoint 处理逻辑不变；省略端口的普通地址仍使用默认端口 `51820`。
- **自动测试与发布**：增加 Endpoint、DNS 报文及 IP4P 解码测试；GitHub Actions 自动同步上游、运行测试、构建 NRO 并发布 Release。

## WireGuard IP4P 使用说明

配置文件位于 Switch TF 卡的 `/switch/akira/wg0.conf`。在 `[Peer]` 中填写**不带端口**的 IP4P 域名：

```ini
[Peer]
PublicKey = <你的对端公钥>
AllowedIPs = 0.0.0.0/0, ::/0
Endpoint = ip4p.example.com
PersistentKeepalive = 30
```

该域名的 AAAA 记录必须是 NATMap 发布的 IP4P 地址。例如：

```ini
Endpoint = 2001::0355:0101:0101
```

上面的字面量表示 `1.1.1.1:853`。也可以把同样的值放进域名的 AAAA 记录，再在 `Endpoint` 中填写域名。

> **不要给 IP4P 域名追加端口。** `Endpoint = ip4p.example.com:51820` 会被当作普通 WireGuard Endpoint，不会查询 AAAA，也不会从 IP4P 数据提取端口。

普通 WireGuard 服务器继续使用原来的 `host:port` 格式。IP4P 只负责发现公网地址和端口，不会代替 WireGuard 配置中的密钥、AllowedIPs 等其他项目。

## 连接与恢复

- 在首页的 **WireGuard** 区域查看当前 Wi-Fi、连接或断开，也可以继续使用原设置页入口。
- 在 **设置 → 网络 → WireGuard 绕过 Wi-Fi（SSID）** 输入一个准确的 Wi-Fi 名称：该网络会自动断开 WireGuard，且不提供手动连接按钮；首次进入或切换到其他 SSID 时自动连接。
- SSID 按原始字节精确匹配并区分大小写。留空可关闭按 SSID 自动连接；修改或清除设置后，当前网络若不再被排除，会自动恢复。
- 已启用 WireGuard 时，锁屏恢复、Wi-Fi 重新连接或节点切换会自动重建隧道。设置绕过项后，在同一非绕过 SSID 内手动断开会保持断开，切换到其他 SSID 才重新自动连接；未设置绕过项时保持原有的手动连接行为。
- 每 30 秒检查一次 DDNS/IP4P 解析结果；变化后自动重建隧道。DNS 暂时失败不会主动断开现有连接。
- 游戏中打开会话菜单：**重新连接**仅重建串流；**重建 WireGuard 并重新连接**会先重建隧道，再重新连接当前主机。
- 自动重建 WireGuard 不会强制结束当前串流。如果锁屏后画面仍冻结，请在游戏会话菜单中手动选择上述重连方式。

## 版本号与自动发布

版本标签采用 **`v<上游版本>-ip4p.<修订号>`**，例如 `v1.0.5-ip4p.1`：

- `1.0.5`：构建时对应的上游 Akira 版本。
- `ip4p.1`：此分支在该上游版本上的第 1 个发布修订。

上游提交、NRO 大小和 SHA-256 会写在对应的 Release 正文，标签不再混入难以阅读的提交哈希。相同上游与自动化内容重复运行不会重复发版；上游或 IP4P 内容变化时会递增修订号，并将新版本设为 **Latest**。每天 02:17 UTC（北京时间 10:17）自动拉取最新上游，将“上游源码＋IP4P 补丁”的实际内容提交回 `master`，再运行测试、构建和发布，因此仓库主线也会持续同步，而不只是构建临时目录同步。同步时保留本仓库的 `.github/workflows`，避免上游 CI 改动破坏自动发布或超出 Actions 令牌权限。也可以手动运行 `Build akira-ip4p release` 工作流。

---

## 上游 Akira 项目

Akira is a hombrew application built with xfangfang's fork of [borealis](https://github.com/xfangfang/borealis) that utilises a forked variant of [chiaki-ng](https://github.com/streetpea/chiaki-ng) on the Nintendo Switch.

## Maintainers
xlanor, kkwong

## Disclaimer
This project is not endorsed or certified by Sony Interactive Entertainment LLC. This project is free and open-source, and licensed under the same license as the core library it uses, chiaki-ng.

## Read the documentation

Please read the docs at [chiaki-ng.github.io/akira](https://chiaki-ng.github.io/akira)

## Issues

Akira is a personal project developed for myself primarily as the main user. Please don't come in and treat me like your personal slave, because I'm getting very tired of debugging people's networks with almost no information at all other than "this doesnt work". If I had a crystal ball, I would use it to win the Euromillions.

I am present on chiaki-ng discord's switch-support channel, where StreetPea has graciously allowed me to seed akira amongst existing chiaki-ng users. 

I will not respond to direct pings, please try to use the search button and/or [read the docs](https://chiaki-ng.github.io/akira) first and then post a message with details of what you've tried. 

I'd also love to hear if you're using this application and it works well for you.

If you find a bug or have a feature request, please help out and open a PR with the fix/implemented feature. 

## Features

- **Basic remote play over an external network.** Same caveats as chiaki-ng, PSPlay, PSPortal, and the rest: you have to punch through to PSN for initiation. 
- **Multiple PSN profiles**
- **Select bitrate.**
- **Hidden menu** (think unlocking developer settings on Android) to raise the bitrate cap to 30k. You *request* a bitrate. The PS5 may or may not give it to you. It's not constant-bitrate encoding.
- Gyro support and reset including the ability to pick which controller drives gyro (default left)
- After many nights debugging with kkwong, input latency is comparable with running android on your switch.
- Switch away from mbedTLS to libnx crypto
- Stream debug menu with stats
- Stream disconnection ability
- **Fully supported in-app wireguard.** (No tailscale support will be forthcoming, stop asking)
- **Fully Remappble input bindings**
- Ability to sleep the console on exit
- **FSR 1.0** with configurable filters
- Trophy page support
- Auto-registration over PSN, requires holepunching.
- Cross-subnet discovery (swept by unicast)
- AIA chain repair (when encountering a PSN node with only leaf TLS certs)

## How to get started
Please read the docs at [chiaki-ng.github.io/akira](https://chiaki-ng.github.io/akira)

## Screenshots

<p align="center" width="100%">
  <img src="readme/hosts.jpg" width="49%" alt="Akira home screen: a manually added PS5 in standby, a PSN Remote Play console marked ready, an Add Console tile, and the signed-in PSN profile in the corner">
  <img src="readme/add_host_manual.jpg" width="49%" alt="Add Host screen with console name, IP address and console type fields, for adding a console by hand">
</p>

<p align="center" width="100%">
  <img src="readme/trophy.jpg" width="49%" alt="Trophy overview with account trophy level, platinum, gold, silver and bronze totals, and per-game cards showing playtime and completion">
  <img src="readme/detailed_trophy.jpg" width="49%" alt="Per-game trophy list with earned versus available counts, completion percentage, and each trophy's grade and rarity">
</p>

<p align="center" width="100%">
  <img src="readme/new_settings.jpg" width="49%" alt="Tabbed settings screen on the Account tab, showing the linked PSN profile with trophy counts, a show trophy page toggle, the companion port and a pair with companion app button">
  <img src="readme/pairing_screen.jpg" width="49%" alt="Pair with Companion screen showing a four digit code, the console IP and port, and a refresh countdown while it waits for the computer">
</p>
<p align="center" width="100%">
  <img src="readme/remappable.jpg" width="70%" alt="Button mapping screen with a DualSense diagram beside every PlayStation button and its assigned Switch button">
</p>

<p align="center" width="100%">
  <img src="readme/akira_ingame_ac_odyssey_20260915.jpg" width="49%" alt="Akira streaming Assassin's Creed Odyssey with the in-game stats overlay">
  <img src="readme/akira_ingame_hogwarts_1_20260915.jpg" width="49%" alt="Akira streaming Hogwarts Legacy while flying toward the castle">
</p>

<p align="center" width="100%">
  <img src="readme/akira_ingame_hogwarts_2_20260915.jpg" width="49%" alt="Akira streaming Hogwarts Legacy above Hogwarts castle">
  <img src="readme/akira_ingame_spiderman_20260915.jpg" width="49%" alt="Akira streaming Marvel's Spider-Man 2 over Greenwich">
</p>

<p align="center">
And some horribly compressed encodes to fit < 10mb:
</p>

<p align="center" width="100%">
<video src="https://github.com/user-attachments/assets/13bff761-42a8-43d6-901c-4aca7dbc26f0" width="80%" controls></video>
</p>

---

This software was built with reference/code from:

- [Streetpea](https://github.com/streetpea/chiaki-ng) the original chiaki-ng code
- [Pylux](https://github.com/ForWard-Technologies-LLC/Pylux) for the PS Cloud Streaming implementation
- [moonlight-switch](https://github.com/XITRIX/Moonlight-Switch) XITRIX's deko3d renderer for moonlight for the deko3d bits
- [switchfin](https://github.com/dragonflylee/switchfin/blob/bbcf9037fc3b11a78f5e0b7489d9e776fff2d99c/scripts/switch/mpv/deko3d.patch#L371) The patches used by dragonflylee in switchfin
- [wiliwili](https://github.com/xfangfang/wiliwili) WiliWili for how to get started with this new borealis api.
- [duckstation](https://github.com/RSDuck/duckstation) Duckstation's uam fork for runtime shader compilation

## Credits
- [PS5 icons by Zacksly, please support him here:](https://zacksly.itch.io/ps5-button-icons-and-controls)
- [Switch icons by zacksly, please support him here:](https://itch.io/queue/c/1334295/designs-by-zacksly?game_id=885118&password=)
- [Florian Grill (PXPlay dev](https://streamingdv.github.io/psplay/index.html) for the reverse engineering of the PS Remote Play API
- [Streetpea](https://github.com/streetpea/chiaki-ng) for chiaki-ng and your tireless effort in maintaining this library.
- [moonlight-switch](https://github.com/XITRIX/Moonlight-Switch) for the deko3d rendering code that I based it off with some changes 
- [thestr4ng3r](https://git.sr.ht/~thestr4ng3r/chiaki) for the original chiaki
- [devkitpro](https://github.com/devkitPro) for the associated homebrew packages
- [yellows8](https://github.com/devkitPro/curl/commits/libnx-backend/) for the work on the libnx backend which I used and updated for curl 8.18.0
- [xfangfang](https://github.com/xfangfang), [dragonflylee](https://github.com/dragonflylee), and [XITRIX](https://github.com/XITRIX) for all the work on borealis, moonlight, wiliwili, and switchfin which have made developing homebrew a much smoother experience due to all the examples avaliable.
- [kkwong](https://git.sr.ht/~kkwong/chiaki) for the initial hwacel and rumble patches
- H0neyBadger for the initial switch port, as well as all switch/chiaki contributors especially Egoistically and kkwong
- [QR Code generator](https://github.com/nayuki/QR-Code-generator) by Project Nayuki for the PS Store QR codes, vendored in.
- [micro-ecc](https://github.com/kmackay/micro-ecc) for the ECDH implementation that was vendored in.
- [vecteezy](https://www.vecteezy.com/vector-art/67445984-adorable-capybara-illustration-enjoying-a-drink) for the capybara logo.
