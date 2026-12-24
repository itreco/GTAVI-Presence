<div align="center">

# GTAVI Presence

**Discord Rich Presence for Grand Theft Auto VI**

[**Download V2**](https://github.com/itreco/GTAVI-Presence/releases/latest/download/GTAVIPresenceNI.asi) · [Release notes](https://github.com/itreco/GTAVI-Presence/releases/latest)

</div>

Show what you’re doing in Grand Theft Auto VI on Discord. V2 shows your activity, location and wanted stars. The previews show the version without character portraits.

![Example Discord cards for Jason at the shooting range and Lucia flying over Vice City](preview/v2.png)

![Store robbery and police pursuit with wanted stars](preview/robbery-pursuit.png)

### Install

1. Close the game. Remove `RecoPresence.asi` if you still have it.
2. Choose **one** file. Use **GTAVIPresenceNI.asi** for the look shown above or **GTAVIPresence.asi** for character portraits. Keep only one version in the `mods` folder beside `vodka.exe`.
3. Open Discord desktop and launch the game with native mods enabled.

Windows x64 · VODKA · GTA VI build 1.0.2.1<br>
No ViceHook, VISE, Kerosene or configuration file required.

### Activity examples

| Activity | Second line |
| :--- | :--- |
| Shooting Range \| Target Practice | Vice City \| Playing as Jason |
| Aviation \| Flying over Vice City | Maverick \| Playing as Lucia |
| Gym \| Working Out | Tequesta \| Playing as Jason |
| Bar \| Playing Pool | Salton \| Playing as Lucia |
| Mini Golf \| Playing a Round | Gatorland \| Playing as Jason |
| Competing in a Street Race | Sugoi \| Balsero |
| Boating \| Cruising the Coast | Dinghy \| Ocean Beach |
| Police Pursuit with Lucia ☆☆☆ | Sugoi \| Ocean Beach |
| Robbing a Store ☆☆ | Tequesta \| With Jason |

<details>
<summary>Visibility and accuracy</summary>

Discord can show chapter and mission titles, which may reveal spoilers. Area names are approximate. Some activities or robberies can be missed, particularly during transitions. Wanted stars can remain visible while police are searching.

If nothing appears, check Activity Privacy in Discord. To uninstall, close the game and remove `GTAVIPresence.asi`.

</details>

<details>
<summary>Build and credits</summary>

Run `src\build.cmd` with Visual Studio 2026 C++ Build Tools and the Windows SDK installed. The build runs local game-state and Discord simulations.

[Data credits](DATA-CREDITS.txt) · [ViceHook credits](VICEHOOK-LICENSE.txt) · [Native references](https://github.com/ragetools/vi-natives)

</details>

---

**Created by Reco** · More updates coming soon

<sub>Unofficial fan project. Grand Theft Auto VI and its artwork belong to Rockstar Games.</sub>
