<div align="center">

# GTAVI Presence

**Discord Rich Presence for Grand Theft Auto VI**

Show your vehicle, area, story mission and playtime on Discord.

[**Download GTAVIPresence.asi**](https://github.com/itreco/GTAVI-Presence/releases/latest/download/GTAVIPresence.asi) &nbsp; · &nbsp; [Releases](https://github.com/itreco/GTAVI-Presence/releases)

</div>

---

### Preview

<p align="center">
  <img src="preview/on-foot.png" alt="Jason on foot in Key Lento" height="118">
  &nbsp;
  <img src="preview/driving.png" alt="Jason driving a Ganado (1970) in Key Lento with Spotify on" height="118">
</p>

<details>
<summary>Mission preview (contains a mission title)</summary>

<p align="center">
  <img src="preview/mission.png" alt="Lucia on the Day Release mission in Key Lento">
</p>

</details>

### Install

1. Close the game. If you're upgrading from Reco Presence, remove `RecoPresence.asi` first.
2. Copy `GTAVIPresence.asi` into the `mods` folder beside `vodka.exe`.
3. Open Discord desktop and launch the game through VODKA.

**One file.** No ViceHook, Kerosene, VISE or configuration required.

Windows x64 · VODKA with native mods enabled · GTA VI build 1.0.2.1

<details>
<summary>What appears on Discord?</summary>

On foot, the status shows your approximate area. In a vehicle it can also show the model and whether you're driving or riding along. Story missions take the first line when detected. Mission titles may reveal spoilers.

Area names are estimated from mapped landmarks. Borders and remote areas can be inaccurate. Only the area label is shared with Discord. Coordinates stay local.

Check Activity Privacy in Discord if your status is hidden. To uninstall, close the game and remove `GTAVIPresence.asi`.

</details>

<details>
<summary>Build and credits</summary>

Run `src\build.cmd` from an x64 Visual Studio 2026 C++ developer prompt with the Windows SDK installed. The build runs local game-state and Discord simulations.

[Vehicle and map credits](DATA-CREDITS.txt) · [ViceHook story data and layout credits](VICEHOOK-LICENSE.txt) · [Native references](https://github.com/ragetools/vi-natives)

</details>

---

**Created by Reco** · More updates coming soon

<sub>Unofficial fan project. The VI logo belongs to Rockstar Games.</sub>
