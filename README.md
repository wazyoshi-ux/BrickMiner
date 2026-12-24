# Gold Miner · 黄金矿工

面向 TrimUI Brick / NextUI（tg5040）的独立黄金矿工游戏。采用 C99、SDL2 和程序绘制的像素素材，附带原创合成音乐及音效。无需额外下载游戏素材。

## 玩法

钩子会自动摆动。瞄准后发射，抓到物品后自动回收。重量越大，回收越慢。金块、宝石和钱袋可以赚取金额，石头价值较低，TNT 会引爆附近物品。回收途中可以消耗一枚炸药丢弃当前物品。

在倒计时结束前达到目标金额即可过关，之后进入商店并开启下一关。关卡无限推进。前十关目标金额从 650 逐步提升至 1730，之后保持稳定。地图资源从 19 件逐步减少至 14 件。顶部始终有可瞄准的高价值矿物。如果炸药消耗导致保底矿物不足，系统会补充可达的矿物。

金矿和石头各有五档大小，大小影响重量和回收速度。大金矿和大石头较少出现。每张地图随机生成 0–8 颗钻石，单颗价值 450–800。蓝钻呈经典钻形，红钻呈六边形，绿钻呈八边形，紫钻呈菱形尖梭状，各有独立切面。骨头和骷髅没有收益，钩到后会占用回收时间。生成地图时会为四处金矿预留清晰的钩取路线。

顶部字段固定在各自的位置，标签与数值使用不同颜色。使用炸药丢弃物品时，爆炸发生在物品随钩爪移动后的屏幕位置。

商店每枚 TNT 售价 1000，最多携带 9 枚，可在回收途中按 B 使用。

力量每次升级花费 2000，最多升级 10 次，效果持续到本局结束。时间补给每次花费 1500，为下一关增加 5 秒，每关最多购买 10 次。

钩爪随摆动方向旋转，摆幅扩大至左右约 82 度，抓取物会贴着钩爪方向显示。钩爪回收时会播放音量柔和、音调较低的循环拉绳声，回到顶部后停止。发射、空钩回收和负重回收均已减速。商店可购买回收力量、炸药或下一关额外时间。游戏内将关卡、目标、已赚、剩余时间、累计得分和炸药数量完整铺在顶部一行。得分按实际采集收入计算，购买补给不会扣除得分。最高得分和音频设置保存在本地，并在标题及结束画面显示最高分。

| 操作 | TrimUI Brick | 键盘 |
| --- | --- | --- |
| 菜单选择 | 上 / 下 | ↑ / ↓ 或 W / S |
| 发射 / 确认 | A | Enter / 空格 |
| 使用炸药 / 返回 | B | X / B |
| 暂停 / 返回 | Start / Menu | Esc / P |
| 退出桌面版 | 标题菜单 Exit | Q |

## 浏览器试玩

解压源码后双击 `preview.html`。试玩版使用独立的 JavaScript 规则实现，画面和玩法与掌机版接近。点击按钮或按键后浏览器才会播放声音。浏览器最高分保存在本地存储中。

## 在 GitHub 编译

1. 新建仓库，把本项目**内部**的文件和文件夹上传到仓库根目录。根目录应直接包含 `Makefile`、`src`、`assets`、`pak` 和 `.github`。
2. 确认存在 `.github/workflows/build-nextui.yml`。如果网页上传时漏掉了隐藏目录，可在 GitHub 的 Add file → Create new file 中输入这个完整路径，再粘贴项目内同名文件的内容并提交。
3. 打开 Actions → Build Gold Miner NextUI，选择最新一次绿色成功的运行。也可以使用 Run workflow 手动触发。
4. 在运行详情底部的 Artifacts 下载 `GoldMiner-NextUI`。解压下载文件，再解压里面的 `GoldMiner-NextUI.zip`。
5. 将完整的 `Brick Miner.pak` 文件夹复制到 SD 卡的 `Tools/tg5040/`，替换已有同名文件夹。安全弹出 SD 卡后，在 NextUI 的 Tools 中启动。

GitHub Actions 会运行规则与素材测试、桌面 SDL 冒烟测试，再使用 tg5040 工具链交叉编译。若要发布 Release，可把 Actions 产出的 `GoldMiner-NextUI.zip` 作为 Release 附件上传。发行包内含可执行文件、启动脚本和声音素材。

## 本地开发

Linux / macOS 安装 C 编译器、Make、pkg-config 和 SDL2 开发库后运行

```sh
make test
make desktop
./build/gold-miner
```

安装 Node.js 后可用 `make test-assets` 检查音频和浏览器规则，用 `make assets` 重新生成 WAV。Windows 可使用配置好 SDL2 的 MSYS2。安装并启动 Docker Desktop 后，也可在 PowerShell 运行 `./scripts/build-nextui.ps1`，输出位于 `build/Brick Miner.pak`。

## 文件结构

- `src/mine.c` 和 `src/mine.h` 保存与渲染分离的游戏规则。
- `src/visual.c` 和 `src/font.h` 负责像素画、界面和粒子。
- `src/audio.c` 混合音乐与音效，WAV 位于 `assets/sounds/`。
- `pak/launch.sh` 启动 NextUI 版本。
- `preview.html`、`preview-core.js` 和 `preview.js` 提供浏览器试玩。

实际掌机运行效果仍需在 TrimUI Brick 上验证。若启动失败，请检查 NextUI 日志目录中的 `Gold Miner.txt`。
