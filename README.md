<div align="center">

# Reco Presence

**Discord Rich Presence for Grand Theft Auto VI**

Show your playtime, current mission and who you're playing as. When Jason and Lucia travel together, both names appear.

[**Download RecoPresence.asi**](https://github.com/itreco/RecoPresence/releases/latest/download/RecoPresence.asi) &nbsp; · &nbsp; [Releases](https://github.com/itreco/RecoPresence/releases)

</div>

---

### Install

1. Close the game and copy `RecoPresence.asi` into the `mods` folder beside `vodka.exe`.
2. Open Discord desktop and launch the game through VODKA.

Upgrading? Replace your existing `RecoPresence.asi`.

**One file.** No ViceHook, VISE or configuration needed. The plugin starts and stops with the game.

**Compatibility** · Windows x64 · VODKA with native mods enabled · GTA VI build 1.0.2.1

<details>
<summary>Troubleshooting and removal</summary>

Mission titles can contain spoilers. When the game lists several possible missions, you may see a general status instead. Companion detection uses shared vehicles and nearby partners.

If your status is hidden, check Discord’s **Activity Privacy** settings. Other game builds may not be detected.

To uninstall, close the game and remove `RecoPresence.asi`.

</details>

<details>
<summary>Build from source</summary>

Run `src\build.cmd` in an x64 Native Tools Command Prompt with Visual Studio 2026 C++ Build Tools and the Windows SDK. It builds the plugin and runs local tests with simulated game data and Discord messages.

Story data and layout references from [ViceHook](https://github.com/ACDevkit/vicehook/tree/larp-support) ([MIT notice](VICEHOOK-LICENSE.txt)). Player field references from [vi-natives](https://github.com/ragetools/vi-natives).

</details>

---

**Created by Reco** · More updates coming soon

<sub>Unofficial fan project. The VI logo belongs to Rockstar Games.</sub>
