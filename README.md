# TimeSplitters: Future Perfect for Meta Quest 3

An experimental standalone VR port of the original US Xbox game. The game code is statically recompiled to ARM64 and runs directly on Quest 3 with Vulkan and OpenXR.

## Latest alpha — 0.3.111-xr

This update fixes stereo HUD rendering in Arcade and the campaign camera inset.
It adds head-tracked spatial audio, tracked optics for the Pistol 9mm and LX-18,
and first-person melee with controller swings. Weapon alignment has been
updated in both hands, and dual-wield shot audio follows the hand that fired.

Host tests and release APK checks passed. The HUD fix and Arcade dual-wield
audio were confirmed in separate Quest 3 test builds. Final APK gameplay,
motion-controlled melee, and sustained performance still need headset checks.

Quest 3 is the testing target. Quest 2 and Quest 3S compatibility is unverified;
a Quest 2 user reported a black screen after selecting Play.

## What's playable

- Stereoscopic first-person gameplay with 6DoF head tracking. Menus and selected scenes appear on a virtual screen.
- Touch Plus tracking for hands, first-person weapons and aiming, including supported dual-wield weapons. Movement follows your head direction, and turning can be smooth or stepped.
- Wrist-mounted SmartLink with a map and the original beam effect rendered per eye. Selected story effects also render per eye.
- The Story menu, profile creation and reload, the first mission and scenes in later missions have been exercised on Quest 3 in development builds.

XMV videos are skipped. Some effects and later missions still need checks on the headset. See the [test history and open issues](docs/port-status.md).

## Install a release APK

