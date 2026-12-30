# MJ Universe · Desktop Pets

[简体中文](README.md) · **English**

Move your mouse slowly and MJ walks along with it. Speed up and he drops to all fours. Get far enough ahead and he might shoot a web and swing across your screen.

**[Download for Windows x64](https://github.com/sslbs09/MJCursor/releases/download/v10.0.0/MJCursor-10.zip)** · [85-second video tour](https://github.com/sslbs09/MJCursor/releases/download/v10.0.0/MJCursor-Tour.mp4) · [Release notes](https://github.com/sslbs09/MJCursor/releases/tag/v10.0.0) · [SHA-256 checksums](https://github.com/sslbs09/MJCursor/releases/download/v10.0.0/SHA256SUMS.txt)

[![MJ shoots a web, crawls after the pointer and swings in slow motion](docs/media/01-mj.gif)](https://github.com/sslbs09/MJCursor/releases/download/v10.0.0/01-mj.mp4)

## Get started

1. Extract the entire `MJCursor-10.zip` archive to a writable folder. Run `MJCursor.exe` and select **EN** in the top right.
2. Choose **MJ** on the left. Turn on **Click reactions** and **MJ web swinging**. Select **Outfit** to cycle through **Paper roll**, **Classic suit** and **School jacket**.
3. Press **Esc** or select **Back to tray**. Click an empty spot on your desktop to see MJ shoot a web. Try a double-click, then move the pointer quickly across the screen.

Click the system tray icon to reopen the menu. Closing the window sends your pet back to the desktop. Select **Quit app** to exit.

**Shuffle** rotates through seven pets. Select a portrait to keep a favorite on screen. A second pet may join in, with at most two on screen at once. Turn off **Occasional duos** to invite a partner only when you choose.

## Four more things to try

Click any preview to download the full MP4. The desktop app is silent. Only the Zhuxian Terrace video and its segment in the full tour use audio from the reference clip.

| [67 gesture · All seven pets](https://github.com/sslbs09/MJCursor/releases/download/v10.0.0/02-67.mp4) | [Za Kou Za Kou · Raccoon and Mie Jianguo](https://github.com/sslbs09/MJCursor/releases/download/v10.0.0/03-zakou.mp4) |
| --- | --- |
| [![Joker, MJ and Raccoon in the Star Scout outfit take turns doing the 67 gesture](docs/media/02-67.gif)](https://github.com/sslbs09/MJCursor/releases/download/v10.0.0/02-67.mp4) | [![Raccoon shakes a leg and mouths the words in sync with the captions](docs/media/03-zakou.gif)](https://github.com/sslbs09/MJCursor/releases/download/v10.0.0/03-zakou.mp4) |
| Double-click in place, or choose **67 gesture**. Joker needs just one click. | Choose **Raccoon → Other duos → Za Kou Za Kou**. |
| **[Belly laugh · Solo or with a friend](https://github.com/sslbs09/MJCursor/releases/download/v10.0.0/04-laugh.mp4)** | **[Zhuxian Terrace · With audio](https://github.com/sslbs09/MJCursor/releases/download/v10.0.0/05-zhuxiantai.mp4)** |
| [![MJ laughs on his own, then doubles up laughing with Joker](docs/media/04-laugh.gif)](https://github.com/sslbs09/MJCursor/releases/download/v10.0.0/04-laugh.mp4) | [![Mie Jianguo takes the decks while Raccoon dances](docs/media/05-zhuxiantai.gif)](https://github.com/sslbs09/MJCursor/releases/download/v10.0.0/05-zhuxiantai.mp4) |
| Choose **Belly laugh** for a solo, or pick a partner under **Laugh together**. | Choose **Mie Jianguo** or **Raccoon**, then **Other duos → Zhuxian Terrace**. |

## Bring your own GLB

Choose **Import GLB** and try one of the three examples in the ZIP. The filenames below match the files on disk.

| File | What to look for |
| --- | --- |
| `星航员.glb` | An unrigged astronaut. Once **Auto-rigged** appears, try **67 gesture**, then **Other duos → Play catch**. |
| `星航员-已绑骨.glb` | The same astronaut with a skeleton. **Mapped rig** means the app is using the model’s existing joints and weights. |
| `薄荷号.glb` | A small robot that moves as one piece. Use **Rigid motion only** for props and other non-humanoid models. |

For best results, export an upright humanoid in an A-pose or T-pose as a single uncompressed GLB 2.0 file with embedded textures. Under **Rig and moves**, choose a motion template. The app uses its own animations and leaves your file unchanged.

**For the English guide**, select **Guide** in the app or open `guide.html` from the ZIP, then choose **中 / EN**. It covers Blender export, rigging and troubleshooting offline. The [illustrated tutorial](docs/tutorial.md) and video captions are in Chinese.

## Build from source

The repository includes the Windows app source, tutorials and demo scripts. Original character model projects, the reference video and personal settings are excluded. The build reuses packed resources from the official **v10.0.0** executable.

On Windows x64, install PowerShell 7, MinGW-w64 GCC and Python 3. Extract the [release ZIP](https://github.com/sslbs09/MJCursor/releases/download/v10.0.0/MJCursor-10.zip) into `temp\release` under the repository root, then run the following from that root.

```powershell
pwsh -NoProfile -File .\build.ps1 -Runtime .\temp\release\MJCursor.exe -Target all
```

The build runs a self-test and writes the app to `dist\MJCursor.exe`. See the [build guide in Chinese](docs/build.md) for resource linking, rig checks and demo rendering.

## Credits

This project is for learning and sharing only, with no commercial use. I made the character models. The rights to the characters and their designs belong to their respective owners.

Thanks to the creator of [Cat Cursor](https://www.catcursor.space/) for the inspiration, and to the open-source projects and contributors who helped make this possible. **Please support the original creators.**

> “Copyright? I go there all the time. I’m even a member.”

[Open-source dependencies and media credits (Chinese)](docs/credits.md)
