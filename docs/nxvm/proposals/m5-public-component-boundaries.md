# M5 Td S211 一级组件职责设计

仅供评审，未实施。范围按用户最后澄清限定为一级组件归属和分发边界。SoftPC 同源五组十目录按外部固定契约处理，只保留 x86-ibmpc 整包对齐命名，不设计这些组件的内部整改。App 是消费者，本文不安排 App 内部优化。

## 推荐结构

现有 9 个一级公共组件，建议调整为 **10 个**。五组同源包、三个 CPU 包、两个 PC 包。关键是把 PC 设备与传统应用组装分开。

|当前|建议|一级所有权|
|---|---|---|
|lib、kvm、emulator、x86-debug|原名原职责|保持 SoftPC 对应 src/test 对称，不改内部|
|x86-ibmpc/product|ibmpc-product|按 SoftPC 平移，去掉重复 product 层。Entry、Command、Hotkey 仍属同一产品契约|
|x86-core-base|保留|两后端共享 CPU、端口、存储、时钟和机器契约，板使用中立接口|
|x86-core-soft|保留|软件 CPU、FPU 与执行实现。MyRaidenII 要它而不需要 PC 板|
|x86-core-whp|保留|专用 Windows 执行后端。RunOS 正式版要它而不需要 Soft|
|x86-nxvm 的 chips、board-*、firmware|ibmpc-hardware|设备协议、总线、板组装、时序、固件模板。具体固件与机型选择留 App|
|x86-nxvm/machine 的三组转换|ibmpc-hardware/adapter|独立可选目标，供五机型与 RunOS 使用，核心不能反向依赖 KVM|
|x86-nxvm/machine 其余代码与 media|app-pc-common/machine|传统五机型的运行、介质、Emulator Machine 接入|
|x86-nxvm/product|app-pc-common/product|传统五机型的启动、INI、执行选择、扩展及组装，调用 ibmpc-product|

## 为什么这样拆

- **ibmpc-hardware 优于 x86-hardware**。MyRaidenII 也是 x86，却用自己的街机板。PC 芯片、XT/AT 总线、8042 和 VGA 不属于所有 x86 机器。不要合并 CPU 三包。Base 提供契约，Soft 与 WHP 按最终 EXE 二选一，继续保留 trace 和 PGO 构建差别。
- **app-pc-common 优于 app-common**。去掉转换后，剩下 3,814 行机器与介质、887 行产品代码只被五个传统 PC App 使用。RunOS 自有驱动、执行与电源策略，MyNES 与 MyRaidenII 也不需要这 4,701 行。叫 app-common 会误示这是八个 App 的通用入口。
- **ibmpc-product 与 app-pc-common/product 分开**。前者是两仓共同的 PC 产品入口与交互契约，后者是 NXVM 五机型如何提供机器、配置和扩展。不能把后者放入 SoftPC 同源包，也不能把 INI 下沉到基础层。
- **保留包内目标粒度**。现有 184 个 C/H 按物理行分为硬件核心 129 文件 25,274 行、转换 7 文件 457 行、传统机器与产品 48 文件 4,701 行。整包平移不会降低编译量。保留芯片、板、可选转换、Machine、Product 的独立目标，并把测试随实际依赖放置。

## 哪些情况值得再加一级

|选择|取得的收益|适用条件与代价|
|---|---|---|
|10 包，硬件含可选 Adapter，传统应用含 Machine|六个 PC 消费方共享转换，RunOS 不带传统 Machine|推荐。物理移除 KVM 后硬件核心仍须能配置和构建|
|11 包，独立 ibmpc-adapter|完全隔离 KVM 依赖|仅当硬件子目标无法独立分发或需单独版本。为 457 行另维护清单及独立测试|
|11 包，独立 ibmpc-machine|其他产品能只取 Machine|出现需要传统 Machine 却不需要传统产品策略的独立消费者再拆。当前先保证可只选 Machine|
|11 包，增加 app-common|可复用非 PC 应用机制|目前仅 NES 与 Raiden 的切片和路径处理部分重合，重复键、默认值、缺失媒体及错误策略有差异。暂缓|
|12 包，独立 Machine 再加 app-common|两种复用分别交付|两项触发条件都成立再选。现阶段增加两套 src/test、Manifest 与门禁|

把 Adapter 留在传统 Machine 会让 RunOS 取用外层包，放入 KVM 或 Emulator 则迫使通用组件认识 PC 协议。把产品放入名为 ibmpc-machine 的包也会模糊配置和运行框架的区别。

## 关键二级边界

