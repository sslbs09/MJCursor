# 从源码编译 MJCursor 10

本仓库提供 Windows 桌宠、GLB 导入与绑定、动作与渲染、界面及离线展示工具的源码。**构建需要 v10.0.0 发布包中的 `MJCursor.exe` 提供已打包的运行资源。** 仓库没有原始角色模型、贴图工程和参考视频。只想使用桌宠，请直接[下载 Windows 包](https://github.com/sslbs09/MJCursor/releases/download/v10.0.0/MJCursor-10.zip)。

## 编译和自检

本版验证环境为 Windows x64、PowerShell 7、MinGW-w64 GCC 13.1.0（x86_64 POSIX SEH）和 Python 3.13。确保 `g++` 与 `python` 在 PATH 中。运行使用 Direct3D 11。

下载 [MJCursor-10.zip](https://github.com/sslbs09/MJCursor/releases/download/v10.0.0/MJCursor-10.zip) 和 [SHA256SUMS.txt](https://github.com/sslbs09/MJCursor/releases/download/v10.0.0/SHA256SUMS.txt)，放在同一文件夹。以下命令在源码根目录执行，把第一行的路径改成下载目录。

```powershell
$Downloads = "$HOME\Downloads"
$Archive = Join-Path $Downloads 'MJCursor-10.zip'
$Expected = (Select-String -LiteralPath (Join-Path $Downloads 'SHA256SUMS.txt') -Pattern '  MJCursor-10\.zip$').Line.Split(' ')[0]
if ((Get-FileHash -LiteralPath $Archive -Algorithm SHA256).Hash -ne $Expected) { throw 'ZIP checksum mismatch' }
Expand-Archive -LiteralPath $Archive -DestinationPath .\temp\release
pwsh -NoProfile -File .\build.ps1 -Runtime .\temp\release\MJCursor.exe -Target all
```

`build.ps1` 会编译着色器、GLB 读取器与 Windows 主程序，随后运行 `--self-test`。成功时输出 `dist/MJCursor.exe` 的 SHA-256。编译时间、工具链和资源写入方式会影响可执行文件的哈希值。把示例复制到输出目录后就能试用。

```powershell
Copy-Item -Path .\temp\release\*.glb -Destination .\dist
.\dist\MJCursor.exe
```

- `-Target app` 是默认值，只生成应用、自检并复制教程和依赖许可。
- `-Target tools` 生成 `temp/cast.exe`、`temp/replay.exe` 和 `temp/rig_check.exe`，供离线渲染、跟随回放与绑定检查使用。
- `-Target all` 同时构建两组。请保留发布版程序，避免将它用作输出路径。

[资源链接脚本](../tools/link_resources.py) 会验证发布版 EXE 的 SHA-256，再用 Windows 数据文件模式读取图标和资源 100–114。着色器资源 115–121 来自本次构建。脚本不会启动输入的 EXE，也不会导出独立的角色模型。

## 验证 GLB 绑定

完成 `all` 构建后，下面用两个教学模型分别跑一帧 67 和一帧传球。输出中的 `binding 1` 是自动绑定，`binding 2` 是原骨骼映射，正常结果为 `bad 0`。

```powershell
foreach ($Name in '星航员.glb','星航员-已绑骨.glb') {
    @('160 -11 2 0 0.7', '160 1 2 0 1.3') | .\temp\rig_check.exe (Join-Path .\temp\release $Name) test
    if ($LASTEXITCODE) { throw "Rig test failed for $Name" }
}
```

需要重新生成练习用模型时，使用 Blender 后台进程在 `temp` 中导出。两个脚本会重置当前 Blender 场景，请使用单独的后台进程。

```powershell
blender --background --factory-startup --python src/rig_sample.py -- temp
blender --background --factory-startup --python src/sample_glb.py -- temp/薄荷号.glb
```

## 生成教程和展示

离线教程模板在 `src/guide_template.html`，界面图在 `docs/media`。运行 `python -B src/make_guide.py` 可重新生成带内嵌图片的 `docs/guide.html`。

视频工具另需可用的 `ffmpeg`（含 libx264）、Windows 微软雅黑与 Bahnschrift 字体，以及 Python 的 NumPy 和 Pillow。先构建 `-Target all`。

```powershell
python -m pip install numpy Pillow
python -B tools/showcase.py
python -B tools/overview.py
python -B tools/previews.py
```

前两条渲染脚本默认输出无声 MP4 到 `temp/videos`。若有自己可用的音频或视频，给两条命令都追加 `--sound "自己的音频文件路径"`。只有诛仙台段使用这段声音，原参考视频未放入仓库。`previews.py` 会更新 `docs/media` 里的五张动图。

展示通过程序的渲染器离线输出，MJ 的跟随使用模拟指针输入。标题、指针标记、进度线和操作提示由脚本合成，场景放大方便看动作。不会录制桌面或操作真实鼠标。

## 代码入口

| 位置 | 功能 |
| --- | --- |
| [host.cpp](../src/host.cpp) · [panel.h](../src/panel.h) | 程序生命周期、托盘、菜单和设置 |
| [follow.h](../src/follow.h) · [spider](../src/spider) | 指针跟随、移动速度、点击和蛛丝 |
| [stage.h](../src/stage.h) · [cast_rules.h](../src/cast_rules.h) | 单人和双人场景、角色组合 |
| [glb.cpp](../src/glb.cpp) · [auto_skin.h](../src/auto_skin.h) | 文件解析、骨骼映射和自动绑定 |
| [render.h](../src/render.h) · [shaders.cpp](../src/shaders.cpp) | Direct3D 绘制与着色器 |

[返回首页](../README.md)　·　[查看依赖与致谢](credits.md)
