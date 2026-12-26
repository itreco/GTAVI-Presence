<div align="center">

# GTAVI Presence

**Discord Rich Presence for Grand Theft Auto VI**

[**Download 3.0.1**](https://github.com/itreco/GTAVI-Presence/releases/latest/download/GTAVIPresence.asi) · [Release notes](https://github.com/itreco/GTAVI-Presence/releases/latest)

</div>

Share your activity, location and wanted level on Discord while playing Grand Theft Auto VI. Version 3.0.1 detects the game automatically on VODKA and LarpMoreBetter.

![Example Discord cards for Jason at the shooting range and Lucia flying over Vice City](preview/v2.png)

![Store robbery and police pursuit with wanted stars](preview/robbery-pursuit.png)

### In-game editor

Press **F12** or **Ctrl + P**. To change the shortcut, click **Settings → Open menu**, press your preferred key or combination and select **Apply changes**. Ctrl + P remains available.

![Activity editor](preview/editor.png)

Customise each activity, drag fields between lines and preview the result. Use **Shared**, **Jason** or **Lucia** for separate designs. **Show on Discord** controls the selected activity. Turning it off shows a generic status.

Choose an accent colour, paste a public HTTPS artwork URL or share designs through JSON presets. Exported presets include the active custom image URL. Use a link you are happy to share.

### Install

1. Close the game and remove any older Presence plugin from your launcher's `mods` folder.
2. Put `GTAVIPresence.asi` in that folder.
3. Open Discord desktop and launch the game with native mods enabled.

Windows x64 · GTA VI build 1.0.2.1 · VODKA and LarpMoreBetter<br>
No ViceHook, VISE, Kerosene or configuration file required.


### Activity examples

| Activity | Second line |
| :--- | :--- |
| Shooting Range \| Target Practice | Jason · Vice City |
| Police Pursuit ★ | Jason · On Foot · Ocean Beach |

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