1. 键盘物理键意图、鼠标坐标、Video 快照到 KVM 帧归 Adapter。扫描集、特殊键字节、重复、8042 翻译及 PS/2 报文归设备。保留原始注入。现有 keyboard_mapper、mouse_mapper、frame 与接口共 457 行。首轮只调整所有权，不与行为修改混批。
2. 板拥有 CPU 接线与硬件资源生命周期，Machine 拥有运行与媒体适配，Product 负责入口与配置。依赖方向为 Product 分别指向 Machine 和 ibmpc-product，Machine 指向硬件、CPU API 和 Emulator Machine。Machine 不能引用本包 Product。调试协议头是实际依赖，需明确声明。
3. 板内按组装 → AT/XT → 芯片组织。board-base 名称虽有 base，当前 board-support 依赖 AT，xt-binding 依赖 XT。保持按设备构建，分清 HDC 协议对象与端口绑定。测试中的 board-base/backend_contract_smoke.c 实际链接完整 Machine，应归机器组装验收。
4. WHP 直接使用 Windows Hypervisor SDK，当前与“只有 Lib 持有宿主实现”存在规则冲突。本次不改 Lib，也不默认批准例外。留待单独决定专用后端的允许范围。

## 消费矩阵

L/K/E 为 lib/kvm/emulator，B/S/W 为 x86-core-base/soft/whp，D 为 x86-debug，H 为硬件含转换，I 为 PC 产品，C 为 app-common，P 为传统机器与产品。H、P 现在同属 x86-nxvm，I 在 NXVM 仍是 x86-ibmpc。表同时给出建议的必要公共源码包集合。● 表示完整模式有生产路径，选表示按 EXE 二选一，热表示只用 Hotkey，测表示独立测试，空缺用短横。表不要求全选包中每个设备。直接头和传递链接另列。

|消费方|L|K|E|B|S|W|D|H|I|C|P|
|---|---|---|---|---|---|---|---|---|---|---|---|
|NXVM|●|●|●|●|选|选|●|●|●|-|●|
|My5160|●|●|●|●|●|-|●|●|●|-|●|
|My5170|●|●|●|●|●|-|●|●|●|-|●|
|MyPC110|●|●|●|●|选|选|●|●|●|-|●|
|MyOB300|●|●|●|●|选|选|●|●|●|-|●|
|RunOS|●|●|●|●|测|●|-|●|热|-|-|
|MyNES|●|●|●|-|-|-|-|-|-|-|-|
|MyRaidenII|●|●|●|●|●|-|-|-|-|-|-|
|SoftPC|●|●|●|-|-|-|●|-|●|-|-|
|NTVDM64 前端|●|●|-|-|-|-|-|-|-|-|-|

每个产品还需自有 App、入口、资源及本仓声明的构建工具。按现目录整包分发，五机型用 L K E B D x86-ibmpc x86-nxvm 和选定后端，RunOS 也要拿整个 x86-nxvm 和旧 keyboard 所在包。独立 CMake 还会拉入 Soft 和 Debug。MyNES 的最小集合为 L K E，MyRaidenII 增 B S。全仓配置枚举的其他目标不算产品原料。单独分发目前受顶层工程、目标别名、生成资源与测试支持约束，表中最小集合未在空目录实构。独立测试需另取相同所有者的 test、声明的夹具和后端。

### 逐 App 路径与链接

直接列按 App 自己的 C/H 字面包含统计，X 代表当前 x86-nxvm。末列为现存 Release 图中去重静态库/直接对象/涵盖源文件，软件 x86 与 x64 同数，斜杠组三数之后的 W 为另一个 EXE。链接器实际抽取哪些成员需 map 或 trace。GCC LTO 下无匹配的完整发布 map，不把所有归档成员算成存活代码。

|入口|直接头|调用、类型或注册证据|链接输入|
|---|---|---|---|
|NXVM|L D X|main.c:14 进入 x86_nxvm_product_run，默认 descriptor 校验，nxvm-machine 公开继承 Machine、Board 和 CPU API|43/1/149，W 41/1/144|
|My5160|L X B|main.c:8 与 XT plan，xt-binding、PPI、xtkeyboard、Xebec、CGA。共享库仍带 AT 依赖，不证明 XT 实际接了 8042|49/1/157|
|My5170|L X|main.c:8 与 5170 descriptor，WD1003、CGA、AT。S 经 machine 进入|45/1/152|
|MyPC110|L X B I|main.c:13–18 初始化并绑定 cards，VL82C420、CT VGA、RB5C396、UART、PCM、DSTN。软件版另有 model-cmos，W 走 service|49/1/171，W 46/1/165|
|MyOB300|L X B K|main.c:18–129 准备回调、CMOS、系统卡、电源热键，board 私有 CT VGA，entry 经 Machine/Product|43/2/153，W 41/2/148|
|RunOS|L X B K E I|product/main.c 调 emulator_product_run，controls.c 调 keyboard_handle_hotkey，session.c 创建 emulator_machine 并绑定 publisher，board/input.c 与 console.c 仅需三个转换头。自有 VHD、PCI、光驱、OHCI、SVGA、AT、ACPI、固件|S17 缓存 34/29/150，S11 同目标声明，未证成员逐一相同|
|MyNES|L K E|product/composition.c 注册 emulator_product_definition，状态回调重置输入。core → 自有 NES 执行，无 x86 库|19/1/69|
|MyRaidenII|L B K E|core/board.c 真正调用 neutral_create、bind_attachment、dma_memory_cycle，product/composition.c 调 emulator_product_run。自有街机板，无 IBM PC|21/1/94|
|SoftPC|L K E D I|app-softpc/product/main.c:17,47 调 ibmpc_product_run，自有 softpc-machine、XP 驱动、快照、RC、PCM/MIDI|x86 21/12/327，x64 仅有交付记录|
|NTVDM64|L K|ntcon-exe/frontend_session.c 绑定会话、热键、帧发布与 console broker，SharedKvm.cmake 对 ntcon.exe 和 14 个观察或测试程序直接传库|见下方 map，非整个仓库都链接 KVM|