Download `timesplitters-quest3-release.apk` from [GitHub Releases](https://github.com/Yurgil/timesplitters-future-perfect-quest3/releases). You can also [build the release profile locally](docs/build.md).

1. Enable Developer Mode on your Quest 3, connect it over USB and accept the USB debugging prompt. Install Android Platform Tools and run `adb devices` to check the connection. [Meta's sideloading guide](https://developers.meta.com/vr/essentials/quick-start/)
2. Install the APK and open **TimeSplitters Quest** once to initialize storage. Use your own supported **US Xbox** copy, title ID `45410066`.

   ```sh
   adb install -r timesplitters-quest3-release.apk
   ```

3. Choose either an ISO or an already extracted game folder using the instructions below.

### Option 1 — Import an ISO

Copy your ISO directly into `/sdcard/Android/data/org.tsfp.quest/files/` for the release app.

```sh
QUEST_FILES=/sdcard/Android/data/org.tsfp.quest/files
adb shell mkdir -p "$QUEST_FILES"
adb push "/path/to/your/game.iso" "$QUEST_FILES/"
```

The app may display `/storage/emulated/0/Android/data/org.tsfp.quest/files/`. On the tested Quest 3, `/sdcard` resolves to `/storage/emulated/0`, so both spellings refer to the same storage. Preserve the capital **A** in `Android`. For **Fresh Install**, substitute `org.tsfp.quest.cleaninstall` for the package name.

Reopen the app under **Unknown Sources** or select **Refresh**, then select **Import** beside the ISO. The app checks the executable revision and free storage before extracting the game. Keep room for both the ISO and about 4 GB of extracted files. Import starts when you select **Import**. You can cancel it and retry. When it finishes, select **Play TimeSplitters**.

### Option 2 — Copy an extracted game folder

Copy the extracted game folder to the headset as `game`. It must contain `default.xbe`, `pak/` and `xmv/` directly at its top level. The required layout is shown below.

```text
Android/data/org.tsfp.quest/files/game/
├── default.xbe
├── pak/
└── xmv/
```

You can also copy these items into an existing `game` folder using ADB.

```sh
GAME_DIR="/path/to/extracted/game"
QUEST_GAME=/sdcard/Android/data/org.tsfp.quest/files/game
adb shell mkdir -p "$QUEST_GAME"
adb push "$GAME_DIR/default.xbe" "$GAME_DIR/pak" "$GAME_DIR/xmv" "$QUEST_GAME/"
```

Reopen the app or select **Refresh** to use the copied game files. For a first check, choose `Story → 2401 — Time to Split → Normal`. Later launches open the game directly.

For the separate **Fresh Install** test app, use `org.tsfp.quest.cleaninstall` in these paths. Files extracted by the in-app ISO importer are stored in that app's private storage.

Android accepts in-place updates signed by the same key. Back up your profile before switching to a build signed by a different key. Uninstalling removes the app's saves and app-specific game directory.

## Touch Plus controls

| Input | In immersive gameplay |
| --- | --- |
| Head movement | Look and lean |
| Left stick | On foot: move relative to where you are looking. See vehicle controls below. |
| Right stick left/right | Turn smoothly or snap by 30°, 45°, or 60° |
| Right stick up/down | On foot: next/previous weapon, one step per flick. In supported vehicles: vertical aiming. |
| Tracked controllers | Aim held weapons |
| Right stick click | Toggle tracked scope aim. A pistol lens is only visible with its optic fitted. |
| Swing a held gun through a nearby opponent | Use the game's melee attack. Either hand works when dual wielding. |
| Swing the baseball bat through a nearby opponent | Use the game's bat attack. Slow the hand between swings. |
| Right trigger | Fire the held weapon (Xbox RT). Disabled for the baseball bat in immersive play. |
| Left trigger | On foot: hold to ready a grenade and show its trajectory; release to throw (Xbox LT) |
| Right **B** | Reload (Xbox **X**) |
| Left **X** | Change grenade type. With a lens open, step down on rifles or cycle zoom on pistols. |
| Left **Y** | Change the current weapon's function, including fitting or removing a pistol optic. With a rifle lens open, step up one zoom level. |
| Right **A** | Xbox **A** |
| Left / right Grip | Xbox left / right shoulder inputs |
| Left **Menu** (☰) | Pause / Xbox Start |
| Hold both stick clicks for two seconds | Calibrate the tracked hands |

With Mag-Charger equipped, left **Y** toggles its vision mode.

### Throwing grenades

1. Press left **X** to select an available grenade type. Close any open optic first so X selects grenades instead of changing zoom.
2. Hold the **left trigger** and point the **left controller** toward the target. The dotted stereo trajectory starts at your left hand and ends at the predicted first contact.
3. **Release the left trigger to throw.** The game keeps its original grenade timing and flight parameters; aim with the controller while holding the trigger.

The preview is available in first-person VR when the selected grenade has ammo and the left controller is tracked. It shows the initial flight to the first contact.

### Vehicles, turrets and the minecart

| Situation | Movement and aiming |
| --- | --- |
| Tank / tracked-vehicle driver | Use the **left stick** to drive in the vehicle's directions and the **right stick** for the vehicle's original view/aim controls. |
| Vehicle gunner / mounted turret | Use the **right stick left/right and up/down** to aim the mounted gun. |
| Battle Mech / final Machine Wars cockpit | Use the **right stick** to aim horizontally and vertically. The game applies its sensitivity, inversion and turn limits. Movement uses the seat's original controls where available. |
| Catacombs minecart | Use **right stick left/right** to look around, with Smooth/Snap and Snap Angle from **VR Options**. Aim your hand-held weapon with its tracked controller. The ride follows the original scripted route. |

Use the **right trigger** to fire. The **left trigger** retains the vehicle's original secondary-fire action where one is available. Mounted weapons follow the right stick; hand-held weapons in the minecart follow the tracked controllers.

Press left **Y** to leave a turret or an ordinary vehicle seat when the game allows it. Scripted rides and cockpits follow the game's exit sequence. At a mounted gun or gunner seat, left **X** performs the gun's original contextual action (Xbox B).

In menus and on the virtual screen, the face buttons and sticks keep their original Xbox mappings. Hold both Grips and move the left stick to use the D-pad there.

Raise the optic into view and click the right stick. The lens moves with the weapon and shows the same magnified image to both eyes. The world around it stays in stereo. Removing a pistol optic hides the lens until you refit it or turn aim off. Switching weapons, opening a menu, or losing controller tracking turns aim off.

Use a single weapon in an Arcade match with a custom weapon set for a repeatable check. Move your head and wrist with the lens open. Check that the image stays inside the rear optic rim, only that area magnifies, and the view never changes to a flat scope screen.

| Weapon | Mode | In-game check |
| --- | --- | --- |
| Pistol 9mm | Alternate, with silencer and optic | Click the right stick in primary mode and check that no lens opens. Press Y to fit the attachment and see the lens appear. Press X to cycle zoom. Press Y to remove the optic and check that the lens disappears. Press Y again and check that the lens returns without another stick click. |
| LX-18 | Alternate, with silencer and optic | Repeat the same sequence. Check that the lens follows the smaller, offset LX-18 optic and does not use the Pistol 9mm position. |
| Vintage Rifle | Fixed optic | Click the right stick, step up/down with Y/X, and click again to close. Also check the water-tower pickup in The Russian Connection, which uses the Sniper Rifle housing. |
| Sniper Rifle | Fixed optic | Repeat the rifle check, including switching away with the lens open and returning. |
| Sci-Fi Sniper Rifle (Future Sniper) | Fixed optic | Repeat the rifle check and verify the existing scope position in Time to Split. |

The Kruger 9mm's silencer does not include an optical scope. Mag-Charger's alternate vision mode is separate and keeps its existing behavior.

For the campaign check, start **The Russian Connection** and wait until Tipper hands over the Pistol 9mm and control returns. If the optic is already fitted, click the right stick without pressing Y. Otherwise fit the attachment with Y first. With aim on, remove and refit it with Y and check that the lens disappears and returns without another stick click.

Open **Settings → VR Options** from the main menu or **Options → VR Options** while paused. **Turn Type** defaults to **Smooth**. Select **Snap** to show **Snap Angle**. Changes apply immediately and are saved between launches.

| VR option | Values |
| --- | --- |
| **Turn Type** | **Smooth** or **Snap** |
| **Snap Angle** | **30 degrees**, **45 degrees**, or **60 degrees**, shown when **Snap** is selected |

For a one-launch snap-turn override, stop the app and restart it with ADB.

```sh
adb shell am force-stop org.tsfp.quest
adb shell am start -n org.tsfp.quest/.XrActivity --ez snap_turn true
```

You can also pass `--ei xr_msaa 1` or `--ei xr_anisotropy 1` at startup. The defaults are 2× MSAA and 4× anisotropic filtering.

## Build from source

The [build guide](docs/build.md) covers the pinned Apple Silicon toolchain, game-code generation, release signing and APK validation. The release profile optimizes the generated game code, strips native debug information and disables the port's capture, profiling and file logging.

The shared OpenXR helpers are included as the pinned `external/RecompVR` Git
submodule. Clone with `--recurse-submodules`, or run
`git submodule update --init --recursive external/RecompVR` in an existing
checkout. See the build guide for development overrides.

On the project Mac, connect Kingston before building. The [storage layout](docs/build.md#local-storage-on-kingston) lists the data paths and their checkout links.

## License and credits

The original Quest port code and documentation are available under [GPL-3.0-only](LICENSE), subject to notices in individual files. The upstream [NOTICE](NOTICE) and [component licenses](LICENSES/README.md) cover separately licensed work.

**Special thanks to TheDoffman** and the [TimeSplitters: Future Perfect Recomp contributors](https://github.com/TheDoffman/timesplitters-future-perfect-pc). Their PC recompilation and shared runtime made this Quest fork possible. Thanks also to [nemonicicon and the ts3FPrecomp contributors](https://github.com/nemonicicon/ts3FPrecomp) and the [xboxrecomp contributors](https://github.com/sp00nz/xboxrecomp).

The shared [RecompVR helpers](https://github.com/Yurgil/RecompVR/tree/f59e9d7abc2c4697c6dae2b6b365b87b3d1603e8) use their own
[MIT license](https://github.com/Yurgil/RecompVR/blob/f59e9d7abc2c4697c6dae2b6b365b87b3d1603e8/LICENSE).

TimeSplitters: Future Perfect was developed by Free Radical Design and published by Electronic Arts. Rights in the original executable, translated game logic and assets remain with their respective rights holders. Generate the translated game code locally from your own supported dump.