NTVDM64 的 msvc-x86-release/worker 把 x64/frontend 的 ntcon.exe 与 map 作为输入。后者 map 可见 main、session_arguments、session_service、frontend_session、stub、console_grid 等应用对象，另有本地 RPC 和服务库。八个共享库实有成员如下，省略 .c.obj 和系统 CRT。

- kvm-session 的 session/hotkey，kvm-window 的 window/events/layout/worker/presentation/geometry/motion/render，kvm-console 的 console/worker，kvm-base 的 publisher/component/mailbox/input/frame_exchange/hotkey。
- console-broker 的 console，console 的 console/input/reader/output，window 的 component/geometry/presentation/mouse/input，base 的 sync/text/input。系统 user32、gdi32、bcrypt 不构成第三个公共包。


## 对齐与实施前提

SoftPC 已于 df57f709 平移，ef926776 后续调整符号。对照 a1eae342，NXVM 旧名映射后的五组十目录没有一组树对象完全相同。不能将整体同步视作纯路径替换。NTVDM64 与 NXVM 的 Lib/KVM 四目录树相同。未来同步必须固定已交付快照，外围适配，不在公共目录形成 NXVM 私有分支。

RunOS 现用 keyboard_handle_hotkey。目标是只消费 Hotkey。SoftPC 新版 hotkey.c 经 product.h、entry_interface.h 可引入 Debug 头，且独立配置会查找 Debug。矩阵中 RunOS 的 D 栏指正式产品链接，不能据此保证新包可在缺 Debug 源码时配置。把它列为导入前的外部兼容条件，本轮不整改同源包。

## 目标目录及依赖

下列每一行同时定义 src 与 test 所有者，花括号展开为平级目录。test 另列专有支持目录，不要求为纯类型空建测试。各 App 现有子树原地保留。独立包各有本地 CMake、Manifest、对外接口与同属测试。目标与符号按职责命名，外层持有内层值、句柄或契约，不向下传 App 总配置。

```
{src,test}/
  lib/{audio,base,console,console-broker,storage,types,window}
  kvm/{base,console,session,types,window}
  emulator/{control,machine,product,session}
  x86-core-base/{cpu,machine}
  x86-core-soft/{cpu,fpu,machine}
  x86-core-whp/
  x86-debug/{product,xasm32}
  ibmpc-hardware/
    chips/{ct-vga,dma8237,fdc8272,hdc,kbc8042,keyboard,optical,pic8259,pit825x}
    chips/{ppi8255,ps2mouse,rb5c396,rtc146818,svga,uart16550,video,vl82c420,xtkeyboard}
    board-base/
    board-at/
    board-xt/
    firmware/vbe/
    adapter/
  ibmpc-product/                     entry, command, hotkey 同级
  app-pc-common/
    machine/media/
    product/
  app-nxvm/
  app-my5160/
  app-my5170/
  app-mypc110/
  app-myob300/
  app-runos/
  app-mynes/
  app-myraidenii/
src 专有
  lib/.../{win32,linux}             仅有宿主实现的叶
  app-nxvm/firmware
  app-runos/{addon,board,firmware,machine,product,storage}
  {app-mynes,app-myraidenii}/{core,machine,product}
test 专有
  lib/{fixtures,integration,support}
  kvm/{fixtures,integration}
  x86-core-whp/integration
  ibmpc-hardware/{chips/support,board-base/{composition,qualification,support}}
  app-pc-common/{integration,setup,machine/support}
  {app-nxvm,app-my5160,app-my5170,app-mypc110,app-myob300,app-mynes,app-myraidenii}/{unit,integration}
  {app-nxvm,app-my5170}/support
  {app-nxvm,app-mynes}/diagnostic
  app-runos/{addon,board,firmware,integration,machine,storage}
```

依赖图以使用方指向提供方，逗号表示并列，省略直接使用 Lib 的重复边。

```
K → L                 E → K,L              D → E,L
B → L                 S → B                W → B,专用平台后端
I → E,K,D（完整模式）       RunOS 只选 I 的热键能力
H.chips → L           H.AT/XT → H.chips,B 契约
H.board → H.AT/XT,H.chips,B.machine API
H.adapter → H.board 契约,H.chips 契约,K.types/base
P.machine.media → H.media 契约,L.storage
P.machine → H,H.adapter,B API,E.machine,K,P.machine.media,可选 D.protocol
P.product → P.machine,I,E.product,L
五传统 App → P.product,各自板与机型扩展,最终选择 S 或 W
RunOS → H,H.adapter,I.handle,E,K,B,W
MyNES → E,K,L         MyRaidenII → E,K,L,B,S
```

H.board 的选择边按拓扑裁剪，现有共享 AT 依赖需先测可分性。若将来加入 app-common，P.product 可并列依赖它，M 不经过 I 或 app-common。保持 context 在前、输入后接输出、显式借用期，create/destroy 成对，错误沿现有 lib_status 或产品边界转换。跨所有者仅公开 _interface.h，例外不得用转发头和别名伪装。WHP 无自有接口头是通过 B 提供同一实现契约，不强造空头。



## 后续顺序

仅为候选，未准入实施。

1. 固定消费者矩阵和测试所有者，沿用 layers.js、component_headers.js、shared_boundaries.cmake 和现有 Manifest。检查跨层 _interface.h、夹具、OBJECT、INTERFACE_SOURCES、传递链接、脚本与可选后端。
2. 独立批次对齐 ibmpc-product 命名与外部契约，核验五机型完整产品和 RunOS 仅热键。此项若被同源交付阻塞，硬件拆分仍可先做。
3. 拆出 ibmpc-hardware，先保证无 KVM 的独立核心，再迁转换与测试，验六个 PC 消费方。保留板级软件时序、WHP 联合和 VBE 专项，禁止低层借夹具引用 Machine。
4. 其余归 app-pc-common，分别验证 Machine 单目标与完整产品，确认 RunOS 不含该包、两款非 PC App 不引入硬件。移除旧入口后按另批批准范围做 Windows 验收。

## 审计依据

- NXVM master 266a79d3ff219b529a03521e1149c6a1f87d989f，准入前干净，P1 03e114be33 仅任务状态。2423e1d836 至审计基线的 src/test 下 x86-nxvm 无差异。S11 发布 664ed30e32 至基线的 src、cmake、根 CMakeLists 无差异。17 个非 RunOS 发布 EXE 与双宽缓存逐一同摘要。RunOS 正式 SHA-256 为 31822175238f38070dd18d87678437b034f21667310873e2e4ebd6133b3d9a9d，与 [S11 交付和 S17 暂停记录](../../runos/history/M2-T35-throughput.md)相符。全局 x64 缓存的 RunOS 与暂停候选 stash 的 blob 同为 188b7e9357becbee41a4bde1114b3a42987b1bb0，不能发布。另一个 runos 专用缓存仍指向旧 lib/kvm-window，排除。
- SoftPC main 从 fd1b90e615acca70142b9c75a5f81e03d97ef8ec 干净开始，观察到 S78 暂存，再复核远端 a1eae3429d31ff5654a0abb479d6839b1da11489 和当时的干净工作树。末次抽查又见 Lib/KVM 等测试在改，以提交树冻结，排除在途内容。df57f709 完成平移，ef926776 又按所有者重命名符号。S78 修改 Lib 两平台 sync、测试和清单，生产 ibmpc-product 未改。其 CURRENT 记独立 138/138、全局 245/245、双宽发布，S78 等待验收。此次直接核到 x86 候选同摘要，x64 缓存仍用旧名，不用它证明新版链接。
- NTVDM64 main c331f0eced0b834dc5445fe1176013c834e238ac。开始有文档改动，复查已涉及 RPC 和 ntcon-exe 等在途代码。共享四目录未改，以提交和现存 map 分别为据，不把 map 算成在途源码验证。三仓只读取各自记录，未建立跨仓依赖。
- 三路并行分别调查输入输出、硬件、应用与同源包，第二轮复查原始入口、夹具越层、调试协议。主审重新展开映射、跟踪注册点、核对树对象、链接规则、对象与摘要。无本轮运行时、耗时、体积或收益实测。



[证据册](m5-public-component-boundaries-inventory.md)仅保留产品链接输入和摘要。外部同源包数据只用于确认依赖，不作为内部优化建议。没有执行构建或运行测试。
