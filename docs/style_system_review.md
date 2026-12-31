# 样式系统易用性审查

样式系统 V2 的 S00 至 S12 已完成静态与自动化验收。原始审查基线 `bf543af`，设计修订基线 `3a1921e0`。阶段结论、设计问题与[行为验收场景](theme_public_api_design.md#行为验收场景)的对应关系见下表，手动验收项单列。

## S12 全链路验收

**通过，手动场景待验收。** 收尾基线 `973bc82`。D-001 至 D-013 均已映射到实现与验证证据，S07 合并交付以来的 D-083 至 D-105 已核销。

- **D-103 · 安装与清理。** 移除 WidgetTheme、ColorPalette 及构建引用，保留默认活动色。核对两套构建生成的 AnimatedWidgetsConfig.cmake 与 AnimatedWidgetsTargets.cmake。Core、Style、Widgets 短名指向原导入目标，Core 和 StyleEditorApi 向消费方传播 C++17。核对 202 个公开头文件及项目内引用，旧主题类型与旧头文件引用扫描通过。
- **D-104 · 上下文与缓存。** ThemeBinding::syncNow 在属性初始化、预检和应用边界复核管理器存活、绑定上下文及注册目录版本。WidgetPropertyBinding 按调用使用编解码目录，状态刷新前检查绑定是否过期。解析计划保留候选快照，按状态缓存，跨作用域及上下文变化触发重新解析。
- **D-105 · 回调重入。** 属性初始化与同步期间重复 attach 或写入显式扩展值会返回诊断，避免替换遍历中的属性表。检查直接信号后的对象存活、发布队列、作用域取消与首次同步中途切换到空主题的恢复路径。

Qt 5.15.2、Qt 6.8.3 MSVC Debug 均通过 tstbuttonstatecolors（含默认活动色断言）。本轮两套配置均编译通过 tstthememanager、tstbuttontheme、tststage5theme、StyleEditor、Designer 插件与 Gallery。主题管理、解析、编解码及编辑器的其他非 GUI 结果沿用前序有效记录。GUI 测试仅编译。

### 待手动验收

1. 在真实窗口中检查显示前提交、嵌套作用域、跨窗口重挂、二级菜单及日历锚点。验证控件重置后立即恢复角色或继承值。
2. 切换明暗主题、焦点、禁用与选择状态，观察动画反向、玻璃采样、阴影边距、原生样式表、RTL 和高 DPI 表现。
3. 在派生按钮与第三方控件上检查属性撤销、回调中切换或销毁上下文、插件卸载和重新注册。
4. 在 Designer 和 StyleEditor 中编辑角色、切换项目、重开草稿，对照隔离预览、来源诊断、导出 JSON 和生成的 C++。在独立消费工程内验证安装包及本地 demo。

### 行为验收映射

顺序对应[行为验收场景](theme_public_api_design.md#行为验收场景)。自动验证复用各阶段最后一次有效的非 GUI 结果。涉及窗口显示、真实输入或绘制的项目保留手动验收标记。

| 场景 | 实现入口与验证证据 | 结论 |
| --- | --- | --- |
| 1 · 同层与跨层悬停、系数清除（D-007、D-013） | StyleResolverV2 分层查找，v2LayeredPriorityRoleFirstTypeChainAndOrderIndependence、sparseExplicitZeroTransparentAndInheritRestore | 自动通过 |
| 2 · 首次显示前同步与重入延迟（D-008） | ThemeScope::apply、ThemeManager::commitScope、ThemeBinding::syncNow；sameSnapshotConvergenceHiddenDeferralAndPreMeasure 已编译 | 静态通过，待手动验收 |
| 3 · 同序特效跨层及 JSON 顺序（D-009） | resourceFileAndMemoryPreserveEffectOrder 检查 spotlight 在 sheen 前且属性被具体规则覆盖 | 自动通过，绘制待手动验收 |
| 4 · 上下文标识与重入预览（D-011、D-012） | customStyleCatalogAndRegistration、reentrantThemeUpdatedSameNamePreviewIsolation | 自动通过 |
| 5 · 禁用透明度（D-018） | v2BidirectionalColorAndFillDerivation 检查纯色及渐变 0.8 × 0.5 × 0.45 = 0.18 | 自动通过 |
| 6 · 文件、资源、内存、无效色和空主题 | resourceFileAndMemoryPreserveEffectOrder、validationErrorsLocateExactFields、roundTripBuiltInThemes | 自动通过 |
| 7 · 批量导出及另存名称 | batchImportExportAndDeferredValidation 校验同名预览独立、冲突文件名和重新加载 | 自动通过 |
| 8 · 加载后绑定自定义控件 | deferredExtensionsAndStrictMode、WidgetPropertyBinding::prepare 和 apply | 数据通过，实例待手动验收 |
| 9 · 严格模式、字段路径 | ThemeJson::decodeWidgets、decodeLayer；validationErrorsLocateExactFields、deferredExtensionsAndStrictMode | 自动通过 |
| 10 · 稳定标识、零值与未知扩展 | WidgetStyleMetadata::name、ThemeCodecContext::widget、sparseExplicitZeroTransparentAndInheritRestore、deferredExtensionsAndStrictMode | 自动及静态通过 |
| 11 · 派生按钮继承及恢复 | WidgetPropertyBinding::initialize 捕获初值，apply 撤销字段，customStyleCatalogAndRegistration 核对元属性 | 数据通过，实例待手动验收 |
| 12 · 第三方白名单与类型 | ThemeBinding::attach、WidgetPropertyBinding::describe、validateRule，customStyleCatalogAndRegistration | 数据通过，实例待手动验收 |
| 13 · 泛型与强类型扩展 | CustomWidgetStyle、CustomEffectStyle、registerRenderer，customStyleCatalogAndRegistration | 自动通过 |
| 14 · 同名替换与失败保护（D-001） | executeAddTheme、registryOrderCaseSensitivityUnicodeAndCopyIsolation、validationFailuresAndInvalidThemeRejection | 自动通过 |
| 15 · 独立预览与注册更新（D-012） | applicationSourceAndSameNamePreviewIsolation、reentrantThemeUpdatedSameNamePreviewIsolation | 自动通过 |
| 16 · 移除、清空、重置 | removeClearAndResetSemantics | 自动通过 |
| 17 · 上下文隔离 | dualThemeContextStrictIsolation | 自动通过 |
| 18 · 同根作用域复用（D-005） | ThemeScope::create 两个重载，单参数路径复用原有模式与上下文 | 静态通过，待手动验收 |
| 19 · 合并刷新与提前提交（D-008） | scheduleBatchedFlush 检查批次标识，apply 先执行 cancelPendingFlush | 静态通过，待手动验收 |
| 20 · 作用域移除和销毁 | find、remove、detachFromRoot、根节点销毁连接与队列标识 | 静态通过，待手动验收 |
| 21 · 嵌套继承和独立主题 | captureScopeSnapshot、v2NestedReplaceInheritScopesAndInstanceOverrideRestore | 数据通过，面板联动待手动验收 |
| 22 · 双向系数与零强度（D-004） | v2BidirectionalColorAndFillDerivation、v2CoefficientChangeDiffTraceAndValidation | 自动通过 |
| 23 · 组合顺序、持续态和禁用冲突（D-006、D-007） | stateSetOrderIndependenceAndProxyLifetimeContracts、v2CombinedStatesConflictResolutionAndBackgroundRule | 自动通过 |
| 24 · 特效状态切换 | PipelineEffectSync 与 SurfacePipeline，themeEffectLifecycleAndAnimationContinuity 已编译 | 静态通过，动画待手动验收 |
| 25 · 空白主题恢复 | v2DefaultsIsolationAndClosedLoop、各控件族默认值捕获与状态解析 | 数据通过，外观待手动验收 |
| 26 · 玻璃禁用与恢复（D-010） | v2EffectsWholeReplacementDisableInheritStableOrderAndGlass、宿主能力检查 | 数据通过，玻璃采样待手动验收 |
| 27 · 特效整体替换（D-010） | sparseWholeReplacementButtonStylesEffectsAndRendererRef、v2EffectsWholeReplacementDisableInheritStableOrderAndGlass | 自动通过 |
| 28 · 单独设置主色（D-002、D-004） | standardButtonBindings、v2Stage6ButtonFamilyMatrixDangerTraceAndCombinedStates、v2Stage8ControlStylesAndPresets | 自动通过 |
| 29 · 稀疏主题切换 | v2DefaultsIsolationAndClosedLoop、v2CoefficientChangeDiffTraceAndValidation | 自动通过 |
| 30 · 族角色优先（D-002） | v2LayeredPriorityRoleFirstTypeChainAndOrderIndependence | 自动通过 |
| 31 · 实例覆盖即时恢复（D-003） | editExplicitOverrides、resetExplicitOverrides、sameValueLockingAndImmediateUnlock 已编译 | 静态通过，控件待手动验收 |
| 32 · 本地编辑和发布失败隔离（D-001） | sparseThemeCopyDerivationAndSnapshotIsolation、validationFailuresAndInvalidThemeRejection | 自动通过 |

## S11 复审

**已通过自动化与静态验收。** 基线 `ded7e67`。12 个分类插件共用 StyleWidgetTypeBuilder 的可写 styleRole 入口，Designer 包装继承控件元属性。编辑器分开保存项目主题与草稿，导出、预览、代码生成使用已应用配置。Gallery 支持具名切换和导入，独立 demo 的 12 份示例已同步到本地，保留其原有未跟踪状态。

- **D-099 · 已修复。** StylePreviewCatalog 合并控件实际状态和预览状态，ThemeBinding::inspectStyle 共用解析输入并返回来源、命中规则及推导信息。
- **D-100 · 已修复。** 无项目主题时导出当前预设。生成代码在写入实例值、样式表后完成 polish 与隐藏绑定同步。导出页防止覆盖当前项目。
- **D-101 · 已修复。** 切换条目或移除原生样式表前释放旧实例及属性闭包，普通属性恢复继承时重新创建并重放显式配置。
- **D-102 · 已修复。** 资源测试改用 saveTo。Qt 5 项目重开暴露共享 JSON 输入的 version 和 roles 被置空，ThemeCodec 统一先复制字段再移除。decodePreservesSharedInput 和 projectThemeDraftAndExport 对照完整序列化内容通过。

Qt 5.15.2、Qt 6.8.3 MSVC Debug 均通过 tststylepropertybuilder、tststyledocumentsession、tststylepreviewprotocol、tststyleresourceutils、tststylepluginregistry、tstthemecodec、tstthememanager。tststage5theme、StyleEditor、插件、Designer 和 Gallery 编译通过。预览进程交互、Designer 属性编辑、生成片段在外部工程运行及独立示例编译列为待手动验收。

## S10 复审

**已通过自动化与静态验收。** 基线 `4e4a241`。ThemeCodec 采用版本 2 的声明式主题，文件、资源和内存入口共享编解码上下文。ThemeManager 按文件名处理目录、分项报告、清理导出名并处理同名冲突。移除旧令牌、规则补丁、效果描述和投影层，保留运行期解析所需的通用类型。显式 Light、Dark 写入 colorScheme，Unspecified 省略。

- **D-094 · 已修复。** 基础颜色和坐标解码可在无自定义编解码器的环境下工作。
- **D-095 · 已修复。** 读写共同检查静态属性、状态与保留字段，拒绝重复别名。QSaveFile 在成功编码后原子提交。
- **D-096 · 已修复。** 保留未知扩展原值，延迟绑定按当前上下文校验；未注册效果和渲染器跳过挂载并记录诊断。
- **D-097 · 已修复。** 编解码使用目录快照，批量保存先捕获注册快照；加载、提交和局部作用域校验回调后检查宿主存活。
- **D-098 · 已修复。** 测试使用 V2 类型与状态，输入及下拉框按 Focus 和 Error 设置，菜单选中使用 Selected。多行输入按具体类型声明。

Qt 5.15.2、Qt 6.8.3 MSVC Debug 下 tstthemecodec、tstthemeresolver、tstthememanager 通过，覆盖资源、文件、内存、同序特效顺序、延迟校验、批量失败隔离及预览保护。两套配置均编译通过 tstbuttontheme、tsteffecttheme、tststage4theme、tststage5theme、StyleEditor 和 Gallery。待手动验收包括真实界面的导入后刷新及运行时扩展挂载。

## S09 复审

**已通过自动化与静态验收。** 基线 `99e21e7`。WidgetStyle、CustomWidgetStyle、EffectStyle、CustomEffectStyle 和 AW_STYLE_* 宏共用标准样式存储。ThemeBinding::attach 复用原生绑定，独立控件通过 WidgetPropertyBinding 捕获初始值。ThemeContext 维护独立的属性、控件、特效和渲染器目录。

- **D-090 · 已修复。** ThemeCodecContext 的原生数字编解码先规范化 JSON 数字再按目标类型检查范围，覆盖 Qt 6 整数转换。
- **D-091 · 已修复。** 恢复目标等于当前值时更新最近一次写入记录。属性回读后检查对象存活。
- **D-092 · 已修复。** 实例白名单与类型注册分开，缩小属性列表会释放旧托管值。状态字段限定在授权范围内。
- **D-093 · 已修复。** 复用原生绑定的控件通过 hasManagedProperties 判断重置需求，直接赋值后立即重置也进入恢复路径。Replace 截断前的规则跳过扩展属性预检。

Qt 5.15.2 和 Qt 6.8.3 MSVC Debug 均通过 tstthememanager。customStyleCatalogAndRegistration 覆盖宏调用、白名单、注册冲突、类型校验与上下文隔离。tsteffecttheme 和 tstbuttontheme 均编译通过。待手动验收包括派生控件显示后的属性恢复、第三方控件直连回调及交互状态联动。

## S08 复审

**已通过自动化与静态验收。** 基线 `2056d1d`。核对 Slider、Slider2、RangeSlider、ProgressBar、ProgressBar2、ScrollBar、OverlayScrollBar、Switch、TagWidget、IconLabel、ClickableIconLabel、MultilineLabel、MarqueeLabel 及 LabelBase。四个旧外观类型改为 Appearance 后缀，迁移使用方与测试，移除 effectbuilders.h。ThemePresets 的 Light 与 Dark 通过具名主题和正负系数独立派生。

- **D-088 · P2 · 已修复。** ClickableIconLabel::targetContentColor 在未配置推导系数时保留 darkerStep 与禁用调色板回退，显式组合色按状态解析。
- **D-089 · P2 · 已修复。** SliderThemeSync 捕获原生悬停和按下的有效填充，避免缺省值成为显式空填充。刻度激活态叠加 Checked 查询，整体外观写入触发同步。

Qt 5.15.2 与 Qt 6.8.3 MSVC Debug 下 tstthemeresolver、tsticonproperties 均通过。v2Stage8ControlStylesAndPresets 核对派生隔离、明暗系数、组合状态、语义继承及角色。两套配置均编译通过 tstsliders、tstprogressbars、tststage5theme、tstbuttontheme、tsteffecttheme、tststage4theme、tstsurfacefill、StyleEditor、Designer 插件和 Gallery。待手动验收包括原生 QStyle 调色板和 QSS 优先级、滚动条联动、滑块焦点和动画及明暗切换的视觉效果。独立 demo 在未跟踪目录内同步调用，未纳入本次提交。

## S07.5～S07.8 合并复审

### 第二轮结论

**S07 已通过自动化与静态验收。** 基线 `666b7ae`，合并交付及修正共覆盖 26 个控件，D-083 至 D-087 已核销。

- D-083 日历选择器及五类弹层同步解析实例声明后再显示，重置交给绑定，透明容器保留选中与悬停状态。
- D-084 多选框释放已撤销的按下色和标签字段，现有与新标签共用布局同步，工厂样式独立。TagWidget 的 iconHint 参与托管和重置。
- D-085 组合框外层的图标着色通过内部编辑器的宿主管理属性传递，撤销后清除相应字段。
- D-086 独立 BasePopupDlg 从解析结果初始化外框布局及绘制选项，派生菜单和日历继续使用各自的绘制实现。
- D-087 子菜单复用与日历二级弹层保留主题锚点，屏幕坐标或内部按钮只负责定位。

Qt 5.15.2、Qt 6.8.3 MSVC Debug 均通过 tsticonproperties，tststage4theme、Gallery、Designer 插件编译通过。沿用前轮未受影响的解析测试结果。待手动验收包括真实窗口下的跨作用域二级弹出、日历与标签复位、DPI、RTL、玻璃及阴影显示。

### 第一轮结论

基线 `666b7ae`，覆盖阴影容器、弹层、下拉框和日历共 26 个控件。第一轮待修正。复用合并交付的双 Qt 编译与非 GUI 结果，新增检查覆盖从声明、覆盖记录、解析到绘制及嵌套弹层的实际调用路径。

- **D-083 · P2 · 日历外观恢复。** calendarthemebridge.cpp 的 setUserAppearance 直接绘制传入结构，合并后的主题值未回写。已应用主题且无实例覆盖时调用 resetThemeOverrides，提前写入默认结构后可能因差异为空而跳过恢复。五类弹层的 setCalendarStyle 也需核对稀疏配置与重置。
- **D-084 · P2 · 多选框主题残留。** multiselectcombobox.cpp 的 captureCompositeThemeDefaults 缺少清空按钮按下色和背景，applyCompositeThemeStyle 在声明消失时跳过对应字段。标签单项设置还会启用整体托管，导致空主题或重置后继续沿用旧字段。
- **D-085 · P2 · 组合下拉框重复覆盖。** compositecombobox.cpp 的 setItemIconHint 与 setArrowIconHint 同时调用内部编辑器公开 setter，外层重置后内部显式覆盖仍生效。应通过宿主管理通道传递，允许编辑器独立配置。
- **D-086 · P2 · 独立弹层外框。** basepopupdlg.cpp 为直接构造的 BasePopupDlg 注册 Popup 类型，实际沿用 ShadowWidget 的空 applySurfaceTheme 及关闭填充和边框的绘制选项，无法呈现 PopupStyle 外框声明。
- **D-087 · P2 · 二级弹层作用域。** 根弹层的定位锚点与父控件分属不同作用域时，propagateSubPopup 沿内部按钮的父链查找主题，PopupMenu 子菜单按矩形定位时又清除主题锚点。应分别保留定位目标与有效主题来源，覆盖复用和再次弹出。

## S07.4 复审

### S07.4 第三轮结论

**S07.4 已通过，S07.5 待开始。** 基线 `820d1f7`，复核第三轮工作区交付。D-082 本轮核销，D-081 沿用第二轮通过结论。当前子阶段无未关闭问题。

**D-082 通过。** src/animatedwidgets/buttons/internal/checkableiconanimator.cpp:29 在切换目标前保存当前权重，第 206 行绘制调用 checkableiconanimator.h:36 的 forEachActiveLayer，固定按 Unchecked、PartiallyChecked、Checked 遍历正权重槽位。反向零进度时权重和图层顺序均保持一致，消除了因目标切换改变 SourceOver 叠加顺序产生的跳色。tests/tsticonproperties.cpp:412 使用同一遍历入口，逐项比较 50%、20% 处反向及三层混合反向前后的槽位和权重。

**验证范围。** 静态复核动画起点、绘制路径、回归断言及 D-081 三态同步入口，git diff --check 通过。Qt 5.15.2 与 Qt 6.8.3 的 tsticonproperties 通过结果引用第三轮交付记录。本轮未重复构建或运行测试，未进行 GUI 视觉验证。

### S07.4 第二轮结论

**待修正。** 基线 `820d1f7`，复核第二轮工作区交付。D-081 通过，D-082 保留 P2。沿用第一轮其余结论。

**D-081 通过。** src/animatedwidgets/buttons/internal/selectionappearance.cpp:381、401、427、553 直接比对原始三态和动画目标，绘制准备及外观刷新可补偿被屏蔽的通知，显示时可直接定格。相同目标提前返回，选中与半选共用 Checked 仍可独立切换图标。

**D-082 部分修复。** 无关颜色更新已不会清除混合起点。src/animatedwidgets/buttons/internal/checkableiconanimator.cpp:29、213–225 保留反向瞬间的权重，但始终将目标槽位画在最后。src/animatedwidgets/buttons/checkableiconpainter.cpp:35 和 src/animatedwidgets/utils/iconpainter.cpp:55 通过透明度逐层 SourceOver 绘制。以黑底上两个完全重叠的不透明像素为例，未选中为红、选中为蓝，两者权重均为 0.5。反向前先红后蓝，归一化 RGB 为 (0.25, 0, 0.5)，反向后零进度先蓝后红，得到 (0.5, 0, 0.25)。仅切换目标即可产生跳色。

建议采用与目标无关的稳定槽位绘制顺序，或保证已有活跃图层的相对顺序在反向时保持一致。tests/tsticonproperties.cpp:409–463 已覆盖权重和重绘判定，建议用实际绘制共用的遍历逻辑补充非 GUI 断言，比较反向前后非零权重槽位的顺序及权重。

**验证范围。** 静态追踪 Show、绘制准备、三态补偿、动画进度与图标合成路径，按 SourceOver 公式核算重叠像素。git diff --check 通过。双 Qt 编译与 tsticonproperties 结果引用第二轮交付记录，本轮未重复执行，未运行 GUI 测试。

### S07.4 第一轮结论

**待修正。** 基线 `820d1f7`，审查范围为当前工作区 S07.4 交付，含新增的 selectionstyles 和 selectionappearance 文件。D-081、D-082 均为 P2。

#### D-081 · P2 · 屏蔽信号设置三态后指示器可能停留在旧状态

为 CheckBox 配置不同的选中和半选图标，先设为选中，再在 QSignalBlocker 作用域内调用 setCheckState(Qt::PartiallyChecked)。Qt 的 setCheckState 路径在内部设置布尔选中值时抑制 checkStateSet 回调，stateChanged 又被屏蔽。两个状态均映射为 Checked，下一帧仅比较 StateSet 无法发现变化，图标仍取旧槽位。即便之后刷新颜色，刷新逻辑也没有校正动画目标。

证据见 src/animatedwidgets/buttons/checkbox.cpp:47、174 和 src/animatedwidgets/buttons/internal/selectionappearance.cpp:120、381、390、458。建议在绘制准备阶段核对原始三态与动画目标，仅在目标不同且错过通知时校正。验收覆盖选中与半选双向切换、隐藏期间赋值及正常切换不重复启动。

#### D-082 · P2 · 无关色槽变化会丢弃反向动画的混合起点

未选中向选中过渡到约两成时反向，动画器保存当前混合帧，同时将 m_fromState 设为上一目标 Checked。此时仅更新半选颜色，即使半选图标未参与过渡，setStateAppearance 仍丢弃快照。下一帧按原进度从完整选中图标开始淡出，造成明显跳变。关闭 iconHint 时仅颜色变化同样会触发该路径。

证据见 src/animatedwidgets/buttons/internal/checkableiconanimator.cpp:49、125、132、190 和 src/animatedwidgets/buttons/internal/selectionappearance.cpp:557。建议保留各源槽位的混合贡献或等价的连续起点，避免无关属性使快照失效。验收覆盖快速反向后更新无关色槽、关闭着色时更新颜色以及参与过渡的颜色变化。

**验证范围。** 本轮静态追踪状态通知、主题覆盖恢复、颜色回退、绘制与动画路径，git diff --check 通过。双 Qt 构建与非 GUI 测试结果引用本阶段交付记录，本轮未重复执行。上述场景由代码路径推导，未运行 GUI 测试。

## S07.3 复审

### S07.3 第四轮结论

**S07.3 已通过，S07.4 待开始。** 基线 `78f4e08`，沿用第三轮统计范围，34 个变更文件内容指纹 `05d3ab10`。D-076 本轮核销，沿用前序 D-074、D-075、D-077 至 D-080 的结论。当前子阶段无未关闭的阻塞项。

**D-076 通过。** src/animatedwidgets/inputs/compositeinputbase.cpp:107–138、226–267 对独立回收请求调用 deleteLater()，由该请求接收 DeferredDelete 后执行一次性回调。旧控件 A 在自身事件中被替换并随即打开模态对话框时，回收请求遵循原事件循环的延迟删除时机。第 207–224、1154 行在重新安装时取消旧请求，实际回收前复核令牌、对象存活、当前槽位和父对象。A → B → A、跨槽复用及转交其他宿主均可保留 A。第 696 行在宿主析构时取消未执行的回调。调用方自行发出的延迟删除请求仍由 Qt 正常处理。

本轮完成回收时序和生命周期静态复核、针对性扫描及差异格式检查。复用第四轮交付记录中 Qt 5.15.2 和 Qt 6.8.3 MSVC Debug 的 tsticonproperties 各 1/1 通过及 tststage4theme、Gallery 编译链接结果。未重跑测试，真实模态事件循环、GUI 事件派发和独立 demo 构建仍待验证。

### S07.3 第三轮结论

**待修正。** 基线 `78f4e08`，沿用第二轮统计范围，34 个变更文件内容指纹 `4db40b9f`。D-080 通过，沿用前序 D-074、D-075、D-077、D-078、D-079 的结论。D-076 仍有一处 P1 缺口。S07.4 待复审通过后启动。

**D-080 通过。** src/animatedwidgets/inputs/compositeinputbase.cpp:1672–1749 在只读、焦点、边距和槽位显隐回调前保存原事件接收者，返回后优先检查 watchedGuard。原接收者销毁时返回 true；仅宿主失效、接收者仍存活时返回 false，避免继续访问宿主。

#### D-076 · P1 · 嵌套事件循环可能在旧控件自身的事件返回前将其释放

同槽 A → B → A、跨槽复用和重新挂接的原反例已通过。compositeinputbase.cpp:172–215、1083–1118 通过回收令牌、弱引用、槽位归属与父对象检查取消过期请求。但第 192 行使用 QTimer::singleShot(0, ...) 调度，第 215 行直接 delete。旧控件 A 在自己的 mousePressEvent 中调用 setLeadingWidget(B)，随后打开以存活外框为父对象的模态对话框。对话框的嵌套事件循环可执行零延时任务。此时 A 仍归原槽位宿主、未被复用，全部检查都通过，A 被释放。对话框关闭后 A 的事件处理继续访问成员时产生释放后访问。

让回收决定遵守 Qt DeferredDelete 的事件循环层级，例如对独立的回收请求对象调用 deleteLater()，收到该请求的延迟删除事件时再核对令牌、控件、槽位和父对象归属。避免直接向可复用的 A 投递不可撤回的删除请求，也不要清除外部提交的 DeferredDelete。验收 A 的原事件返回前进入模态循环、嵌套期间重新挂入 A、正常回收、跨宿主转交和宿主销毁。

本轮完成核心实现静态扫描、回收与事件过滤调用链复核及已跟踪源码差异格式检查。复用第三轮交付记录中 Qt 5.15.2 与 Qt 6.8.3 MSVC Debug 的 tsticonproperties 各 1/1 通过及 tststage4theme、Gallery 编译结果。未重跑测试。上述反例为静态推演，真实嵌套事件循环、GUI 交互和独立 demo 构建仍待验证。

### S07.3 第二轮结论

**待修正。** 基线 `78f4e08`，include、src、tests 下 34 个变更文件内容指纹 `43b8ff3b`。D-075、D-077、D-078、D-079 通过，沿用 D-074 的核销结论。D-076 仍有延迟删除缺口，新增 D-080（P1）。S07.4 待复审通过后启动。

#### D-080 · P1 · 被过滤的编辑器已销毁时仍继续派发事件

src/animatedwidgets/inputs/compositeinputbase.cpp:1610–1634。将动画时长设为 0，设置不同的常态和只读边框颜色。对内部编辑器调用 setReadOnly(true)，在外框 currentBorderColorChanged 的一次性直连槽中只销毁 editor()，保留外框。ReadOnlyChange 过滤器调用 refreshState() 后只检查 selfGuard，随后调用默认事件过滤器返回 false。Qt 会继续向已销毁的 watched 传递原事件。

在可同步触发回调前保存原事件接收者的 QPointer。原接收者失效时返回 true，宿主失效时避免继续访问成员。核对焦点、只读、边距同步与槽位显隐分支；原接收者仍有效时保留正常事件传递。

#### D-076 · P1 · 旧删除请求会销毁已经重新挂入的控件

compositeinputbase.cpp:1026–1037、1052–1057、1089–1096。旧控件在 hide 期间销毁及重入安装 C 的原路径已受弱引用和槽位代次保护。剩余路径为同一事件循环内依次 setLeadingWidget(A)、setLeadingWidget(B)、setLeadingWidget(A)。移除 A 时已调用 deleteLater()，随后允许将 A 重新挂回。处理 DeferredDelete 后 A 被销毁，前置槽变空。B 的 showEvent 中重新安装 A 也能触发。代次检查只能终止旧调用，无法撤回已经投递的删除事件。

将槽位自身发起的回收设计为可失效的操作。真正释放前确认控件仍归原宿主管理且未重新安装，覆盖旧控件和安装中断的新控件两条清理路径。避免移除调用方独立发出的删除请求。验收同槽恢复、跨槽复用、回调重挂、转交其他父对象和正常移除，核对延迟事件处理后的指针、布局及销毁连接。

#### 已通过项与验证范围

- D-075：四个派生类的公开转发入口在编辑器失效后返回安全值或跳过写入。独立销毁发生在事件派发中的情形见 D-080。
- D-077：compositeinputbase.cpp:1471–1513 在同步通知后核对 m_refreshSerial 与宿主存活，阻止旧操作覆盖新的背景、分隔线及线宽。
- D-078：compositeinputbase.cpp:1689–1723 与 internal/inputstylepainter.cpp:39–76 在常态零线宽时按槽位与编辑区边界计算分隔位置。tests/tsticonproperties.cpp:253–341 覆盖四方向、RTL、间距和空矩形。
- D-079：四个派生类均在第 46 行连接 contentPaddingChanged。编辑器直接设置、清除覆盖和主题应用可主动同步上下边距，多行编辑器保留专属上下间距规则。

本轮完成静态调用链复核、核心实现扫描及源码差异格式检查。复用第二轮交付中 Qt 5.15.2 与 Qt 6.8.3 MSVC Debug 的 tsticonproperties 各 1/1 通过和相关 GUI 目标编译结果。未重跑测试。上述两项反例为静态推演，实际窗口事件和独立 demo 构建仍待验证。

### S07.3 第一轮结论

**待修正。** 基线 `78f4e08`，include、src、tests 下 19 个变更文件内容指纹 `e06ce9b8`。D-074 通过。D-075、D-076 为 P1，D-077 至 D-079 为 P2。S07.4 待复审通过后启动。

**D-074 通过。** src/animatedwidgets/inputs/internal/spinboxappearance.cpp:1497–1502、1524–1646 的七个步进按钮颜色及背景读取入口统一使用 preferredStepButton()。上按钮失效时读取下按钮，双侧均缺失时使用各属性原有回退值。

静态复核组合外框、四个派生类、编辑器托管属性、槽位关联、状态过渡及绘制路径，完成核心实现扫描和源码差异格式检查。复用第一轮交付记录中 Qt 5.15.2 与 Qt 6.8.3 MSVC Debug 的 tstthemeresolver、tsticonproperties 各配置均通过及相关 GUI 目标编译结果。未重跑测试。下述反例和 D-074 均为静态推演，实际窗口交互及独立 demo 构建尚未验证。

### D-075 · P1 · 内部编辑器单独销毁后公开转发接口解引用空指针

src/animatedwidgets/inputs/ 下 compositelineedit.cpp:51–76、compositeplaintextedit.cpp:63–77、compositespinbox.cpp:55–62、compositedoublespinbox.cpp:55–62。四个宿主以 QPointer 保存 editor，但多个转发方法直接调用 d->m_editor->…。对 editor() 调用 deleteLater()，释放完成后保留外框，再调用 text()、plainText()、value() 或对应 setter 即访问空指针。

统一处理编辑器缺失时的读写行为，检查所有转发属性和多步更新。读取返回明确的安全值，写入跳过失效目标。核对独立销毁后宿主查询、重置和布局路径。

### D-076 · P1 · 槽位替换回调可使旧控件失效或在同一布局中留下两个控件

compositeinputbase.cpp:934–1008。已有可见前置控件 A，外部调用 setLeadingWidget(B)。外层先清空跟踪信息再执行 previous->hide()。若 Hide 事件过滤器同步销毁 A 并消费事件，第 968 行仍对旧裸指针调用 deleteLater()。若 A 的 hideEvent 改为调用 setLeadingWidget(C)，内层已将 C 加入布局，外层只检查宿主，随后又安装 B 并覆盖跟踪连接，导致 B、C 共存。

用弱引用保护旧控件，在同步事件边界核对槽位归属和请求是否已被替代，保证布局、查询结果及销毁连接只对应最终控件。覆盖隐藏时销毁、重入替换、置空及同一控件重新挂入，避免旧请求延迟删除已重新使用的控件。

### D-077 · P2 · 边框通知重入后旧状态覆盖新背景、分隔线及线宽

compositeinputbase.cpp:528–530、1045–1053、1360–1394。将动画时长设置为 0，为常态和错误态配置不同的边框、背景、分隔线及宽度。currentBorderColorChanged 的一次性直连槽调用 setHasError(false)，外层调用 setHasError(true)。内层已恢复常态，外层在同步通知后只检查存活，仍按旧 Error 状态写入剩余视觉目标。m_errorEpoch 只保护末尾通知。src/animatedwidgets/core/valuetransition.cpp:79–95 的立即更新会同步发出 valueChanged。

让最新刷新负责整套视觉目标，回调返回后中止过期写入或按最新目标合并复核。验证最终状态、边框、背景、分隔线和线宽一致，并核对事件过滤器触发刷新期间销毁宿主的退出路径。

### D-078 · P2 · 常态线宽为零时聚焦分隔线缺失

compositeinputbase.cpp:1411–1436、1548–1574 根据基础线宽隐藏分隔占位，再根据占位是否隐藏决定是否生成分隔线。添加可见前置槽，启用对应方向分隔线，设置常态宽度 0、Focus 宽度 2 和红色分隔线。聚焦时外框宽度为 2，但 option.dividers 为空，internal/inputstylepainter.cpp:115 无法绘制分隔线。

将稳定的槽位边界与当前态绘制条件分开。基础占位宽度为零时仍应能从有效槽位计算分隔位置。核对四个方向、RTL、槽位显隐及焦点退出后恢复，避免改变焦点时布局跳动。

### D-079 · P2 · 编辑器单独修改或清除内边距后上下槽位可能保留旧边距

compositelineedit.cpp:31–41、99–108，compositeinputbase.cpp:171–175、403–406、1013–1023、1494–1506。添加顶部槽，外框 setContentPadding(24)，再直接调用 editor()->clearContentPaddingOverride()。编辑器恢复默认值 10，外框未重新应用时顶部和底部仍可能保留 24。编辑器 updateGeometry() 通知的是父级 m_editorHost 的布局，当前事件过滤器却只在编辑器自身监听 LayoutRequest。直接修改 editor()->setContentPadding() 也存在该路径。

按编辑器实际生效的内边距变化同步上下槽位，覆盖直接设置、清除覆盖、仅编辑器主题变化及隐藏作用域提交。避免依赖额外 sizeHint() 查询、再次设置外框或手动调用第二次 apply()。保留多行输入框自身的上下间距规则。

## S07.2 复审

### S07.2 第五轮结论

**S07.2 已通过，S07.3 待开始。** 基线 `e52a7b3`，沿用第四轮统计范围，31 个新增或修改文件内容指纹 `b3f8c61a`。D-073 本轮核销，沿用前序 D-067 至 D-072 的结论。当前阶段无未关闭的阻塞项。

**D-073 通过。** src/animatedwidgets/inputs/spinbox.cpp 与 doublespinbox.cpp:28–29 统一使用 QPointer 保存两个按钮。第 538–548 行在方向同步后确认宿主存活，再返回对应弱引用的当前值。第 411–479、630–655 行分别检查两个方向，图标尺寸可回落到存活的下按钮，连续设置尺寸、可见性和位置时在首侧调用后确认宿主存活并重新读取另一侧。

#### D-074 · 已通过 S07.3 第一轮复核 · 上按钮单独销毁后宿主颜色读值与下按钮不一致

src/animatedwidgets/inputs/internal/spinboxappearance.cpp:409–425 会向仍存活的下按钮同步宿主属性，但第 1516–1640 行的七个颜色和背景 getter 只读取上按钮。单独移除上按钮后调用 setStepButtonNormalColor(Qt::red)，下按钮常态内容为红色，宿主 stepButtonNormalColor() 回退到默认值 #202124。建议沿用 stepIconSize() 的顺序，优先读取上按钮，缺失时读取下按钮，两侧均缺失时再使用约定的回退值。该差异仅涉及单侧缺失后的公开读值。

本轮复核两个宿主的按钮引用、公开入口和连续写入路径，完成针对性静态扫描及已跟踪源码差异格式检查。复用第五轮交付记录中 Qt 5.15.2 与 Qt 6.8.3 MSVC Debug 的 tsticonproperties 各 1/1 通过和 tststage4theme 编译结果。未重跑测试。子按钮独立销毁及颜色查询仅静态推演，真实 GUI 交互与独立 demo 构建仍待验证。

### S07.2 第四轮结论

**待修正。** 基线 `e52a7b3`，沿用第三轮统计范围，31 个新增或修改文件内容指纹 `0361dde6`。D-072 通过，沿用前序 D-067 至 D-071 的结论。D-073 仍有一处 P1 缺口，S07.3 待复审通过后启动。

**D-072 通过。** src/animatedwidgets/inputs/internal/spinboxappearance.cpp:639–705 将嵌套读取与 valueChanged 引发的同步合并到外层。上按钮写入后重新读取方向，下按钮写入或收到重入请求时再次查询，最后核对两个按钮。先读取下按钮再恢复范围、仅切换 wrapping 及恢复范围并修改值的原反例均能在有界循环内更新。显式作用域提交仍通过辅助同步覆盖隐藏控件的缓存指针。

#### D-073 · P1 · 单独销毁步进按钮后，宿主仍可能返回或解引用悬空指针

spinboxappearance.cpp:615–637 在查询前复制回调，返回后先检查宿主；第 643–645 行阻止 getter 递归调用 stepEnabled()。原宿主销毁和嵌套查询路径通过。但 spinbox.cpp 与 doublespinbox.cpp:28–29 仍分别持有两个裸指针。第 515–525 行的 getter 只检查宿主，无法识别子按钮已释放。

先缓存上按钮，构造完成后启用一次性 stepEnabled() 回调。再次读取 stepUpButton() 时，让回调只销毁缓存的上按钮并保留宿主。外观类的弱引用已清空，外层 getter 仍返回原地址。随后调整尺寸时，第 608 行的非空判断无法识别悬空指针，第 624 行继续访问该地址。若只销毁下按钮，第 625 行同样存在风险。第 412–434、453–454 行的图标和可见性入口也直接访问这些成员。

统一宿主和外观类对子按钮存活状态的判断。同步后 getter 对已失效的方向返回 nullptr，布局、图标及可见性入口分别处理缺失的方向，连续更新两侧时核对首个回调后宿主和另一侧的存活。覆盖整数、浮点控件分别单独销毁上、下按钮，保留已有的宿主销毁保护和方向同步逻辑。

本轮完成调用链静态推演、核心实现扫描及已跟踪源码差异格式检查。复用第四轮交付记录中 Qt 5.15.2 和 Qt 6.8.3 MSVC Debug 的 tsticonproperties 各 1/1 通过及 tststage4theme 编译结果。未重跑测试。上述反例为静态推演，实际 GUI 回调和独立 demo 构建尚未验证。

### S07.2 第三轮结论

**待修正。** 基线 `e52a7b3`，沿用前两轮统计范围，31 个新增或修改文件内容指纹 `9f5611ea`。D-069 通过，沿用第二轮 D-067、D-068、D-070、D-071 结论。D-072 仍有 P2 缺口，新增 D-073（P1）。S07.3 待复审通过后启动。

**D-069 通过。** src/animatedwidgets/inputs/internal/spinboxappearance.cpp:815–826 在读取按钮成员前先检查宿主存活、切换序号与目标管理器。向每个按钮传播前再次验证显式上下文，保留清除显式绑定后的继承语义。

#### D-073 · P1 · 步进方向查询返回后可能解引用失效按钮

spinbox.cpp 和 doublespinbox.cpp:21 将可重写的 stepEnabled() 作为查询回调。spinboxappearance.cpp:606–641 在调用前判断按钮是否存在，返回后直接调用按钮的 isEnabled()。派生步进框构造完成后启用一次性通知，在 stepEnabled() 中发信号，由直连槽销毁宿主，然后返回 StepNone。已同步的作用域再次 apply() 可通过辅助同步进入此路径。宿主和按钮已销毁，第 616 行仍解引用清空的弱引用。末尾匹配检查还将弱引用访问与虚调用放进同一表达式。

将方向查询与子控件读写分开。调用前保留必要的局部快照，返回后首先检查宿主，再核对按钮、当前请求和可用状态，最后才访问成员。核对首次查询、下方向查询与写后复核中的销毁。若 stepEnabled() 内查询 stepUpButton() 或 stepDownButton()，获取函数会再次进入同步，需避免递归调用同一查询。

#### D-072 · P2 · 嵌套读取按钮后才改变范围，外层跳过最终复核

上轮缓存指针和 valueChanged 重入反例已修正。thememanager.cpp:1039–1055、1088–1092 让干净绑定也参与显式辅助同步，themebinding.cpp:975–982 覆盖无样式差异的路径。

隐藏步进框范围 0 至 99、值为 0，完成作用域同步并缓存上按钮。将范围缩至 0 至 0，显式 apply()。上按钮禁用时，一次性 EnabledChange 过滤器先调用 stepDownButton()，再恢复范围 0 至 99，值保持 0。spinbox.cpp、doublespinbox.cpp:515–525 的读取入口触发嵌套同步，按旧范围完成并递增 m_stepButtonsEpoch。后续范围变化不触发 valueChanged。外层 spinboxappearance.cpp:619–620 发现序号变化就退出，跳过第 638–644 行的最终复核。此时缓存的上按钮仍禁用。

让最外层同步在回调返回后按最新范围做有界复核。嵌套读取可合并为复核请求，避免仅因进入内层就认定最终方向已正确。验证读取后改范围、读取后切换 wrapping、改值引发重入以及无回调的干净绑定路径。验收使用原缓存指针，避免重新获取时的刷新掩盖结果。

本轮完成核心实现静态扫描、共享绑定及作用域调用链复核、已跟踪源码差异格式检查。复用第三轮交付记录中 Qt 5.15.2、Qt 6.8.3 MSVC Debug 的 tstthememanager、tsticonproperties 各配置均通过及 tststage4theme、tststage5theme 和关联插件的编译结果。本轮未重跑测试。上述反例为静态推演，实际 GUI 交互与独立 demo 构建仍待验证。

### S07.2 第二轮结论

**待修正。** 基线 `e52a7b3`，沿用第一轮统计范围，27 个新增或修改文件内容指纹 `226e0852`。D-067、D-068、D-070、D-071 通过。D-069 仍为 P1，D-072 仍为 P2。S07.3 待复审通过后启动。

| 编号 | 复核依据 |
|---|---|
| D-067 | multilineinputappearance.cpp:1016–1024、spinboxappearance.cpp:1061–1068 刷新后先检查宿主存活，再核对错误状态变更序号及最终值，阻止过期通知。 |
| D-068 | overlayscrollbar.cpp:213–247、538–541 在主题同步、几何和显示回调后先检查控制器及滚动条，再核对几何更新序号和轴归属。两轴之间也有保护。 |
| D-070 | plaintextedit.cpp:558、textedit.cpp:560、textbrowser.cpp:557 通过 setupViewport 进入 multilineinputappearance.cpp:196–231，替换同父级视口时也会转移监听、刷新调色板和浮动滚动条关联。 |
| D-071 | spinbox.cpp、doublespinbox.cpp:545–548 及 spinboxappearance.cpp:211–241、1561–1577 查询当前编辑器，转移事件过滤器和连接，并在调色板和边距更新时重新确认目标。 |

#### D-069 · P1 · 步进框在确认宿主存活前读取按钮成员

src/animatedwidgets/inputs/internal/spinboxappearance.cpp:720–756。可见步进框切换到文字色不同的显式上下文，第 730 行 setExplicitContext() 可触发同步 PaletteChange。若一次性过滤器销毁步进框并消费事件，第 751 行范围循环会先从已释放的外观对象复制 m_upButton、m_downButton，之后第 752 行才执行 resolveValidTarget()。按钮成员使用弱引用仍要求其所在对象存活。

参照 multilineinputappearance.cpp:729–734，在构造按钮列表之前先检查宿主、请求序号与目标管理器，保留逐个子按钮传播前的复核。分别推演 SpinBox 和 DoubleSpinBox 在宿主同步期间销毁、目标上下文销毁及切换至 B 的路径。

#### D-072 · P2 · 隐藏控件的缓存按钮和重入后的方向状态仍可能过期

- **缓存指针。** 先完成隐藏步进框所在作用域的同步，在范围 0 至 99、值为 0 时保存上按钮指针。将范围缩为 0 至 0，数值及主题配置均未变化。立即调用 scope->apply() 并通过原指针读取 isEnabled()。thememanager.cpp:1011 仅收集脏绑定和显式重试目标，themebinding.cpp:926–937 也可能跳过无差异的适配器应用。spinbox.cpp 和 doublespinbox.cpp:515–525 的获取函数只有再次调用时才刷新方向，原指针仍可观察到上按钮启用。
- **同步重入。** 两个控件的 updateStepButtons() 在第 631–641 行预先计算两个方向。初始值为 0，范围收为 0 至 0 后调用 stepDownButton()。上按钮禁用时的 EnabledChange 一次性回调恢复范围 0 至 99 并设值为 1，valueChanged 触发内层刷新，使两个方向都可用。外层恢复后仍用旧的 downEnabled=false 覆盖下按钮，读取入口本身也可能返回错误结果。

让显式同步能在样式无差异时核对实际方向。上按钮回调返回后按最新状态重新判定后续写入，或停止过期操作。验收时同时检查缓存指针与重新获取的指针，覆盖范围收放、wrapping、只读和禁用。避免轮询及全库无条件重解析。

本轮完成调用链静态推演、核心文件扫描和已跟踪源码差异格式检查。复用第二轮交付记录中 Qt 5.15.2、Qt 6.8.3 MSVC Debug 的 tsticonproperties 各 1/1 通过及 tststage4theme、编辑器、插件和 Gallery 编译结果。未重跑测试。以上反例为静态推演，GUI 运行行为与独立 demo 构建尚未验证。

### S07.2 第一轮结论

**待修正。** 基线 `e52a7b3`，CMakeLists.txt、include、src、tests 下 27 个新增或修改文件（含 inputpalettesync.h 和 inputpalettesync.cpp），内容指纹 `3236230e`。D-067 至 D-069 为 P1，D-070 至 D-072 为 P2。S07.3 待复审通过后启动。

静态核对五种控件的错误状态、共享调色板、编辑器与 viewport 绑定、步进按钮及滚动条同步，执行核心实现扫描和已跟踪源码差异格式检查。复用交付记录中 Qt 5.15.2 和 Qt 6.8.3 MSVC Debug 的 tstthemeresolver、tsticonproperties 各配置 2/2 通过及 tststage4theme、编辑器、插件和 Gallery 的编译结果。本轮未重跑测试。以下反例为源码推演，实际 GUI 交互、富文本显示及独立 demo 构建尚未验证。

### D-067 · P1 · 错误状态刷新后可能向已销毁的控件或以过期状态发信号

src/animatedwidgets/inputs/ 下 plaintextedit.cpp:158、textedit.cpp:160、textbrowser.cpp:157、spinbox.cpp:369 和 doublespinbox.cpp:369 在外观对象返回 true 后直接发出 hasErrorChanged(error)。internal/multilineinputappearance.cpp:966–972 和 internal/spinboxappearance.cpp:978–983 在写入状态后刷新调色板。为错误态配置不同文字色，调用 setHasError(true)，让 PaletteChange 过滤器在 internal/inputpalettesync.cpp:117 同步销毁宿主并消费事件。内部保护返回后外层仍会访问失效的 this。若过滤器只回设 false，外层又会发出过期的 true。

五个公开入口均需在刷新后检查存活和最终状态，确保只通知仍有效的变更。核对回调销毁、回设及正常单次通知，避免外层过期信号污染组合输入框。

### D-068 · P1 · 浮动滚动条首次显示时可能访问已释放的轴

src/animatedwidgets/scrollbars/overlayscrollbar.cpp:205–209、274–286、503–504。使隐藏轴的主题变脏，连接 scrollBarStyleChanged 直连槽销毁 OverlayScrollBar，再扩大滚动范围触发首次显示。ensureCurrent() 可经 scrollbar.cpp:216 同步发信号。析构后轴所属的 Private 已释放，读取 axis.overlayBar 本身就不安全，外层仍会继续处理另一轴。

在同步前保留控制器弱引用，返回后先确认控制器仍存活再访问轴。核对两轴之间及几何、显示回调后的访问顺序。覆盖纵轴首次显示时销毁、单独移除轴及正常双轴显示。

### D-069 · P1 · 上下文切换回调后仍向子控件传递旧裸指针

src/animatedwidgets/inputs/internal/spinboxappearance.cpp:663–674、multilineinputappearance.cpp:465–481、693–699。可见控件切换到上下文 A 时，themebinding.cpp:291–301 会立即同步。若 A 的文字色触发 PaletteChange，回调释放 A 但保留控件，外层仅检查宿主，继续把原参数传给步进按钮或滚动条。子绑定会再次通过失效的 context 获取管理器。若回调改为切到 B，外层则可能把子控件重新绑回 A。

在进入回调前记录目标管理器的弱引用并核对宿主最新的显式绑定。宿主或任一子控件同步返回后，目标失效或请求被替代时停止旧传播。区分清除显式上下文和固定当前继承上下文。验证 A 被销毁、A 重入切到 B、恢复继承及后续重挂父节点。

### D-070 · P2 · 替换同父级 viewport 时遗漏透明属性与事件监听

src/animatedwidgets/inputs/internal/multilineinputappearance.cpp:144、195–205、1348–1353。先创建以编辑器为父对象的 QWidget 并开启 autoFillBackground，再调用 setViewport()。ChildAdded 在构造子控件时已发出，当时 viewport() 仍是旧对象。安装同父级 viewport 时无需重新设置父对象，因而可能漏掉 attachViewport()。新视口保留不透明背景，后续调色板和焦点变更也缺少监听。

通过实际 viewport 安装路径接入三个多行控件，例如覆盖 setupViewport 并保留 Qt 基类行为。安全解除旧监听，初始化新视口的透明属性和调色板，核对同父级、不同父级、重复替换及相关浮动滚动条监听。

### D-071 · P2 · 步进框替换内部编辑器后仍依赖初始化时的缓存

spinbox.cpp:55、doublespinbox.cpp:55 只在初始化时传入 lineEdit()。internal/spinboxappearance.cpp:170–171、208–222、1483–1489 的调色板提供器和边距更新都读取 m_editor。派生控件通过 QAbstractSpinBox::setLineEdit() 安装带显式调色板的新编辑器后，旧弱引用失效。再修改文字色或内边距时，新编辑器缺少同步和事件监听。

通过宿主查询当前编辑器，替换后更新监听、调色板、边距和必要的连接。避免重复创建主题绑定或重复连接。覆盖整数与浮点控件的替换和再次切换主题。

### D-072 · P2 · 隐藏步进框在值不变时可能保留过期的方向状态

spinbox.cpp 和 doublespinbox.cpp:59–60、548–554、607–610。既有启用路径依赖 valueChanged、启用或只读事件及绘制。初值为 0 的隐藏控件执行 setRange(0, 0)，数值未变也没有绘制，上按钮可仍处于启用状态。此时显式 scope->apply() 仅同步外观，读取的按钮状态与 stepEnabled() 不一致。边界切换 wrapping 也需核对。

在显式同步或读取方向状态的有效入口按当前 stepEnabled() 更新上下按钮，保持用户数值和范围。核对隐藏控件范围收窄与放宽、wrapping、只读和禁用，避免依赖首次绘制完成同步。

## S07.1 复审

### S07.1 第四轮结论

**S07.1 已通过，S07.2 待开始。** 基线 `3797d6e`，沿用第三轮统计范围，28 个新增或修改文件内容指纹 `ffeebe30`。D-063 本轮核销，沿用第二轮 D-062、D-064、D-065、D-066 的结论。当前子阶段无未关闭的阻塞项。

**D-063 通过。** src/animatedwidgets/inputs/lineedit.cpp:400–461 先拦截同步重入，再区分独立更新与延迟补刷。第四次回调产生的新颜色由下一批按最新目标写入。单次独立更新最多执行 4 轮同步和 2 批各 4 轮的补刷。持续交替设色时不再自行排队。若最后一轮回调仍修改目标，实际颜色可能与目标暂时不同，第 1189–1190 行的下一次独立更新可重置预算并恢复同步。补刷绑定控件生命周期，同步回调后检查弱引用。

本轮完成调色板调用链静态推演、针对性扫描和已跟踪源码差异格式核对。扫描中的 DEP-7 为数值工具函数风格建议。复用第四轮交付记录中 Qt 5.15.2 与 Qt 6.8.3 MSVC Debug 的 tsticonproperties 各 1/1 通过及 tststage4theme 编译结果。未重跑测试。真实窗口下的调色板回调和事件循环行为、独立 demo 构建仍待验证。

### S07.1 第三轮结论

**待修正。** 基线 `3797d6e`，沿用第二轮统计范围，28 个新增或修改文件内容指纹 `c349702e`。D-062、D-064、D-065、D-066 沿用第二轮通过结论。D-063 的有限重入和销毁路径通过静态复核，持续振荡仍有一处 P2 缺口。S07.2 待复审通过后启动。

#### D-063 · P2 · 持续振荡时零延时补刷会自行反复排队

src/animatedwidgets/inputs/lineedit.cpp:1118–1168 已能在第四轮回调写入紫色目标后安排一次补刷。回调读取最新状态，提前发生的新修改不会被旧值覆盖，控件销毁时由 QObject 上下文取消投递。

若 PaletteChange 过滤器在文字为红色时调用 setTextColor(蓝)，为蓝色时调用 setTextColor(红)，外部只需首次设置红色。四轮依次写入红、蓝、红、蓝，退出时实际为蓝、目标为红。第 1165 行在调用 updateTextPalette() 前清除调度标志，补刷重复相同四轮，再次满足第 1160–1164 行的排队条件。每次只有一个待执行任务，但只要控件和过滤器存活，事件循环会持续执行零延时任务。第三轮交付的验收场景 8 只验证了队列长度与调用栈深度。

保留有限重入的最新值补刷，给同一次外部更新引发的连续补刷设置停止条件。达到限制后停止主动调度，允许新的独立修改重新触发同步。持续振荡时以回到事件循环空闲为验收目标。复核四次回调后停止、补刷前换色、销毁、持续交替和移除过滤器后重新设色。

本轮静态复核调色板更新与定时器路径，完成针对性扫描及已跟踪源码差异格式检查。复用第三轮交付记录中 Qt 5.15.2 和 Qt 6.8.3 MSVC Debug 的 tsticonproperties 各 1/1 通过及 tststage4theme 编译结果。未重跑测试，实际窗口事件循环与独立 demo 构建尚未验证。

### S07.1 第二轮结论

**待修正。** 基线 `3797d6e`，CMakeLists.txt、include、src、tests 下 28 个新增或修改文件（含 inputstyles.h 和 inputstyles.cpp），内容指纹 `5287b954`。D-062、D-064、D-065、D-066 通过。D-063 仍有一处 P2 遗漏，S07.2 待复审通过后启动。

| 编号 | 复核依据 |
|---|---|
| D-062 | lineedit.cpp:222–224、344–346、1171–1186 在虚边距调用及调色板回调后检查存活，失效时停止后续访问。 |
| D-064 | lineedit.cpp:179、1078、1197、1209 以及 inputlayoutoption.h:16 将 qreal 保留至绘制几何。tsticonproperties.cpp:196–233 核对元属性及 0、0.4、1.5、2.5 线宽。 |
| D-065 | searchlineedit.cpp:512–547 在原模型上更新或清空 HighlightRole，避免外观变化重置当前索引。逐行写入后检查对象存活及模型归属。 |
| D-066 | iconlineedit.cpp:66–67、198–213 为前后图标写入宿主管理值，包括显式 false。themebinding.cpp:612–637 将宿主配置与子控件用户覆盖分开合成。 |

#### D-063 · P2 · 同步轮次耗尽时仍丢失最后一次有效文字颜色

单次重入已修正。src/animatedwidgets/inputs/lineedit.cpp:1087–1105、1137–1143 最多同步四轮，退出守卫无条件清除 m_paletteSyncPending。对已构造的无主题输入框安装有限次 PaletteChange 过滤器，外部调用 setTextColor(红)，前四次事件依次调用 setTextColor(蓝、绿、黄、紫)，随后过滤器停止修改。四轮实际写入红、蓝、绿、黄，最后产生的紫色只进入解析目标，实际 QPalette::Text 仍为黄色。当前状态已记录，同状态重绘无法补齐。

保留同步工作量上限。达到上限时若实际颜色仍落后于最新目标，保留待同步请求并合并后续补刷。补刷读取最新状态，控件销毁时取消，持续振荡时避免无限任务链。核对单次重入、第四轮产生最终更新、补刷前再次修改及销毁。验收以目标文字颜色和实际调色板一致为准。

本轮完成针对性静态扫描、调用链与非 GUI 断言复核、已跟踪源码差异格式检查。复用第二轮交付记录中 Qt 5.15.2、Qt 6.8.3 MSVC Debug 的 tstthemeresolver、tsticonproperties 各配置 2/2 通过及受影响 GUI 目标编译结果。未重跑测试。上述反例为静态推演，实际 GUI 行为与独立 demo 构建尚未验证。

### S07.1 第一轮结论

**待修正。** 基线 `3797d6e`，CMakeLists.txt、include、src、tests 下 23 个新增或修改文件（含 inputstyles.h 和 inputstyles.cpp），内容指纹 `419207e0`。D-062 为 P1，D-063 至 D-066 为 P2。S07.2 待复审通过后启动。

静态复核四种单行输入框的初始化、类型链、状态解析、调色板、图标同步及搜索建议模型。完成核心文件静态扫描和已跟踪源码差异格式检查。复用交付记录中 Qt 5.15.2、Qt 6.8.3 MSVC Debug 的 tstthemeresolver、tsticonproperties、tstbuttonstatecolors 各配置 3/3 通过及相关 GUI 目标编译结果。未重跑测试。以下反例为静态推演，窗口交互与独立 demo 构建尚未验证。

### D-062 · P1 · 更新边距的同步回调后可能访问已释放的输入框

include/animatedwidgets/inputs/lineedit.h:177 将 updateContentMargins() 声明为虚函数。派生类调用基类实现后发出信号，直连槽销毁已构造的输入框。切换主题修改 contentPadding 触发几何更新时，src/animatedwidgets/inputs/lineedit.cpp:338–340 在虚调用后继续经已释放的 Private 读取 m_owner。第 220–221 行的局部重算也有相同路径。

在虚调用返回后的下一次对象访问前检查已有 ownerGuard，适配器返回 Destroyed，局部重算立即退出。沿 renderer、重置、尺寸 setter、LayoutDirectionChange 和 StyleChange/Polish 调用链检查同类访问，尤其是第 1138–1140 行 updateTextPalette() 同步触发事件后仍更新边距的路径。

### D-063 · P2 · PaletteChange 重入时丢失最新文字颜色

src/animatedwidgets/inputs/lineedit.cpp:581–599、1037–1100、1172。无主题时为输入框安装一次性 PaletteChange 事件过滤器，外层 setTextColor(红) 触发事件，过滤器调用 setTextColor(蓝)。内层更新解析目标和已应用状态后因 m_updatingPalette 直接返回，外层只清标志。实际 QPalette::Text 保留红色，解析结果为蓝色，后续同状态绘制也不会补刷。

记录更新期间发生的有效目标变化，在外层返回后按最新结果合并补刷，避免自发 PaletteChange 无限递归。核对颜色重入、状态重入、回调销毁及无关调色板角色保留。

### D-064 · P2 · 输入框将有效的小数线宽提前取整

src/animatedwidgets/style/inputstyles.cpp:80–81 接受 qreal，tests/tstthemeresolver.cpp:4818–4832 断言组合状态线宽为 2.5。src/animatedwidgets/inputs/lineedit.cpp:178、1052、1162–1165 在进入绘制前取整，2.5 变成 3，聚焦线宽 0.4 变成 0 并跳过边框。include/animatedwidgets/inputs/inputlayoutoption.h:16 也使用 int。

将浮点线宽保留到描边几何，仅在必须使用整数的边距计算处取整。核对基础和状态线宽 0、0.4、1.5、2.5，检查共用布局选项的其他输入控件。保持测量使用稳定基础值。

### D-065 · P2 · 修改高亮样式会重置候选列表并改变回车结果

src/animatedwidgets/inputs/searchlineedit.cpp:157–160、490–509、551–564。打开搜索建议后通过键盘选中第二条，仅切换高亮颜色。rebuildSuggestionModel() 调用 clear() 使当前索引失效，随后按回车可能走第 0 行回退并激活第一条。高亮开关和加粗变化走相同路径。

样式变化时按现有行更新 HighlightRole，关闭高亮或失配时清除旧角色。保留选中项、当前索引和滚动位置。核对重入时模型、弹层及输入框的存活，候选内容变化仍可正常重建。

### D-066 · P2 · 图标提示的最终值依赖子按钮先前的值

src/animatedwidgets/inputs/iconlineedit.cpp:178–184、201–207、268–285。主题 A 显式设置 leadingIconHint=false，内部 HoverIconButton 初值也为 false，相等判断跳过同步。主题 B 保留输入框规则并为 HoverIconButton 增加 iconHint=true。输入框目标无变化，内部按钮独立绑定后可变为 true，输入框 getter 直接读取子按钮，结果与父级显式配置相反。尾部图标同理。

按配置来源确定内部图标属性的归属，避免仅凭当前值相等跳过必要同步。父控件下发与用户实例覆盖应可区分。核对同值首次应用、仅改变按钮主题、父级清除覆盖及反向切换后的两侧图标。

## S06 复审

### S06 第三轮结论

**S06 已通过，S07 待开始。** 基线 `cbadb4d`，include、src、tests 下 28 个变更文件内容指纹 `e584c9cd`。D-059 本轮核销，沿用第二轮 D-056、D-057、D-058、D-060、D-061 的结论。当前阶段无未关闭的阻塞项。

**D-059 通过。** src/animatedwidgets/buttons/animatedbuttonbase.cpp:630–646 的 hasBackgroundFill() 主动查询 Hover、Pressed 和 Checked，并继续遍历已声明的稀疏状态键。HoverButton 与 HoverIconButton 未选中时也能识别仅由主题推导的选中背景。第 595–628 行批量清空覆盖 Checked、Focus 和显式组合。tests/tstthemeresolver.cpp:4500–4565 对两个类型链验证了无显式 Checked 声明时的推导结果、批量清空与移除覆盖后的恢复。

本轮静态复核控件查询入口、默认值和纯数据回归断言，差异格式检查通过。复用第三轮交付记录中 Qt 5.15.2 与 Qt 6.8.3 MSVC Debug 的 tstthemeresolver 各 1/1 通过及 tstbuttontheme 编译链接结果。未重跑测试。控件实例查询和 GUI 交互仅静态推演，独立 demo 未单独构建。

### S06 第二轮结论

**待修正。** 基线 `cbadb4d`，include、src、tests 下 28 个变更文件内容指纹 `5ca28bae`。D-056、D-057、D-058、D-060、D-061 通过。D-059 的批量清除已修正，查询仍有一处 P2 遗漏。S07 待复审通过后启动。

| 编号 | 复核依据 |
|---|---|
| D-056 | themebinding.cpp:768–779、882–905 复用同一轮捕获的全局快照，回调后通过新采集的上下文核对版本。 |
| D-057 | animatedbuttonbase.cpp:258–262、366–379、878–910 将刷新放到局部重算及尺寸更新的末尾，适配器回调后检查弱引用，失效时返回 Destroyed。 |
| D-058 | styleresolverv2.cpp:566–602 区分背景专用顺序和其他字段的显式子集匹配。tstthemeresolver.cpp:4375–4443 覆盖两种声明顺序、边框色与宽度、可推导文字及背景。 |
| D-060 | animatedbuttonbase.cpp:426–428、735–738、1265–1271、1357–1360 补充按下、释放、拖动与显示时的刷新，并在绘制前按状态差异补齐 setDown 路径。 |
| D-061 | animatedbuttonbase.cpp:200–205、249–256、330–335、1308、1327 统一判定颜色有效性和透明度，基础边框变化触发布局更新。 |

#### D-059 · P2 · 未选中时漏查仅由主题推导的 Checked 背景

src/animatedwidgets/buttons/animatedbuttonbase.cpp:595–645 已按稀疏键清空 Focus 和组合背景。hasBackgroundFill() 除常态和当前状态外，只主动查询 Hover、Pressed，再遍历显式声明键。src/animatedwidgets/style/styleresolverv2.cpp:1234–1269 收集的键不包含纯推导状态。

使用可选中、未选中且未悬停的 HoverButton，主题设置实色 backgroundColor 和 setCheckedIntensity(0.2)。分别调用 clearBackgroundFill(ButtonState::Hover) 和 clearBackgroundFill(ButtonState::Pressed)。常态透明，悬停和按下均为空。显式系数使第 345–348 行跳过 Checked 的兄弟状态回退，第 672–679、1301–1307 行允许 Checked 使用全局背景。此时 backgroundFill(ButtonState::Checked) 非空，hasBackgroundFill() 却返回 false。选中后仅因查询了当前状态而变为 true。

将 Checked 纳入可独立推导的单态探测，保留稀疏键查询。核对选中前后查询均为真、批量清空后为假。tests/tstthemeresolver.cpp:4445 起现有断言覆盖显式键，可补充无 Checked 声明但解析结果非空的纯数据场景。控件查询入口仍需单独核对。

本轮完成核心实现静态扫描、调用链和断言复核、差异格式检查。复用第二轮交付记录中 Qt 5.15.2、Qt 6.8.3 MSVC Debug 的 tstthemeresolver、tstbuttonstatecolors 各配置 2/2 通过及 GUI 目标编译结果。未重跑测试。以上反例为源码推演，实际 GUI 行为与独立 demo 构建尚未验证。

### S06 第一轮结论

**待修正。** 基线 `cbadb4d`，include、src、tests 下 27 个变更文件内容指纹 `37ca8fd1`。D-056、D-057 为 P1，D-058 至 D-061 为 P2。S07 待复审通过后启动。

静态核对按钮绑定、角色和状态匹配、实例覆盖、动画目标、布局与绘制入口。完成核心实现静态扫描、回归断言和差异格式检查。复用交付记录中 Qt 5.15.2 和 Qt 6.8.3 MSVC Debug 的 tstthemeresolver、tstbuttonstatecolors 各配置 2/2 通过及受影响 GUI 目标编译结果。本轮未重跑测试。以下反例来自源码推演，GUI 运行行为及独立 demo 构建尚未验证。

### D-056 · P1 · 适配器返回后解引用可能已销毁的主题上下文

src/animatedwidgets/theme/themebinding.cpp:773–774、878–883，include/animatedwidgets/theme/themebinding.h:202。ScopeSnapshot::context 是裸指针。按钮适配器刷新状态时会调用可重写的 updateAnimationTargets()。若派生按钮在该回调中发出信号，直连槽释放独立 ThemeContext 并保留按钮，handleContextDestroyed() 会重绑，旧 snapshot.context 仍指向已释放对象。外层取得 postApplySnapshot 后，在检查上下文变化前再次读取旧管理器。

在构造本轮解析输入时保存原始 ThemeSnapshotPtr，投影与回填均使用同一次捕获。回调返回后只通过存活的上下文处理重绑，避免旧解析结果配上新快照。推演销毁上下文但保留按钮，以及回调内切换主题两条路径。

### D-057 · P1 · 刷新动画目标后继续访问已释放的按钮

src/animatedwidgets/buttons/animatedbuttonbase.cpp:248–250、355–363、724、781–815。refreshButtonState() 末尾调用虚函数 updateAnimationTargets()。派生按钮在该函数中发信号，直连槽销毁按钮。颜色变更使 visualChanged 为真，applyResolvedStyle() 在回调前检查 ownerGuard，返回后仍通过已释放的 Private 访问 m_owner。局部属性重算及外层尺寸 setter 也有回调后的更新操作。

将必要的更新移到可能销毁对象的调用之前，或在下一次访问前用局部弱引用检查。沿调用链核对适配器返回 Destroyed、局部重算和外层 setter 的退出路径。

### D-058 · P2 · 组合边框颜色与宽度命中不同规则

设计稿第 151–160 行规定，仅交互背景采用专用推导顺序。animatedbuttonbase.cpp:56–59 将 borderColor 也列为可推导字段，styleresolverv2.cpp:578–583、421–439 因而先筛选包含当前交互位的多态规则。同层设 Checked+Focus 为红色 3，Focus+Hover 为蓝色 1，Checked+Focus+Hover 下颜色命中蓝色，宽度命中 3，预期红色 3。

边框和可推导文字优先按通用显式子集规则匹配，缺失时再执行相应推导。保留背景专用顺序。tests/tstthemeresolver.cpp:4245–4296 仅有单条 Focus 边框，补双候选、交换声明顺序及颜色与宽度断言。

### D-059 · P2 · 批量清除与查询遗漏焦点和组合背景

animatedbuttonbase.cpp:555–603。以 setBackgroundFill(StateSet, ...) 设置 Checked+Hover 组合背景，随后 clearBackgroundFills() 只写入常态及旧四个单态的空填充。未选中时 hasBackgroundFill() 可返回 false，命中组合后仍显示原填充。Focus 单态亦可复现。

按已声明的稀疏状态键处理背景，保留同键其他属性，区分显式清空和清除覆盖后的继承。查询须考虑未激活的已配置状态。避免展开状态组合全集。

### D-060 · P2 · 程序化按下与拖动时动画目标可能落后于实际状态

animatedbuttonbase.cpp:410、424–440、693–724、1208–1255。可见按钮指定不同的普通和按下背景，动画时长为零，调用继承的 setDown(true) 后触发重绘。Qt 改变按下状态并请求绘制，此路径没有 MouseButtonPress、KeyPress 或 toggled。initPaintOption() 读到 Pressed，但背景仍取上一次动画值。animateClick() 和按住鼠标拖出再拖回也需核对。

在状态变化后确保当前 StateSet 与动画目标一致，覆盖无信号的 setDown 和信号驱动的按下与释放。相同状态的重复绘制不得重启动画或重建解析树。核对普通、按下、恢复三帧的状态和视觉目标。

### D-061 · P2 · 无效边框色被计入布局宽度

animatedbuttonbase.cpp:211、318–323、1199–1201 通过 alpha() 判断基础边框。FilledIconButton 默认没有 normalBorder，resolvedstylev2.cpp:288–289 返回无效 QColor，其 alpha() 仍为 255。此时按 borderWidth 返回边距的自定义 Renderer 在测量时得到默认宽度 1，绘制时无效色已被转换为透明，宽度为 0。切为显式透明边框会改变相同外观的尺寸。

统一基础边框判定，保留 drawsBorder 语义，颜色分支同时判断 isValid() 与透明度。验证无边框、显式透明、可见边框三种布局输入和切换时的 updateGeometry()，保持临时状态宽度独立于稳定布局。

## S05 复审

### S05 第四轮结论

**S05 已通过，S06 待开始。** 基线 `6b49b88`，沿用第三轮统计范围，77 个现存文件内容指纹 `2a47fd9b`。D-048、D-050、D-052 本轮核销，沿用第二轮 D-049、D-051、D-053 和第三轮 D-054、D-055 的结论。当前阶段无未关闭的阻塞项。

| 编号 | 复核依据 |
|---|---|
| D-048 | thememanager.cpp:1305–1356 允许跨其他作用域查找重复请求，仅前序主题变更阻断本事务的尝试记录。两个独立作用域共用完成槽时，队列由 [A, B] 收敛至 [B] 再清空。修订号变化、隐藏绑定升级和已排队请求的完成通知均保留。 |
| D-050 | themescope.cpp:256–315 的工厂在动态属性写入前持有对象与根控件的弱引用。同步回调移除并重建作用域时，原初始化流程检查存活后退出，原工厂返回 nullptr。第 337–365 行清理前核对注册项和属性归属。 |
| D-052 | legacythemeprojection.cpp:295–338 对已移除 ID 跳过 Disable 和 Patch，仅由 Add 解除屏蔽。tstthemeresolver.cpp:3910–3926、3972–3987 验证显式启用仍受屏蔽，重新添加后采用新参数，其他特效继续继承。 |

本轮完成针对性静态扫描、调用链推演、回归断言与差异格式核对。复用第四轮交付记录中 Qt 5.15.2、Qt 6.8.3 MSVC Debug 的 tstthemeresolver、tstthemecodec、tstthememanager 各配置 3/3 通过及四个主题 GUI 测试目标、编辑器、Gallery 的编译链接结果。未重复运行测试。多作用域直连回调和控件销毁路径仅静态复核，独立 demo 未单独构建。

### S05 第三轮结论

**待修正。** 基线 `6b49b88`，沿用第二轮统计范围，77 个现存文件内容指纹 `35d61ce9`。D-054、D-055 原反例通过，沿用 D-049、D-051、D-053 的结论。D-048、D-050 仍为 P1，D-052 仍为 P2。S06 待复审通过后启动。

#### D-048 · P1 · 两个作用域共用完成槽时队列持续增长

单作用域的持续失败重试已受事务记录保护。取同一管理器下两个独立作用域 A、B，各修改一次圆角，在自动刷新前通过一次有效全局主题切换触发 commitCompleted。该信号直连槽每次依次调用 A.apply()、B.apply()，无需绑定。首次回调后队列为 [A, B]。处理 A 后剩 B，回调又追加 A、B，得到 [B, A, B]。处理 B 后得到 [A, B, A, B]。即使配置已全部提交，出队短路仍会通知，队列每轮净增一项。

src/animatedwidgets/theme/thememanager.cpp:1305–1336 遇到其他作用域就停止查重，且任何待处理作用域都会跳过本事务尝试记录。第 1019–1032 行的短路经第 903–906 行发出完成通知，第 1088 行持续排空。应在接收时按作用域及有效目标识别已覆盖请求，让无关作用域之间可以去重。保留真实目标变化、显式隐藏升级和已接收请求的完成通知。用有次数上限的推演检查首次提交、稳定阶段和新增修改。

#### D-050 · P1 · 同根重建时动态属性回调可释放构造中的作用域

原 ChildRemoved 递归移除已在解除父子关系前失效旧关联。src/animatedwidgets/theme/themescope.cpp:255–260 在构造期间先注册 this，再写入 _aw_themeScope。根控件的 DynamicPropertyChange 处理器在该属性变为有效时调用 remove(root)，第 428–431 行可找到并删除正在构造的作用域。返回后第 260 行继续访问 m_root。第 381、402 行的工厂弱引用要等 new 返回后才建立。此路径也可由 ChildRemoved 回调同根重建触发。

将可同步分发事件的注册后初始化移至构造完成且工厂已持有弱引用之后。写入属性、同步子树等回调后检查对象及根关联，失效时停止初始化，保留替代对象的注册记录。核对两个 create 重载的首次创建及移除后重建。

#### D-052 · P2 · Disable 提前撤销 Remove 的屏蔽标记

tests/tstthemeresolver.cpp:3938–3953 已验证 Remove → Patch 和 Remove → Patch → Add。若族规则添加 sheen，变体依次 Remove → Disable → Patch(enabled=true)，src/animatedwidgets/style/internal/legacythemeprojection.cpp:323–325 的 Disable 会移除 removedIds 记录，后续 Patch 重新启用特效。旧 styleresolver.cpp:517–533 对已不存在的特效忽略 Disable 与 Patch。令已移除 ID 保持屏蔽直至 Add，补充插入 Disable 后的投影及解析断言。

#### 已通过项与验证范围

- D-054：themebinding.cpp:344–354、706、843 在已写回默认状态后利用解析计划触发强制恢复，覆盖先清除最后一项覆盖再修改步长的路径。
- D-055：thememanager.cpp:572–573、903–906、941–946、1310–1324 保留跨管理器完成责任，连续同目标重复请求在接收时短路，已排队的短路与校验失败可发出完成通知。不同作用域间的重复接收见 D-048。

本轮完成核心实现静态扫描、调用链和测试断言复核、差异格式检查。复用第三轮交付中 Qt 5.15.2 和 Qt 6.8.3 MSVC Debug 的 tstthemeresolver、tstthemecodec、tstthememanager 各配置 3/3 通过及受影响 GUI 目标编译结果。未重跑测试。上述反例为静态推演，GUI 运行行为及独立 demo 构建尚未验证。

### S05 第二轮结论

**待修正。** 基线 `6b49b88`，沿用第一轮统计范围，本轮 77 个现存文件内容指纹 `c7da616c`。D-049、D-051、D-053 通过。D-048、D-050 仍为 P1，D-052、D-054 仍为 P2，新增 D-055（P2）。S06 待复审通过后启动。

| 编号 | 复核依据 |
|---|---|
| D-049 | themescope.cpp:344–370 两个 create 重载都在上下文回调后检查对象存活、挂接状态和根控件。 |
| D-051 | thememanager.cpp:901–922、955–977 在校验前与 QSS 回调后核对上下文，保留显式同步标志转交当前管理器。原隐藏同步遗漏已修正，转交失败时的通知另见 D-055。 |
| D-053 | legacythemeprojection.cpp:339 起将 Clear 显式投影为默认引用。tstthemeresolver.cpp:3881 起覆盖变体清除与其他变体继续继承。 |

#### D-048 · P1 · 持续失败的绑定仍会让重入提交无限排队

无变化的成功提交已短路。让一个适配器持续返回 PrecheckFailed，将 changed 或 commitCompleted 直连至同一作用域的 apply()。themebinding.cpp:802–813 保留失败标志，themescope.cpp:1260–1275 将该失败视为待处理工作。thememanager.cpp:990–993 清除失败标志后重试，1028–1036 再次通知，1215–1242 继续排队。作用域校验成功，因此 hasFailedValidationFor 无法阻止该循环。

在同一事务内识别已尝试且目标未变的失败绑定，避免通知回调无条件重试。保留事务结束后的主动重试、目标变化后的新批次和隐藏绑定首次升级。验证两个直连入口的有界次数及失败诊断。

#### D-050 · P1 · 解除 QObject 父子关系时仍可递归移除

原 QSS 销毁根控件路径已修正。themescope.cpp:396–405 先调用 setParent(nullptr)，到第 300 行才在 detachFromRoot 内标记移除。旧根同步收到 ChildRemoved 时，若 childEvent 或事件过滤器再次调用 ThemeScope::remove(root)，仍能查到原对象并进入第二次移除。内层释放作用域后，外层第 403 行可能解引用已清空的 QPointer。

在首个可重入调用前建立移除状态，保证嵌套 remove 幂等，父对象变更返回后复查存活。同步检查析构分支第 286–289 行以及同根重建时的注册表归属。

#### D-052 · P2 · Remove 后接 Patch 会重新启用已移除的特效

单独 Remove 及 Remove 后 Add 已修复。button 添加 sheen，button:filled 依次 removeEffect、patchEffect 同一 ID。legacythemeprojection.cpp:309–312 清除 removedIds 中的记录，并在找不到目标时创建启用项。旧 styleresolver.cpp:517–519 对不存在的目标忽略 Patch。保留移除标记直到显式 Add，补充 Remove → Patch 和 Remove → Patch → Add 的投影与 V2 解析断言。

#### D-054 · P2 · 先清除最后一项覆盖再修改步长仍读取旧状态色

先修改步长再清除覆盖已修复。反向操作时，无主题 FilledButton 设置并清除唯一圆角覆盖，animatedbuttonbase.cpp:244–246 将按 15 推导的 Hover 写回状态槽。themebinding.cpp:835 将 m_hasAppliedStyle 置为 false。随后 setDarkerStep(0) 在第 344–352 行跳过同步，第 697 行也会提前返回。animatedbuttonbase.cpp:300–302 优先读取非空旧填充。

区分从未解析与已写回默认派生值的状态。步长变化时刷新已生成的状态值，保留显式颜色、主题系数和未初始化控件的默认行为。核对两个操作顺序。

#### D-055 · P2 · 已返回 queued 的请求可能丢失完成报告

设计稿第 815 行要求排队请求完成时发出 commitCompleted。thememanager.cpp:922、977 将 A 已排队的请求转交空闲 B，B 通过 runTopLevelOperation 以 fromQueue=false 执行。若 B 的 schema 拒绝配置，第 941–949 行仅返回错误。A 的 drainPendingOperations 在第 1046 行丢弃返回值，两端均未通知。另一路径是同一通知内连续两次提交同一待处理作用域，第二次已返回 queued，但第 998–1003 行短路时没有完成通知。

明确排队请求的完成责任。跨管理器转交、校验失败和出队短路均应可观察，避免重复通知。可在接收重复请求时直接返回未排队的短路结果。与 D-048 共同验证回调不会形成循环。

本轮完成核心实现静态扫描、源码调用链、非 GUI 回归断言与差异格式核对。复用第二轮交付中 Qt 5.15.2、Qt 6.8.3 MSVC Debug 的 tstthemeresolver、tstthemecodec、tstthememanager 各配置 3/3 通过和受影响 GUI 目标编译结果。未重复运行测试。上述反例为静态推演，GUI 路径未实跑，独立 demo 未单独构建。

### S05 第一轮结论

**待修正。** 基线 `6b49b88`，构建文件、源码、测试、未跟踪的 LegacyThemeProjection 源文件和独立示例共 75 个现存文件，内容指纹 `1f20f6b3`。D-048 至 D-050 为 P1，D-051 至 D-054 为 P2。S06 待复审通过后启动。

静态核对作用域复用与移除、刷新队列、隐藏同步、绑定输入、按钮适配器和旧主题投影。核心实现已做针对性静态扫描，已跟踪源码差异格式检查通过。复用交付记录中 Qt 5.15.2、Qt 6.8.3 MSVC Debug 的 tstthemeresolver、tstthemecodec、tstthememanager 各配置 3/3 通过及 GUI 目标编译结果。本轮未运行测试。下述反例为源码推演，控件级回调、销毁与隐藏同步尚无运行期验证。独立 demo 未单独构建。

### D-048 · P1 · 无变化的重入 apply 可令事务队列无限循环

src/animatedwidgets/theme/thememanager.cpp:951–975、1142–1151，themescope.cpp:915–924。将作用域 changed 直连到调用该作用域 apply() 的槽。首次提交触发槽入队，出队后即使没有绑定且 shortCircuited 为真，仍发出 changed 和 commitCompleted，槽持续补回队列。仅监听完成信号并再次提交也可形成循环。

区分新修改、仍需同步的隐藏绑定和同一批次的重复提交。对已满足的重入请求直接短路，避免产生下一次相同通知。保留自动提交升级为显式隐藏同步及回调产生新批次时的 FIFO 行为。推演时给槽设置次数上限。

### D-049 · P1 · 同根切换上下文后可能返回悬空指针

src/animatedwidgets/theme/themescope.cpp:324–327、407–441。已有作用域的 changed 直连槽调用 ThemeScope::remove(root)，再调用 create(root, contextB)。setExplicitContext() 同步发出 changed，原作用域被移除并释放，外层仍返回 existing。参照带主题重载，回调之后检查弱引用和关联状态，已移除时返回 nullptr。

### D-050 · P1 · 移除作用域时根控件销毁导致重复释放

src/animatedwidgets/theme/themescope.cpp:245–246、285–316、375–376、983、1008–1047。作用域由根控件持有。移除外层作用域时，detachFromRoot(true) 仍保留 QObject 父对象并同步子作用域 QSS。若子作用域接管的样式表被外部改写，nativeStyleSheetConflict 直连槽销毁外层根控件，原作用域随父对象释放，remove() 返回后仍对旧指针执行 delete。

明确移除期间的销毁责任，在可能销毁对象的同步调用后检查存活，确保根控件、作用域和已排队任务均只清理一次。核对清除动态属性及恢复 QSS 期间的再次进入。

### D-051 · P2 · 作用域排队后切换上下文可能丢失隐藏同步

src/animatedwidgets/theme/thememanager.cpp:884–946、1126–1152、1182–1190。A 的发布回调内先请求 scope->apply()，再切换到 B。切换引发的拓扑刷新默认跳过隐藏绑定，A 出队时仍按 A 的 schema 校验，接着过滤掉已属于 B 的绑定，可能返回成功短路。显式提交已经取消自动刷新，隐藏绑定没有完成同步。

执行时及 QSS 回调返回后核对当前上下文。将仍有效的显式请求交给当前管理器执行并保留隐藏同步语义，或明确报告请求失效。验证最终报告、上下文及绑定目标值一致。

### D-052 · P2 · V1 变体移除特效的语义在投影中丢失

src/animatedwidgets/style/internal/legacythemeprojection.cpp:321–323、382–395。button 添加 sheen，button:filled 移除 sheen。每个选择器独立构造 WidgetStyleData，变体在自身空列表执行 removeEffect，无法屏蔽族规则。旧 styleresolver.cpp:535 从级联结果移除。投影应保留屏蔽语义，验证 FilledButton 不再继承该效果且其他变体仍继承。

### D-053 · P2 · V1 显式清除渲染器被当作未配置

src/animatedwidgets/style/internal/legacythemeprojection.cpp:329–332 对非 Set 值直接返回。stylerule.cpp:240 的 clearRenderer() 产生 Clear，旧 styleresolver.cpp:669 将其恢复为默认。button 指定渲染器且 button:filled 清除时，V2 仍会向上命中族渲染器。将 Clear 映射为显式默认引用，保留未配置时的继承。与 D-052 一起补投影到 V2 解析的非 GUI 回归。

### D-054 · P2 · 按钮运行时修改 darkerStep 后重新解析沿用旧步长

src/animatedwidgets/buttons/animatedbuttonbase.cpp:92、244–246、300、408–410、757–762、794 和 src/animatedwidgets/theme/themebinding.cpp:718。绑定初始化时将步长 15 写入解析配置，setDarkerStep(0) 仅更新控件成员。设置纯色 Normal 且没有显式 Hover 或主题推导系数时，清除圆角覆盖触发全量解析，旧步长推导出的 Hover 写回状态槽，优先于控件自身的动态计算。

运行时修改步长后同步更新绑定的推导输入并使旧结果失效，保留显式状态色与主题系数的既有优先级。核对步长为零、再次修改和清除无关覆盖的结果。

## S04 复审

### S04 第三轮结论

**S04 已通过，S05 待开始。** 源码基线 `788f588`，沿用前两轮 43 个现存文件的统计范围，内容指纹 `037652bf`，另删除 ThemeData 头文件与实现。D-045、D-047 本轮核销，沿用第二轮 D-041 至 D-044、D-046 的结论。当前阶段无未关闭的阻塞项。

| 编号 | 复核依据 |
|---|---|
| D-045 | 通过。themecodec.cpp:2006、2027、2100、2120 对 Unspecified 返回 colorScheme 诊断，按字段存在性写入和恢复显式空 QSS。tstthemecodec.cpp:591–652 覆盖对象和字节入口，并核对未设置 QSS 仍省略字段。 |
| D-047 | 通过。stylepreviewcanvas.cpp:75–117 在策略回调后、写入或清空主题前检查画布存活、同步序号、管理器版本及作用域存活与身份。主题写入后再次检查画布和操作有效性。绑定失败回退前核对序号与版本，回退复用同一同步函数。 |

本轮完成静态扫描、回调与回退路径推演、回归断言及差异格式核对。复用第三轮交付记录中 Qt 5.15.2 与 Qt 6.8.3 MSVC Debug 的 tstthemecodec 各 1/1 通过及编辑器、相关插件、tststage5theme 编译链接结果。未重复运行测试。GUI 重入与销毁仅静态复核，独立 demo 沿用第一轮静态检查结果。

### S04 第二轮结论

**待修正。** 源码基线 `788f588`，沿用第一轮 43 个现存文件的统计范围，内容指纹 `bab31cf4`，另删除 ThemeData 头文件与实现。D-041 至 D-044、D-046 通过。D-047 因存在失效访问提升为 P1，D-045 仍为 P2。S05 待复审通过后启动。

| 编号 | 复核依据 |
|---|---|
| D-041 | thememanager.cpp:847 的 ManagerFlagGuard 覆盖空重试通知。tstthememanager.cpp:706 验证次数上限、FIFO 和回调销毁。 |
| D-042 | thememanager.cpp:106 的拒绝报告仅取调用参数及缺省值。tstthememanager.cpp:432 核对拒绝字段和并发发布。 |
| D-043 | thememanager.cpp:762 在按名发布前校验当前 schema。tstthememanager.cpp:780 覆盖直接与出队失败及版本保持。 |
| D-044 | thememanager.cpp:92 复制规范化字符数据。tstthememanager.cpp:838 覆盖外部缓冲修改、同名关联和排队目标。 |
| D-046 | theme.cpp:668、679、1442、1454 在引用暴露后复制时隔离旧载荷。tstthemeresolver.cpp:321 覆盖旧令牌与规则引用。 |

#### D-047 · P1 · 策略回调后仍可能访问已销毁对象或覆盖新预览

原先从 themeChanged 排队切换的路径已按最终快照同步。但 styleeditor/preview/stylepreviewcanvas.cpp:82–89 设置策略后直接写入或清空作用域，第 129、133 行的存活与序号检查发生在写入之后。src/animatedwidgets/theme/themescope.cpp:234–237、266 明确允许 nativeStyleSheetConflict 直连槽销毁作用域。

预览 A 接管 QSS 后，由外部改写画布样式表，再清空预览。策略切回 Preserve 时控制器检测到冲突并同步发信号。若槽销毁作用域，第 89 行解引用已清空的 QPointer。若槽销毁画布，读取成员已不安全。若槽同步成功切到 B，外层仍清空 B 的作用域，管理器却保留 B。

在设置策略前捕获画布、目标作用域的弱引用和本次同步序号。回调返回后先检查存活和操作是否过期，再写主题或清空。正常发布与失败回退均应遵守同一规则。静态推演销毁、切换和清空分支，按项目约定仅编译 GUI 目标。

#### D-045 · P2 · 带旧载荷的主题仍有两类有损往返

纯新版和混合控件字段已能得到诊断。对 LegacyThemeBridge::makeLight() 分别调用 setColorScheme(Inherit) 和 setNativeStyleSheet(QString{})，仍能通过 src/animatedwidgets/style/themecodec.cpp:1985–2012。第 2013 行把 Unspecified 编为 isDark=false，第 2023 行省略显式空 QSS。第 2113 行经 theme.cpp:1399–1401 解码后分别变为 Light 和 hasNativeStyleSheet()==false。

对无法保留的语义返回字段诊断与空结果，或在 V1 可表达时保留字段存在性。补充两条非 GUI 回归，覆盖对象和字节入口，并保留正常 V1 往返。

本轮完成针对性静态扫描、调用链与回归断言复核、差异格式检查。沿用第二轮交付记录中 Qt 5.15.2、Qt 6.8.3 MSVC Debug 的三项非 GUI 测试各 3/3 通过以及编辑器、tststage5theme 和相关插件的编译结果。本轮未重跑测试，以上两项反例为静态推演。

### S04 第一轮结论

**待修正。** 源码基线 `788f588`，构建文件、源码、测试及独立示例共 43 个现存文件，内容指纹 `14c144ef`，另删除 ThemeData 头文件与实现。D-041 至 D-043 为 P1，D-044 至 D-047 为 P2，均待修正。D-012 的事务验收仍未通过，S05 待复审通过后启动。

静态检查覆盖注册、发布、通知队列、快照隔离、预览及过渡调用点。源码差异格式检查通过。复用交付记录中 Qt 5.15.2 与 Qt 6.8.3 MSVC Debug 的目标构建及非 GUI 测试结果（tstthemeresolver、tstthemecodec、tstthememanager 各配置 3/3 通过）。本轮反例由源码推演，未重新运行测试。独立 demo 仅静态核对。控件接入新版解析器及完整新版 JSON 分别按后续阶段推进。

### D-041 · P1 · 排队的空重试可无限触发完成通知

`src/animatedwidgets/theme/thememanager.cpp:490–530、799–842`。将 commitCompleted 直连到调用 retryFailedBindings() 的槽。没有绑定失败时，首次发布让重试入队，空重试在设置 m_inRetry 前再次发出完成通知，槽继续入队，队列无法排空，发布调用无法返回。

让递归保护覆盖空重试的完成通知，保留其他操作的 FIFO 顺序及上下文销毁保护。用带次数上限的直连槽验证首次重试收到完成通知，嵌套重试短路且不再入队，后续正常操作仍可执行。

### D-042 · P1 · 跨线程拒绝分支读取正在发布的状态

`src/animatedwidgets/theme/thememanager.cpp:225、423、448、471、492、862–867`。非 GUI 线程构造拒绝报告时读取非原子 m_revision，重试还通过 currentThemeName() 读取 m_currentSnapshot。GUI 线程并发发布会写入同一成员，形成数据竞争。现有 `tests/tstthememanager.cpp:390` 的主线程等待路径未覆盖并发写入。

拒绝报告只使用调用参数和明确约定的缺省值，或读取安全发布的报告数据。核对全部拒绝入口，避免在通知期间持锁。验证拒绝请求无状态变更且报告字段符合约定。

### D-043 · P1 · 按名称激活绕过当前特效校验

`src/animatedwidgets/theme/thememanager.cpp:676、696–728`。注册含合法特效参数的主题，注销特效并以相同 ID 注册参数范围更窄的 schema。此时按对象发布会校验失败，按名称发布仅验证注册项存在，直接提交旧快照。排队期间更换 schema 也能触发。参见 `src/animatedwidgets/theme/effectregistry.cpp:249、337` 和 `src/animatedwidgets/style/styleresolverv2.cpp:784`。

在执行按名激活时用当前上下文校验注册快照。覆盖直接和排队两种调用，确认失败后当前主题、关联来源、版本号和注册表均保持原值，排队失败通过完成报告返回。

### D-044 · P2 · 注册关联及队列名称共享外部缓冲

`src/animatedwidgets/theme/thememanager.cpp:70、459、596、725–727、761、865`。trimmed() 在无空白时可共享输入。用 QString::fromRawData 包装 Ocean 字符数组并按名激活，随后把首字符改成 X。当前快照仍叫 Ocean，关联名却变为 Xcean，同名替换不再刷新。排队的切换和移除同样可能改变目标。

入队前深复制规范化名称，激活时使用注册项自有名称。回归覆盖外部缓冲修改后的同名刷新、排队切换和移除。

### D-045 · P2 · V1 编码静默丢失新版配置

`src/animatedwidgets/style/themecodec.cpp:1966–1991`。以 Theme::create("Ocean").setCornerRadius(17) 导出，编码器只取旧载荷，缺失时写入默认 tokens 和空规则。调用成功却丢失显式圆角，带旧载荷的混合主题也会漏掉新版字段。

过渡期遇到无法无损表达的配置应返回空结果并报告具体诊断，确保保存入口传播失败。覆盖纯新版、混合主题和原有 V1 往返。完整新版格式仍归 S10。

### D-046 · P2 · 旧载荷可写引用绕过值复制

`src/animatedwidgets/style/theme.cpp:664、670、1415–1444`。先取 auto& tokens = LegacyThemeBridge::editTokens(a)，再执行 Theme b = a，随后修改 tokens.cornerRadius，副本 b 同步变化。editRules 和 editRule 同样暴露长期可写引用。已发布快照另有深复制，此处影响普通值复制及赋值。

改用局部值编辑后写回，或隔离可能已暴露引用的载荷。覆盖先取得引用再复制构造和赋值的顺序，并验证旧规则隔离。

### D-047 · P2 · 预览重入后作用域与管理器可能分离

`styleeditor/preview/stylepreviewcanvas.cpp:76–128` 和 `src/animatedwidgets/theme/thememanager.cpp:545`。预览 A 的 themeChanged 直连槽请求预览 B，内层收到 queued 后先写 B 作用域。管理器排空队列并切到 B 后，外层继续把 A 写回 Replace 作用域，两次调用均可返回成功。

将作用域与原生样式表策略同步到最终已提交主题，避免以排队回执提前应用，防止过期外层调用覆盖新结果。静态核对切换、清空及失败回退路径。

## S03 复审

### S03 第三轮结论

**S03 已通过，S04 待开始。** 源码基线 `66b37d8`。构建文件、代码、测试及 9 个独立示例共 48 个现存文件，内容指纹 `b9fb0e99`，另删除旧路径的 glassstyle.h。D-036、D-039、D-040 本轮核销，沿用第二轮 D-033、D-034、D-035、D-037、D-038 的阶段结论。当前阶段无未关闭的阻塞项。

| 编号 | 复核证据 |
| --- | --- |
| D-036 | `src/animatedwidgets/effects/surfacepipeline.cpp:316` 析构先标记销毁，移出活动列表并断开连接，再对已挂接且宿主仍存活的条目执行解绑。回调中移除自身或清空管线只会看到空列表。显式与主题添加均经第 167 行的销毁检查，原位替换保留身份和存活检查。静态复核通过。 |
| D-039 | 对照基线核对 `tests/tsteffecttheme.cpp`。两项新增 GUI 用例及其短生命周期计数器已移除，保留原有用例的接口适配及非 GUI 解析断言。 |
| D-040 | 源码和测试中已无 `applyShadowV2` 声明、定义或调用。保留 `ResolvedShadowV2`、几何差异判定与 `tests/tstthemeresolver.cpp:3474` 起的回归断言。S05/S07 接入宿主时按第三轮交付记录复核同步信号后的对象存活。 |

本轮执行静态扫描、差异格式检查和调用路径核对。复用第三轮交付记录中的 Qt 5.15.2、Qt 6.8.3 MSVC Debug 下 tsteffecttheme 编译链接结果及仍有效的前序非 GUI 结果。GUI 运行与析构重入行为尚未动态验证。独立 demo 缺少既有构建配置，仅完成静态核对。S10 继续验证有序特效和玻璃枚举的 JSON 往返。

### S03 第二轮结论

**待修正。** 源码基线 `66b37d8`。构建文件、代码、测试及 9 个独立示例共 48 个现存文件，内容指纹 `aba54153`，另删除旧路径的 glassstyle.h。原六项中五项通过本阶段复核，D-036 仍有析构重入缺口。新增 D-039、D-040。S04 待复审通过后启动。

| 编号 | 复核结果及证据 |
| --- | --- |
| D-033 | 静态通过。9 个示例的 10 处回调均改用 GlassStyle& 和 setter。独立目标没有既有构建配置，编译待验证 |
| D-034 | 纯数据通过。styleresolverv2.cpp:886 保留浮点几何和边缘，resolvedstylev2.cpp:416 联动几何失效。tstthemeresolver.cpp:3474 起验证差异及回放。实际宿主接入见 D-040 |
| D-035 | 覆盖记录和解析路径通过。GlassPatch 的 replace、mergeFrom、isEmpty 及相等比较覆盖两个枚举。surfaceeffects.cpp:147、179 和 styleresolver.cpp:636 接入写入及恢复。纯数据断言见 tstthemeresolver.cpp:3574 |
| D-036 | 部分通过。surfacepipeline.cpp:191–239 对替换中途移除、再次替换及管线销毁增加检查。析构遍历仍可被回调修改 |
| D-037 | 静态通过。surfaceeffects.cpp:615 先计算清除后的值，空配置跳过实例创建 |
| D-038 | 通过。glassstyle.cpp:481、685、739 对非法枚举保留原值并统一校验。纯数据断言见 tstthemeresolver.cpp:3626 |

本轮核对实际调用点、静态扫描和差异格式，复用交付记录中 Qt 5.15.2、Qt 6.8.3 的 tstthemeresolver 与 tstthemecodec 各 2/2 通过、tsteffecttheme 仅编译结果。GUI 行为和以下回调反例为静态推演。

### D-036 · P1 · 析构时仍在活动列表上执行可重入解绑

宿主仍存活时销毁管线，若 A 的 detachHost 通过持有的管线指针调用 removeEffect(A 的 ID)，`src/animatedwidgets/effects/surfacepipeline.cpp:307` 的析构循环仍能查到 A，且 attached 仍为 true。第 359–371 行会擦除正在遍历的元素，retireEffect 在第 99 行再次对 A 调用 detachHost。即使回调只执行一次，仍存在重复解绑和迭代器失效。第一轮要求的替换过程中销毁宿主时，其他仍挂接的实例也可能进入此路径。

修正与验收：析构先将活动条目移入局部所有权，再逐个解绑；明确拒绝析构期间的新挂接。静态核对回调移除自身、清空其他实例和再次添加三条路径，确保每个已挂接对象只解绑一次。

### D-039 · P2 · 新增 GUI 测试超出本阶段授权，且计数器寿命短于管线

相对基线新增 `tests/tsteffecttheme.cpp:2030` 和第 2136 行两个 GUI 用例，后者第 2174 行调用 showOffscreen。项目要求新增和运行 GUI 用例均需明确授权。第 2259 行起 Case B 中 pipeline 先于计数器构造，退出作用域时尾部特效及 C 的 detachHost 仍会写入寿命已结束的计数器。

修正与验收：将本阶段新增的 GUI 用例与原有 GUI 用例的必要接口适配区分处理，保留原有测试和已获授权的非 GUI 覆盖。新增 GUI 用例需明确授权方可纳入；若保留，计数器必须覆盖整个管线析构期。运行时结果单独标为待验证。

### D-040 · P2 · 新增阴影同步函数没有调用方且跨信号继续访问裸指针

`src/animatedwidgets/theme/internal/pipelineeffectsync.cpp:259` 的 applyShadowV2 仅有声明和定义，宿主 `src/animatedwidgets/shadow/shadowwidget.cpp:161` 仍走 V1。新函数连续调用多个 setter 并读回属性。`dropshadoweffect.cpp:151` 经 `visualeffect.cpp:77` 同步发出 changed，直连槽销毁宿主及阴影后下一次 setter 将访问失效对象。

修正与验收：按 S05/S07 的真实调用时间推迟引入该函数，或在实际消费入口建立覆盖完整批次的存活契约并处理销毁。保留 S03 的 V2 纯数据模型和几何差异验收。

### 后续阶段记录

目前 V1 的 `themecodec.cpp:1572` 和第 1636–1646 行只读写原十项字段，新增的 blurAlgorithm 与 blurOutput 在 V1 往返时会丢失。S10 直接切换 V2 时覆盖这两个字段的往返与错误路径。

### S03 第一轮结论

**待修正。** 源码基线 `66b37d8`，工作区中 37 个新增或修改的代码、测试与构建文件内容指纹 `c569b6af`，另删除旧路径 `include/animatedwidgets/glass/glassstyle.h`。D-033 至 D-036 为 P1，D-037、D-038 为 P2。S04 待复审通过后开始。

核对了特效声明顺序、整份覆盖、玻璃类型上移、注册表、渲染管线、实例覆盖和独立示例。D-017 的单一 moc 归属、公开枚举一致性及 CPU 检测路径符合设计。D-009 的声明顺序已覆盖，文件往返留在 S10。D-010 的主题层默认参数恢复已有用例，实例路径仍见 D-035。

本轮执行静态扫描、差异格式及调用方核对。复用交付记录中 Qt 5.15.2 与 Qt 6.8.3 下 tstthemeresolver、tststylepropertybuilder 各 2/2 通过及所列 GUI 目标编译结果。以下反例为静态推演。独立 demo 未在交付构建清单中。GUI 和重入行为尚未运行验证。

### D-033 · P1 · 独立示例仍使用已移除的玻璃回调签名

`include/animatedwidgets/effects/surfaceeffects.h:207` 将 GlassStyle 左值传入 edit，旧回调要求 GlassPatch&，模板实例化时参数不匹配。`demo/CMakeLists.txt:5` 收录的 9 个文件仍有 10 处旧调用，分别为 01_buttons:260、03_labels:253、04_switches:152、05_inputs:293、06_comboboxes:287、07_progressbars:259、08_sliders:321、10_containers:138 和 181、11_popups:192。

修正与验收：在 S03 同步改为 GlassStyle& 和对应 setter，检查回调内旧补丁专用表达式及相关说明。核对独立目标全部源文件，保留 V1 规则中仍有消费者的 GlassPatch。使用已有配置验证，缺少独立构建配置时记录静态核对范围。

### D-034 · P1 · 内置阴影路径丢失边缘与小数几何参数

`src/animatedwidgets/style/styleresolverv2.cpp:885` 将半径取整、偏移转 QPoint，省略 edges，handlesShadowBuiltIn 为真时又跳过通用特效栈。`include/animatedwidgets/style/shadowpatch.h:10` 的 ResolvedShadow 仅表示可见性、颜色、整数半径和偏移。仅将 LeftEdge 换为 RightEdge 时，声明变化，但 `resolvedstylev2.cpp:408` 无法标记 Shadow 和 Geometry。实际 `src/animatedwidgets/effects/dropshadoweffect.cpp:193` 逐边向上取整，零偏移下 12.2 应保留 13 像素边距。

修正与验收：让 V2 内置阴影目标保留 Qt::Edges、qreal 半径与 QPointF 偏移，贯通相等、差异、回放与宿主消费，明确受保护阴影的层序策略。扩展 `tests/tstthemeresolver.cpp:3399` 的纯数据用例，分别只改边、半径小数、偏移小数，验证几何失效及通用与内置路径的一致性。

### D-035 · P1 · 玻璃算法与输出模式的实例覆盖会被后续同步冲掉

对已应用主题的按钮设置 BoxGaussian 和 SampledResolution，再切到玻璃半径不同的主题。`src/animatedwidgets/effects/surfaceeffects.cpp:601` 排除这两个字段，第 646–671 行直接写实例。整份 setGlass 调用的 `include/animatedwidgets/style/glasspatch.h:23` 也未记录它们。新加入的 `src/animatedwidgets/theme/internal/pipelineeffectsync.cpp:252` 将解析目标的算法和输出无条件写回，实例选择会丢失。单字段 Inherit 也直接取类默认值。

修正与验收：让两项进入实例覆盖存储与合成路径，兼顾整份赋值、回调单字段、同值锁定和清除。切换主题及强制同步时保留显式字段，解除后恢复当前下层值。核对 `src/animatedwidgets/buttons/animatedbuttonbase.cpp:229` 的实际同步入口。

### D-036 · P1 · 原位替换期间可对已移除特效再次挂接宿主

`src/animatedwidgets/effects/surfacepipeline.cpp:171` 先把新实例 B 放入旧实例 A 的槽位，再经 retireEffect 调用 A 的虚函数 detachHost。若 A 在回调内移除同 ID 或换成 C，B 已退出管线。DispatchGuard 延长了 B 的存活期，外层仍会连接 B 并调用 attachHost，注册检查在此之后才进行。若回调销毁管线，第 83 行附近的 retireEffect 还会在回调后读取已失效的私有状态。

修正与验收：明确替换过程中实例何时可见，保证 attach/detach 成对。对 detachHost、attachHost 前后可能失效的管线与注册身份做检查，避免回调后继续操作已退出实例或访问已销毁的私有数据。静态推演回调移除、再次替换及销毁宿主三条路径，保持同 ID 正常替换的原位置。

### D-037 · P2 · 仅清除玻璃覆盖就会分配实例

无主题且 hasGlass() 为假的按钮调用 `effects()->setGlass([](GlassStyle& g) { g.setBlurRadius(Inherit); })`。`surfaceeffects.cpp:628` 因存在清除字段而排除默认值短路，随后 `pipelineeffectsync.cpp:181` 调用 glass(true)。空操作会使 hasGlass() 变为真。

修正与验收：先清除覆盖，再按最终目标判断是否需要实例。无玻璃且仅清除缺省字段时保持惰性，若下层确实启用玻璃仍应恢复。

### D-038 · P2 · 强类型玻璃枚举绕过有效范围校验

`src/animatedwidgets/style/glassstyle.cpp:628` 和第 678 行附近的解析器直接接受同类型 QVariant。整数 99 会被拒绝，而转成 BlurAlgorithm 或 BlurOutput 后可以通过。第 437–440 行的强类型样式编码还会将非法枚举静默转换为 Auto 或 FullResolution。

修正与验收：让强类型、整数、名称三条路径遵循同一枚举范围。保留非法值至校验并返回字段诊断。用纯数据用例验证越界枚举和合法 Auto、SimdGaussian。

### 验证边界与后续阶段

`tests/tsteffecttheme.cpp:2083` 手工构造实例、排序并直接对同一指针调用 applyValidatedProperties，能覆盖属性写入，无法证明 PipelineEffectSync 重复同步时复用实例。后续接入需核对真实 prepare/apply 流程。另需在 S09/S10 落实宽容模式，未知 ID 当前仍进入 resolvedEffects，而 `pipelineeffectsync.cpp:475` 对未注册 ID 返回失败。

## S02 复审

### S02 第三轮结论

**S02 已通过，S03 待开始。** 源码基线 `bf543af`，工作区 S01/S02 相关 32 个文件内容指纹 `d5f829b3`。D-030 至 D-032 本轮核销，沿用第二轮 D-025 至 D-029 的结论。当前阶段无未关闭的阻塞项。

| 编号 | 复核证据 |
| --- | --- |
| D-030 | `src/animatedwidgets/style/resolvedstylev2.cpp:318` 比较计划结构，第 340 行起将 statePlanChanged 纳入空差异判断。第 389 行起按声明标记类别并替换变化的计划。`tests/tstthemeresolver.cpp:2970` 起覆盖单态相同而组合边框不同、空差异短路、冷热缓存及等价计划重建。 |
| D-031 | `resolvedstylev2.cpp:419` 起按需转显式时传递完整目标状态表，反向挂载计划时清除旧表。第 465 行起回放差异。测试第 3046 行起验证同值字段、部分修改、空状态包和移除，结合前一组覆盖四种模式转换。 |
| D-032 | 已移除相关状态交叉生成及枚举比较路径。结构相等和冷缓存比较均不触发状态求值。测试第 3125 行起验证比较后两侧缓存为零，首次查询后仅增加一个条目。 |

性能口径：热缓存下的 K 为旧计划生命周期内访问过的不同规范状态数，包含历史访问。计划变化时读取 K 个键并重求对应状态，临时键列表占 O(K)，复制属性及新缓存另计。交付记录中的量级估算还受映射查找、语义绑定数量及属性载荷复制成本影响。

验证范围为源码、回归断言、静态扫描和差异格式核对。复用第三轮交付记录中的 Qt 5.15.2、Qt 6.8.3 MSVC Debug 构建与 tstthemeresolver 各 1/1 通过结果。forButton 默认步长已对齐为 15。后续 S03 验证特效管线，S05–S08 验证真实绑定及控件接入。

### S02 第二轮结论

**待修正。** 源码基线 `bf543af`，工作区 S01/S02 相关 32 个文件内容指纹 `ffa3ea0b`。原五项复现路径已修正。新增 D-030、D-031 两项 P1 和 D-032 一项 P2。S03 待复审通过后开始。

本轮静态追踪解析计划、缓存、差异回放、校验与新增非 GUI 断言，执行静态扫描和差异格式检查。按项目约定复用第二轮交付记录中的 Qt 5.15.2 和 Qt 6.8.3 下 tstthemeresolver 各 1/1 通过及 tstsurfacefill 编译结果。以下新增反例为源码推演。

| 原编号 | 核销证据 |
| --- | --- |
| D-025 | 默认查询通过 ResolvedStatePlan 按规范化掩码求值，显式请求可用 isStateResolved 区分。测试第 2607–2730 行覆盖默认组合与扩展状态。差异回放另见 D-030、D-031 |
| D-026 | ButtonLegacy 支持同层兄弟状态回退、显式零和跨层隔离。测试第 2737 行显式传入 15。接入时注意 forButton() 默认步长 8 与现有按钮 15 的差异，建议对齐默认值或显式要求调用方传入实际步长 |
| D-027 | surfacefill.cpp 第 443、446、528 行共用遮罩合成，测试第 2805 行起覆盖选中后 Auto 交互 |
| D-028 | styleresolverv2.cpp 第 104、126、671、841 行按字段严格校验并跳过无效系数，测试第 2843 行起覆盖非法类型与合法零值 |
| D-029 | resolvedstylev2.cpp 第 120 行与属性读取共用状态规范化和基础回退，测试第 2907 行起核对来源 |

### D-030 · P1 · 组合结果改变时相等比较和空差异判断漏报

设置支持 Focus、Checked，保留默认按需模式。A 在 ButtonStyle 同层声明 focus 红边框和 checked 蓝边框。B 保留按钮族 focus 红边框，将 checked 蓝边框移至 FilledButtonStyle。单独聚焦均红，单独选中均蓝。聚焦且选中时 A 由同层优先级得到红色，B 由更具体的控件层得到蓝色。

`src/animatedwidgets/style/styleresolverv2.cpp:726` 生成的相关键遗漏这组隐式并集。`src/animatedwidgets/style/resolvedstylev2.cpp:313` 仅比较采样键，误判 A 等于 B。第 417 行附近已识别计划改变，但第 339 行 isEmpty 忽略 statePlanChanged。按空差异短路的调用方继续使用旧计划，边框类别也未标记。

修正与验收：将影响可观察结果的计划变更纳入相等、空差异和类别失效判定。可按规则结构保守失效并重求当前活跃状态。避免靠追加特定组合或枚举幂集修补。覆盖冷缓存、已查询组合、等价计划重建和跳过空差异的真实调用路径。

### D-031 · P1 · 从按需模式切到显式状态时丢失相同字段

同一份样式设置红色基础背景、蓝色 hover。A 默认按需解析，B 仅请求 Hover。两者的 Hover 结果一致，compute 按解析值比较，未写入蓝色。A 的实际 states 容器为空。applyTo 清除旧计划后仅回放增量，导致 Hover 未求解，背景回退为红色。即使无条件调用 applyTo 也会复现。

证据见 `src/animatedwidgets/style/resolvedstylev2.cpp:351`、425 行及 `src/animatedwidgets/style/styleresolverv2.cpp:1205` 附近。切换至显式模式时完整传递目标状态表，或在释放旧计划前物化目标所需状态。验收按需 → 显式 → 按需，覆盖相同状态值、仅修改一个字段和空状态包，逐项核对 isStateResolved、属性值及与目标快照相等。

### D-032 · P2 · 差异比较预生成交叉组合，复杂度报告偏低

`src/animatedwidgets/style/styleresolverv2.cpp:790` 附近对持续态包与多状态交互包做双层循环。两组各有 P、M 项时，即使去重后结果很小，也执行 P × M 次组合尝试。随后相等比较和差异计算对并集逐项调用 findState，触发两边的缓存填充。交付记录第 263–266 行按原稿行号给出的线性规模未计入该成本。普通查询按需生效，比较两份计划时仍会求解从未查询的组合。

建议与 D-030 一并采用结构比较和按需失效，等价计划优先短路。更新复杂度说明，区分构建、首次查询、命中及差异计算，核对多条声明下未访问组合的缓存增长。保持控件侧无需枚举组合。

### S02 第一轮结论

**待修正。** 源码基线 `bf543af`，工作区 S01/S02 相关 31 个文件（CMake、style 头文件与实现、解析器测试）内容指纹 `32703243`。D-025、D-026 为 P1，D-027 至 D-029 为 P2。S03 待 S02 复审通过后启动。

已核对角色优先、局部 Replace 截断、同层与跨层悬停色、显式零与 Inherit、正负强度和禁用倍率，以及差异应用的往返断言。D-002、D-007、D-013、D-018 的本阶段用例符合预期。D-004、D-006 仍需以下状态路径验证。执行静态扫描和差异检查，复用交付记录中 Qt 5.15.2、Qt 6.8.3 下 tstthemeresolver 各 1/1 通过及 tstsurfacefill 仅编译通过的结果。以下反例为源码推演，本轮未重复运行测试。

### D-025 · P1 · 默认解析遗漏组合状态和扩展状态

给 FilledButton 配置红色基础背景和绿色 checked:hover，指定支持 Checked、Hover，保留默认空 requestedStates。查询 checked | hover 会返回红色。即使设置了单独的 checked 背景，组合查询也会跳过该持续态。Error、ReadOnly、Selected 的单态同样缺失。

`src/animatedwidgets/style/styleresolverv2.cpp:762` 仅预生成五个单态，`src/animatedwidgets/style/resolvedstylev2.cpp:182` 精确查找失败后直接返回基础值。现有 `tests/tstthemeresolver.cpp:2414`、第 2464、2482 行都显式指定请求集合。

修正与验收：定义空请求的完整语义。默认路径按支持能力覆盖可达组合，或按需解析并缓存。既要命中显式组合，也要覆盖只声明 checked 时的 checked:hover 推导。显式限定请求时应能区分未求解与真正回退基础值。验收空请求下的组合、扩展单态，以及只改变组合颜色时的差异。

### D-026 · P1 · 缺省 Auto 丢失按钮已有的回退来源

同层常态红、显式悬停蓝，省略按下、选中及所有系数。现有按钮按下会将蓝色再调整一级，选中优先取显式按下，其次从悬停推导。V2 对单独的按下和选中均从红色基础值推导。即使传入按钮系数 115、130、130，颜色来源仍有差异。

对照 `src/animatedwidgets/buttons/animatedbuttonbase.cpp:288` 至第 300 行、`src/animatedwidgets/style/styleresolverv2.cpp:275` 和第 368–395 行。`tests/tstthemeresolver.cpp:2172` 只核对单个悬停因子的数学结果。设计稿第 86 行要求保留控件原有 Auto 行为。

修正与验收：给 Auto 提供可按控件指定的同层回退来源策略，在显式目标及持续态专用规则之后执行。覆盖显式 Hover、显式 Pressed、仅 Normal 和显式零强度，避免跨层借用低优先级状态色。

### D-027 · P2 · 图片的 Auto 交互推导覆盖已有选中遮罩

图片基础背景设置 checkedIntensity = -0.5，悬停系数缺省。显式请求 checked:hover 时先生成白色遮罩，随后 Auto 直接改写为黑色遮罩，选中反馈消失，结果与普通 hover 相同。

`src/animatedwidgets/style/styleresolverv2.cpp:382` 串联推导，`src/animatedwidgets/style/stylederivation.cpp:66` 调用 adjusted，`src/animatedwidgets/style/surfacefill.cpp:421` 直接赋值。第 513 行附近的显式强度路径已有 source-over 合成。

修正与验收：保留原 Auto 的遮罩强度，在 V2 路径上与既有遮罩合成。覆盖显式选中加 Auto 悬停、按下和原图已有遮罩的情况，比较合成颜色及 Alpha。保持无前置遮罩的 Auto 结果。

### D-028 · P2 · 内置数值字段可绕过校验并变成显式零

通过 `ThemeData::setGlobalProperty()` 给 hoverIntensity 写入有效红色 QColor，validateSnapshot 返回无错误。读取系数时转换失败返回 0，覆盖原本的继承或 Auto 行为。cornerRadius 写入 1.6 也可因整数转换舍入而通过。

`src/animatedwidgets/style/styleresolverv2.cpp:570` 按输入类型提前 continue，第 592 行只检查 toInt 转换结果，第 476 行读取系数未检查转换成功标志。

修正与验收：先按内置字段约束校验类型、有限性、整数精度和范围，转换失败不得作为有效系数。加入错类型、小数、溢出及合法零值对照，并核对返回字段路径。自定义字段保留扩展校验入口。

### D-029 · P2 · 属性读取与来源追踪使用不同的状态键

启用 collectTrace，查询 Disabled | Hover 的背景。属性读取按 Disabled 返回，trace.find 却按原始组合查找并返回空。查询悬停时继承的基础圆角也会得到值却没有对应来源。

`src/animatedwidgets/style/styleresolverv2.cpp:792` 按有效状态保存，`src/animatedwidgets/style/resolvedstylev2.cpp:88` 直接查原键，属性读取在第 182–189 行执行归一化和基础回退。

修正与验收：查询与追踪复用同一套支持状态过滤、归一化和基础回退语义。覆盖 Disabled | Hover、Pressed | Hover、被过滤的状态及静态属性，核对 trace.resolvedValue 与实际读取值一致。

## S01 复审

### S01 第三轮复审结论

**S01 已通过，S02 待开始。** 源码基线 `bf543af`，工作区 S01 相关 25 个文件的内容指纹 `ac360e2f`。D-022、D-024 本轮核销，沿用第二轮 D-021、D-023 的通过结论。本阶段无未关闭的阻塞项。

| 编号 | 修正与证据 |
| --- | --- |
| D-022 | 通过。`stylesnapshotutils.cpp:36` 独立复制字符串。主题名、类型与角色、特效及渲染器 ID、属性键在存储边界分离。图片路径直接写入副本成员。`tests/tstthemeresolver.cpp:1817` 起的用例在发布后改写预先取得的缓冲，核对原主题、派生主题和已发布快照的名称、路径及按原键查找结果。 |
| D-024 | 通过。`surfacefill.cpp:450` 的 detachedCopy 直接分离路径、渐变色标、网格点和光带，保留填充类型。`stylesnapshotutils.cpp:50` 复用该入口。`tests/tstthemeresolver.cpp:1875` 起验证图片转纯色及空填充后，写入、派生和快照往返均保留类型与有效值。 |

本轮完成源码路径、回归断言、静态扫描和差异格式核对。复用第三轮交付记录中 Qt 5.15.2 与 Qt 6.8.3 的 MSVC Debug 构建及 tstthemeresolver 各 1/1 通过结果。D-004 与 D-013 的实际解析效果继续按阶段验证。空白渲染器标识的诊断语义留待 S02/S04 处理。

### 第二轮结论

**待修正。** 源码基线 `bf543af`，23 个 S01 文件的工作区内容指纹 `c9fe0379`。D-021、D-023 通过。D-022 已修正原始载荷指针案例，仍需隔离共享字符串。新增 D-024 记录复制改变填充类型的回归。S02 待复审通过后开始。

| 编号 | 核对结果 |
| --- | --- |
| D-021 | 通过。按钮及主题所有者的链式操作保留值类别，临时代理 setter 按值返回重新绑定的视图。见 `buttonstyles.h:79`、第 204、428 行及 `tests/tstthemeresolver.cpp:1578` 起的编译期断言和第 1665 行合法链式调用 |
| D-022 | 部分通过。第 1760 行起已覆盖顶层和嵌套 SurfaceFill 指针、大型自定义类型及原生 QSS。图片路径和配置标识仍有共享写入路径 |
| D-023 | 通过。`effectstyledata.cpp:75` 将 Inherit 归一为移除。测试第 1915 行起在主题和按钮两层验证移除、重加顺延及禁用保留位置 |

本轮核对源码、测试断言和交付记录，执行静态扫描及差异格式检查。复用实施者记录的 Qt 5.15.2、Qt 6.8.3 下 tstthemeresolver 通过和 AnimatedWidgetsWidgets 构建结果。以下案例为静态推演，尚待回归验证。

### D-022 · P1 · 图片路径与标识仍可能共享外部可写缓冲

```cpp
QString path = QStringLiteral("a.png");
QChar* writable = path.data();
auto theme = ThemeData::create(QStringLiteral("Ocean"));
theme.setBackgroundColor(SurfaceFill::fromImage(path));
auto snap = theme.snapshot();
writable[0] = QLatin1Char('b');
```

`src/animatedwidgets/style/internal/stylesnapshotutils.cpp:44` 将等值的新字符串交给 `setImageSource()`。该方法在 `surfacefill.cpp:310` 仅当内容不同才赋值，因此原路径缓冲仍可共享。未含首尾空白的主题名也可通过 `themedata.cpp:378`、第 1009 行从 trimmed() 共享到快照。类似路径包括 `styleprimitives.cpp:89` 的类型与角色、`effectstyledata.cpp:63` 的特效 ID 及 `rendererref.cpp:67` 的渲染器 ID。外部改写角色还可能改变已插入的映射键。

修正与验收：在写入边界取得独立的字符串存储，包括标识和键。为 SurfaceFill 提供保持值语义的内部分离操作。用预先取得的可写缓冲修改原始路径、主题名及角色，验证原主题、派生主题和已发布快照仍保留原值并按原键查找。

### D-024 · P1 · 快照分离会把纯色背景改回图片

```cpp
auto fill = SurfaceFill::fromImage(QStringLiteral("a.png"));
fill.setSolidColor(QColor(Qt::red));
auto theme = ThemeData::create(QStringLiteral("Ocean"));
theme.setBackgroundColor(fill);
```

`surfacefill.cpp:225` 的 setSolidColor 切换类型但保留路径。写入主题经过 `themedata.cpp:494` 和 `stylesnapshotutils.cpp:41`，复制函数看到非空路径就调用 setImageSource。该方法在 `surfacefill.cpp:309` 无条件设置 Image，导致存储值偏离传入的 Solid。传入无效颜色切换到 None 时也会发生同样的类型变化。

修正与验收：复制时直接分离底层数据，避免调用会改变类型的公开 setter。分别验证 Image 转 Solid、Image 转 None 后经过写入、派生和快照往返，类型与有效内容均保持一致。两项修正可共用同一分离实现。

### 第一轮结论

**待修正。** 源码基线 `bf543af`，S01 工作区 23 个文件（CMake、style 头文件与实现、快照工具及解析器测试），按 Git 文件列表顺序汇总的内容指纹 `fb62c39b`。D-021、D-022 为阻塞项，D-023 需同步修正。S02 待复审通过后开始。

静态复核了新增公开类型、CMake 依赖、代理引用、稀疏写入、复制与快照、声明顺序及五项新增用例。当前 Style 层保持 Core / Gui 依赖。显式零值、透明色、单字段清除和同键替换已有对应验收。D-004 的颜色推导及 D-013 的实际继承结果仍需后续阶段验证。交付记录报告 Qt 5.15.2、Qt 6.8.3 下 tstthemeresolver 均通过且 AnimatedWidgetsWidgets 编译成功。本轮复用交付记录，以下新增案例为静态推演。

### D-021 · P1 · 临时所有者经过链式操作后可生成悬垂状态代理

```cpp
auto proxy = FilledButtonStyle().setCornerRadius(12).hover();
proxy.setBorderWidth(2);
```

`buttonstyles.h:144` 的 setter 返回 `Derived&`，临时量经此调用成为左值表达式，选中第 69 行的左值 hover。C++17 可直接构造局部代理，复制和移动禁用仍允许这条路径。第一句结束时按钮样式销毁，第二句经 `stateproxy.h:44` 的借用引用向已销毁的存储写入。`themedata.h:140`、第 183 行的全局状态代理同样可达。另需检查 `auto& p = button.hover().setBorderWidth(2)`，临时代理的 setter 返回自身左值引用，分号后代理本身失效。

修正与验收：所有返回所有者的链式操作（包括 add、disable 和清除）保留调用方值类别。右值代理 setter 可按值返回新视图，避免泄露临时代理的左值引用。扩展 `tests/tstthemeresolver.cpp:1494` 的编译期检查，覆盖经过 setter 和 add 的右值路径，同时保留左值组合调用与临时样式传给 add 的合法写法。

### D-022 · P1 · 共享 QVariant 叶子可绕过快照隔离

```cpp
auto theme = ThemeData::create(QStringLiteral("Ocean"));
QVariant value = QVariant::fromValue(SurfaceFill::solid(Qt::red));
auto* fill = static_cast<SurfaceFill*>(value.data());
theme.setGlobalProperty(QStringLiteral("backgroundColor"), value);
auto snapshot = theme.snapshot();
*fill = SurfaceFill::solid(Qt::blue);
```

`src/animatedwidgets/style/internal/stylesnapshotutils.cpp:16` 递归重建 Map、Hash 和 List，其他类型直接复制 QVariant。SurfaceFill 使用共享的堆存储，写入前获取的可写地址可直接改变共享对象，绕过后续写时复制。`themedata.cpp:575` 和第 705 行写入、快照都经过相同路径。已有第 1574 行测试覆盖容器元素引用，缺少共享叶子地址案例。

修正与验收：在值进入样式存储时为共享叶子建立独立载荷，覆盖顶层和嵌套属性。保留调用方可写地址并修改原值，确认样式、派生副本及已发布快照仍为红色。核对 Qt 5 与 Qt 6 的分离行为。

### D-023 · P2 · 显式 Inherit 特效仍占用声明顺序

`EffectStyleData` 公开 `EffectPolicy::Inherit`。将有效 ID 的策略改为 Inherit，再通过 `ThemeData::addEffect()` 或 `WidgetStyleData::setEffect()` 写入，`src/animatedwidgets/style/effectstyledata.cpp:68` 仍将其插入列表。contains 返回真，快照残留条目，重新启用时沿用旧位置。与 remove 恢复未指定状态的语义冲突。

修正与验收：在共享写入入口把 Inherit 归一为删除，或仅用条目缺席表达继承。主题与控件两层都验证 A、B 两项中清除 A 后仅剩 B，再次添加 A 得到 B、A。禁用标记继续保留原位置。

### 非阻塞接口说明

`RendererRef::byId()` 将空白名称转换为 None，`WidgetStyleData::setRenderer()` 继而清除原配置。建议在发布校验接口定稿时明确空白 ID 的诊断或清除语义，避免输入错误与显式 Inherit 混淆。

## S00 复审

### 第三轮复审结论

**S00 已通过，S01 待开始。** 源码基线 `bf543af`，第三轮交付稿 Git blob `8c8c9666`（状态回写前）。本轮核销 D-014、D-020，沿用第二轮 D-015 至 D-019 的通过结论。D-001 至 D-013 仍按责任阶段验证实现。

| 编号 | 核对结果 | 交付稿与源码依据 |
| --- | --- | --- |
| D-014 | 通过。S03 仅切换玻璃配置消费者，完整 GlassPatch 随按值持有它的 StyleRulePatch 保留至 S10 | 设计稿第 845、857、904 行，`include/animatedwidgets/style/stylerule.h:97` |
| D-014 | 通过。S10 同步切换公开补丁编解码签名和往返用例，再删除 ThemePatch、ThemeTokens 等旧类型 | 设计稿第 866、868、887、912 行，`include/animatedwidgets/style/themecodec.h:33` 和 `tests/tstthemecodec.cpp:199` |
| D-014 | 通过。独立 demo 中 12 个源文件直接使用 ThemePtr 或 ThemeBuilder。S04 同步替换，S05、S08、S10 跟随其余接口切换，S11 完成演示升级 | 设计稿第 859、862、866、868、893 行，`demo/01_buttons.cpp:64` 和第 189 行 |
| D-020 | 通过。S11、S12 按直接影响选择最小非 GUI 用例，复用仍有效的已有结果。GUI 目标按需编译 | 设计稿第 869–870、986 行 |

本轮静态核对阶段表、公开头文件、测试与示例引用。各阶段的真实构建结果和运行行为由实施阶段验证。S01 以 S00.1 第 3 项的首次公开清单为边界，公开 Theme 值接口在 S04 切换。

### 第二轮复审结论

第二轮结论为待修正。源码基线 `bf543af`，修订交付稿 Git blob `125a81a2`（状态回写前）。5 项设计通过，D-014 仍阻塞，D-020 需统一验证范围。S01 待复审通过后启动。本轮按纯文档阶段核对公开头、源码引用、测试入口、阶段表与交接记录，未编译或运行测试。

### 第二轮逐项核销

| 编号 | 结果 | 修订稿证据与剩余工作 |
| --- | --- | --- |
| D-014 | P1 待修正 | 第 843–866、904、912 行已补 S04 根目标值类型切换。S03、S08 仍有公开接口引用待退出类型，详见下方 |
| D-015 | 设计通过 | 第 745–759 行已限定 S01 无冲突类型，七种同名类型分配到 S03、S07、S08 原位处理。S07 的 31 项为新增数，另有 2 项同名切换 |
| D-016 | 设计通过 | 第 605–612、731–743 行采用独立内置目录及显式 codecContext()，首次加载无需等待 Widgets 初始化 |
| D-017 | 设计通过 | 第 761–765 行固定公开枚举和唯一 moc 目标，AVX2 私有化。S03 实现须保留 blurprocessor.cpp:352 的运行时 CPU 能力检查 |
| D-018 | 设计通过 | 第 685、775、1006 行统一一次倍率，纯色与渐变期望有效 Alpha 均为 0.18 |
| D-019 | 设计通过 | 第 769–829 行补齐公共属性、提交结果、批量跳过项及同根显式上下文切换 |
| D-020 | P2 待修正 | 第 927–938 行已补原遗漏类型。测试入口统计为 16 个 APPLESS、6 个 GUILESS、8 个 MAIN。第 869–870 行与第 986 行的运行范围冲突 |

### 第二轮待修正范围

- **D-014，S03**。`include/animatedwidgets/style/stylerule.h:62` 暴露 GlassPatch 引用，第 97 行按值持有该类型。`src/animatedwidgets/style/stylerule.cpp:203` 和 `tests/tstthemeresolver.cpp:462` 也直接使用旧接口。仅将编解码器依赖下沉无法满足 S03 退出公开的要求。明确同阶段替换成员、访问器和调用方，或保留其完整定义到最后一个公开消费者退出。
- **D-014，S08**。`include/animatedwidgets/style/themecodec.h:33` 至第 46 行公开的 patch 编解码签名仍涉及 ThemePatch 和 ThemeTokens。`tests/tstthemecodec.cpp:199` 按值创建并往返 ThemePatch。将这些签名及用例明确分配到 S08 同步切换，或把相关类型和接口一起留到 S10 切换。同步 S00.3 中 tstthemecodec 的责任阶段。独立 demo 的 12 个文件在 S04 删除 ThemePtr 后到 S11 之间也有构建空档，需将其直接依赖的最小改造前移，S11 保留完整演示升级。
- **D-020**。将 S11 的全部九项和 S12 的全量非 GUI 回归改为候选范围。按直接影响选择最小用例，未失效的通过结果继续复用。保留 GUI 目标按需编译约定。交接记录中“无提前删除缺口”的结论待上述逐项核对后更新。

### 第一轮记录（交付稿 `fb50a3be`）

静态核对设计稿第 680–865 行、根目录与子目录 CMake、公开声明、旧类型引用、作用域绑定、填充绘制和 Qt Test 入口。按 S00 文档阶段约定未编译或运行程序。以下为计划的可实施性审查，构建风险来自依赖追踪。

### D-014 · P1 · 删除旧类型的阶段早于最后一个消费者

S00.2 第 779–783 行在 S04 移除 ThemePtr、ThemeBuilder，S08 清零 ThemePatch、ThemeTokens，S10 才切换 ThemeCodec。根 CMake 第 70–71、91 行始终将编解码器编入 AnimatedWidgetsStyle。`src/animatedwidgets/style/themecodec.cpp:1994` 返回 ThemePtr，第 2031、2040、2066 行仍构造其余三个类型。`include/animatedwidgets/style/styleresolver.h:24`、`include/animatedwidgets/theme/themescope.h:46` 和 `include/animatedwidgets/theme/themebinding.h:119` 也直接使用 ThemePtr。编辑器预览同时依赖这些接口。独立 demo 的 12 个源文件仍引用旧类型，计划到 S11 才接入。

修正要求：按符号列出最后消费者、首次可用替代和删除阶段。把编解码器所需的最小值模型、作用域签名、测试及示例直接调用点与删除操作放在同一阶段，或延后删除至调用点切换。区分基础签名切换和后续完整功能，避免引入长期兼容层。复审逐个检查 S04、S05、S08 的目标依赖闭包。

### D-015 · P1 · S01 新样式与现存同名公开类型的首次共存时间冲突

第 735–736、775 行要求 S01 落地强类型样式，现有同名类型到 S03、S07 或 S08 才处理。例见 `include/animatedwidgets/glass/glassstyle.h:11`、`include/animatedwidgets/sliders/sliderstyle.h:415` 和 `include/animatedwidgets/progressbars/progressbarstyle.h:250`。同一命名空间的两份定义不能同时进入控件翻译单元。

修正要求：固定 S01 实际公开的类型清单。冲突类型可先完成内部数据模型，待对应阶段原位重设或同步改名所有调用方。明确 GlassStyle 在 S01 和 S03 各自的归属及唯一 moc 目标。

### D-016 · P1 · 默认编解码上下文存在首次调用顺序依赖

第 729–733 行将默认提供者安装放在 defaultContext 初始化时，却要求仅链接 Widgets 即可让无参 load 自动使用它。`src/animatedwidgets/theme/themecontext.cpp:101` 按首次调用构造局部静态对象。若应用首先调用 Theme::load，提供者尚未安装，静态链接也无法单靠链接关系保证初始化。显式转换同样无法直接满足接收 codecContext 引用的隐式调用。

修正要求：确定唯一的初始化契约和可编译签名。说明纯 Style、首次调用即加载、默认上下文已就绪及显式上下文四条路径的注册表来源，明确提供者寿命和卸载处理。可采用独立内置类型表与显式 context.codecContext()，同步修订正文示例和严格模式规则。

### D-017 · P2 · GlassStyle 跨目标条件编译定义不一致

`include/animatedwidgets/glass/glassstyle.h:19` 和第 41 行按 AVX2 宏改变公开枚举和内联默认算法。根 CMake 第 599 行只向 AnimatedWidgetsWidgets 及其消费者提供该宏。按原定义上移后，启用 AVX2 时 Style 与 Widgets 可看到不同的类型和元对象枚举。

修正要求：让公开类型与编译特性解耦，将具体算法选择放到运行层，或在类型归属目标统一导出特性并保证 moc 和消费者一致。核对开关两种配置的声明与依赖。

### D-018 · P2 · 禁用透明度倍率可能应用两次

第 685 行要求同时乘到填充和色标，正文约定为基础不透明度的单次倍率。`src/animatedwidgets/style/surfacefillpainter.cpp:166` 叠加整体 opacity，色标另有自身 Alpha。两处都乘 0.45，原本不透明的渐变有效值会降至 0.2025。现有 `src/animatedwidgets/style/surfacefill.cpp:387` 只缩放整体透明度。

修正要求：约定有效 Alpha 为原始有效 Alpha 乘一次倍率。加入整体 0.8、色标 0.5、倍率 0.45 得 0.18 的验收例，覆盖纯色与渐变。

### D-019 · P2 · 核心签名和结果类型仍有互斥选项

第 744–765 行同时给出 addTheme 返回 bool 与 ThemeCommitReport 两种选择，loadTheme 缺少返回类型。第 682 行约定批量报告含跳过项，报告字段未覆盖。第 755–756 行 create 的默认空指针也未说明同根复用时显式上下文冲突如何处理，可能重现 D-005。

修正要求：定下唯一签名，写清校验失败、已入队、提交后部分失败的返回含义和批量跳过项；同根传入不同上下文时明确切换或拒绝。对照公共属性讨论补记表面色、成功色、警告色、错误色及动画缓动的归属或移除决策。

### D-020 · P2 · 控件责任清单与验证范围需要校准

S00.5 第 846–865 行宣称 12 族，表中实际为 15 组控件加预设。公开可构造类型 `HierarchicalComboBox`、`ComboListPopup` 和 `CascaderColumnView` 未说明独立接入或随宿主处理。见 `include/animatedwidgets/comboboxes/hierarchicalcombobox.h:17`、`include/animatedwidgets/comboboxes/combolistpopup.h:20`、`include/animatedwidgets/popups/cascadercolumnview.h:15`。第 776–777 行验证说明还需区分编译与运行，`tstsurfacefill`、`tstglass`、`tsteffecttheme` 均有 GUI 依赖。

修正要求：标注上述类型的责任阶段、继承来源或排除理由，统一统计口径。将 GUI 目标明确标为仅按需编译，列出可运行的最小非 GUI 验证范围。复审以更新后的清单和静态证据为准。

## 设计决议复核

本轮直接重设主题接口与文件格式。下表为当前决议，后文保留原审查证据。

| 编号 | 设计稿依据 | 验证重点 |
| --- | --- | --- |
| D-006、D-007 | 状态色推导与优先级、同层匹配规则 | 组合背景使用专用顺序，分层解析保留来源 |
| D-008 | 合并刷新与立即应用 | 隐藏控件同步、重入延迟及提交报告 |
| D-009、D-010 | 状态、角色和特效，特效按类型整体覆盖 | 有序数组往返、同类型覆盖保留位置、缺省参数取自身默认值 |
| D-011 | 编解码上下文 | 显式上下文与按类型引用的稳定标识 |
| D-012 | 发布事务与重入 | 通知批次结束后按序处理独立预览 |
| D-013 | 单项恢复继承 | `Inherit` 清除单字段，显式零值可保留 |

## 分阶段交付与复审记录

### S07.5～S07.8 · 阴影容器、弹层、下拉框与日历族合并接入（第一轮待复审交付）

起始源码基线 `666b7ae`，按合并实施节奏连续完成 S07.5、S07.6、S07.7、S07.8 四个子阶段共 26 个控件的原生 V2 样式接入、命名冲突迁移、非 GUI 回归验证及双 Qt 编译验证，统一进入独立复审。

#### 共享纯数据层（`AnimatedWidgetsStyle`，零 `Qt::Widgets` 依赖）

- 变更文件：`include/animatedwidgets/style/styleprimitives.h`、`src/animatedwidgets/style/styleprimitives.cpp`、`src/animatedwidgets/style/resolvedstylev2.cpp`、`include/animatedwidgets/style/styleresolverv2.h`、`src/animatedwidgets/style/styleresolverv2.cpp`、`CMakeLists.txt`。
- 新增 40 项规范属性名（弹层、下拉框、标签与日历专属属性），并在 `categoryForProperty()`、`builtInPropertyKind()` 与四组语义绑定辅助方法（`standardContainerBindings`、`standardPopupBindings`、`standardComboBoxBindings`、`standardCalendarBindings`）中统一注册校验与变更分类。
- 静态扫描确认 `include/animatedwidgets/style/` 与 `src/animatedwidgets/style/` 不包含任何 `QWidget`、`QApplication` 或 `QtWidgets` 依赖。

#### S07.5 · 阴影与卡片容器（2 个控件）

- 新增文件：`include/animatedwidgets/style/containerstyles.h`、`src/animatedwidgets/style/containerstyles.cpp`。
- 修改文件：`include/animatedwidgets/shadow/shadowwidget.h`、`src/animatedwidgets/shadow/shadowwidget.cpp`、`include/animatedwidgets/containers/cardbox.h`、`src/animatedwidgets/containers/cardbox.cpp`。
- 公开样式 API：首次公开 `ShadowWidgetStyle`（`disabledOpacity`、`ShadowStyle`、`GlassStyle`、`VisualEffect`、`RendererRef`）、`CardBoxStyle`（背景 `SurfaceFill`、边框色、线宽、圆角、`contentPadding`、`disabled()` 状态代理 `CardBoxStateProxy`、`Inherit` 清除及链式返回）。
- 类型链与语义：
  - `ShadowWidget`：`ShadowWidget`，`handlesShadowBuiltIn = true`，内置 `DropShadowEffect` 保留在 `protectedEffectIds` 中受宿主保护。
  - `CardBox`：`CardBox -> ShadowWidget`，支持 `Normal`/`Disabled` 状态；语义绑定 `backgroundColor -> surfaceColor`（回退 `backgroundColor`）、`borderColor -> borderColor`、`borderWidth -> borderWidth`、`cornerRadius -> cornerRadius`。
- 关键实现与修正：
  - `ShadowWidget` 增加可重写的 `buildSurfaceWidgetSpec()`、`resolvedStyle()`、`currentStyleStates()`、逐字段阴影覆盖清除（`clearShadowColorOverride` / `clearShadowRadiusOverride` / `clearShadowVisibleOverride` / `clearShadowOffsetOverride` / `clearShadowEdgesOverride`）、`setShadowEdges()` 覆盖记录、`onThemeEnabledChanged()`、`onThemeContextChanged()`、`onThemeAnchorChanged()` 及 `QEvent::ParentChange` 拓扑刷新通知；同步内置阴影时无条件写入 `target.shadow.edges`（支持显式 `Qt::Edges()`）。
  - `CardBox` 接入 `Normal`/`Disabled` 状态解析（`resolvedBackgroundFill` / `resolvedBorderColor` / `resolvedBorderWidth` 与 `StateSet` 重载 setter/clear）、`contentPadding` 主题覆盖及清除、禁用态动态重算布局边距与重绘。

#### S07.6 · 弹层与菜单（7 个控件 + `IPopupMenuStyle` 重命名）

- 新增文件：`include/animatedwidgets/style/popupstyles.h`、`src/animatedwidgets/style/popupstyles.cpp`、`include/animatedwidgets/popups/ipopupmenustyle.h`。
- 删除文件：`include/animatedwidgets/popups/popupmenustyle.h`（原接口 `PopupMenuStyle` 重命名为 `IPopupMenuStyle`，释放名称给 V2 样式类）。
- 修改文件：`include/animatedwidgets/popups/basepopupdlg.h`、`src/animatedwidgets/popups/basepopupdlg.cpp`、`include/animatedwidgets/popups/defaultpopupmenustyle.h`、`include/animatedwidgets/popups/popupmenu.h`、`src/animatedwidgets/popups/popupmenu.cpp`、`include/animatedwidgets/comboboxes/combolistpopup.h`、`src/animatedwidgets/comboboxes/combolistpopup.cpp`、`include/animatedwidgets/popups/searchpopupmenu.h`、`src/animatedwidgets/popups/searchpopupmenu.cpp`、`include/animatedwidgets/popups/treepopupmenu.h`、`src/animatedwidgets/popups/treepopupmenu.cpp`、`include/animatedwidgets/popups/cascaderpopupmenu.h`、`src/animatedwidgets/popups/cascaderpopupmenu.cpp`、`src/animatedwidgets/utils/inputcontextmenu.cpp`、`src/animatedwidgets/inputs/searchlineedit.cpp`、`styleeditor/dialogs/styleiconresourcepopup.cpp`。
- 公开样式 API：首次公开 `PopupStyle`、`PopupMenuStyle`、`SearchPopupMenuStyle`、`TreePopupMenuStyle`、`CascaderPopupMenuStyle` 及 `PopupStateProxy`（`hover()`、`selected()`、`disabled()`）。
- 类型链与语义：
  - `BasePopupDlg`：`Popup -> ShadowWidget`（不再错误附带 `PopupMenu`），新增 `anchorWidget()` / `setAnchorWidget()`。
  - `PopupMenu` / `ComboListPopup`：`PopupMenu -> Popup -> ShadowWidget`，支持 `Hover`/`Selected`/`Checked`/`Disabled`；语义绑定背景至 `surfaceColor`、常规文字至 `textColor`、选中文字至 `accentColor`、分隔线至 `borderColor`。
  - `SearchPopupMenu` / `TreePopupMenu` / `CascaderPopupMenu`：在延迟绑定构造函数中完成最终类型链 `SearchPopupMenu|TreePopupMenu|CascaderPopupMenu -> PopupMenu -> Popup -> ShadowWidget`，避免基类构造期虚分派限制。
- 子控件与弹层同步：
  - `PopupMenu::onThemeContextChanged()` 与 `openSubmenu()` 递归传播上下文、锚点与继承玻璃基底；提供 `clearPopupBackgroundOverride` 等逐字段清除接口。
  - `SearchPopupMenu` / `TreePopupMenu` 将 `highlightEnabled`/`highlightColor`/`highlightBold` 写入过滤高亮配置，并通过非锁定的 `ThemeBinding::setHostManagedProperties()` 向内部 `IconLineEdit` 同步上下文、锚点与 `leadingIconHint`。
  - `CascaderPopupMenu` 覆写 `onStyleApplied()` 将列表样式传播到 `CascaderColumnView` 及内部各列视图，并在 `setAdaptiveHeight()` 前执行 `ensureThemeCurrent(true)`。
  - `ComboListPopup` 覆写 `onStyleApplied()` 同步默认空态标签文字调色板。

#### S07.7 · 下拉框与组合下拉框（8 个控件）

- 新增文件：`include/animatedwidgets/style/comboboxstyles.h`、`src/animatedwidgets/style/comboboxstyles.cpp`。
- 修改文件：`include/animatedwidgets/inputs/compositeinputbase.h`、`src/animatedwidgets/inputs/compositeinputbase.cpp`、`include/animatedwidgets/comboboxes/combobox.h`、`src/animatedwidgets/comboboxes/combobox.cpp`、`include/animatedwidgets/comboboxes/hierarchicalcombobox.h`、`src/animatedwidgets/comboboxes/hierarchicalcombobox.cpp`、`include/animatedwidgets/comboboxes/searchcombobox.h`、`src/animatedwidgets/comboboxes/searchcombobox.cpp`、`include/animatedwidgets/comboboxes/creatablecombobox.h`、`src/animatedwidgets/comboboxes/creatablecombobox.cpp`、`include/animatedwidgets/comboboxes/treecombobox.h`、`src/animatedwidgets/comboboxes/treecombobox.cpp`、`include/animatedwidgets/comboboxes/cascadercombobox.h`、`src/animatedwidgets/comboboxes/cascadercombobox.cpp`、`include/animatedwidgets/comboboxes/multiselectcombobox.h`、`src/animatedwidgets/comboboxes/multiselectcombobox.cpp`、`include/animatedwidgets/comboboxes/compositecombobox.h`、`src/animatedwidgets/comboboxes/compositecombobox.cpp`。
- 公开样式 API：首次公开 `ComboBoxStyle`、`SearchComboBoxStyle`、`CreatableComboBoxStyle`、`TreeComboBoxStyle`、`CascaderComboBoxStyle`、`MultiSelectComboBoxStyle`、`CompositeComboBoxStyle`。
- 类型链与语义：
  - `ComboBox` / `HierarchicalComboBox`：`ComboBox -> Input`；支持 `Hover`/`Focus`/`ReadOnly`/`Error`/`Disabled`、`AutoDerivationConfig::forInput()` 与 `standardComboBoxBindings`。
  - `SearchComboBox`：`SearchComboBox -> ComboBox -> Input`。
  - `CreatableComboBox`：`CreatableComboBox -> SearchComboBox -> ComboBox -> Input`。
  - `TreeComboBox`：`TreeComboBox -> ComboBox -> Input`。
  - `CascaderComboBox`：`CascaderComboBox -> ComboBox -> Input`。
  - `MultiSelectComboBox`：`MultiSelectComboBox -> CompositeInput`。
  - `CompositeComboBox`：`CompositeComboBox -> CompositeInput`。
- 关键实现与生命周期保护：
  - `ComboBox` 完整迁移至原生 `ResolvedStyleV2` + `InputPaletteSync` + `easingCurve` + `contentPaddingChanged(int)` 信号及逐字段覆盖清除，使用 `InitMode::Subclassed` + `initThemeBinding()` 解决全部派生类的最终类型链注册，弹出菜单与 `itemIconHint` 经非锁定托管通道同步并传递 `ThemeContext` / `anchorWidget`。
  - `CreatableComboBox`、`TreeComboBox` 对内部 `HoverButton`（新建项按钮）、`TreePopupMenu` 高亮属性及搜索框采用 `ThemeBinding::setHostManagedProperties` / `editHostManagedProperties` 同步，避免污染 `explicitOverrides()`。
  - `CompositeInputBase` 提供受保护扩展钩子（`compositeSemanticBindings` / `captureCompositeThemeDefaults` / `applyCompositeThemeStyle`），供 `CompositeComboBox` 和 `MultiSelectComboBox` 原生接入，同时两者将内部编辑器、清除/箭头按钮及标签持有统一转为 `QPointer` 并做空值保护（承接 S07.3 D-075 约定），消除构造期对子控件公开 setter 的显式覆盖污染。

#### S07.8 · 日历选择器与日历弹层（9 个控件 + `CalendarAppearance` 重命名）

- 新增文件：`include/animatedwidgets/style/calendarstyles.h`、`src/animatedwidgets/style/calendarstyles.cpp`、`include/animatedwidgets/calendars/calendarappearance.h`、`src/animatedwidgets/calendars/calendarappearance.cpp`、`src/animatedwidgets/calendars/internal/calendarthemebridge.h`、`src/animatedwidgets/calendars/internal/calendarthemebridge.cpp`。
- 删除文件：`include/animatedwidgets/calendars/calendarstyle.h`、`src/animatedwidgets/calendars/calendarstyle.cpp`（原运行期外观结构体 `CalendarStyle` 重命名为 `CalendarAppearance`，释放名称给 V2 样式类）。
- 修改文件：4 个独立选择器与 5 个日历弹层的头/源文件、`src/animatedwidgets/calendars/internal/calendarstyleutils.{h,cpp}`、`src/animatedwidgets/calendars/internal/calendardateitemdelegate.{h,cpp}`、`src/animatedwidgets/calendars/internal/calendartimeitemstyledelegate.{h,cpp}`、`plugins/styleeditor/calendars/calendarstyleproperties.h`、`tests/tsticonproperties.cpp`、`demo/12_calendars.cpp`。
- 公开样式 API：首次公开 `CalendarStyle`（涵盖 `backgroundColor`、`borderColor`、`borderWidth`、`cornerRadius`、`textColor`、`adjacentMonthTextColor`、`weekdayBackgroundColor`、`weekdayTextColor`、`rangeBackgroundColor`、`todayBorderColor`、`todayBorderWidth`、`dateCornerRadius`、`navigationColor`、`navigationHoverColor`、`actionBackgroundColor`、`actionTextColor`、`separatorColor`、`iconHint`、`hover()`/`selected()`/`disabled()` 状态代理、`ShadowStyle`/`GlassStyle`/`VisualEffect`/`RendererRef` 及 `Inherit`）。
- 类型链与语义：
  - 4 个独立选择器（`CalendarDateSelector`、`CalendarMonthSelector`、`CalendarYearSelector`、`CalendarTimeSelector`）：类型链 `Calendar`，通过轻量 `CalendarSelectorThemeAdapter` 接入 `ThemeBinding`，暴露 `styleRole`/`themeContext`/`themeBinding`/`resolvedStyle`/`resetThemeOverrides`，保持轻量绘制不引入 `SurfacePipeline`。
  - 5 个日历弹层（`CalendarDateSelectPopup`、`CalendarDateTimeSelectPopup`、`CalendarDateRangeSelectPopup`、`CalendarMonthSelectPopup`、`CalendarYearSelectPopup`）：类型链 `Calendar -> Popup -> ShadowWidget`，切换为 `ShadowSurfaceStylePainter` 渲染（移除 `setStyleSheet(popupStyleSheet)` 对玻璃/阴影/特效的遮挡），原生支持阴影、玻璃、视觉特效与 `ShadowSurfaceRenderer`。
  - 语义回退：`backgroundColor -> surfaceColor`（回退 `backgroundColor`）、`backgroundColor(Selected) -> accentColor`、`borderColor`/`separatorColor -> borderColor`、`textColor`/`navigationColor -> textColor`、`todayBorderColor`/`navigationHoverColor`/`actionBackgroundColor -> accentColor`、`cornerRadius -> cornerRadius`。
- 子控件、非主题外观与次级弹层同步：
  - `CalendarSelectorThemeAdapter::applyHostedAppearance()` 在宿主管控下无锁同步非主题字段（字体、格子尺寸、`scrollbarStyle` 等）及主题托管属性，保持透明底色且不写入子选择器 `explicitOverrides()`。
  - `CalendarDateSelector::createTitle()` 移除构造期直接调用 `setContentNormal()` 导致的子按钮覆盖锁定；`CalendarStyleUtils::applyChildren()` 改为经非锁定 `ThemeBinding::setHostManagedProperties()` 同步内部 `HoverIconButton`/`HoverButton`/`FilledButton`。
  - 5 个日历弹层在 `applySurfaceTheme()` 中以 `syncShadow = false` 调用 `applyPopupAppearance()`，防止覆盖 `ShadowWidget` 从 `ResolvedShadowV2` 同步的浮点模糊半径、偏移与阴影边；`CalendarThemeBridge::propagateSubPopup()` 统一向年/月次级弹层传播上下文、锚点、玻璃基底与宿主覆盖。
  - 仓库现状确认：当前代码库不存在独立的日期或时间输入框控件，日历弹层由宿主控件或按钮直接弹出，已逐项核对 `examples/calendarspage.cpp` 与 `demo/12_calendars.cpp`。

#### 26 个控件接入完成矩阵

| 阶段 | 控件 | 类型链 | V2 样式类 | 接入方式 | 特效 / 玻璃 / 渲染器 |
| --- | --- | --- | --- | --- | --- |
| S07.5 | `ShadowWidget` | `ShadowWidget` | `ShadowWidgetStyle` | `SurfacePipeline` + `ThemeBinding` | 受保护内置阴影 / Glass / VisualEffect / `ShadowSurfaceRenderer` |
| S07.5 | `CardBox` | `CardBox -> ShadowWidget` | `CardBoxStyle` | 继承 `ShadowWidget` + `Normal`/`Disabled` | 受保护内置阴影 / Glass / VisualEffect / `ShadowSurfaceRenderer` |
| S07.6 | `BasePopupDlg` | `Popup -> ShadowWidget` | `PopupStyle` | 继承 `ShadowWidget` + 锚点/上下文传播 | 受保护内置阴影 / Glass / VisualEffect / `ShadowSurfaceRenderer` |
| S07.6 | `PopupMenu` | `PopupMenu -> Popup -> ShadowWidget` | `PopupMenuStyle` | 继承 `BasePopupDlg` + 列表/子菜单传播 | 受保护内置阴影 / Glass / VisualEffect / `ShadowSurfaceRenderer` |
| S07.6 | `ComboListPopup` | `PopupMenu -> Popup -> ShadowWidget` | `PopupMenuStyle` | 继承 `PopupMenu` + 空态文本刷新 | 继承 `PopupMenu` |
| S07.6 | `SearchPopupMenu` | `SearchPopupMenu -> PopupMenu -> Popup -> ShadowWidget` | `SearchPopupMenuStyle` | 延迟绑定 + 托管搜索框 + 高亮属性 | 继承 `PopupMenu` |
| S07.6 | `TreePopupMenu` | `TreePopupMenu -> PopupMenu -> Popup -> ShadowWidget` | `TreePopupMenuStyle` | 延迟绑定 + 托管搜索框 + 高亮属性 | 继承 `PopupMenu` |
| S07.6 | `CascaderPopupMenu` | `CascaderPopupMenu -> PopupMenu -> Popup -> ShadowWidget` | `CascaderPopupMenuStyle` | 延迟绑定 + 列视图样式同步 | 继承 `PopupMenu` |
| S07.6 | `CascaderColumnView` | 内部随宿主 `CascaderPopupMenu` 同步 | 随 `CascaderPopupMenuStyle` | 宿主 `onStyleApplied()` 同步列表/滚动条样式 | 随宿主 |
| S07.7 | `ComboBox` | `ComboBox -> Input` | `ComboBoxStyle` | 原生 `ThemeBinding` + `InputPaletteSync` + 托管弹层 | `InputSurfaceRenderer` / Glass / VisualEffect |
| S07.7 | `HierarchicalComboBox` | `ComboBox -> Input`（派生类可覆写） | `ComboBoxStyle` | 继承 `ComboBox`（`InitMode` 延迟钩子） | 继承 `ComboBox` |
| S07.7 | `SearchComboBox` | `SearchComboBox -> ComboBox -> Input` | `SearchComboBoxStyle` | 延迟绑定 + 过滤高亮属性 | 继承 `ComboBox` |
| S07.7 | `CreatableComboBox` | `CreatableComboBox -> SearchComboBox -> ComboBox -> Input` | `CreatableComboBoxStyle` | 延迟绑定 + 托管创建按钮 | 继承 `SearchComboBox` |
| S07.7 | `TreeComboBox` | `TreeComboBox -> ComboBox -> Input` | `TreeComboBoxStyle` | 延迟绑定 + 托管 `TreePopupMenu` 与搜索框 | 继承 `ComboBox` |
| S07.7 | `CascaderComboBox` | `CascaderComboBox -> ComboBox -> Input` | `CascaderComboBoxStyle` | 延迟绑定 + 托管 `CascaderPopupMenu` | 继承 `ComboBox` |
| S07.7 | `MultiSelectComboBox` | `MultiSelectComboBox -> CompositeInput` | `MultiSelectComboBoxStyle` | 延迟绑定 + 托管输入/按钮/标签/弹层 | 继承 `CompositeInputBase` |
| S07.7 | `CompositeComboBox` | `CompositeComboBox -> CompositeInput` | `CompositeComboBoxStyle` | 延迟绑定 + 托管内部 `ComboBox` | 继承 `CompositeInputBase` |
| S07.8 | `CalendarDateSelector` | `Calendar` | `CalendarStyle` | `CalendarSelectorThemeAdapter`（轻量） | 轻量绘制（无管线） |
| S07.8 | `CalendarMonthSelector` | `Calendar` | `CalendarStyle` | `CalendarSelectorThemeAdapter`（轻量） | 轻量绘制（无管线） |
| S07.8 | `CalendarYearSelector` | `Calendar` | `CalendarStyle` | `CalendarSelectorThemeAdapter`（轻量） | 轻量绘制（无管线） |
| S07.8 | `CalendarTimeSelector` | `Calendar` | `CalendarStyle` | `CalendarSelectorThemeAdapter`（轻量） | 轻量绘制（无管线） |
| S07.8 | `CalendarDateSelectPopup` | `Calendar -> Popup -> ShadowWidget` | `CalendarStyle` | 继承 `BasePopupDlg` + 托管子选择器/子弹层 | 受保护内置阴影 / Glass / VisualEffect / `ShadowSurfaceRenderer` |
| S07.8 | `CalendarDateTimeSelectPopup` | `Calendar -> Popup -> ShadowWidget` | `CalendarStyle` | 继承 `BasePopupDlg` + 托管日期/时间选择器/子弹层 | 受保护内置阴影 / Glass / VisualEffect / `ShadowSurfaceRenderer` |
| S07.8 | `CalendarDateRangeSelectPopup` | `Calendar -> Popup -> ShadowWidget` | `CalendarStyle` | 继承 `BasePopupDlg` + 托管双日期选择器/子弹层 | 受保护内置阴影 / Glass / VisualEffect / `ShadowSurfaceRenderer` |
| S07.8 | `CalendarMonthSelectPopup` | `Calendar -> Popup -> ShadowWidget` | `CalendarStyle` | 继承 `BasePopupDlg` + 托管月选择器 | 受保护内置阴影 / Glass / VisualEffect / `ShadowSurfaceRenderer` |
| S07.8 | `CalendarYearSelectPopup` | `Calendar -> Popup -> ShadowWidget` | `CalendarStyle` | 继承 `BasePopupDlg` + 托管年选择器 | 受保护内置阴影 / Glass / VisualEffect / `ShadowSurfaceRenderer` |

#### 跨模块集成自审结论

- `ComboBox` / `TreeComboBox` / `CascaderComboBox` / `MultiSelectComboBox` 与 `PopupMenu` / `SearchPopupMenu` / `TreePopupMenu` / `CascaderPopupMenu`、`CompositeComboBox` 与 `CompositeInputBase`、以及日历弹层与独立选择器之间的 `ThemeContext` / `anchorWidget` 传递及非锁定 `hostManagedProperties` 通道已全链路核对，避免宿主管控属性污染子控件的 `explicitOverrides()`。
- `PopupMenu` 与旧版 V1 `StyleRulePatch` 测试（`Checked` 选中项背景/文字）通过 `Selected | Checked` 联合查询与 `WidgetDefault` 仅声明 `Selected` 保持兼容。
- 静态检查：`git diff --check` 无空白或冲突标记错误；`AnimatedWidgetsStyle` 零 `QWidget`/`QApplication`/`QtWidgets` 依赖；旧头文件 `popups/popupmenustyle.h` 与 `calendars/calendarstyle.h` 全仓无残留引用。

#### 验证结果（Qt 6.8.3 & Qt 5.15.2 MSVC Debug）

- 新增非 GUI 回归用例：
  - `tests/tstthemeresolver.cpp`：新增 4 组纯数据解析用例（`v2Stage7ContainersShadowCardStylesHierarchyStatesAndEffects`、`v2Stage7PopupsStylesHierarchySelectedRoleAndValidation`、`v2Stage7ComboBoxesStylesChainsSemanticsAndIsolation`、`v2Stage7CalendarsStyleHierarchySemanticsStatesAndIsolation`）。
  - `tests/tsticonproperties.cpp`：新增 `stage7ContainersPopupsComboBoxesAndCalendarsMetaProperties` 元对象属性校验（覆盖全部迁移控件的 `styleRole`、`ComboBox` 的 `easingCurve`/`borderWidth`/`contentPaddingChanged` 及 `CardBox` 几何属性）。
- **Qt 6.8.3 MSVC Debug**：
  - 编译通过：`AnimatedWidgetsStyle`、`AnimatedWidgetsWidgets`、`tstthemeresolver`、`tsticonproperties`、`tststage4theme`、`tsteffecttheme`、`tstglass`、`tstsurfacefill`、`animatedwidgetsdesigner`、`animatedwidgets-gallery`、`animatedwidgets-styleeditor`（含全部 12 个 StyleEditor 插件）。
  - 非 GUI 测试通过：`ctest -R "^(tstthemeresolver|tsticonproperties)$"` -> 2/2 Passed（100%）。
- **Qt 5.15.2 MSVC Debug**：
  - 编译通过：`AnimatedWidgetsStyle`、`AnimatedWidgetsWidgets`、`tstthemeresolver`、`tsticonproperties`、`tststage4theme`、`tsteffecttheme`、`tstglass`、`tstsurfacefill`、`animatedwidgetsdesigner`、`animatedwidgets-gallery`、`animatedwidgets-styleeditor`（含全部 12 个 StyleEditor 插件）。
  - 非 GUI 测试通过：`ctest -R "^(tstthemeresolver|tsticonproperties)$"` -> 2/2 Passed（100%）。

#### 待验证项（受非 GUI 策略限制，留待运行期人工 / 独立验证）

- 26 个控件在真实窗口环境下的视觉绘制、鼠标悬停/聚焦/禁用态动画、弹出层阴影与毛玻璃背景采样效果、DPI 缩放与 RTL 布局表现。
- 多级级联菜单、可搜索/可新建/树形/多选下拉框弹出层在跨 `ThemeScope` 与动态主题切换下的实时交互刷新。
- 日历弹层打开年/月次级弹层时的上下文继承、锚点定位、阴影边缘及非主题外观字段（字体、滚动条样式）联动表现。
- 独立 `demo/` 示例工程的外部独立编译与运行表现（已同步更新 `demo/12_calendars.cpp` 的 `CalendarAppearance` 接口）。

### S07.4 · 勾选与单选控件完整原生接入（第三轮待复审交付）

- **阶段与状态**：S07.4 · 待复审（源码起始基线 `820d1f7`，保留已通过的 D-081 同步逻辑、现有 `BlendWeights` 权重模型及实时颜色/透明度更新能力，本轮仅修复 D-082 剩余的绘制顺序跳色问题）。
- **本轮增量修改范围（3 个源码/测试文件 + 2 个文档文件；累计相对基线 `820d1f7` 仍为 22 个源码/构建/测试文件；无新增或删除文件，无 `SelectionAppearance`、`AnimatedWidgetsStyle`、公共头文件或主题层变更）**：
  - 选择控件动画器：`src/animatedwidgets/buttons/internal/checkableiconanimator.h`、`src/animatedwidgets/buttons/internal/checkableiconanimator.cpp`。
  - 非 GUI 回归测试：`tests/tsticonproperties.cpp`。
  - 文档：`docs/style_system_review.md`、`docs/theme_public_api_design.md`。
- **D-082（P2 · 固定槽位绘制顺序消除反向 SourceOver 跳色）修正说明**：
  - 在 `CheckableIconAnimator::BlendWeights` 新增共用遍历方法 `forEachActiveLayer(qreal mix, bool running, Visitor&& visit)`（`src/animatedwidgets/buttons/internal/checkableiconanimator.h:33–42`），始终按固定槽位顺序 `Unchecked -> PartiallyChecked -> Checked` 遍历所有 `weights[slot] > 0.0` 的活跃图层，目标槽位仅参与权重计算，不再单独放到最后绘制，且无任何离屏快照或额外图像分配。
  - `CheckableIconAnimator::paint()`（`src/animatedwidgets/buttons/internal/checkableiconanimator.cpp:203–211`）改为直接调用 `m_blend.forEachActiveLayer(mix, running, ...)` 按实时权重、当前 `m_iconHint`、实时颜色和每槽不透明度绘制：
    - 静止态（`running == false`）：仅 `target` 槽位权重为 `1.0`，单次绘制目标图标。
    - 二态反向（如 `Unchecked -> Checked` 在 `0.5` 或 `0.2` 处反向至 `Unchecked`）：反向瞬间 `mix == 0.0` 的活跃槽位序列与权重与反向前完全一致（均为 `Unchecked -> Checked`），在 Qt 默认 `SourceOver` 合成下重叠像素颜色严格连续，无任何跳色。
    - 三态连续交叉切换与反向：活跃图层始终维持 `Unchecked -> PartiallyChecked -> Checked` 固定顺序，权重和恒为 `1.0`。
  - **非 GUI 回归测试**（`tests/tsticonproperties.cpp:411–490`）：改为直接调用与 `paint()` 共用的 `BlendWeights::forEachActiveLayer()`，验证：
    - `Unchecked -> Checked` 在 `0.5` 处反向至 `Unchecked` 时，`mix == 0.0` 的 `(slot, weight)` 序列与反向前完全一致（覆盖复审反例）；
    - `0.2` 处反向、反向中点（`0.5`）、同目标空操作、进入 `PartiallyChecked` 的三态交叉混合以及从三层混合状态再次反向时的活跃槽位顺序与权重连续性；
    - 静止/定格状态仅遍历目标单槽位且权重为 `1.0`。
- **双 Qt 编译与非 GUI 验证结果（最终代码版本）**：
  - **静态检查**：`git diff --check` 通过，核对修改文件无敏感信息或本机环境路径。
  - **Qt 6.8.3（MSVC Debug）**：
    - 非 GUI 测试：`tsticonproperties` **1/1 Passed**（`0.22s`，含共用 `forEachActiveLayer()` 顺序与权重连续性断言）。
    - 受影响 GUI 目标编译：`tststage4theme`（仅编译）通过（`exitCode: 0`）。
  - **Qt 5.15.2（MSVC Debug）**：
    - 非 GUI 测试：`tsticonproperties` **1/1 Passed**（`0.22s`）。
    - 受影响 GUI 目标编译：`tststage4theme`（仅编译）通过（`exitCode: 0`）。
  - **复用有效前序验证**：本轮仅修改 `checkableiconanimator.{h,cpp}` 与 `tsticonproperties.cpp`，前序在 Qt 6.8.3 与 Qt 5.15.2 下通过的 `tstthemeresolver`、`tstthememanager`、`animatedwidgetsdesigner`、`animatedwidgets-gallery`、`animatedwidgetsstyleeditorselections` 验证结果继续有效；遵循项目约定未新增或运行 GUI / 离屏测试。
- **已知限制与待验证项**：
  - 真实窗口下快速反向与三态交叉动画渲染帧观感及独立 `demo/` 构建仍待后续运行期验证。
  - D-082 状态保持待独立复审核销，不提前推进 S07.5。

### S07.4 · 勾选与单选控件完整原生接入（第二轮待复审交付）

- **阶段与状态**：S07.4 · 待复审（源码起始基线 `820d1f7`，保留第一轮已通过的 `SelectionStyle` / `CheckBoxStyle` / `RadioButtonStyle` 类型体系、`propertyFallbacks`、`ThemeBinding` 接入、`iconHint` 语义及轻量绘制架构，本轮仅修复第一轮审查提出的 D-081、D-082）。
- **本轮增量修改范围（5 个源码/测试文件 + 2 个文档文件；累计相对基线 `820d1f7` 仍为 22 个源码/构建/测试文件；无新增或删除文件，无 `AnimatedWidgetsStyle`、公共头文件或主题层变更）**：
  - 选择控件动画与外观内部实现：`src/animatedwidgets/buttons/internal/checkableiconanimator.h`、`src/animatedwidgets/buttons/internal/checkableiconanimator.cpp`、`src/animatedwidgets/buttons/internal/selectionappearance.h`、`src/animatedwidgets/buttons/internal/selectionappearance.cpp`。
  - 非 GUI 回归测试：`tests/tsticonproperties.cpp`。
  - 文档：`docs/style_system_review.md`、`docs/theme_public_api_design.md`。
- **D-081（P2 · 屏蔽信号设置三态后指示器可能停留在旧状态）修正说明**：
  - 在 `SelectionAppearance` 新增 `syncCheckStateIfOutOfSync(bool immediate)`（`src/animatedwidgets/buttons/internal/selectionappearance.cpp:381–390`），复用既有 `currentAnimatorCheckState()` 直接比对控件原始三态（`Unchecked` / `PartiallyChecked` / `Checked`）与 `m_animator.state()`；仅当两者失步时才触发校正，未失步时立即返回 `false`。
  - 在 `CheckableIconAnimator` 新增 `setStateImmediate(int state)`（`src/animatedwidgets/buttons/internal/checkableiconanimator.cpp:189–195`），目标已对齐且未运行过渡时直接返回，否则定格至目标槽位，用于隐藏状态下错过通知后的首次显示校正。
  - 接入三条补偿同步入口：
    1. `ensureVisualStateFresh()`（`selectionappearance.cpp:401–405`，由 `preparePaint()` `:472–475` 调用）：先调用 `syncCheckStateIfOutOfSync(false)`；若发现三态失步，即使 `StateSet` 同为 `StyleState::Checked` 也会刷新缓存外观并校正动画器目标。
    2. `handleEventAfterBase(QEvent::Show)`（`:426–430`）：先调用 `syncCheckStateIfOutOfSync(true)` 立即定格，确保隐藏期间在 `QSignalBlocker` 下修改三态后首次显示不出现过时的旧槽位过渡。
    3. `syncVisualAppearanceFromCachedStyle(bool emitUpdate)`（`:549–586`）：同步调用 `syncCheckStateIfOutOfSync(false)` 并将 `checkStateCorrected` 纳入重绘触发条件，确保后续主题或颜色刷新也能同步校正未对准的动画目标。
  - 保持 `Qt::Checked` 与 `Qt::PartiallyChecked` 共用 `StyleState::Checked` 的设计，未新增任何公共状态枚举或组合枚举。
  - **静态推演核对**：
    - `Checked -> PartiallyChecked` / `PartiallyChecked -> Checked`（`QSignalBlocker` 下）：`setCheckState()` 跳过 `checkStateSet()` 且屏蔽 `stateChanged()`，但仍触发 `update()`；下一帧 `preparePaint()` 命中 `m_animator.state() != currentAnimatorCheckState()`，立即驱动动画器切换至真实目标槽位并同步外观。
    - `Unchecked <-> Checked` / `Unchecked <-> PartiallyChecked`（`QSignalBlocker` 下）：同步校正目标槽位与 `StyleState::Checked`。
    - 隐藏期间 `QSignalBlocker` 下设置任意三态：随后 `show()` 触发 `QEvent::Show`，`syncCheckStateIfOutOfSync(true)` 直接定格到最新三态，首帧无多余过渡。
    - 正常信号路径：`checkStateSet()` 或 `stateChanged()` 已通过 `syncCheckState()` 将 `m_animator.state()` 更新为最新目标，后续 `preparePaint()` 与 `syncVisualAppearanceFromCachedStyle()` 中 `m_animator.state() == actualState` 直接短路返回，不会重复启动过渡动画。
- **D-082（P2 · 无关色槽变化会丢弃反向动画的混合起点）修正说明**：
  - 移除 `CheckableIconAnimator` 中的离屏烘焙快照 `m_transitionPixmap` / `m_transitionUsesPixmap` 与单源状态字段 `m_fromState` / `m_toState`（`src/animatedwidgets/buttons/internal/checkableiconanimator.h:22–76`、`checkableiconanimator.cpp:11–42`），改为实时维护三槽位混合权重结构 `CheckableIconAnimator::BlendWeights`（`start` 与 `target`）：
    - 过渡中任一进度 `mix ∈ [0, 1]` 的实时槽位权重为 `w[i] = start[i] * (1 - mix) + (i == target ? mix : 0)`，权重和恒为 `1.0`。
    - `beginTransition(nextState, currentMix, running)` 在中途反向或三态连续交叉切换时，直接将当前实时权重 `at(currentMix, running)` 捕获为新起点 `start`，保证 `mix == 0` 处视觉权重完全连续、无任何跳变；对同目标请求保持空操作。
    - `setState()`（`:166–187`）在重置进度至 `0.0` 时以 `QSignalBlocker` 屏蔽中间 `valueChanged` 信号，仅在启动过渡时驱动正常动画；当 `duration == 0` 或宿主隐藏时调用 `reset()` 单次定格（`m_blend.snapTo(target)`）。
  - 提取纯逻辑判定 `CheckableIconAnimator::appearanceChangeAffectsRendering(colorChanged, opacityChanged, iconHint, slotWeight)`（`:89–94`）并接入 `setStateAppearance()`（`:96–110`）与 `stateWeight()`（`:118–124`）：
    - 仅更新目标槽位的颜色与不透明度，不再调用 `reset()`、停止动画或丢弃混合起点。
    - 仅当 `(opacityChanged || (colorChanged && iconHint)) && slotWeight > 0.0` 时返回视觉已变化；对未参与当前过渡的零权重槽位或 `iconHint == false` 下的纯颜色更新，直接静默写入且不产生无效重绘。
  - `paint()`（`:203–224`）按实时权重遍历绘制各活跃源槽位（最后绘制 `targetState`），实时读取当前 `m_iconHint`、`m_colors` 与 `m_opacities`：过渡期间主题颜色刷新与 `Disabled` 透明度变化均在当前精确混合权重上平滑生效，无需中断或重置动画。
  - **非 GUI 单元测试覆盖**（`tests/tsticonproperties.cpp:412–463`）：在 `selectionThemePropertiesAndIsolation()` 中补充 `BlendWeights` 数值连续性用例（正向 20%、20% 处反向零跳变起点与中点、同目标空操作、三态连续交叉混合及权重和守恒、`snapTo` 定格）及 `appearanceChangeAffectsRendering()` 判定用例（`iconHint == false`、零权重无关槽位、活跃着色槽位、不透明度变化）。
- **双 Qt 编译与非 GUI 验证结果（最终代码版本）**：
  - **静态检查**：`git diff --check` 通过，核对修改文件无敏感信息或本机环境路径。
  - **Qt 6.8.3（MSVC Debug）**：
    - 非 GUI 测试：`tsticonproperties` **1/1 Passed**（`0.31s`，含新增 D-082 混合权重与无效重绘过滤断言）。
    - 受影响 GUI 目标编译：`tststage4theme`（仅编译）、`animatedwidgets-gallery`（仅编译），均 `exitCode: 0`。
  - **Qt 5.15.2（MSVC Debug）**：
    - 非 GUI 测试：`tsticonproperties` **1/1 Passed**（`0.21s`）。
    - 受影响 GUI 目标编译：`tststage4theme`（仅编译）、`animatedwidgets-gallery`（仅编译），均 `exitCode: 0`。
  - **复用有效前序验证**：本轮未修改 `AnimatedWidgetsStyle`、`ThemeBinding`、`ThemeManager` 或任何公开头文件，第一轮在 Qt 6.8.3 与 Qt 5.15.2 下通过的 `tstthemeresolver`（各 1/1 Passed）、`tstthememanager`（各 1/1 Passed）、`animatedwidgetsdesigner`（仅编译）及 `animatedwidgetsstyleeditorselections`（仅编译）结果继续有效。
- **已知限制与待验证项**：
  - 遵循项目 GUI 验证约定未新增或运行 GUI、交互、焦点、悬停及离屏测试：真实窗口下 `QSignalBlocker` 三态切换渲染、快速反向及三态连续交叉切换中的动画帧观感、主题动态切换与禁用态透明度过渡以及独立 `demo/` 构建仍待后续运行期验证。
  - D-081、D-082 状态保持待独立复审核销，不提前推进 S07.5。

### S07.4 · 勾选与单选控件完整原生接入（第一轮待复审交付）

- **阶段与状态**：S07.4 · 待复审（源码起始基线 `820d1f7`，仅迁移 `CheckBox` 与 `RadioButton`，保持轻量绘制不接入 `SurfacePipeline` / `Glass` / `VisualEffect` / `Renderer`）。
- **1. 实施起始基线与修改范围（4 个新增文件 + 18 个修改源码/构建/测试文件 + 2 个文档文件）**：
  - 起始基线：`820d1f7`（`refactor(inputs,style): migrate composite inputs to native v2 styles`）。
  - `AnimatedWidgetsStyle`（纯数据层，无 `Qt::Widgets` / `QWidget` / 动画对象 / 图标资源依赖）：
    - 新增：`include/animatedwidgets/style/selectionstyles.h`、`src/animatedwidgets/style/selectionstyles.cpp`。
    - 修改：`include/animatedwidgets/style/styleprimitives.h`、`src/animatedwidgets/style/styleprimitives.cpp`（新增 `checkedIconColor`、`uncheckedIconColor`、`partiallyCheckedIconColor` 规范属性键）；`include/animatedwidgets/style/resolvedstylev2.h`、`src/animatedwidgets/style/resolvedstylev2.cpp`（新增选择颜色读取接口、`matchedStatesForProperty()` 及 `StyleChangeCategory::Color` 归类）；`include/animatedwidgets/style/styleresolverv2.h`、`src/animatedwidgets/style/internal/resolvedstateplan.h`、`src/animatedwidgets/style/styleresolverv2.cpp`（新增 `propertyFallbacks` 跨层属性回退、`ColorOnly` 校验、`standardSelectionBindings()` 与 `standardSelectionPropertyFallbacks()`）。
  - `AnimatedWidgetsWidgets`（绑定透传、内部共享辅助与选择控件）：
    - 新增：`src/animatedwidgets/buttons/internal/selectionappearance.h`、`src/animatedwidgets/buttons/internal/selectionappearance.cpp`。
    - 修改：`include/animatedwidgets/theme/themebinding.h`、`src/animatedwidgets/theme/themebinding.cpp`（透传 `WidgetThemeSpec::propertyFallbacks`）；`src/animatedwidgets/buttons/internal/checkableiconanimator.h`、`src/animatedwidgets/buttons/internal/checkableiconanimator.cpp`；`include/animatedwidgets/buttons/checkbox.h`、`src/animatedwidgets/buttons/checkbox.cpp`；`include/animatedwidgets/buttons/radiobutton.h`、`src/animatedwidgets/buttons/radiobutton.cpp`；`CMakeLists.txt`。
  - 非 GUI 回归测试：`tests/tstthemeresolver.cpp`、`tests/tsticonproperties.cpp`。
  - 文档：`docs/style_system_review.md`、`docs/theme_public_api_design.md`。
- **2. 新增公开 API**：
  - **样式类型**（`include/animatedwidgets/style/selectionstyles.h`）：
    - `SelectionStateProxy`（支持 `hover`、`pressed`、`checked`、`focus`、`disabled` 任意顺序组合；支持 `setCheckedIconColor`、`setUncheckedIconColor`、`setTextColor` 及 `Inherit`）。
    - `CheckBoxStateProxy`（在 `SelectionStateProxy` 状态与属性集合基础上增加 `CheckBox` 专属 `setPartiallyCheckedIconColor` 及 `Inherit`）。
    - `SelectionStyleBase<Derived, StateProxy>`（CRTP 链式 Setter，保持派生类型不退化，临时对象的状态代理调用 `&& = delete`）：支持 `setCheckedIconColor`、`setUncheckedIconColor`、`setTextColor`、`setAnimationDuration`、`setIconHint` 及各自 `Inherit`。
    - 具体样式类型：`SelectionStyle`（`"Selection"`）、`CheckBoxStyle`（`"CheckBox"`，额外公开 `setPartiallyCheckedIconColor`）、`RadioButtonStyle`（`"RadioButton"`，不含 `partiallyCheckedIconColor`）。
  - **解析器与结果扩展**：`StylePropertyNames::{checkedIconColor,uncheckedIconColor,partiallyCheckedIconColor}()`、`StyleResolveInputV2::propertyFallbacks`、`StyleResolverV2::standardSelectionBindings()` / `standardSelectionPropertyFallbacks()`、`ResolvedStyleV2::{checkedIconColor,uncheckedIconColor,partiallyCheckedIconColor,matchedStatesForProperty}()`。
  - **控件主题接入 API**（保持 `CheckBox : public QCheckBox` 与 `RadioButton : public QRadioButton` 继承及原公开头文件路径不变）：
    - 两者新增 `Q_PROPERTY(QString styleRole ...)`、`Q_PROPERTY(QColor textColor ...)`、`styleRole()` / `setStyleRole()`、`themeContext()` / `setThemeContext()`、`themeBinding()`、`resolvedStyle()`、`currentStyleStates()`、`resolvedCheckedIconColor()`、`resolvedUncheckedIconColor()`、`resolvedTextColor()`、状态重载 setter、`resetThemeOverrides()`、`clearCheckedIconColorOverride()`、`clearUncheckedIconColorOverride()`、`clearTextColorOverride()`、`clearAnimationDurationOverride()`、`clearIconHintOverride()`。
    - `CheckBox` 额外提供 `resolvedPartiallyCheckedIconColor()`、`setPartiallyCheckedIconColor(StateSet, QColor)`、`clearPartiallyCheckedIconColorOverride()`；`RadioButton` 不暴露任何半选字段。
- **3. 样式类型链、半选状态与颜色回退语义**：
  - 类型链：`CheckBox -> Selection`、`RadioButton -> Selection`，遵守已有同层角色优先、字段级跨层回退、`ThemeScope`（`Inherit` / `Replace`）与实例覆盖优先级；不引入按钮背景 Auto 颜色推导（`derivableProperties` 为空）。
  - 公共语义与跨层回退：
    - `checkedIconColor -> accentColor`
    - `uncheckedIconColor -> borderColor`
    - `partiallyCheckedIconColor -> 有效 checkedIconColor`（经 `StyleResolveInputV2::propertyFallbacks` 跨层回退，仅对 `CheckBox` 启用：依次覆盖显式 `partiallyCheckedIconColor` → 有效 `checkedIconColor` → `accentColor`，避免污染 `RadioButton`）
    - `textColor -> 全局 textColor`（无有效声明时保持无效 `QColor()`，绘制阶段动态回退至 `palette().color(group, QPalette::ButtonText)` / QSS）
    - `animationDuration -> 全局 animationDuration`（控件默认 `300`）
  - 状态与半选语义：支持 `normal`、`hover`、`pressed`、`checked`、`focus`、`disabled` 及组合状态；保留 `Qt::CheckState` 作为控件内部选中态用于选择图标与指示器色槽，`Qt::Unchecked` 不含 `StyleState::Checked`（取 `uncheckedIconColor`），`Qt::Checked` 与 `Qt::PartiallyChecked` 均匹配 `StyleState::Checked`（分别取 `checkedIconColor` 与 `partiallyCheckedIconColor`）。
- **4. `iconHint`、自定义彩色图标、主题着色与禁用透明度约定**：
  - 默认 `iconHint = false`（与全库一致），保留自定义彩色图标与 `examples/selectionpage.ui` 现有 SVG 原始配色不被 `SourceIn` 着色破坏。
  - **主题颜色参与指示器着色的条件**：仅当最终生效的 `iconHint == true`（可由主题/作用域经 `SelectionStyle::setIconHint(true)` 统一开启，或由控件实例 `setIconHint(true)` 单独开启）且对应状态解析色为有效 `QColor` 时，对指示器图标执行着色；使用者显式调用 `setIconHint(false)` 记录为实例覆盖，可阻止主题开启着色，调用 `clearIconHintOverride()` 或 `resetThemeOverrides()` 后恢复继承。
  - **文字颜色**不受 `iconHint` 门控：存在有效解析 `textColor` 时使用解析色，否则动态读取当前 `palette()` / QSS；未配置显式 `Disabled` 规则时按有效 `disabledOpacity`（默认 `0.45`）衰减，存在显式 `Disabled` 命中时（`matchedStatesForProperty(...).contains(StyleState::Disabled)`）直接绘制目标色，不重复叠加禁用透明度。
  - **指示器禁用透明度**：仅当有效 `iconHint == true`、目标色有效且该颜色来自显式 `Disabled` 规则（含经 `partiallyCheckedIconColor -> checkedIconColor` 传播的显式 `Disabled` 匹配）时使用不透明度 `1.0`；其余情况（未着色或颜色回退自常态/选中态）应用有效 `disabledOpacity`（默认 `0.45`），杜绝双重变淡。
- **5. 动画刷新、重复启动防护与实例覆盖处理**：
  - `CheckableIconAnimator::setState()` 入口增加 `if (state == m_toState) return;` 防护，消除 `checkStateSet()` 与随后 `stateChanged()` / `toggled()` 信号对同一目标态重复重启过渡动画的问题；同时保留中途反向切换快照混合及 `IconSpin` 旋转动画，并在隐藏或时长为 0 时单次定格。
  - `CheckableIconAnimator::setStateAppearance()` 仅在颜色或每状态不透明度确实变化时更新，普通色值刷新不再调用 `reset()` 打断正在进行的勾选切换动画；`setDuration()` / `setIconSize()` 在有效值未变化时直接返回。
  - 实例 setter（含与当前有效值相同的值）在 `!m_themeBinding->isApplying()` 时均写入 `m_explicitOverrides` 锁定，主题回写不会污染实例覆盖；`clear*Override()` 与 `resetThemeOverrides()` 通过 `ThemeBinding` 同步恢复下层值（含无主题默认行为）。
  - `paintEvent()` 仅读取缓存的 `CheckableIconAnimator` 与 `m_resolvedTextColor`（仅在当前 `StateSet` 与 `m_appliedVisualStates` 不同时从已解析缓存做 O(1) 读取），不在绘制热路径重算主题样式树；`event()`、`changeEvent()`、`checkStateSet()` 在基类虚调用返回后均以 `QPointer` 检查对象存活。
- **6. 双 Qt 编译与非 GUI 验证结果（最终代码版本）**：
  - **静态检查**：`git diff --check` 通过，确认修改及新增文件中无敏感信息或本机环境路径。
  - **Qt 6.8.3（MSVC Debug）**：
    - 非 GUI 测试：`tstthemeresolver` **1/1 Passed**（`0.33s`，含新增 `v2Stage7SelectionsStylesHierarchyStatesFallbacksAndIsolation`）、`tsticonproperties` **1/1 Passed**（`0.25s`，含新增 `selectionThemePropertiesAndIsolation`）、`tstthememanager` **1/1 Passed**（`0.45s`）。
    - 编译通过：`tstthemeresolver`、`tsticonproperties`、`tstthememanager`（覆盖 `AnimatedWidgetsStyle`、`AnimatedWidgetsWidgets`）、`tststage4theme`（仅编译）、`animatedwidgetsdesigner`（仅编译）、`animatedwidgets-gallery`（仅编译）、`animatedwidgetsstyleeditorselections`（仅编译），均 `exitCode: 0`。
  - **Qt 5.15.2（MSVC Debug）**：
    - 非 GUI 测试：`tstthemeresolver` **1/1 Passed**（`0.97s`）、`tsticonproperties` **1/1 Passed**（`0.21s`）、`tstthememanager` **1/1 Passed**（`0.25s`）。
    - 编译通过：`tstthemeresolver`、`tsticonproperties`、`tstthememanager`、`tststage4theme`（仅编译）、`animatedwidgetsdesigner`（仅编译）、`animatedwidgets-gallery`（仅编译）、`animatedwidgetsstyleeditorselections`（仅编译），均 `exitCode: 0`。
- **7. 已知限制与待验证项**：
  - 遵循项目 GUI 验证约定未新增或运行 GUI、交互、焦点、悬停及离屏测试：真实窗口下的鼠标/键盘三态切换、`QButtonGroup` 与 `RadioButton` 自动互斥、中途反向动画与旋转动画视觉连贯性、动态 reparent 与隐藏 `scope->apply()`、以及 QSS / `palette()` 动态回退与独立 `demo/` 构建仍待后续运行期验证。
  - `plugins/styleeditor/selections/selectionstyleproperties.cpp` 对 `styleRole` / `textColor` 的编辑器属性扩展留至 S11 统一接入。
  - 已将 S07.4 标记为待复审并停止，等待独立复审结论后再推进 S07.5。

### S07.3 · 组合输入框族完整原生接入与 D-074 修正（第四轮待复审交付）

- **阶段与状态**：S07.3 · [已通过](#s073-第四轮结论)。以下保留第四轮交付记录。
- **本轮增量修改范围（1 个控件实现文件 + 2 个文档文件；累计相对基线 `78f4e08` 仍为 34 个源码/测试文件；无新增或删除文件，无公开头文件、`AnimatedWidgetsStyle` 或主题层变更）**：
  - 组合输入框外框：`src/animatedwidgets/inputs/compositeinputbase.cpp`。
  - 文档：`docs/style_system_review.md`、`docs/theme_public_api_design.md`。
- **D-076（P1 · 嵌套事件循环可能在旧控件自身事件返回前将其释放）修正说明**：
  - **回收机制的生命周期与所有权**：
    - 在匿名命名空间新增轻量内部 `QObject` 子类 `SlotWidgetRetirementRequest`（`src/animatedwidgets/inputs/compositeinputbase.cpp:109–141`），以 `m_owner`（`CompositeInputBase*`）作为父对象并持有一次性回收回调 `m_onDeferredDelete`。
    - `PendingSlotRetirement`（`:155–160`）除 `QPointer<QWidget> widget`、`QPointer<QWidget> expectedHost`、`quint64 token` 外同时记录 `QPointer<SlotWidgetRetirementRequest> request`。
    - `~CompositeInputBase()`（`:696`）先调用 `d->cancelAllSlotWidgetRetirements()`（`:207–213`）清空所有未执行请求的回调并重置表项，随后释放 `d`；`~QWidget()` / `~QObject()` 析构子对象时自动释放全部 `SlotWidgetRetirementRequest`（取消其待派发 `DeferredDelete` 事件）以及仍归属于各槽位宿主的未回收子控件，析构期间不会访问已释放的 `Private`。
    - `SlotWidgetRetirementRequest::event()`（`:124–136`）在收到 `QEvent::DeferredDelete` 时，先构造 `QPointer<SlotWidgetRetirementRequest> selfGuard(this)` 并将回调移至局部变量后调用；若 `delete widgetGuard.data()` 同步触发外部 `destroyed` 槽销毁了 `m_owner`（进而连带析构作为子对象的 `request` 自身），`if (!selfGuard) return true;` 立即退出，不访问已释放 `this` 亦不触发二次 `delete`；正常路径则交由 `QObject::event(event)` 完成 `request` 自身析构。
  - **`DeferredDelete` 的事件循环层级时机**：
    - `scheduleSlotWidgetRetirement()`（`:226–245`）不再使用可在嵌套事件循环触发的 `QTimer::singleShot(0, ...)`，改为创建 `SlotWidgetRetirementRequest` 并对其调用 `request->deleteLater()`，彻底避免直接向可复用的目标控件投递不可撤回的 `deleteLater()`，也不调用 `removePostedEvents(..., DeferredDelete)` 干扰调用方自发删除请求，且无轮询或重试任务链。
    - Qt 为 `request->deleteLater()` 投递的 `QDeferredDeleteEvent` 绑定当前调用所在的事件循环层级 `L`；当旧控件在自身事件处理中进入更高层级的嵌套模态循环（如 `QDialog::exec()`，层级 `L + 1`）时，Qt 跳过层级为 `L` 的延迟删除事件，仅在嵌套循环退出且原事件处理返回至外层循环 `L` 时才派发给 `request`，从而保证原事件接收者在处理返回前保持存活。
  - **重新挂入与取消回收逻辑**：
    - `cancelSlotWidgetRetirement()`（`:215–224`）在目标控件重新装入同槽位或跨槽位之前调用（`:1154`），同时调用 `entry.request->cancel()` 清空回调并从 `m_pendingSlotRetirements` 移除对应记录（并顺带清理已失效弱引用）；已取消的 `request` 在外层循环收到 `DeferredDelete` 时不执行任何回收动作并自行释放。
    - `retirePendingSlotWidget()`（`:247–266`）在回调中先检查 `ownerGuard`，再按 `token` 移除记录，并最终复核 `found && widgetGuard && hostGuard && !isWidgetInAnySlot(widgetGuard.data()) && widgetGuard->parentWidget() == hostGuard.data()`，全部成立才 `delete widgetGuard.data()`。
- **11 项验收场景静态推演**：
  1. **`A` 自身鼠标事件中替换为 `B` 并进入模态 `QDialog::exec()`**：外层层级 `L` 投递给 `request_1` 的 `DeferredDelete` 在模态循环 `L + 1` 期间不会被派发，`A` 全程保持存活。
  2. **原事件处理返回前 `A` 仍存活**：`QDialog::exec()` 退出返回 `A::mousePressEvent()` 时仍处于原事件派发栈，`request_1` 尚未收到 `DeferredDelete`，`A` 访问自身成员完全安全；待返回外层循环 `L` 后 `request_1` 执行回收释放 `A`。
  3. **嵌套事件循环期间重新安装 `A`**：模态框内调用 `setLeadingWidget(A)` 取消 `request_1`（擦除 `token=1`）、为 `B` 投递 `L + 1` 层级 `request_2` 并装回 `A`；`B` 在嵌套循环回收，退出回外层循环 `L` 后已取消的 `request_1` 空跑自毁，`A` 持续存活有效。
  4. **`A -> B -> A`（同事件循环）**：二次挂入 `A` 取消 `request_1` 并为 `B` 创建 `request_2`；`DeferredDelete` 处理后 `A` 保持存活、在布局中、`leadingWidget() == A` 且过滤器和 `destroyed` 连接唯一，`B` 正常释放。
  5. **`A` 从 Leading 转移至 Trailing**：无论经 `setLeadingWidget(nullptr)` 后 `setTrailingWidget(A)` 还是在 `hideEvent` 中迁移，`request_1` 被取消或未创建，且槽位归属与 `expectedHost` 校验双重拦截，`A` 在 Trailing 保持有效。
  6. **`A` 被转交其他父控件或其他宿主**：`request_1` 收到 `DeferredDelete` 时检测到 `widgetGuard->parentWidget() != hostGuard.data()`，跳过删除且不干预新父对象所有权。
  7. **`A` 被外部主动销毁**：`widgetGuard` 变空，`retirePendingSlotWidget` 直接返回，`request_1` 自毁无悬空访问。
  8. **旧控件正常最终回收**：无重挂且仍归属原 `expectedHost` 时，`DeferredDelete` 触发 `delete widgetGuard.data()`，随后 `QObject::event` 释放 `request` 自身。
  9. **回收任务执行前宿主销毁**：`~CompositeInputBase()` 调用 `cancelAllSlotWidgetRetirements()`，随后 `~QObject()` 释放 `request` 并撤回其待投递 `DeferredDelete` 事件，未回收子控件随 `slot.host` 安全析构，无 `Private` 悬空访问。
  10. **同一控件连续多次移除与重新安装**：`A -> nullptr -> A -> nullptr` 中前序 `request_1` 被取消，仅最后一次 `request_2` 命中 `token` 并安全释放一次。
  11. **调用方自行安排的 `A->deleteLater()`**：全程未调用 `removePostedEvents(..., DeferredDelete)`，调用方自发删除事件按正常 Qt 语义投递；若 `A` 先被外部 `deleteLater()` 释放，弱引用与 `destroyed` 连接协同清理槽位并使 `request` 无副作用退出。
- **双 Qt 最小编译与非 GUI 测试结果（最终代码版本）**：
  - **静态检查**：`git diff --check -- src/animatedwidgets/inputs/compositeinputbase.cpp` 零格式/空白错误。
  - **Qt 6.8.3（MSVC Debug）**：
    - 非 GUI 测试：`ctest -R "^tsticonproperties$"` **1/1 Passed**（`0.29s`）。
    - 编译通过：`tsticonproperties`（重新编译 `compositeinputbase.cpp` 与 `AnimatedWidgetsWidgets.lib`）、`tststage4theme`（仅编译/链接）、`animatedwidgets-gallery`（仅编译/链接），均 `exitCode: 0`。
  - **Qt 5.15.2（MSVC Debug）**：
    - 非 GUI 测试：`ctest -R "^tsticonproperties$"` **1/1 Passed**（`0.26s`）。
    - 编译通过：`tsticonproperties`（重新编译 `compositeinputbase.cpp` 与 `AnimatedWidgetsWidgets.lib`）、`tststage4theme`（仅编译/链接）、`animatedwidgets-gallery`（仅编译/链接），均 `exitCode: 0`。
  - **沿用的未失效前序结果**：本轮仅修改 `compositeinputbase.cpp` 私有实现，未改动任何公开头文件、`AnimatedWidgetsStyle`、`ThemeManager`、`ThemeBinding`、`ThemeScope` 及测试源码；第一轮双 Qt 的 `tstthemeresolver`（1/1 Passed）、第二轮双 Qt 的 `tstsurfacefill` 与 `animatedwidgets-styleeditor`（含全部 11 个样式编辑器插件）编译结果以及 S07.2 第三轮双 Qt 的 `tstthememanager`（1/1 Passed）继续有效。
- **待验证项与阶段边界**：
  - 遵循项目 GUI 验证约定未新增或运行 GUI、窗口交互、焦点、悬停及离屏测试：上述 D-076 真实嵌套模态事件循环、D-080 真实事件派发以及独立 `demo/` 构建仍待后续运行期验证。
  - 保留 S07.3 第一至三轮全部审查结论，当前将 S07.3 更新为待复审并停止，待独立复审通过后再推进 S07.4。

### S07.3 · 组合输入框族完整原生接入与 D-074 修正（第三轮待复审交付）

- **阶段与状态**：S07.3 · 第三轮待修正（源码起始基线 `78f4e08`，D-080 通过，D-076 的嵌套事件循环回收路径仍开放）。
- **本轮增量修改范围（1 个控件实现文件 + 2 个文档文件；累计相对基线 `78f4e08` 仍为 34 个源码/测试文件；无新增或删除文件，无公开头、`AnimatedWidgetsStyle` 或主题核心层变更）**：
  - 组合输入框外框：`src/animatedwidgets/inputs/compositeinputbase.cpp`。
  - 文档：`docs/style_system_review.md`、`docs/theme_public_api_design.md`。
- **D-076（P1 · 旧删除请求会销毁已经重新挂入的控件）修正说明**：
  - 在 `CompositeInputBase::Private` 引入可失效的槽位控件回收记录 `PendingSlotRetirement`（保存 `QPointer<QWidget> widget`、`QPointer<QWidget> expectedHost` 与递增 `quint64 token`）及三个内部辅助函数：`cancelSlotWidgetRetirement()`、`scheduleSlotWidgetRetirement()`、`retirePendingSlotWidget()`（`src/animatedwidgets/inputs/compositeinputbase.cpp:121–125`、`172–214`、`512–513`）。
  - 替换 `setSlotWidget()` 中两处直接 `deleteLater()` 为 `d->scheduleSlotWidgetRetirement(..., target.host)`（旧控件移出路径 `:1091–1092` 与 `setParent(target.host)` 安装被重入打断的清理路径 `:1108–1120`），并在安装新控件或重新装回旧控件前调用 `d->cancelSlotWidgetRetirement(widgetGuard.data())`（`:1102`）；若控件当前父对象已是 `target.host` 则跳过冗余 `setParent()`，若 `setParent()` 回调期间被移出 `target.host` 或移入其他槽位则清空 `widgetGuard` 并继续同步当前槽位隐藏与分隔线（`:1107–1127`）。
  - `scheduleSlotWidgetRetirement()` 通过 `QTimer::singleShot(0, m_owner, ...)` 调度一次性零延时回收，且仅在控件仍存活、未在任一槽位且父对象仍为 `expectedHost` 时登记；不使用 `QCoreApplication::removePostedEvents(..., DeferredDelete)`，不干扰调用方自行发起的 `deleteLater()`，且不引入轮询或重试链。
  - `retirePendingSlotWidget()` 先按 `token` 移除回收项并清理失效弱引用，再复核 `found && widgetGuard && hostGuard && !isWidgetInAnySlot(widgetGuard.data()) && widgetGuard->parentWidget() == hostGuard.data()`，全部满足后才执行 `delete widgetGuard.data()`（删除前已完成所有自身状态更新，删除后不再访问任何成员）。`~CompositeInputBase()`（`:644`）清空回收表，且 `QTimer::singleShot` 绑定 `m_owner` 上下文随宿主析构自动取消，仍归属于槽位宿主的未回收子控件由 Qt 父子析构正常释放。
- **D-080（P1 · 被过滤的编辑器已销毁时仍继续派发事件）修正说明**：
  - 在 `CompositeInputBase::eventFilter()`（`src/animatedwidgets/inputs/compositeinputbase.cpp:1672–1750`）中明确区分过滤器宿主自身（`QPointer<CompositeInputBase> selfGuard(this)`）与原事件接收者（`QPointer<QObject> watchedGuard(watched)`），仅在可触发同步回调的分支构造守卫，不在纯读取或忽略事件分支增加无意义保护：
    - 编辑器 `ReadOnlyChange`、`FocusIn`、`FocusOut` 分支（`:1678–1689`）：`refreshState()` 返回后先判断 `!watchedGuard` 返回 `true` 立即终止向已销毁原接收者派发事件，再判断 `!selfGuard` 返回 `false` 避免访问已释放宿主。
    - 编辑器 `LayoutRequest`、`StyleChange`（`:1690–1701`）与 `m_editorHost` 的 `LayoutRequest`（`:1709–1720`）：`paddingSync()` 返回后执行相同双守卫检查。
    - 四方向槽位控件 `ShowToParent`、`HideToParent` 分支（`:1723–1746`）：在 `slot.host->setVisible(shown)`、`updateDividers()`、`updateGeometry()` 三个同步边界后均先检查 `!watchedGuard` 返回 `true`、再检查 `!selfGuard` 返回 `false`。
    - 当 `watched` 与 `this` 均存活时继续返回 `QWidget::eventFilter(watched, event)`，保留原有事件传递语义；即使回调销毁原 `watched` 并替换为新编辑器，原 `watchedGuard` 仍能准确识别已销毁接收者并返回 `true`。
- **静态推演验收清单（含事件循环处理延迟回收后的最终状态）**：
  - **`A -> B -> A`（同事件循环）**：`A` 被 `B` 替换时生成 `token=1`；再次 `setLeadingWidget(A)` 取消 `token=1` 并为 `B` 生成 `token=2`；事件循环处理延迟任务后，`token=1` 因未命中直接跳过，`A` 保持存活、在布局中、`leadingWidget() == A` 且事件过滤器和 `destroyed` 连接唯一；`token=2` 命中并正常释放 `B`。
  - **`B.showEvent` 重入 `setLeadingWidget(A)`**：外层 `setLeadingWidget(B)` 为 `A` 生成 `token=1`；`B->show()` 内层移除 `B`（生成 `token=2`）、取消 `token=1`、重新安装 `A` 并递增 `generation`；外层因 `generation` 变化退出；事件循环后 `A` 保持存活有效、`B` 正常释放。
  - **`A` 从 Leading 转移到 Trailing**：无论经 `setLeadingWidget(nullptr)` 后 `setTrailingWidget(A)` 还是在 `A` 的 `hideEvent` 中直接 `setTrailingWidget(A)`，旧回收均被取消或跳过（且 `isWidgetInAnySlot(A)` 与 `parentWidget() != leading.host` 均拦截），事件循环后 `A` 在 Trailing 保持存活有效。
  - **`A` 转交给其他父控件或其他宿主**：移除后调用 `A->setParent(otherParent)`（或 `nullptr` / 其他 `CompositeInputBase`），事件循环中 `retirePendingSlotWidget` 检测到 `widgetGuard->parentWidget() != hostGuard.data()`，跳过删除，不误删已转交控件。
  - **正常旧控件回收与多次移除/重挂/再移除**：`setLeadingWidget(A)` 后替换或置空时，`token` 命中且未重挂、父对象仍为原槽位宿主，事件循环正常释放旧控件；连续 `A -> nullptr -> A -> nullptr` 仅最后一次 `token` 生效释放一次。
  - **同步回调中销毁宿主**：`hide()` / `setParent()` / `show()` 回调销毁 `CompositeInputBase` 时，`selfGuard` 拦截后续成员访问，`m_owner` 上下文自动取消已排队的 `QTimer::singleShot`，子控件随宿主父子关系安全析构。
  - **`eventFilter` 中仅销毁 `watched`**：如 0ms 动画下 `editor()->setReadOnly(true)` 触发 `currentBorderColorChanged` 仅销毁 `editor()`（或槽位 `ShowToParent`/`HideToParent` 回调仅销毁槽位控件），`!watchedGuard` 立即返回 `true`，Qt 不再向已销毁 `watched` 派发原事件。
  - **`eventFilter` 中同时销毁宿主与 `watched`**：`!watchedGuard` 优先返回 `true` 且不访问任何宿主成员；若宿主被销毁而 `watched` 已事先改挂至外部并存活，`!selfGuard` 返回 `false` 且不调用已销毁宿主成员。
  - **控件销毁后延迟任务取消**：宿主析构自动取消 `QTimer::singleShot(0, m_owner, ...)`；若目标控件在定时器触发前已被外部销毁，回调中 `widgetGuard` 为空且立即返回无副作用。
- **双 Qt 最小编译与非 GUI 测试结果（最终代码版本）**：
  - **静态检查**：`git diff --check -- src/animatedwidgets/inputs/compositeinputbase.cpp` 零格式/空白问题。
  - **Qt 6.8.3（MSVC Debug）**：
    - 非 GUI 测试：`ctest -R "^tsticonproperties$"` **1/1 Passed**（`0.56s`）。
    - 编译通过：`tsticonproperties`（重新编译 `compositeinputbase.cpp` 与 `AnimatedWidgetsWidgets.lib`）、`tststage4theme`（仅编译/链接）、`animatedwidgets-gallery`（仅编译/链接），均 `exitCode: 0`。
  - **Qt 5.15.2（MSVC Debug）**：
    - 非 GUI 测试：`ctest -R "^tsticonproperties$"` **1/1 Passed**（`0.24s`）。
    - 编译通过：`tsticonproperties`（重新编译 `compositeinputbase.cpp` 与 `AnimatedWidgetsWidgets.lib`）、`tststage4theme`（仅编译/链接）、`animatedwidgets-gallery`（仅编译/链接），均 `exitCode: 0`。
  - **沿用的未失效前序结果**：本轮仅修改 `compositeinputbase.cpp` 私有实现，未改动任何公开头文件、`AnimatedWidgetsStyle`、`ThemeManager`、`ThemeBinding`、`ThemeScope` 及测试源码；第一轮双 Qt 的 `tstthemeresolver`（1/1 Passed）、第二轮双 Qt 的 `tstsurfacefill` 与 `animatedwidgets-styleeditor`（含全部 11 个样式编辑器插件）编译结果以及 S07.2 第三轮双 Qt 的 `tstthememanager`（1/1 Passed）继续有效。
- **待验证项与阶段边界**：
  - 遵循项目 GUI 验证约定未新增或运行 GUI、窗口交互、焦点、悬停及离屏测试：D-076 的真实事件循环延迟回收行为、D-080 的真实窗口事件过滤派发中止行为以及独立 `demo/` 构建仍待后续运行期验证。
  - 保留 S07.3 第一轮与第二轮全部审查结论，当前将 S07.3 标记为待复审并停止，待独立复审通过后再推进 S07.4。

### S07.3 · 组合输入框族完整原生接入与 D-074 修正（第二轮待复审交付）

- **阶段与状态**：S07.3 · 第二轮待修正（源码起始基线 `78f4e08`，D-076、D-080 仍开放）。
- **本轮增量修改范围（24 个源码/测试文件 + 2 个文档文件；累计相对基线 `78f4e08` 共 34 个源码/测试文件；无新增或删除文件；`AnimatedWidgetsStyle` / `ThemeManager` / `ThemeBinding` / `ThemeScope` 本轮未改动）**：
  - 编辑器内边距变化通知（D-079）：`include/animatedwidgets/inputs/{lineedit,plaintextedit,textedit,textbrowser,spinbox,doublespinbox}.h`、`src/animatedwidgets/inputs/{lineedit,plaintextedit,textedit,textbrowser,spinbox,doublespinbox}.cpp`、`src/animatedwidgets/inputs/internal/{multilineinputappearance,spinboxappearance}.{h,cpp}`。
  - 组合输入框外框、四类具体组合控件及纯几何分隔线辅助（D-075、D-076、D-077、D-078、D-079）：`src/animatedwidgets/inputs/internal/inputstylepainter.{h,cpp}`、`src/animatedwidgets/inputs/compositeinputbase.cpp`、`src/animatedwidgets/inputs/{compositelineedit,compositeplaintextedit,compositespinbox,compositedoublespinbox}.cpp`。
  - 非 GUI 纯数据与元属性回归：`tests/tsticonproperties.cpp`。
  - 文档：`docs/style_system_review.md`、`docs/theme_public_api_design.md`。
- **D-075（P1 · 内部编辑器单独销毁后公开转发接口解引用空指针）修正说明**：
  - 全面核查四个具体组合控件（`compositelineedit.cpp:54–216`、`compositeplaintextedit.cpp:55–340`、`compositespinbox.cpp:54–159`、`compositedoublespinbox.cpp:54–168`）的所有公开转发读写入口：
    - `editor()` 在内部编辑器失效后返回 `nullptr`。
    - 所有转发 getter 先校验 `d->m_editor`，失效时返回明确安全默认值（`QString()`、`false`、`0`、`0.0`、`QColor()`；`CompositePlainTextEdit::scrollBarStyle()` 返回函数内静态默认 `ScrollBarStyle` 引用），不重建被外部移除的编辑器。
    - 所有转发 setter 在 `!d->m_editor` 时安全跳过；多步更新路径（`setContentPadding()`、`setStepButtonsVisible()`）在调用编辑器后经 `QPointer` 确认宿主与编辑器仍存活再执行 `setSlotMargins()` / `updateGeometry()`。
  - 外框侧在 `CompositeInputBase::setEditorWidget()`（`compositeinputbase.cpp:1111–1135`）连接内部编辑器的 `QObject::destroyed`（析构中显式断开 `m_editorDestroyedConnection`）：独立销毁编辑器后立即清理 `m_editorWidget`、触发 `updateGeometry()` 与 `refreshState()`，避免残留旧 `ReadOnly` / `Focus` 状态。
- **D-076（P1 · 槽位替换回调可使旧控件失效或在同一布局中留下两个控件）修正说明**：
  - 在 `CompositeInputBase::Private::SlotData` 新增 `generation` 与 `replaceDepth`，并新增 `isWidgetInAnySlot()`（`compositeinputbase.cpp:122–132`、`154–162`）。
  - 重构 `CompositeInputBase::setSlotWidget()`（`compositeinputbase.cpp:971–1109`）：
    - 以 `QPointer<QWidget> previousGuard` 与 `widgetGuard` 保护旧控件和待装入控件；`previousGuard->hide()` 返回后先确认 `selfGuard` 存活，再仅当 `previousGuard && !d->isWidgetInAnySlot(previousGuard.data())` 时调用 `deleteLater()`，避免对已销毁旧控件解引用或延迟删除在回调中重新挂入任一槽位的控件。
    - 每次替换递增 `target.generation` 并通过 `qScopeGuard` 维护 `replaceDepth`；当替换中途发生重入 `setSlotWidget(slot, nullptr)` 时同样递增 `generation` 并收起宿主与分隔线，确保“后发重入操作胜出”。
    - 在 `hide()`、`setParent()`、`addWidget()`、`show()`、`host->setVisible()`、`updateDividers()`、`updateGeometry()` 等同步事件边界均复核 `selfGuard` 与 `target.generation == generation`；若 `setParent(target.host)` 期间被新请求取代，则对未被任何槽位持有的过期控件执行 `hide()` + `deleteLater()`，杜绝同一布局残留多个控件。
    - 同步保护 `destroyed` 回调（`:1069–1089`），确保四方向槽位（Leading / Trailing / Top / Bottom）的布局、公开查询、事件过滤器和销毁连接始终指向同一个最终控件。
- **D-077（P2 · 边框通知重入后旧状态覆盖新背景、分隔线及线宽）修正说明**：
  - 在 `CompositeInputBase::Private` 新增 `m_refreshSerial`（`compositeinputbase.cpp:477`），并在 `CompositeInputBase::refreshState()`（`:1472–1514`）入口递增捕获 `serial`。
  - 在 `m_borderTransition`、`m_dividerTransition`、`m_backgroundFill` 等可能同步触发 `currentBorderColorChanged` 或重入的更新调用后均检查 `if (!selfGuard || d->m_refreshSerial != serial) return;`。当 `animationDuration == 0` 且直连槽在 `currentBorderColorChanged` 中调用 `setHasError(false)` 或切换主题时，内层刷新已完成最新整套视觉目标写入，外层恢复后立即中止过期写入，保持最终状态、边框、背景、分隔线和线宽完全一致。
  - 在 `CompositeInputBase::eventFilter()`（`:1606–1668`）对触发 `refreshState()` 与 `paddingSync()` 的路径统一加 `QPointer<CompositeInputBase> selfGuard(this)`，若回调销毁宿主立即返回 `true`，不继续在失效对象上调用 `QWidget::eventFilter()`。
- **D-078（P2 · 常态线宽为零时聚焦分隔线缺失）修正说明**：
  - 将“稳定布局占位”与“当前状态绘制条件”彻底分离：`updateDividers()`（`compositeinputbase.cpp:1531–1553`）仍严格基于基础 `m_borderWidth` 决定是否分配布局占位控件，确保焦点线宽变化不产生布局跳动。
  - 在 `InputStylePainter` 提取纯几何计算辅助 `compositeDividerLine(CompositeDividerSlot, const CompositeDividerRects&)`（`inputstylepainter.h:15–31, 47`、`.cpp:38–76`）：当布局占位控件可见且宽度/高度大于 0 时取占位中线；当占位隐藏或为零宽（如常态 `borderWidth == 0`、Focus `borderWidth == 2`）时，依据 `slotHostRect`、`editorHostRect`、`middleHostRect` 与 `leftToRight` 精确计算四方向分隔中线（含 `spacing > 0` 时的间距中点及 RTL 左右映射）。
  - 在 `CompositeInputBase::initPaintOption()`（`compositeinputbase.cpp:1679–1726`）按当前有效绘制条件（`m_borderVisible && m_activeBorderWidth > 0.0`）与 `isDividerEnabledForSlot(slot, leftToRight)` 遍历四方向槽位生成 `option.dividers`；焦点离开恢复 `activeBorderWidth == 0` 后自动停止生成分隔线并由 `InputStylePainter::layout()` 回退为 `Qt::NoPen`。
- **D-079（P2 · 编辑器单独修改或清除内边距后上下槽位可能保留旧边距）修正说明**：
  - 为六个内置输入框（`LineEdit`、`PlainTextEdit`、`TextEdit`、`TextBrowser`、`SpinBox`、`DoubleSpinBox`）的 `Q_PROPERTY(int contentPadding ...)` 增加 `NOTIFY contentPaddingChanged` 信号（并在 `LineEdit`、`MultilineInputAppearance`、`SpinBoxAppearance` 内部使用 `m_contentPaddingEpoch` + `ownerGuard` 保护，且在 `applyResolvedStyle()` 中紧随 `syncScalarPropertiesFromStyle()` 捕获 epoch，避免重入产生过期或重复通知）。
  - 四个具体组合输入框在构造中直连内部编辑器的 `contentPaddingChanged(int)` 至 `setSlotMargins(...)`（保留 `CompositePlainTextEdit` 既有的 `QMargins(padding, qMax(4, padding / 2), padding, 0)` / `QMargins(padding, 0, padding, qMax(4, padding / 2))` 垂直间距规则）：无论直接调用 `editor()->setContentPadding()`、`editor()->clearContentPaddingOverride()`、`editor()->resetThemeOverrides()`，还是仅作用于内部编辑器的主题/作用域规则在隐藏态 `scope->apply()` 中生效，均在当次同步内立即更新上下槽位边距，不依赖 `sizeHint()` 或二次 `apply()`，且不污染编辑器的显式覆盖。
  - 同时在 `CompositeInputBase` 为 `m_editorHost` 安装 `QEvent::LayoutRequest` 事件过滤兜底（`compositeinputbase.cpp:544, 599, 1637–1646`），兼顾通过 `setEditorWidget()` 接入的自定义编辑器。
- **静态反例推演与非 GUI 回归证据**：
  - **D-075**：推演四个具体组合控件对 `editor()` 执行 `deleteLater()` 并释放后依次调用全部公开转发 getter/setter 及 `setContentPadding()` / `setStepButtonsVisible()` / `resetThemeOverrides()` / `setThemeContext()`，均安全返回默认值或跳过；编辑器 `destroyed` 同步刷新外框状态。
  - **D-076**：推演前置槽原为 A 调用 `setLeadingWidget(B)` 时 A 的 Hide 过滤器分别执行：(1) 销毁 A 并消费事件；(2) 重入 `setLeadingWidget(C)`；(3) 重入 `setLeadingWidget(nullptr)`；(4) 重入 `setLeadingWidget(A)` 或 `setTrailingWidget(A)`；以及 B 在 `setParent()` / `show()` 中重入替换或被销毁；四方向槽位均仅保留最新控件且无悬空 `deleteLater()`。
  - **D-077**：推演 `animationDuration == 0` 下 `setHasError(true)` 经 `ValueTransition::valueChanged` 同步进入 `currentBorderColorChanged` 并调用 `setHasError(false)` 或切换主题，外层 `refreshState()` 命中 `m_refreshSerial != serial` 立即退出，视觉状态与 `hasError()` 完全一致；`eventFilter` 回调销毁宿主后安全返回 `true`。
  - **D-078**：`tests/tsticonproperties.cpp` 新增 `compositeDividerGeometryAndEditorPaddingNotify`（`:253–341`），直接验证可见占位、零宽隐藏占位下四方向（Leading / Trailing / Top / Bottom）、LTR / RTL、非零 `spacing` 中点及空矩形边界，并静态核对 `CompositeInputBase::initPaintOption()` 与 `updateDividers()` 调用链。
  - **D-079**：`tests/tsticonproperties.cpp` 验证六个编辑器 `contentPadding` 元属性均具备 `contentPaddingChanged` 通知信号；静态推演 `setContentPadding(24)` 后调用 `editor()->clearContentPaddingOverride()` / `resetThemeOverrides()`、直接调用 `editor()->setContentPadding()`、仅编辑器规则在隐藏态 `scope->apply()` 及多行输入框垂直边距规则。
- **双 Qt 编译与最小非 GUI 验证结果（最终代码版本）**：
  - **静态检查**：`git diff --check -- include/ src/ tests/` 零格式/空白问题。
  - **Qt 6.8.3（MSVC Debug）**：
    - 非 GUI 测试：`ctest -R "^tsticonproperties$"` **1/1 Passed**（`1.25s`，含新增 D-078 / D-079 回归断言）。
    - 编译通过：`tsticonproperties`（含 `AnimatedWidgetsWidgets` 全量受影响输入源码）、`tststage4theme`（仅编译）、`tstsurfacefill`（仅编译）、`animatedwidgets-styleeditor`（仅编译，含全部 11 个样式编辑器插件）、`animatedwidgets-gallery`（仅编译），均 `exitCode: 0`。
  - **Qt 5.15.2（MSVC Debug）**：
    - 非 GUI 测试：`ctest -R "^tsticonproperties$"` **1/1 Passed**（`0.40s`）。
    - 编译通过：`tsticonproperties`、`tststage4theme`（仅编译）、`tstsurfacefill`（仅编译）、`animatedwidgets-styleeditor`（仅编译，含全部 11 个样式编辑器插件）、`animatedwidgets-gallery`（仅编译），均 `exitCode: 0`。
  - **沿用的未失效前序结果**：本轮未修改 `AnimatedWidgetsStyle`、`ThemeManager`、`ThemeBinding`、`ThemeScope` 及 `tests/tstthemeresolver.cpp`，第一轮双 Qt 的 `tstthemeresolver`（1/1 Passed）及 S07.2 第三轮双 Qt 的 `tstthememanager`（1/1 Passed）持续有效。
- **待验证项与阶段边界**：
  - 遵循项目 GUI 验证约定未新增或运行 GUI、窗口交互、焦点、悬停及离屏测试：D-075 至 D-079 的真实窗口事件回调路径（编辑器独立销毁、Hide/ParentChange 重入槽位替换、0ms 边框通知重入、零常态线宽下聚焦分隔线实际像素绘制、隐藏作用域单次提交同步槽位边距）及独立 `demo/` 构建仍待后续运行期验证。
  - 保留 S07.3 第一轮审查结论与 D-074 通过记录，当前已将 S07.3 标记为待复审并停止，待复审通过后再推进 S07.4。

### S07.3 · 组合输入框族完整原生接入与 D-074 修正（第一轮待复审交付）

- **阶段与状态**：S07.3 · 第一轮待修正（源码起始基线 `78f4e08`，D-074 已通过，D-075 至 D-079 仍开放）。
- **1. 实施起始基线与修改范围（19 个源码/测试文件 + 2 个文档文件；无新增或删除文件）**：
  - 起始基线：`78f4e08`（`refactor(inputs,style,theme): migrate multiline editors and spin boxes to native v2 styles`）。
  - `AnimatedWidgetsStyle`（纯数据层，无 `Qt::Widgets` / `QWidget` / `QApplication` 依赖）：
    - `include/animatedwidgets/style/styleprimitives.h`、`src/animatedwidgets/style/styleprimitives.cpp`（新增 `StylePropertyNames::dividerColor()`）。
    - `include/animatedwidgets/style/resolvedstylev2.h`、`src/animatedwidgets/style/resolvedstylev2.cpp`（新增 `ResolvedStyleV2::dividerColor(StateSet)` 并将 `dividerColor` 纳入 `StyleChangeCategory::Color`）。
    - `src/animatedwidgets/style/styleresolverv2.cpp`（将 `dividerColor` 纳入 `BuiltInPropertyKind::ColorOnly` 校验）。
    - `include/animatedwidgets/style/inputstyles.h`、`src/animatedwidgets/style/inputstyles.cpp`（新增 `CompositeInputStateProxy`、`CompositeInputStyleBase` 及 5 个公开组合输入框样式类）。
  - `AnimatedWidgetsWidgets`（输入绘制、D-074 与组合输入框族）：
    - `src/animatedwidgets/inputs/internal/spinboxappearance.h`、`src/animatedwidgets/inputs/internal/spinboxappearance.cpp`（D-074 修正）。
    - `include/animatedwidgets/inputs/inputpaintoption.h`、`src/animatedwidgets/inputs/internal/inputstylepainter.cpp`（支持 `InputSurfaceOptions::divider` 及 `Qt::NoPen` 兜底）。
    - `include/animatedwidgets/inputs/compositeinputbase.h`、`src/animatedwidgets/inputs/compositeinputbase.cpp`（外框 V2 `ThemeBinding`、`IThemeStyleAdapter`、状态采集、分隔线色、浮点线宽、受管编辑器及槽位生命周期）。
    - `src/animatedwidgets/inputs/compositelineedit.cpp`、`src/animatedwidgets/inputs/compositeplaintextedit.cpp`、`src/animatedwidgets/inputs/compositespinbox.cpp`、`src/animatedwidgets/inputs/compositedoublespinbox.cpp`（延迟绑定接入具体类型链、受管编辑器非锁定配置及 `QPointer` 持有）。
  - 纯数据与元属性测试：`tests/tstthemeresolver.cpp`、`tests/tsticonproperties.cpp`。
  - 文档：`docs/style_system_review.md`、`docs/theme_public_api_design.md`。
- **2. D-074 修正方案与源码依据（已通过第一轮复审）**：
  - 在 `SpinBoxAppearance` 新增无副作用私有辅助 `preferredStepButton() const`（`src/animatedwidgets/inputs/internal/spinboxappearance.h:216`、`.cpp:1497–1501`），按“存活上按钮 → 存活下按钮 → `nullptr`”顺序选取读取目标，不重建已移除按钮。
  - 将 `stepButtonNormalColor()`、`stepButtonHoverColor()`、`stepButtonPressedColor()`、`stepButtonDisabledColor()`、`stepButtonBackgroundHover()`、`stepButtonBackgroundPressed()`、`stepButtonBackgroundDisabled()` 七个颜色/背景 getter（`spinboxappearance.cpp:1524–1647`）及单侧存活时的 `iconHint()`（`:1503–1511`）统一切换至 `preferredStepButton()`；双侧均失效时继续返回约定的默认/透明回退值。
  - 静态核对覆盖双按钮正常、仅上按钮存活、仅下按钮存活与双侧均失效四种情形，保留全部 D-073 弱引用与方向同步机制，`SpinBox` 与 `DoubleSpinBox` 保持一致。
- **3. 五个新增样式类与控件接入矩阵**：
  - 首次公开于 `AnimatedWidgetsStyle`（`include/animatedwidgets/style/inputstyles.h` / `src/animatedwidgets/style/inputstyles.cpp`）：
    - `CompositeInputStyle`（`staticWidgetType() == "CompositeInput"`）→ 命中直接构造的 `CompositeInputBase` 及所有具体组合输入框基类层。
    - `CompositeLineEditStyle`（`"CompositeLineEdit"`）→ 类型链 `CompositeLineEdit -> CompositeInput`。
    - `CompositePlainTextEditStyle`（`"CompositePlainTextEdit"`）→ 类型链 `CompositePlainTextEdit -> CompositeInput`。
    - `CompositeSpinBoxStyle`（`"CompositeSpinBox"`）→ 类型链 `CompositeSpinBox -> CompositeInput`。
    - `CompositeDoubleSpinBoxStyle`（`"CompositeDoubleSpinBox"`）→ 类型链 `CompositeDoubleSpinBox -> CompositeInput`。
  - 样式仅声明外框实际支持的字段：`backgroundColor`（`QColor` / `SurfaceFill`）、`borderColor`、`borderWidth`（`qreal`）、`dividerColor`、`cornerRadius`、`animationDuration`、`easingCurve`、`hoverIntensity`、`disabledOpacity`、`renderer` 及特效 `add` / `remove` / `disable`；`CompositeInputStateProxy` 支持 `hover`、`focus`、`readOnly`、`error`、`disabled` 及其任意组合。
- **4. `CompositeInputBase` 直接构造与派生初始化方案**：
  - 保留公开构造函数 `CompositeInputBase(QWidget* parent = nullptr)`，委托受保护构造 `CompositeInputBase(InitMode::Standalone, parent)` 并立即调用 `initializeThemeBinding({"CompositeInput"})`，确保直接实例化即拥有有效外框绑定并命中 `CompositeInputStyle`。
  - 四个具体组合输入框使用 `CompositeInputBase(InitMode::DeferredBinding, parent)`，完成内部编辑器创建与 `configureManagedEditor()` 后，调用一次 `initializeThemeBinding({<Concrete>, "CompositeInput"})` 创建唯一外框 `ThemeBinding`；不依赖构造期虚函数分派。
- **5. 外框与 `editor()` 样式职责划分**：
  - **外框负责**：整体背景（`SurfaceFill`）、外框边框颜色与浮点线宽、圆角、四方向分隔线颜色与绘制、外框动画时长与缓动、外框 `InputRenderer` / `RendererRef`、外框 `GlassStyle` 与 `VisualEffect`；保持 `spacing` 与四方向分隔线显隐（`drawInput*Border`）为布局属性，未强行纳入主题模型。
  - **内部 `editor()` 负责**：文字颜色与调色板、内容内边距、前/后置图标按钮（`IconLineEdit`）、滚动条（`PlainTextEdit`）、步进按钮（`SpinBox` / `DoubleSpinBox`）及其自身显式覆盖；嵌套宿主 `CompositeSpinBox -> SpinBox -> HoverIconButton` 与 `CompositeDoubleSpinBox -> DoubleSpinBox -> HoverIconButton` 严格分层，外框不越级覆写孙级按钮。
- **6. 宿主管理属性与用户显式覆盖的合成方式**：
  - 移除四个组合控件构造中对内部编辑器的 `setBackgroundNormal/Hover/Focus/Error/Disabled(Qt::transparent)`、`setAnimationDuration(0)` 与初始化 `setContentPadding(editor->contentPadding())` 写入，消除对编辑器用户显式覆盖的污染。
  - 内部边框隐藏通过不触碰 `m_explicitOverrides` 的 `editor->setBorderVisible(false)` 控制；背景与防重复特效通过 `CompositeInputBase::configureManagedEditor()`（`compositeinputbase.cpp:76–85`、`578–588`）写入 `ThemeBinding::setHostManagedProperties()`：基础 `backgroundColor = SurfaceFill::none()` 配合 `disableEffect(Glass/Shadow/Sheen/Spotlight)`。
  - 因 `SurfaceFill::none()` 在 `InstanceOverride` 层捕获全部单态与组合态（含 `Focus|Error`、`ReadOnly|Focus`、`Disabled|Error`、`Disabled|ReadOnly`）且派生仍保持 `None`，下层主题/作用域背景与重复特效不会泄漏到内部编辑器；用户直接在 `editor()` 上设置的覆盖仍按 `用户显式覆盖 > 宿主管理字段 > 作用域/主题 > 语义映射 > 构造默认` 胜出，调用 `editor()->resetThemeOverrides()` 仅清除用户覆盖并保留宿主管理配置。
  - 外框 `resetThemeOverrides()` 仅清除外框自身覆盖；通过 `ManagedEditorHooks::paddingSync` 在构造、`applyResolvedStyle()`、`syncAuxiliaryState()` 与 `eventFilter(LayoutRequest/StyleChange)` 中将上下槽位边距与 `editor()->contentPadding()` 保持同步而不锁定 `contentPadding`。
- **7. 状态采集、目标解析、动画及绘制数据流**：
  - `CompositeInputBase::currentStyleStates()`（`compositeinputbase.cpp:692–713`）采集 `Disabled`、`ReadOnly`（经 `readOnlyProvider` 或 `editor->property("readOnly")`）、`Error`、`Focus`（`hasFocus()` 或 `isAncestorOf(QApplication::focusWidget())`，覆盖多行 `viewport()`、步进框内嵌 `QLineEdit` 及四方向槽位子控件焦点切换）、`Hover` 并经 `ResolvedStyleV2::normalizeStates()` 规范化；通过安装于 `m_editorWidget` 的 `eventFilter` 监听 `ReadOnlyChange` / `FocusIn` / `FocusOut` 确保直接调用 `editor()->setReadOnly()` 立即驱动外框刷新。
  - `setHasError()`（`compositeinputbase.cpp:1044–1054`）采用 `m_errorEpoch` 与 `QPointer` 守卫配合双向信号连接，防止回调销毁与过期回写。
  - 复用既有 `SurfacePipeline` 与 `InputStylePainter::draw()`：`refreshState()`（`:1360–1394`）从 `m_resolvedStyle` 按当前 `StateSet` 更新边框色过渡、分隔线色过渡（显式设置时独立过渡，未设置时回落至 `currentBorderColor()`）、背景 `SurfaceFillTransition` 与当前态浮点线宽 `m_activeBorderWidth`；`sizeHint()` / `minimumSizeHint()` 先 `ensureThemeCurrent(true)` 保证隐藏控件测量准确。
- **8. 分隔线、浮点线宽与 RTL 布局处理**：
  - `CompositeInputBase::borderWidth` 属性升级为 `qreal`，基础线宽 `m_borderWidth` 用于稳定布局（`initLayoutOption`、`updateFrameMargins` 使用 `qCeil(m_borderWidth)`、`updateDividers` 占位宽度 `qMax(1, qCeil(m_borderWidth))`），当前态线宽 `m_activeBorderWidth` 用于 `initPaintOption` 实际描边与分隔线画笔，避免焦点线宽变化引起布局抖动。
  - `InputSurfaceOptions` 新增可选 `QColor divider`，`InputStylePainter::layout()`（`inputstylepainter.cpp:47–51`）在 `divider` 有效时使用该色、无效时回落至 `border`、宽度为 0 或透明色时显式设为 `Qt::NoPen`（修正原默认 `QPen` 为 `SolidLine` 导致透明分隔线画出黑线的问题）。
  - `updateDividers()`（`compositeinputbase.cpp:1411–1435`）结合 `layoutDirection()` 处理 RTL 左右分隔线映射，并在 `setSlotWidget()` 与 `eventFilter(ShowToParent/HideToParent)` 中跟踪槽位控件隐藏与销毁，动态同步宿主持有与分隔线显隐。
- **9. `ThemeContext` 及作用域传播**：
  - `setEditorWidget()` 将内部编辑器 `ThemeBinding::setAnchorWidget(this)` 锚定至外框；`CompositeInputBase::event(QEvent::ParentChange)` 复用 `ThemeManager::notifySubtreeTopologyChanged(this)` 同步重挂父节点后的整个子树（含内部编辑器与孙级步进/图标按钮）。
  - `CompositeInputBase::setThemeContext()`（`compositeinputbase.cpp:639–682`）沿用 D-069 保护机制（`targetManager` 弱引用、`m_contextChangeSerial`、`selfGuard` 与 `resolveValidTarget()` 复核），经 `ManagedEditorHooks::contextSync` 级联调用内部编辑器的 `setThemeContext(activeTarget)`（传入 `nullptr` 时恢复自动继承，不固定当前上下文），且不改绑用户放入 Leading/Trailing/Top/Bottom 槽位的自定义控件。
- **10. 既有调用方 `CompositeComboBox`、`MultiSelectComboBox` 影响与阶段边界**：
  - 两者当前继续调用公开默认构造函数 `CompositeInputBase(parent)`（自动获得 `CompositeInput` 外框绑定）及 `setEditorWidget()`、`onGlassChanged()`、`CompositeInputBase::event()` / `eventFilter()`；已核对无接口冲突并在双 Qt 下通过 `AnimatedWidgetsWidgets`、样式编辑器插件及 Gallery 编译；两者自身完整原生 V2 样式（`MultiSelectComboBoxStyle`、`CompositeComboBoxStyle`）按计划留至 S07.7。
- **11. 双 Qt 编译与非 GUI 测试结果（最终代码版本）**：
  - **静态检查**：`git diff --check -- include/ src/ tests/` 零空白/格式错误。
  - **Qt 6.8.3（MSVC Debug）**：
    - 非 GUI 测试：`ctest -R "^tstthemeresolver$"` **1/1 Passed**（`1.08s`，含新增 `v2Stage7CompositeInputsStylesChainsDividersAndManagedOverrides`）；`ctest -R "^tsticonproperties$"` **1/1 Passed**（`0.94s`，含新增 5 个组合控件元属性与 `InputStylePainter::layout()` 分隔线画笔断言）。
    - 编译通过：`tstthemeresolver`、`tsticonproperties`（含 `AnimatedWidgetsStyle` / `AnimatedWidgetsWidgets`）、`tststage4theme`（仅编译）、`tstsurfacefill`（仅编译）、`animatedwidgets-styleeditor`（仅编译，含全部 11 个样式编辑器插件）、`animatedwidgets-gallery`（仅编译），均 `exitCode: 0`。
  - **Qt 5.15.2（MSVC Debug）**：
    - 非 GUI 测试：`ctest -R "^tstthemeresolver$"` **1/1 Passed**（`0.27s`）；`ctest -R "^tsticonproperties$"` **1/1 Passed**（`0.20s`）。
    - 编译通过：`tstthemeresolver`、`tsticonproperties`、`tststage4theme`（仅编译）、`tstsurfacefill`（仅编译）、`animatedwidgets-styleeditor`（仅编译，含全部 11 个样式编辑器插件）、`animatedwidgets-gallery`（仅编译），均 `exitCode: 0`。
  - **沿用的未失效前序结果**：本轮未修改 `ThemeManager`、`ThemeBinding` 或 `ThemeScope`，S07.2 第三轮双 Qt 的 `tstthememanager`（1/1 Passed）持续有效。
- **12. 尚未验证事项与后续阶段衔接**：
  - 遵循项目约定未新增或运行 GUI、窗口交互、焦点、悬停及离屏测试：D-074 单独销毁上按钮后的运行期读值、组合控件内 `viewport()`/`QLineEdit`/槽位焦点切换、直接调用 `editor()->setReadOnly()` / `setHasError()`、四方向分隔线与 RTL 绘制、动态隐显/销毁槽位控件、重挂父节点与 `ThemeContext` 回调重入、以及独立 `demo/` 构建均记为待运行验证。
  - 待 S07.3 独立复审通过后按计划推进 S07.4（`CheckBox`、`RadioButton`）；`MultiSelectComboBox` 与 `CompositeComboBox` 的原生 V2 样式接入衔接至 S07.7。

### S07.2 · 多行输入框与步进数值框完整原生接入（第五轮待复审交付）

- **阶段与状态**：S07.2 · [已通过](#s072-第五轮结论)。以下保留第五轮交付记录。
- **本轮增量修改范围（2 个控件实现文件 + 2 个文档文件；无新增或删除文件，无公开头、外观类或主题层变更）**：
  - 步进数值框控件实现：`src/animatedwidgets/inputs/spinbox.cpp`、`src/animatedwidgets/inputs/doublespinbox.cpp`。
  - 文档：`docs/style_system_review.md`、`docs/theme_public_api_design.md`。
- **D-073（P1 · 单独销毁步进按钮后宿主仍可能返回或解引用悬空指针）修正说明**：
  - **根因**：`SpinBoxAppearance` 已使用 `QPointer<HoverIconButton>` 追踪上下按钮，但 `SpinBox::Private` 与 `DoubleSpinBox::Private` 仍保存裸指针 `HoverIconButton* m_upButton / m_downButton`。若派生步进框在 `stepEnabled()` 查询回调或子按钮同步事件中单独销毁上按钮或下按钮而保留宿主，`stepUpButton()` / `stepDownButton()` 仅校验宿主存活从而返回悬空地址，后续 `updateStepButtonGeometry()`、图标读写与可见性设置亦会解引用已释放对象。
  - **修正方案**：
    1. 将 `SpinBox::Private` 与 `DoubleSpinBox::Private` 的 `m_upButton`、`m_downButton` 统一改为 `QPointer<HoverIconButton>`，保持既有 `QObject` 父子所有权、方向同步、主题绑定及宿主管理属性不变，不自动重建被外部移除的子按钮。
    2. 逐项加固十个公开/内部入口（`SpinBox` 与 `DoubleSpinBox` 保持完全一致）：
       - `stepUpButton()` / `stepDownButton()`（`:538–548`）：同步返回后通过 `selfGuard ? d->m_upButton.data() : nullptr` / `d->m_downButton.data()` 返回，已销毁方向自动返回 `nullptr`。
       - `stepIconSize()`（`:411–417`）：优先读取存活的 `m_upButton->iconSize()`，若仅上按钮销毁则回落至 `m_downButton->iconSize()`，两侧均失效返回空 `QSize{}`。
       - `setStepIconSize()`（`:419–429`）：分别判空跳过失效按钮，更新 `upButton` 后检查 `selfGuard` 再读取 `d->m_downButton`（若首个回调销毁宿主或下按钮则安全中止/跳过）。
       - `stepUpIcon()` / `stepDownIcon()`（`:431–443`）：缺失方向返回空 `QIcon()`；`setStepUpIcon()` / `setStepDownIcon()`（`:435–447`）：判空跳过失效方向。
       - `setStepButtonsVisible()`（`:461–479`）：两侧分别判空调用 `setVisible()`，每次同步事件返回后均检查 `if (!selfGuard || d->m_stepButtonsVisible != visible) return;`，避免访问已释放宿主或被重入切换覆盖，再更新尾部边距与 `updateGeometry()`。
       - `updateStepButtonGeometry()`（`:630–654`）：改为 `if (!d->m_upButton && !d->m_downButton) return;`，分别布局存活的上下按钮并在 `upButton->setGeometry()` 返回后检查 `selfGuard` 再访问 `d->m_downButton`。
  - **关键源码位置**：`src/animatedwidgets/inputs/spinbox.cpp:28–29`、`50–62`、`411–479`、`538–548`、`630–654`；`src/animatedwidgets/inputs/doublespinbox.cpp:28–29`、`50–62`、`411–479`、`538–548`、`630–654`。
- **重点静态反例推演（覆盖 `SpinBox` 与 `DoubleSpinBox`）**：
  1. **`stepEnabled()` 查询期间单独销毁上按钮（保留宿主）**：`SpinBoxAppearance::m_upButton` 与 `Private::m_upButton` 同步置空，`stepUpButton()` 返回 `nullptr`，`stepDownButton()` 仍返回有效下按钮；`stepUpIcon()` 返回空 `QIcon()`，`stepIconSize()` 回落读取下按钮尺寸，`updateStepButtonGeometry()` 跳过上按钮并正常定位下按钮。
  2. **`stepEnabled()` 查询期间单独销毁下按钮（保留宿主）**：`stepDownButton()` 返回 `nullptr`，`stepDownIcon()` 返回空 `QIcon()`，`setStepDownIcon()` / `setStepIconSize()` / `setStepButtonsVisible()` / `updateStepButtonGeometry()` 均跳过下按钮且正常处理上按钮。
  3. **`stepEnabled()` 查询期间销毁整个宿主**：沿用第四轮通过的 `ownerGuard` 与 `StepButtonsSyncGuard` 防护，外层 `stepUpButton()` / `stepDownButton()` 检测到 `!selfGuard` 直接返回 `nullptr`，不访问 `d`。
  4. **首个按钮同步事件销毁宿主或另一按钮**：在 `setStepIconSize()`、`setStepButtonsVisible()`、`updateStepButtonGeometry()` 中，`upButton` 调用返回后先校验 `selfGuard`，再经 `QPointer` 读取 `d->m_downButton`，销毁宿主立即退出、销毁下按钮自动跳过。
  5. **正常双按钮使用**：构造、信号连接、`SpinBoxAppearance::initialize()`、方向状态同步与主题同步行为与前序完全一致。
- **最小双 Qt 验证结果（本轮最终代码版本）**：
  - **静态检查**：`git diff --check -- src/animatedwidgets/inputs/spinbox.cpp src/animatedwidgets/inputs/doublespinbox.cpp` 零空白/格式错误。
  - **Qt 6.8.3（MSVC Debug）**：
    - 编译通过：`tsticonproperties`（重编 `spinbox.cpp`、`doublespinbox.cpp` 及 `AnimatedWidgetsWidgets`）、`tststage4theme`（仅编译），均 `exitCode: 0`。
    - 非 GUI 测试：`ctest -R "^tsticonproperties$"` **1/1 Passed**（`0.94s`，`exitCode: 0`）。
  - **Qt 5.15.2（MSVC Debug）**：
    - 编译通过：`tsticonproperties`（重编 `spinbox.cpp`、`doublespinbox.cpp` 及 `AnimatedWidgetsWidgets`）、`tststage4theme`（仅编译），均 `exitCode: 0`。
    - 非 GUI 测试：`ctest -R "^tsticonproperties$"` **1/1 Passed**（`1.05s`，`exitCode: 0`）。
  - **沿用的未失效前序结果**：本轮仅修改 `spinbox.cpp` 与 `doublespinbox.cpp`，未修改 `AnimatedWidgetsStyle`、`ThemeManager`、`ThemeBinding`、`SpinBoxAppearance` 或测试源码；前序双 Qt `tstthemeresolver`、`tstthememanager` 及 `tststage5theme` / 插件编译结果继续有效。
- **待验证边界**：遵循项目约定未新增或运行 GUI、窗口交互、焦点、悬停及离屏测试；运行期在 `stepEnabled()` 或子按钮事件回调中单独销毁步进按钮的 GUI 场景及独立 `demo/` 构建仍记为待验证。

### S07.2 · 多行输入框与步进数值框完整原生接入（第四轮待复审交付）

- **阶段与状态**：S07.2 · 第四轮待修正（源码起始基线 `e52a7b3`，D-073 的子按钮独立销毁路径仍开放）。
- **本轮增量修改范围（2 个内部源码/头文件 + 2 个文档文件；无新增或删除文件，无公开头或主题层接口变更）**：
  - 步进数值框共享外观：`src/animatedwidgets/inputs/internal/spinboxappearance.h`、`src/animatedwidgets/inputs/internal/spinboxappearance.cpp`。
  - 文档：`docs/style_system_review.md`、`docs/theme_public_api_design.md`。
- **D-073 与 D-072 逐项修正说明**：
  - **D-073（P1 · `stepEnabled()` 虚函数返回后可能访问失效的宿主或按钮）**：
    - **根因**：`SpinBoxAppearance::syncStepButtonStates()` 中的 `desiredEnabled()` 通过 `m_callbacks.stepEnabledProvider()` 调用可重写虚函数 `QAbstractSpinBox::stepEnabled()`；此前在调用前检查按钮非空，返回后未验证宿主与按钮存活便直接访问 `upButton->isEnabled()` / `downButton->isEnabled()`，且末尾匹配判断将弱引用访问与虚调用放在同一表达式中。此外若派生类 `stepEnabled()` 内部调用 `stepUpButton()` / `stepDownButton()`，获取函数会再次进入方向同步导致递归调用同一虚函数。
    - **修正方案**：
      1. 抽出独立辅助方法 `SpinBoxAppearance::queryStepButtonStates()`（`spinboxappearance.cpp:615–637`），将方向查询与子控件读取、比较、写入彻底分离。调用前先确认 `ownerGuard` 存活；若控件禁用或只读直接输出 `(false, false)` 跳过虚调用；否则将 `m_callbacks.stepEnabledProvider` 复制到局部栈变量后执行 `provider()`，返回后**第一时间检查 `if (!ownerGuard) return false;`**，再按实时 `isEnabled() && !isReadOnly()` 计算 `upEnabledOut` / `downEnabledOut`，全程不访问任何按钮成员。
      2. 在 `SpinBoxAppearance::syncStepButtonStates()`（`spinboxappearance.cpp:639–705`）中，每次 `queryStepButtonStates()` 或 `setEnabled()` 返回后均优先确认 `ownerGuard` 存活，再以局部 `const QPointer<HoverIconButton>` 重新读取对应按钮并单独判断 `isEnabled()` / 调用 `setEnabled()`，绝不在包含虚查询的表达式中访问按钮；同步期 RAII 守卫 `StepButtonsSyncGuard`（`spinboxappearance.cpp:133–153`）析构时同样先验证 `owner` 存活再复位状态标志。
      3. 入口通过 `m_syncingStepButtons` 拦截所有同步中的嵌套进入（包括派生类 `stepEnabled()` 内调用 `stepUpButton()` / `stepDownButton()`），将其合并记录为 `m_stepButtonsResyncPending = true` 并立即返回，彻底消除虚查询递归。
    - **关键源码位置**：`src/animatedwidgets/inputs/internal/spinboxappearance.h:211–213`、`258–259`；`src/animatedwidgets/inputs/internal/spinboxappearance.cpp:133–153`、`615–705`。
  - **D-072（P2 · 嵌套读取按钮后再改变范围，外层跳过最终复核）**：
    - **根因**：此前通过递增 `m_stepButtonsEpoch` 判断外层是否过期，当隐藏步进框在 `EnabledChange` 回调中先调用 `stepDownButton()`（触发内层按旧范围完成同步并递增 `m_stepButtonsEpoch`），再调用 `setRange(0, 99)`（值保持 0、不触发 `valueChanged`）时，外层返回发现序号变化直接退出，跳过了最终方向复核，导致缓存的上按钮仍保持禁用。
    - **修正方案**：
      1. 移除 `m_stepButtonsEpoch`，改为由最外层 `syncStepButtonStates()` 统一负责有界收敛（`kMaxPasses = 4`），配合两个轻量标志 `m_syncingStepButtons` 与 `m_stepButtonsResyncPending`（由 `StepButtonsSyncGuard` 托管）。
      2. 嵌套进入的 `stepUpButton()` / `stepDownButton()` / `valueChanged` / `EnabledChange` / `ReadOnlyChange` 统一合并为 `m_stepButtonsResyncPending = true` 返回，不再打断外层收敛循环。
      3. 单轮内：先查最新方向并按需更新上按钮；若发生上按钮写入则清除待复核标记并立即重查最新方向再决定下按钮；若双按钮均无写入且无待复核请求则直接走轻量快路径返回；若发生下按钮写入或期间出现待复核请求则再次重查最新方向；最后将实时 `liveUp` / `liveDown` 与最新方向逐一核对，一致即退出，不一致则进入下一轮收敛（最多 4 轮），保留 `syncAuxiliaryState()` 与干净绑定显式 `scope->apply()` 路径及 S04/S05 事务语义不变。
    - **关键源码位置**：`src/animatedwidgets/inputs/internal/spinboxappearance.h:258–259`；`src/animatedwidgets/inputs/internal/spinboxappearance.cpp:615–705`（`SpinBox` 与 `DoubleSpinBox` 共享同一实现）。
- **重点静态反例推演（均覆盖 `SpinBox` 与 `DoubleSpinBox`）**：
  1. **`stepEnabled()` 回调销毁宿主（首查、次查与写后复核）**：`provider()` 销毁宿主后 `ownerGuard` 立即置空，`queryStepButtonStates()` 返回 `false`，外层立刻退出，`~StepButtonsSyncGuard()` 检测到 `!owner` 不写回标志，全程零悬垂访问。
  2. **`stepEnabled()` 内部读取 `stepUpButton()` / `stepDownButton()`**：获取函数经 `updateStepButtons()` 进入 `syncStepButtonStates()`，命中 `m_syncingStepButtons == true` 后置 `m_stepButtonsResyncPending = true` 立即返回，不递归调用 `stepEnabled()`；外层单轮结束复核匹配后即退出。
  3. **`EnabledChange` 内先调用 `stepDownButton()` 再 `setRange(0, 99)`（值不变）**：隐藏步进框缓存上按钮 `up` 后收窄为 `0–0` 并 `scope->apply()` → 外层第 0 轮禁用 `up` → 回调内 `stepDownButton()` 合并为待复核请求并返回按钮，随后 `setRange(0, 99)` 生效 → 回调返回外层后 `if (upWrote)` 立即重查 `stepEnabled()` 得到 `(true, false)` → 末尾核对发现 `liveUp (false) != true`，自动进入第 1 轮将 `up` 恢复为启用并匹配退出；直接读取原缓存指针 `up->isEnabled()` 为 `true`。
  4. **`EnabledChange` 内仅修改 `wrapping`**：外层写后重查 `stepEnabled()` 读取新 `wrapping` 下的双方向状态并在有界轮次内收敛，缓存指针即时一致。
  5. **`EnabledChange` 内修改数值引发 `valueChanged`**：内层 `valueChanged` 触发的 `syncStepButtonStates()` 合并为待复核请求，外层在写后重查最新方向（`range 0–99, value = 1` → `(true, true)`），依次启用下按钮与上按钮并收敛，不会用旧值覆盖下按钮。
  6. **隐藏控件缓存按钮指针后显式 `scope->apply()`（无样式差异与无主题路径）**：继续沿用第三轮通过的 `ThemeManager::syncAuxiliaryStates()` / `ThemeBinding::syncAuxiliaryState()` 链路进入 `SpinBoxAppearance::syncAuxiliaryState()` → `syncStepButtonStates()`，不重解析样式、不轮询。
  7. **结束重入后的正常独立方向同步**：`~StepButtonsSyncGuard()` 在宿主存活时清零 `m_syncingStepButtons` 与 `m_stepButtonsResyncPending`，后续独立的范围、数值、`wrapping`、只读与禁用变更均走轻量正常同步路径。
- **最小双 Qt 验证结果（本轮最终代码版本）**：
  - **静态检查**：`git diff --check -- src/animatedwidgets/inputs/internal/spinboxappearance.h src/animatedwidgets/inputs/internal/spinboxappearance.cpp` 零空白/格式错误。
  - **Qt 6.8.3（MSVC Debug）**：
    - 编译通过：`tsticonproperties`（重编 `spinbox.cpp`、`doublespinbox.cpp`、`spinboxappearance.cpp` 及 `AnimatedWidgetsWidgets`）、`tststage4theme`（仅编译），均 `exitCode: 0`。
    - 非 GUI 测试：`ctest -R "^tsticonproperties$"` **1/1 Passed**（`1.49s`，`exitCode: 0`）。
  - **Qt 5.15.2（MSVC Debug）**：
    - 编译通过：`tsticonproperties`（重编 `spinbox.cpp`、`doublespinbox.cpp`、`spinboxappearance.cpp` 及 `AnimatedWidgetsWidgets`）、`tststage4theme`（仅编译），均 `exitCode: 0`。
    - 非 GUI 测试：`ctest -R "^tsticonproperties$"` **1/1 Passed**（`0.24s`，`exitCode: 0`）。
  - **沿用的未失效前序结果**：本轮仅修改内部文件 `spinboxappearance.{h,cpp}`，未修改 `AnimatedWidgetsStyle`、`ThemeManager`、`ThemeBinding`、编辑器插件或测试源码；第一轮双 Qt `tstthemeresolver`（1/1 Passed）、第三轮双 Qt `tstthememanager`（1/1 Passed）及第三轮 `tststage5theme` / 编辑器插件编译结果均持续有效。
- **待验证边界**：遵循项目约定未新增或运行 GUI、窗口交互、焦点、悬停及离屏测试；D-072、D-073 对应的真实运行期事件回调与虚函数覆写路径及独立 `demo/` 构建仍记为待验证。

### S07.2 · 多行输入框与步进数值框完整原生接入（第三轮待复审交付）

- **阶段与状态**：S07.2 · 第三轮待修正（源码起始基线 `e52a7b3`，D-072、D-073 仍开放）。
- **本轮增量修改范围（8 个源码/头文件 + 2 个文档文件；无新增或删除文件）**：
  - 主题绑定与管理器：`include/animatedwidgets/theme/themebinding.h`、`src/animatedwidgets/theme/themebinding.cpp`、`include/animatedwidgets/theme/thememanager.h`、`src/animatedwidgets/theme/thememanager.cpp`。
  - 步进数值框共享外观与控件：`src/animatedwidgets/inputs/internal/spinboxappearance.h`、`src/animatedwidgets/inputs/internal/spinboxappearance.cpp`、`src/animatedwidgets/inputs/spinbox.cpp`、`src/animatedwidgets/inputs/doublespinbox.cpp`。
  - 文档：`docs/style_system_review.md`、`docs/theme_public_api_design.md`。
- **D-069 与 D-072 逐项修正说明**：
  - **D-069（P1 · 步进框在确认宿主存活前读取按钮成员）**：
    - **根因**：`SpinBoxAppearance::setThemeContext()` 在 `m_themeBinding->setExplicitContext(context)` 返回后直接进入 `for (const QPointer<HoverIconButton>& button : {m_upButton, m_downButton})`，范围循环的初始化列表会在循环体首次执行 `resolveValidTarget(activeTarget)` 之前读取已释放的 `SpinBoxAppearance` 成员 `m_upButton` 与 `m_downButton`。
    - **修正方案**：参照 `MultilineInputAppearance::setThemeContext()`（`src/animatedwidgets/inputs/internal/multilineinputappearance.cpp:730–749`），在 `SpinBoxAppearance::setThemeContext()` 读取按钮成员之前先执行 `if (!resolveValidTarget(activeTarget)) return;` 校验宿主存活、请求序号 `m_contextChangeSerial` 及目标管理器 `targetManager`；校验通过后再将 `m_upButton`、`m_downButton` 复制为局部 `QPointer<HoverIconButton>`，并在每次子按钮传播前保留 `resolveValidTarget(activeTarget)` 复核。同时在 `syncStepButtonsFromStyle()` 与 `handleEvent(QEvent::ParentChange)` 中统一使用局部 `QPointer<HoverIconButton>` 快照，避免跨回调读取裸指针。
    - **关键源码位置**：`src/animatedwidgets/inputs/internal/spinboxappearance.cpp:786–827`（主修正）、`392–406`、`678–693`。
    - **反例推演与验收（覆盖 `SpinBox` 与 `DoubleSpinBox`）**：
      1. `setExplicitContext(ctxA)` 触发 `PaletteChange` 同步销毁步进框：`resolveValidTarget()` 在第 817 行检测到 `!ownerGuard` 立即返回，不访问任何 `SpinBoxAppearance` 成员。
      2. 回调销毁目标上下文 A 而保留宿主：`targetManager` 置空，`resolveValidTarget()` 在第 817 行或子按钮传播前返回 `false`，不向步进按钮传递失效指针。
      3. 回调重入切至上下文 B：内层递增 `m_contextChangeSerial` 并完成宿主及双按钮向 B 的同步，外层在第 817 行或下一次循环前因序号及 `explicitContext()` 不匹配直接返回，不回写 A。
      4. `upButton->setThemeContext()` 触发回调销毁宿主/上下文或重入切至 B：循环进入 `downButton` 前第 823 行再次复核 `resolveValidTarget()` 并中止传播。
      5. 传入 `nullptr`：`resolveValidTarget()` 输出 `nullptr` 给双按钮，恢复自动作用域/父节点继承，不固定当前解析上下文。
    - **实际验证**：Qt 5.15.2 / Qt 6.8.3 双版本受影响目标编译通过 + 完整调用链静态推演。
    - **尚未验证**：真实 GUI 窗口下在 `PaletteChange` 回调中销毁步进框或切换上下文的运行期验证。
  - **D-072（P2 · 隐藏控件的缓存按钮和重入后的方向状态仍可能过期）**：
    - **根因**：
      1. **缓存按钮指针缺口（场景 A）**：隐藏步进框完成作用域首次同步后，绑定处于干净状态且 `committedHiddenSynced() == true`；随后调用 `setRange(0, 0)`（值不变、无绘制、不触发 `valueChanged`）并调用 `scope->apply()` 时，`ThemeManager::executeApplyScope()` 在无脏绑定、无新批次且已隐藏同步时短路返回，或在有其他脏绑定时仅同步脏绑定；即使步进框绑定进入 `ThemeBinding::syncNow()`，无主题早退或 `StyleDiffV2` 为空时也会跳过 `applyResolvedStyle()`，导致缓存的 `stepUpButton()` 指针仍保持旧的启用状态。
      2. **同步重入缺口（场景 B）**：`SpinBox::updateStepButtons()` 与 `DoubleSpinBox::updateStepButtons()` 在首次 `setEnabled()` 前预先计算了 `upEnabled` 与 `downEnabled`；若上按钮的 `EnabledChange` 回调恢复 `setRange(0, 99)` 并设置 `value = 1`，`valueChanged` 引发内层 `updateStepButtons()` 将双方向恢复启用，外层返回后仍以过期的 `downEnabled = false` 覆盖下按钮；若 `EnabledChange` 仅修改范围或 `wrapping` 而不触发 `valueChanged`，同样会残留过期方向状态。
    - **修正方案**：
      1. **轻量非样式辅助状态同步钩子（覆盖场景 A，零轮询、零定时器、不重解析样式、不破坏事务与队列语义）**：
         - 在 `IThemeStyleAdapter` 增加默认空实现虚函数 `virtual void syncAuxiliaryState() {}`（其他控件适配器零开销），`ThemeBinding` 提供转发方法 `syncAuxiliaryState()`。
         - 在 `ThemeBinding::ensureCurrentOutcome()` 干净早退分支、`ThemeBinding::syncNow()` 无主题早退分支（`immediate == true` 时，带存活与 `m_resyncRequested`/`m_mutationCounter` 复查）及 `diff.isEmpty()` 跳过 `applyResolvedStyle()` 的分支中，调用 `m_adapter->syncAuxiliaryState()` 并在返回后复核 `selfGuard && widgetGuard`。
         - 在 `ThemeManager` 新增受 `QPointer<ThemeManager>` 与 `QPointer<ThemeBinding>` 保护的 `syncAuxiliaryStates()` / `syncSubtreeAuxiliaryState()`：在 `executeApplyScope()` 中收集本上下文内未进入 `affected` 的 `cleanBindings`，当 `explicitApply == true` 时无论走短路返回还是正常提交分支，均对 `cleanBindings` 执行 `syncAuxiliaryStates()`（不改变 `ThemeCommitReport` 计数、不额外排队、不触发重解析）；在 `commitScopeInternal()` 事务内显式 `apply()` 的非待执行短路分支中同步调用 `syncSubtreeAuxiliaryState(scope->rootWidget())`，完整保留 D-048 多作用域去重与 D-055 完成通知契约。
         - `SpinBoxAppearance::syncAuxiliaryState()` 覆写该钩子，按 `ownerGuard` 依次执行 `syncActiveEditor(false)` 与 `syncStepButtonStates()`。
      2. **共享重入安全的方向状态同步（覆盖场景 B，统一 `SpinBox` 与 `DoubleSpinBox`）**：
         - 将 `SpinBoxAppearance::Callbacks::onSyncStepButtons` 替换为 `std::function<QAbstractSpinBox::StepEnabled()> stepEnabledProvider`，由 `SpinBox::Private` 与 `DoubleSpinBox::Private` 统一提供 `[owner] { return owner->stepEnabled(); }`；两控件的 `updateStepButtons()` 统一委托 `d->appearance.syncStepButtonStates()`。
         - `SpinBoxAppearance::syncStepButtonStates()` 维护单调递增序号 `quint64 m_stepButtonsEpoch = 0;` 与 `QPointer<QAbstractSpinBox> ownerGuard`，并在写入每个按钮前实时重新计算 `m_owner->isEnabled() && !m_owner->isReadOnly() && stepEnabledProvider().testFlag(...)`。
         - 每次 `setEnabled()` 返回后优先检查 `if (!ownerGuard || m_stepButtonsEpoch != epoch) return;`：若回调销毁控件则立刻退出且不读成员；若回调通过 `valueChanged` / `ReadOnlyChange` / `EnabledChange` 触发内层 `syncStepButtonStates()`，外层立即识别 `m_stepButtonsEpoch != epoch` 并停止过期的剩余写入。
         - 在有界轮次（`kMaxPasses = 4`）内，若写回后双按钮实时状态仍与最新 `stepEnabled()` 不一致（例如 `EnabledChange` 仅调用 `setRange`/`setWrapping` 而未触发 `valueChanged`），在原调用内自动收敛并在匹配后立即退出。
    - **关键源码位置**：
      - `include/animatedwidgets/theme/themebinding.h:122`、`198`；`src/animatedwidgets/theme/themebinding.cpp:765–792`、`853–860`、`978–982`。
      - `include/animatedwidgets/theme/thememanager.h:225–226`；`src/animatedwidgets/theme/thememanager.cpp:453–476`、`1026–1093`、`1401–1414`。
      - `src/animatedwidgets/inputs/internal/spinboxappearance.h:42–55`、`174`、`243`；`src/animatedwidgets/inputs/internal/spinboxappearance.cpp:422`、`553`、`593–657`。
      - `src/animatedwidgets/inputs/spinbox.cpp:17–22`、`628–631`；`src/animatedwidgets/inputs/doublespinbox.cpp:17–22`、`628–631`。
    - **反例推演与验收（覆盖 `SpinBox` 与 `DoubleSpinBox`）**：
      1. **场景 A（缓存指针 + 干净隐藏绑定 + 显式 `scope->apply()`）**：隐藏步进框初始范围 `0–99`、值 `0`，首次 `scope->apply()` 后绑定干净；缓存 `auto* up = spinBox.stepUpButton()`（启用），调用 `spinBox.setRange(0, 0)` 后调用 `scope->apply()` → `executeApplyScope()` 在短路分支或正常分支均对 `cleanBindings` 执行 `syncAuxiliaryStates()` → `SpinBoxAppearance::syncAuxiliaryState()` → `syncStepButtonStates()` → `up->setEnabled(false)`；随后无论直接读取缓存 `up->isEnabled()` 还是重新调用 `spinBox.stepUpButton()->isEnabled()` 均返回 `false`。同理验证范围放宽 `setRange(0, 10)`、边界切换 `setWrapping(true)`、只读、禁用及样式无差异脏绑定路径。
      2. **场景 B（`EnabledChange` 重入恢复范围并改值）**：范围 `0–99`、值 `0` 收窄为 `0–0` 后进入 `syncStepButtonStates()`（`epoch = 1`），`upButton->setEnabled(false)` 的一次性 `EnabledChange` 回调恢复 `setRange(0, 99)` 并设 `value = 1` → `valueChanged` 执行内层 `syncStepButtonStates()`（`epoch = 2`）将上下按钮均设为启用；外层返回后检查 `m_stepButtonsEpoch (2) != epoch (1)` 立即返回，不再以旧 `downEnabled = false` 覆盖下按钮；移除过滤器后后续范围/数值/`wrapping` 变更均正常独立同步。
      3. **场景 B 扩展（`EnabledChange` 仅改范围/`wrapping` 不触发 `valueChanged`）**：外层在更新下按钮前重新求值 `stepEnabled()`，写后复核发现上按钮与新范围不一致，进入第 2 轮收敛至最新状态并停止；持续振荡时受 `kMaxPasses = 4` 有界保护。
      4. **D-048 / D-055 兼容性**：辅助同步不入队、不发射信号、不标脏绑定，多作用域共享 `commitCompleted` 直连槽时队列不增长，事务通知契约保持不变。
    - **实际验证**：Qt 5.15.2 / Qt 6.8.3 双版本编译及非 GUI 单元测试（`tstthememanager`、`tsticonproperties`）全部通过 + 上述路径静态推演。
    - **尚未验证**：真实 GUI 窗口下隐藏步进框缓存指针与 `EnabledChange` 过滤器的运行期行为验证。
- **最小双 Qt 验证结果（本轮最终代码版本）**：
  - **静态检查**：`git diff --check -- include/ src/ tests/` 零空白/格式错误。
  - **Qt 6.8.3（MSVC Debug）**：
    - 编译通过：`tstthememanager`（重编 `AnimatedWidgetsWidgets` 受影响目标）、`tsticonproperties`、`tststage4theme`（仅编译）、`tststage5theme`（仅编译，含全部样式编辑器插件与测试插件），均 `exitCode: 0`。
    - 非 GUI 测试：`ctest -R "^tstthememanager$"` **1/1 Passed**（`0.53s`，`exitCode: 0`）；`ctest -R "^tsticonproperties$"` **1/1 Passed**（`0.89s`，`exitCode: 0`）。
  - **Qt 5.15.2（MSVC Debug）**：
    - 编译通过：`tstthememanager`（重编 `AnimatedWidgetsWidgets` 受影响目标）、`tsticonproperties`、`tststage4theme`（仅编译）、`tststage5theme`（仅编译，含全部样式编辑器插件与测试插件），均 `exitCode: 0`。
    - 非 GUI 测试：`ctest -R "^tstthememanager$"` **1/1 Passed**（`0.28s`，`exitCode: 0`）；`ctest -R "^tsticonproperties$"` **1/1 Passed**（`0.27s`，`exitCode: 0`）。
  - **沿用的未失效前序结果**：第一轮双 Qt 的 `tstthemeresolver`（1/1 Passed，本轮未改动 `AnimatedWidgetsStyle` 与 `tstthemeresolver.cpp`，结果持续有效）以及第二轮双 Qt 的 `animatedwidgets-styleeditor`、`animatedwidgets-gallery` 依赖验证结果（本轮所有编辑器插件已随 `tststage5theme` 同步重编通过）。
- **待验证边界**：遵循项目约定未新增或运行 GUI、窗口交互、焦点、悬停及离屏测试；D-069 与 D-072 对应的真实运行期事件回调路径及独立 `demo/` 构建均记为待验证。

### S07.2 · 多行输入框与步进数值框完整原生接入（第二轮待复审交付）

- **阶段与状态**：S07.2 · 第二轮待修正（源码起始基线 `e52a7b3`，D-069、D-072 仍开放）。
- **本轮增量修改范围（16 个源码/头文件 + 2 个文档文件；保留既有新增文件，无新增或删除文件）**：
  - 公开头文件：`include/animatedwidgets/inputs/plaintextedit.h`、`include/animatedwidgets/inputs/textedit.h`、`include/animatedwidgets/inputs/textbrowser.h`、`include/animatedwidgets/inputs/spinbox.h`、`include/animatedwidgets/inputs/doublespinbox.h`。
  - 控件与共享外观实现：`src/animatedwidgets/inputs/lineedit.cpp`、`src/animatedwidgets/inputs/internal/multilineinputappearance.h`、`src/animatedwidgets/inputs/internal/multilineinputappearance.cpp`、`src/animatedwidgets/inputs/plaintextedit.cpp`、`src/animatedwidgets/inputs/textedit.cpp`、`src/animatedwidgets/inputs/textbrowser.cpp`、`src/animatedwidgets/inputs/internal/spinboxappearance.h`、`src/animatedwidgets/inputs/internal/spinboxappearance.cpp`、`src/animatedwidgets/inputs/spinbox.cpp`、`src/animatedwidgets/inputs/doublespinbox.cpp`、`src/animatedwidgets/scrollbars/overlayscrollbar.cpp`。
  - 文档：`docs/style_system_review.md`、`docs/theme_public_api_design.md`。
- **D-067 至 D-072 逐项修正说明**：
  - **D-067（P1 · 错误状态刷新后可能向已销毁的控件或以过期状态发信号）**：
    - **根因**：`MultilineInputAppearance::setHasError()` 与 `SpinBoxAppearance::setHasError()` 在修改 `m_hasError` 后调用 `refreshInputState()`（触发 `InputPaletteSync` → `setPalette()` → 同步 `PaletteChange` 事件），随后无条件返回 `true`，导致外层在宿主已销毁或回调重入回设/多次修改 `hasError` 时仍向失效对象或以过期状态发出 `hasErrorChanged(error)`；`LineEdit::setHasError()` 虽已检查 `selfGuard`，但同样未防护回调回设或嵌套修改引发的过期/重复通知。
    - **修正方案**：在 `MultilineInputAppearance`、`SpinBoxAppearance` 与 `LineEdit::Private` 中增加单调递增版本计数 `quint64 m_errorEpoch = 0;`。进入 `setHasError(bool error)` 时先判相等返回，再更新 `m_hasError = error`、记录 `epoch = ++m_errorEpoch` 并建立宿主 `QPointer` 守卫；`refreshInputState()` 返回后优先检查 `ownerGuard` 存活（失效时不访问任何成员变量直接返回），仅当 `ownerGuard && m_errorEpoch == epoch && m_hasError == error` 时才由外层发出 `hasErrorChanged(error)`。
    - **关键源码位置**：`src/animatedwidgets/inputs/internal/multilineinputappearance.h` / `.cpp:1016–1025`、`src/animatedwidgets/inputs/internal/spinboxappearance.h` / `.cpp:1061–1069`、`src/animatedwidgets/inputs/lineedit.cpp:742–751`，以及 `plaintextedit.cpp:158`、`textedit.cpp:160`、`textbrowser.cpp:157`、`spinbox.cpp:373`、`doublespinbox.cpp:373`。
    - **反例推演与验收**：
      1. 正常单次 `setHasError(true)`：`epoch` 匹配且宿主存活，准确发出 1 次 `hasErrorChanged(true)`。
      2. `PaletteChange` 回调同步销毁宿主：`ownerGuard` 失效，立即返回 `false`、不解引用失效 `this`、不发射信号。
      3. `PaletteChange` 回调回设 `setHasError(false)`：内层 `epoch+1` 生效并完成最终态 `false` 通知，外层返回发现 `m_errorEpoch != epoch` 直接跳过，不发出过期的 `true` 污染组合输入框。
      4. 多次嵌套修改（`false -> true -> false -> true`）：仅最后一次生效的变更满足 `m_errorEpoch == epoch`，无过期或重复通知。
    - **实际验证**：Qt 5.15.2 / Qt 6.8.3 双版本编译通过 + 完整调用链静态推演。
    - **尚未验证**：真实 GUI 窗口下安装 `PaletteChange` 过滤器销毁宿主或回设 `hasError` 的运行期观测。
  - **D-068（P1 · 浮动滚动条首次显示时可能访问已释放的轴）**：
    - **根因**：`OverlayScrollBar::Private::applyAxisVisibility()` 在隐藏轴首次显示前调用 `ThemeBinding::ensureCurrent()`，可能同步触发 `ScrollBar::scrollBarStyleChanged` 直连槽销毁整个 `OverlayScrollBar`（释放 `Private` 及纵横两轴），返回后继续访问 `axis.overlayBar` 且外层 `updateGeometry()` 继续处理另一轴；同时 `ensureCurrent()` 若触发重入 `updateGeometry()`，`setGeometry()` / `show()` 后也可能销毁对象或以旧几何覆盖新布局。
    - **修正方案**：在 `OverlayScrollBar::Private` 中增加 `quint64 m_geometrySerial = 0;`，`updateGeometry()` 开头捕获 `QPointer<OverlayScrollBar> selfGuard(this)` 与 `serial = ++d->m_geometrySerial`；`applyAxisVisibility()` 接收控制器指针与 `serial`，入口即以栈上 `QPointer<OverlayScrollBar> ownerGuard` 和 `QPointer<ScrollBar> barGuard` 捕获弱引用，在 `ThemeBinding::ensureCurrent()`、`setGeometry()`、`show()` 每次同步事件边界后**优先检查 `ownerGuard` 与 `barGuard` 存活**，再核对 `m_geometrySerial == serial` 与轴归属 `axis.overlayBar.data() == barGuard.data()`；`updateGeometry()` 在纵轴返回后检查 `if (!selfGuard || d->m_geometrySerial != serial) return;` 再处理横轴。
    - **关键源码位置**：`src/animatedwidgets/scrollbars/overlayscrollbar.cpp:47–65`、`214–247`、`425–430`、`536–541`。
    - **反例推演与验收**：
      1. 纵轴首次显示触发 `scrollBarStyleChanged` 销毁 `OverlayScrollBar`：`!ownerGuard` 立即返回，绝不访问已释放 `Private`/`Axis`，外层 `updateGeometry()` 亦因 `!selfGuard` 立即退出，不碰横轴。
      2. 回调仅删除单轴 `overlayBar` 或触发重入 `updateGeometry()`：`!barGuard` 或 `m_geometrySerial != serial` 立即中止旧几何写回。
      3. 正常双轴显示：两轴均在首次 `show()` 前完成最新主题同步并按最新几何展示。
    - **实际验证**：Qt 5.15.2 / Qt 6.8.3 双版本编译通过 + 纵横双轴调用链静态推演。
    - **尚未验证**：运行期在 `scrollBarStyleChanged` 槽中销毁 `OverlayScrollBar` 的 GUI 场景。
  - **D-069（P1 · 上下文切换回调后仍向子控件传递旧裸指针）**：
    - **根因**：`SpinBoxAppearance::setThemeContext()` 与 `MultilineInputAppearance::setThemeContext()` 在 `m_themeBinding->setExplicitContext(context)` 同步触发主题应用及 `PaletteChange` 后，仅检查宿主存活，仍将原 `ThemeContext* context` 裸指针继续传给步进按钮或内嵌/浮动滚动条；若回调销毁原上下文 A 或重入切至上下文 B，子控件会解引用已销毁指针或被重新绑回 A。
    - **修正方案**：在 `MultilineInputAppearance` 与 `SpinBoxAppearance` 中增加 `quint64 m_contextChangeSerial = 0;`。进入 `setThemeContext(ThemeContext* context)` 时，在首次可能重入的调用前记录 `hadTargetContext = (context != nullptr)`、目标管理器弱引用 `QPointer<ThemeManager> targetManager(context ? &context->themeManager() : nullptr)` 以及请求序号 `serial = ++m_contextChangeSerial`。在宿主 `setExplicitContext()` 返回后以及每个子控件（垂直/水平 `ScrollBar`、`OverlayScrollBar`、上下 `HoverIconButton`）同步前后，均通过 `resolveValidTarget()` 核对：宿主存活、`m_contextChangeSerial == serial`；若为非空请求则要求 `targetManager` 仍存活且 `m_themeBinding->explicitContext() == &targetManager->context()`；若传入 `nullptr` 则要求 `m_themeBinding->explicitContext() == nullptr` 并向子控件显式传入 `nullptr` 以恢复自动继承（不固定当前继承到的上下文）。
    - **关键源码位置**：`src/animatedwidgets/inputs/internal/multilineinputappearance.h` / `.cpp:699–749`、`src/animatedwidgets/inputs/internal/spinboxappearance.h` / `.cpp:720–754`。
    - **反例推演与验收**：
      1. 切至 A 时回调销毁 A、宿主存活：`targetManager` 随 `ThemeContext::~ThemeContext()` 置空，`resolveValidTarget()` 返回 `false`，停止向子控件传播。
      2. 切至 A 时回调重入切至 B：内层递增 `m_contextChangeSerial` 并完成宿主及子控件向 B 的同步，外层返回发现序号不匹配直接停止，绝不将子控件绑回 A。
      3. 子控件同步期间再次切换上下文或销毁目标：进入下一子控件前再次校验 `resolveValidTarget()` 立即停止旧传播。
      4. 传入 `nullptr` 清除显式上下文后重挂至另一父节点：宿主及子控件 `explicitContext()` 均为 `nullptr`，`ParentChange` 自动沿新父节点作用域链解析上下文。
    - **实际验证**：Qt 5.15.2 / Qt 6.8.3 双版本编译通过 + 四条路径静态推演。
    - **尚未验证**：运行期在 `PaletteChange` 中销毁 `ThemeContext` 或嵌套切换上下文的 GUI 场景。
  - **D-070（P2 · 替换同父级 viewport 时遗漏透明属性与事件监听）**：
    - **根因**：对已以编辑器为父对象创建的 `QWidget` 调用 `setViewport(v)` 时，`ChildAdded` 已在构造 `v` 时发出（当时 `viewport()` 仍是旧视口），安装新视口不一定会再触发 `ChildAdded`，导致 `MultilineInputAppearance` 遗漏 `attachViewport()`，新视口保留不透明背景且缺失事件过滤器和调色板/滚动条监听转移。
    - **修正方案**：在 `PlainTextEdit`、`TextEdit`、`TextBrowser` 中覆写 `setupViewport(QWidget* viewport) override`（先调用对应 Qt 基类 `setupViewport(viewport)` 保留原生初始化行为，再通知 `d->m_appearance.handleViewportChanged(viewport)`）；`MultilineInputAppearance::handleViewportChanged()` 解除旧 `m_observedViewport` 监听、为新 viewport 设置透明属性（`setAutoFillBackground(false)`、`WA_OpaquePaintEvent=false`）并安装 `ViewportEventWatcher`，随后在已初始化状态下依次刷新边距、`refreshInputState(true)`（同步新视口调色板与状态）、通知 `OverlayScrollBar::updateGeometry()`（通过新增的 `OverlayScrollBar::Private::syncViewportWatcher()` 同步转移对新 viewport 的事件过滤器）并重绘；保留 `ChildAdded` 兜底检查，且不触碰 `QTextDocument` 富文本格式。
    - **关键源码位置**：`include/animatedwidgets/inputs/{plaintextedit,textedit,textbrowser}.h`、`src/animatedwidgets/inputs/plaintextedit.cpp:558–562`、`textedit.cpp:560–564`、`textbrowser.cpp:557–561`、`src/animatedwidgets/inputs/internal/multilineinputappearance.cpp:195–232`、`src/animatedwidgets/scrollbars/overlayscrollbar.cpp:203–212`、`428`。
    - **反例推演与验收**：构造期先走基类默认视口再经 `initialize()` 挂接；运行期无论同父级（`new QWidget(edit)` 后 `setViewport`）、不同父级或连续多次替换，`QAbstractScrollArea::setViewport()` 必然调用虚函数 `setupViewport()`，完整解除旧监听、清透明背景、同步调色板并刷新 `OverlayScrollBar` 监听。
    - **实际验证**：Qt 5.15.2 / Qt 6.8.3 双版本编译通过 + `setupViewport` / `OverlayScrollBar` 调用链静态推演。
    - **尚未验证**：真实 GUI 窗口下替换同父级 viewport 后的视觉绘制与滚动行为。
  - **D-071（P2 · 步进框替换内部编辑器后仍依赖初始化时的缓存）**：
    - **根因**：`SpinBoxAppearance` 仅在 `initialize()` 缓存一次 `lineEdit()`，当派生控件调用 `QAbstractSpinBox::setLineEdit()` 替换内部编辑器后，旧弱引用失效，新编辑器缺少透明属性、文本边距、调色板及事件过滤器同步。
    - **修正方案**：`SpinBoxAppearance` 通过 `Callbacks::editorProvider`（`[owner] { return owner->lineEdit(); }`）动态查询宿主当前有效编辑器；`InputPaletteSync` 次级提供器、`currentStyleStates()` 与 `sizeHintWithControls()` 均直接查询 `currentEditor()`；新增 `SpinBoxAppearance::syncActiveEditor(bool refreshAfterAttach)` 负责在编辑器变化时断开旧 `m_editorReturnConnection` 与旧 `m_editorWatcher` 过滤器，为新编辑器一次性安装上下文菜单、无边框/透明属性、过滤器、`returnPressed -> clearFocus` 连接及文本边距，并按需刷新调色板和状态（不重复创建 `ThemeBinding`、不重捕获默认值、不修改业务数值/范围/精度）；同时在 `SpinBox`/`DoubleSpinBox` 提供 `protected void setLineEdit(QLineEdit*)` 同步入口，并在 `handleEvent(ChildAdded/ChildRemoved/ChildPolished/Show/StyleChange/Polish/...)`、`applyResolvedStyle()`、`recomputeLocalResolvedStyle()`、`updateEditorPalette()`、`updateEditorMargins()` 中统一调用 `syncActiveEditor()` 覆盖直接调用与基类调用两种路径。
    - **关键源码位置**：`src/animatedwidgets/inputs/internal/spinboxappearance.h:40–55`、`.cpp:210–254`、`390–400`、`531–540`、`560–590`、`include/animatedwidgets/inputs/{spinbox,doublespinbox}.h:193`、`src/animatedwidgets/inputs/{spinbox,doublespinbox}.cpp:545–549`。
    - **反例推演与验收**：派生整数/浮点步进框无论通过派生类 `setLineEdit()` 还是强转基类 `QAbstractSpinBox::setLineEdit()` 替换带显式调色板的同/异父级编辑器，随后修改文字色、内边距或切换主题均立即作用于新编辑器，无旧连接残留与重复绑定。
    - **实际验证**：Qt 5.15.2 / Qt 6.8.3 双版本编译通过 + 派生与基类替换调用链静态推演。
    - **尚未验证**：运行期派生步进框替换内部 `QLineEdit` 后的 GUI 焦点与文本绘制观测。
  - **D-072（P2 · 隐藏步进框在值不变时可能保留过期的方向状态）**：
    - **根因**：原步进按钮启用状态仅在 `valueChanged`、`EnabledChange`、`ReadOnlyChange` 与 `paintEvent` 刷新；在隐藏控件上 `value == 0` 时调用 `setRange(0, 0)` 或切换 `wrapping`，因数值未变且未发生绘制，外部调用 `scope->apply()` 或读取 `stepUpButton()->isEnabled()` 会观察到过期的按钮启用状态。
    - **修正方案**：在 `SpinBoxAppearance::Callbacks` 中增加 `onSyncStepButtons`（`[owner] { owner->updateStepButtons(); }`），并在 `applyResolvedStyle()`、`recomputeLocalResolvedStyle()` 同步完成后调用；在 `SpinBox` 与 `DoubleSpinBox` 的 `stepUpButton()` / `stepDownButton()` 读取入口（带 `QPointer<const Self>` 防护）以及 `event()` 的 `Show`、`EnabledChange`、`ReadOnlyChange`、`LayoutRequest` 分支和 `paintEvent()`（带 `selfGuard` 防护）均调用 `updateStepButtons()`；`updateStepButtons()` 按 `isEnabled() && !isReadOnly() && (stepEnabled() & StepUp/DownEnabled)` 仅在状态实际变化时更新对应按钮（带 `selfGuard` 保护），零轮询、零定时器、不遮蔽 Qt 非虚范围/wrapping setter、不触碰业务数值与范围。
    - **关键源码位置**：`src/animatedwidgets/inputs/internal/spinboxappearance.cpp:395–398`、`531–534`、`src/animatedwidgets/inputs/{spinbox,doublespinbox}.cpp:515–525`、`560–569`、`573–576`、`628–641`。
    - **反例推演与验收**：隐藏的 `SpinBox`/`DoubleSpinBox`（`value=0`）在范围收窄 `setRange(0, 0)`、放宽、切换 `wrapping`、切换只读/禁用、显式 `scope->apply()`、读取 `stepUpButton()`/`stepDownButton()` 或 `show()` 时，上下按钮独立启用状态均立即与 `stepEnabled()` 一致，不依赖首次绘制。
    - **实际验证**：Qt 5.15.2 / Qt 6.8.3 双版本编译通过 + 全入口静态推演。
    - **尚未验证**：运行期隐藏步进框执行 `setRange(0, 0)` / `setWrapping(true)` / `scope->apply()` 的真实 GUI 行为验证。
- **最小双 Qt 验证结果（本轮最终代码版本）**：
  - **静态检查**：`git diff --check -- include/ src/ tests/` 零空白/格式错误。
  - **Qt 6.8.3（MSVC Debug）**：
    - 编译通过：`tsticonproperties`（重编 `AnimatedWidgetsWidgets` 受影响目标）、`tststage4theme`（仅编译）、`animatedwidgets-styleeditor`（仅编译，含全部编辑器插件）、`animatedwidgets-gallery`（仅编译），均 `exitCode: 0`。
    - 非 GUI 测试：`ctest -R "^tsticonproperties$"` **1/1 Passed**（`0.56s`，`exitCode: 0`）。
  - **Qt 5.15.2（MSVC Debug）**：
    - 编译通过：`tsticonproperties`（重编 `AnimatedWidgetsWidgets` 受影响目标）、`tststage4theme`（仅编译）、`animatedwidgets-styleeditor`（仅编译，含全部编辑器插件）、`animatedwidgets-gallery`（仅编译），均 `exitCode: 0`。
    - 非 GUI 测试：`ctest -R "^tsticonproperties$"` **1/1 Passed**（`0.34s`，`exitCode: 0`）。
  - **沿用的未失效前序结果**：第一轮双 Qt 的 `tstthemeresolver`（1/1 Passed，本轮未改动 `AnimatedWidgetsStyle` 与 `tstthemeresolver.cpp`，结果持续有效）。
- **待验证边界**：遵循项目约定未新增或运行 GUI、窗口交互、焦点、悬停及离屏测试；D-067 至 D-072 对应的真实运行期事件回调路径及独立 `demo/` 构建均记为待验证。

### S07.2 · 多行输入框与步进数值框完整原生接入（第一轮待复审交付）

- **复审状态**：第一轮待修正，见 [D-067 至 D-072](#s072-第一轮结论)。

- **1. 实施起始基线与修改范围**：
  - 起始基线：`e52a7b3`（`refactor(inputs,style,theme): migrate single-line inputs to native v2 style resolution`）。
  - 源码与测试变更范围（2 个新增 + 25 个修改，共 27 个文件，无删除文件；不含 2 个文档文件及工作区既有未提交修改）：
    - 构建配置：`CMakeLists.txt`（注册 `inputpalettesync.h/.cpp`）。
    - 样式层（`AnimatedWidgetsStyle`，保持零 `Qt::Widgets` 依赖）：`include/animatedwidgets/style/styleprimitives.h`、`src/animatedwidgets/style/styleprimitives.cpp`、`include/animatedwidgets/style/inputstyles.h`、`src/animatedwidgets/style/inputstyles.cpp`、`src/animatedwidgets/style/styleresolverv2.cpp`。
    - 共享调色板同步辅助：`src/animatedwidgets/inputs/internal/inputpalettesync.h`（新增）、`src/animatedwidgets/inputs/internal/inputpalettesync.cpp`（新增）、`src/animatedwidgets/inputs/lineedit.cpp`（切换复用）。
    - 多行输入框族与滚动条衔接：`src/animatedwidgets/inputs/internal/multilineinputappearance.h/.cpp`、`include/animatedwidgets/inputs/plaintextedit.h`、`src/animatedwidgets/inputs/plaintextedit.cpp`、`include/animatedwidgets/inputs/textedit.h`、`src/animatedwidgets/inputs/textedit.cpp`、`include/animatedwidgets/inputs/textbrowser.h`、`src/animatedwidgets/inputs/textbrowser.cpp`、`src/animatedwidgets/scrollbars/overlayscrollbar.cpp`。
    - 步进数值框族：`src/animatedwidgets/inputs/internal/spinboxappearance.h/.cpp`、`include/animatedwidgets/inputs/spinbox.h`、`src/animatedwidgets/inputs/spinbox.cpp`、`include/animatedwidgets/inputs/doublespinbox.h`、`src/animatedwidgets/inputs/doublespinbox.cpp`。
    - 测试：`tests/tstthemeresolver.cpp`、`tests/tsticonproperties.cpp`、`tests/tststage4theme.cpp`。
    - 文档：`docs/style_system_review.md`、`docs/theme_public_api_design.md`。
- **2. 五个控件与新增强类型样式接入矩阵**：
  - `PlainTextEdit` ↔ 首次公开 `PlainTextEditStyle`（`InputStyleBase<PlainTextEditStyle>`，类型名 `PlainTextEdit`）：完整 V2 `ThemeBinding`、背景 `SurfaceFill`、边框色、`qreal` 边框宽、文字色、圆角、内边距、动画时长、缓动曲线、自动推导、`InputRenderer`、`GlassStyle`、`VisualEffect`、组合状态、单项/状态覆盖清除与恢复、内嵌滚动条联动。
  - `TextEdit` ↔ 首次公开 `TextEditStyle`（`InputStyleBase<TextEditStyle>`，类型名 `TextEdit`）：同上；状态文字覆盖接口命名为 `setDefaultTextColor(StateSet, QColor)` 避免遮蔽 `QTextEdit::setTextColor(QColor)`，保留富文本格式与浏览器/编辑交互。
  - `TextBrowser` ↔ 首次公开 `TextBrowserStyle`（`InputStyleBase<TextBrowserStyle>`，类型名 `TextBrowser`）：同 `TextEdit`；天然只读参与 `ReadOnly` / `ReadOnly+Focus` / `ReadOnly+Error+Focus` / `Disabled+ReadOnly` 组合解析，保留超链接与浏览语义。
  - `SpinBox` ↔ 首次公开 `SpinBoxStyle`（`SpinBoxStyleBase<SpinBoxStyle>`，类型名 `SpinBox`）：新增完整 `ThemeBinding` + `IThemeStyleAdapter`，除输入框公共属性外新增 `iconHint` 与 7 项步进按钮颜色/背景属性（`stepButtonColor` / `stepButtonHoverColor` / `stepButtonPressedColor` / `stepButtonDisabledColor` / `stepButtonHoverBackground` / `stepButtonPressedBackground` / `stepButtonDisabledBackground`，均已在 `StyleResolverV2` 注册为 `ColorOnly` 严格类型校验），通过 `hostManagedProperties` 驱动上下 `HoverIconButton`。
  - `DoubleSpinBox` ↔ 首次公开 `DoubleSpinBoxStyle`（`SpinBoxStyleBase<DoubleSpinBoxStyle>`，类型名 `DoubleSpinBox`）：同 `SpinBox`，与 `SpinBox` 独立匹配且共享 `InputStyle` 基类规则与默认语义。
- **3. 默认值、类型链与旧版 `input:multiline` 过渡**：
  - 多行输入框类型链：`PlainTextEdit -> MultilineInput -> Input`、`TextEdit -> MultilineInput -> Input`、`TextBrowser -> MultilineInput -> Input`。保留内部 `MultilineInput` 节点承接 `LegacyThemeProjection` 对旧版 `input:multiline` 的投影，不新增未约定的公开 `MultilineInputStyle`；V2 具体类型规则可精确覆盖 `MultilineInput` 与 `InputStyle`，同层仍遵守角色优先及添加顺序无关规则。
  - 步进数值框类型链：`SpinBox -> Input`、`DoubleSpinBox -> Input`；类型链通过构造函数静态传入 `MultilineInputAppearance` / `SpinBoxAppearance`，无构造期虚函数分派风险，每实例仅持有一个 `ThemeBinding`。
  - 不可变构造默认值独立存储于 `Defaults` 结构体（白色常态背景、`#f5f7fa` 禁用背景、`#c8cdd5`/`#8da3c0`/`#3478f6`/`#e5484d`/`#d5dae0` 边框、`#20242a`/`#9298a2` 文字、`borderWidth=1.0`、`cornerRadius=6`、`contentPadding=10`、`animationDuration=300`、`OutCubic`；步进框另含 `iconHint=false`、`stepButtonColor=#202124`、`stepButtonDisabledColor=#9298a2`、`stepButtonHoverBackground=#e9f1ff`、`stepButtonDisabledBackground=transparent`），永不被主题或用户 setter 污染。
  - 全部 5 个控件统一复用 `StyleResolverV2::standardInputBindings()`（背景←`backgroundColor`、常态边框←`borderColor`、聚焦边框←`accentColor`、错误边框←`errorColor`、文字←`textColor`、圆角/线宽/时长/缓动←全局）和 `AutoDerivationConfig::forInput()`。
- **4. 实际 `StateSet` 到绘制的数据流**：
  - `Theme / ThemeScope / InstanceOverrides -> ThemeBinding -> StyleResolverV2 -> ResolvedStyleV2（不可变按需状态计划）-> currentStyleStates()（采集中性/Hover/Focus/ReadOnly/Error/Disabled 并经 ResolvedStyleV2::normalizeStates 规范化）-> refreshInputState()（查询背景 SurfaceFill、边框色、qreal 活跃线宽 m_activeBorderWidth 与文字目标色，驱动 ValueTransition / InputSurfaceFillState 动画及 InputPaletteSync）-> initLayoutOption()（稳定基础 qreal m_borderWidth）+ initPaintOption()（状态 StateSet、m_activeBorderWidth、动画视觉值）-> InputStylePainter::draw() -> InputRenderer / SurfacePipeline`。
  - 移除多行输入及步进框内旧五状态槽位与二次颜色推导；不新增组合状态枚举，不枚举状态笛卡尔积；绘制热路径不重建主题与样式树；`qreal borderWidth` 贯穿解析与绘制，仅在整数边距/尺寸处 `qCeil()` 取整。
- **5. Viewport、Palette、富文本与滚动条处理**：
  - Viewport：`MultilineInputAppearance::attachViewport()` 跟踪当前 `viewport()`（通过 `QPointer` + `ViewportEventWatcher`），在 `ChildAdded` 检测到 `viewport()` 替换时自动转移透明属性、事件过滤器与调色板同步；`paintViewportBackground()` 仅在不透明纯色且无自定义渲染器/毛玻璃/视觉特效时重填，并以宿主内圆角路径映射到 viewport 坐标执行 `IntersectClip`，避免大圆角漏白、渐变断裂及 Glass/特效重复绘制。
  - 富文本与 `TextBrowser`：主题文字色仅写入 `QPalette::Text` 作为默认外观，绝不遍历 `QTextDocument` 改写 `QTextCharFormat`，保留 HTML 显式样式、超链接、正文、光标、选区、撤销栈、文档 `modified` 状态与滚动位置。
  - 内嵌滚动条与 `OverlayScrollBar`：`MultilineInputAppearance` 为内嵌 `ScrollBar` 绑定 `anchorWidget(m_owner)`，在 `setThemeContext()` 与 `ParentChange` 时同步传播上下文与重绑，并在 `syncHiddenScrollBarTheme()` 中调用 `ThemeBinding::ensureCurrent(horizontal, m_owner, true)` 确保 `PlainTextEdit` 隐藏水平滚动条驱动的原生垂直滚动条拿到最新主题；`OverlayScrollBar` 在 `attachAxis()` 为 `overlayBar` 绑定 `anchorWidget(m_area)`、在隐藏转显示前调用 `ThemeBinding::ensureCurrent()`、在 `ParentChange` 时刷新两轴上下文绑定（带 `QPointer` 存活守卫），不误写滚动条用户实例覆盖。
- **6. SpinBox 原生编辑器与上下步进按钮同步**：
  - `SpinBoxAppearance::initialize()` 接管原生 `QLineEdit` 编辑器（透明背景、无边框、上下文菜单、`EditorEventWatcher` 监听 `FocusIn/FocusOut/ReadOnlyChange/PaletteChange`）与 `m_upButton`/`m_downButton` 两个 `HoverIconButton`（`setAnchorWidget(m_owner)`、`setThemeContext()` 透传、`ParentChange` 刷新）。
  - 上下步进按钮启用状态继续完全由 `SpinBox::updateStepButtons()` / `DoubleSpinBox::updateStepButtons()` 按 `isEnabled() && (stepEnabled() & StepUp/DownEnabled)` 维护（并在 `EnabledChange`/`ReadOnlyChange` 同步刷新），主题同步不触碰子按钮 `setEnabled()`；步进按钮与内部编辑器边距均补齐 RTL 对称布局。
- **7. 宿主管理属性与子控件用户实例覆盖分工**：
  - 复用 S07.1 D-066 建立的 `ThemeBinding::setHostManagedProperties()`：构造与主题同步期间绝不对步进按钮调用普通主题 setter（原构造期的 `setCornerRadius(3)` 与 `setBackgroundHover("#e9f1ff")` 已迁入 `buildStepButtonManagedProperties()`），完整显式下发 `iconHint`（含 `false`）、`cornerRadius=3`、`animationDuration`、`easingCurve`、常态/交互图标色及常态透明/交互背景色（含显式透明色），彻底阻断外部 `HoverIconButtonStyle` 规则渗入；同时保留用户直接对 `stepUpButton()`/`stepDownButton()` 写入的 `explicitOverrides()` 最高优先级。
  - 父控件调用 `clearIconHintOverride()` / `clearStepButtonColorsOverride()` / `resetThemeOverrides()` 后立即同步恢复步进按钮至下层主题或默认值。
- **8. 原有 API 改动及调用方迁移**：
  - 5 个控件统一将 `borderWidth` 属性及 getter/setter 由 `int` 升级为 `qreal`（延续 S07.1 D-064），新增 `easingCurve`、`resolvedStyle()`、`currentStyleStates()`、`resolved*()`、组合状态覆盖 setter 及全套单字段 `clear*Override()`；`SpinBox` / `DoubleSpinBox` 新增 `styleRole`、`themeContext()` / `setThemeContext()`、`themeBinding()`、`resetThemeOverrides()`、`clearIconHintOverride()`、`clearStepButtonColorsOverride()`。
  - 同步更新 `tests/tststage4theme.cpp:723–725` 的 `qreal(2.0)` 断言；保留 `tststage4theme` 全部既有测量销毁（LR-03）、Palette 同步及 `input:multiline` 验收逻辑；保留 `InputThemeSync` 供未迁移的 `ComboBox` 继续使用。
- **9. 共享辅助模块调整及对 S07.1 的影响**：
  - 提取 `src/animatedwidgets/inputs/internal/inputpalettesync.h/.cpp`，复用 S07.1 第四轮已通过复审的有界同步（`kMaxPalettePasses=4`）+ 有界延迟合并补刷（`kMaxDeferredPalettePasses=2`）+ `QPointer` 存活守卫逻辑，支持 `PrimaryOnly`（`LineEdit`）与 `PrimaryAndSecondary`（多行输入 `owner + dynamic viewport()`、步进框 `owner + lineEdit()`）。
  - `src/animatedwidgets/inputs/lineedit.cpp` 切换调用 `InputPaletteSync`（`PrimaryOnly`），净精简约 99 行重复代码，完整保持 S07.1 D-062/D-063 既有行为契约。
- **10. 最小双 Qt 编译及非 GUI 验证结果**：
  - **静态检查**：`git diff --check` 零空白/格式错误；扫描 `include/animatedwidgets/style/` 与 `src/animatedwidgets/style/` 确认零 `QtWidgets` / `QWidget` / `QApplication` 依赖。
  - **Qt 6.8.3（MSVC Debug）**：
    - 编译通过（最终代码版本）：`tstthemeresolver`、`tsticonproperties`（含 `AnimatedWidgetsStyle`、`AnimatedWidgetsWidgets`）、`tststage4theme`（仅编译）、`animatedwidgets-styleeditor`（仅编译，含 `AnimatedWidgetsPreviewCatalog` 及含 `animatedwidgets-styleeditor-inputs.dll` 在内的全部编辑器插件）、`animatedwidgets-gallery`（仅编译），均 `exitCode: 0`。
    - 非 GUI 测试：`ctest -R "^(tstthemeresolver|tsticonproperties)$"` **2/2 Passed**（`tstthemeresolver` 0.99s、`tsticonproperties` 0.31s，`exitCode: 0`）。
  - **Qt 5.15.2（MSVC Debug）**：
    - 编译通过（最终代码版本）：`tstthemeresolver`、`tsticonproperties`（含 `AnimatedWidgetsStyle`、`AnimatedWidgetsWidgets`）、`tststage4theme`（仅编译）、`animatedwidgets-styleeditor`（仅编译，含全部编辑器插件）、`animatedwidgets-gallery`（仅编译），均 `exitCode: 0`。
    - 非 GUI 测试：`ctest -R "^(tstthemeresolver|tsticonproperties)$"` **2/2 Passed**（`tstthemeresolver` 1.65s、`tsticonproperties` 0.34s，`exitCode: 0`）。
- **11. 尚未验证事项与后续阶段衔接**：
  - 按项目约定未新增或运行 GUI、窗口交互、焦点、悬停及离屏测试；多行输入真实滚动/viewport 替换/富文本编辑/内嵌滚动条交互、`SpinBox` 键盘滚轮自动重复/步进按钮真实点击与 RTL 像素呈现、以及独立 `demo/` 构建均记为待验证。
  - `CompositePlainTextEdit` / `CompositeSpinBox` / `CompositeDoubleSpinBox` 的外框主题绑定与非锁定编辑器同步通道留待 **S07.3** 实施；`ScrollBarStyle` 原位重构为 `ScrollBarAppearance` 与完整滚动条新公开样式留待 **S08** 实施。

### S07.1 · 单行输入框族完整原生接入（第四轮待复审交付）

- **阶段与状态**：S07.1 · [已通过](#s071-第四轮结论)。以下保留第四轮交付记录。
- **本轮增量修改范围（1 个源码文件 + 2 个文档文件；无新增或删除文件）**：
  - 单行输入框调色板同步：`src/animatedwidgets/inputs/lineedit.cpp`（D-063）。
  - 文档：`docs/style_system_review.md`、`docs/theme_public_api_design.md`。
- **D-063 持续振荡停止条件修正说明**：
  - **根因**：第三轮延迟补刷回调在执行前清除 `m_deferredPaletteSyncScheduled` 并直接重走 `updateTextPalette()`；若外部 `PaletteChange` 过滤器持续在红蓝之间交替写入，每轮 4 次同步结束后仍满足调度条件，会自我续排零延时任务，导致事件循环无法恢复空闲。
  - **修正方案**：
    - 在 `LineEdit::Private` 中引入内部来源枚举 `PaletteSyncOrigin { External, Deferred }`、统一执行方法 `syncTextPalette(PaletteSyncOrigin)` 及连续延迟补刷计数器 `int m_deferredPalettePasses = 0;`（保留 `kMaxPalettePasses = 4` 同步轮次上限，新增 `kMaxDeferredPalettePasses = 2` 连续延迟补刷预算）。
    - `LineEdit::updateTextPalette()` 以 `PaletteSyncOrigin::External` 调用 `syncTextPalette()`：在非重入（`!m_updatingPalette`）的独立外部更新入口重置 `m_deferredPalettePasses = 0`；在同步期间通过 `PaletteChange` 重入时命中 `if (m_updatingPalette)` 仅置位 `m_paletteSyncPending = true`，不会重置预算。
    - 延迟补刷回调以 `PaletteSyncOrigin::Deferred` 调用 `syncTextPalette()`，在非重入入口递增 `++m_deferredPalettePasses`；当同步循环内正常收敛退出时立即归零 `m_deferredPalettePasses = 0`；当 4 轮同步耗尽且目标仍不一致时，仅在 `!m_deferredPaletteSyncScheduled && m_deferredPalettePasses < kMaxDeferredPalettePasses` 时调度 `QTimer::singleShot(0, m_owner, ...)`。
    - 持续振荡在最多 2 次连续延迟补刷后停止主动调度，事件循环恢复空闲；移除振荡过滤器后，任意新的独立属性修改、主题切换或状态变化通过 `External` 入口重置预算并恢复正常同步。保留 `QObject` 上下文自动取消、最新目标实时读取、`Active`/`Inactive`/`Disabled` 文本色与透明 `Base` 同步、无关 `QPalette` 角色保护及 D-062 `QPointer<LineEdit>` 存活守卫。
  - **关键源码位置**：`src/animatedwidgets/inputs/lineedit.cpp:366–462`（`PaletteSyncOrigin`、`TextPaletteTargets`、`resolveTextPaletteTargets()`、`paletteMatchesTargets()`、`syncTextPalette()`）、`488–491`（`m_updatingPalette`、`m_paletteSyncPending`、`m_deferredPaletteSyncScheduled`、`m_deferredPalettePasses`）、`1187–1189`（`LineEdit::updateTextPalette()`）。
  - **七条重点验收路径静态推演**：
    1. **普通单次同步**：`External` 重置 `m_deferredPalettePasses = 0`，`pass = 0` 写入后 `!m_paletteSyncPending` 立即归零并返回，不调度定时器。
    2. **前四次回调修改颜色（红 → 蓝 → 绿 → 黄 → 紫）后停止**：4 轮同步写入红、蓝、绿、黄，退出时 `m_deferredPalettePasses == 0 < 2` 且目标（紫）落后于实际（黄），调度第 1 次延迟补刷；下轮事件循环触发 `Deferred`（`m_deferredPalettePasses` 变为 1），`pass = 0` 写入紫并收敛归零。
    3. **有限延迟补刷**：若回调在第 5–8 次有限修改后停止，第 1 次或第 2 次 `Deferred` 补刷写入最新目标后不再重入，立即归零 `m_deferredPalettePasses = 0` 并退出。
    4. **补刷前再次设置颜色**：定时器触发前外部调用 `setTextColor(新色)` 走 `External` 重置预算；若已同步收敛，后续触发的延迟回调检测到 `paletteMatchesTargets` 为真后直接归零返回，零额外 `setPalette()`，绝不覆盖新目标；若仍耗尽，复用已排队的单一任务且预算仍受 `kMaxDeferredPalettePasses = 2` 约束。
    5. **持续红蓝交替后停止主动调度**：初始 `External`（4 轮）→ 第 1 次 `Deferred`（`m_deferredPalettePasses = 1`，4 轮）→ 第 2 次 `Deferred`（`m_deferredPalettePasses = 2`，4 轮）后 `2 < 2` 为假，不再调度 `QTimer::singleShot`，`m_deferredPaletteSyncScheduled` 保持 `false`，事件循环恢复空闲。
    6. **移除振荡过滤器后重新设置颜色**：外部调用 `setTextColor(...)`（即使目标与振荡停机时 `m_resolvedStyle` 相同，仍走 `recomputeLocalResolvedStyle()` → `refreshInputState()` → `updateTextPalette()`）或切换主题/状态，进入 `External` 重置 `m_deferredPalettePasses = 0`，识别当前 `palette()` 与最新目标差异并立即同步收敛。
    7. **补刷前销毁输入框**：`QTimer::singleShot(0, m_owner, ...)` 绑定 `LineEdit` 上下文，析构时由 Qt 自动取消投递；同步 `setPalette()` 回调期间由 `QPointer<LineEdit> ownerGuard` 防止销毁后访问。
- **最小双 Qt 验证结果**：
  - **Qt 6.8.3（MSVC Debug）**：
    - 编译通过：`tsticonproperties`（重编 `AnimatedWidgetsWidgets` / `lineedit.cpp`）、`tststage4theme`（仅编译，GUI 主题消费方），均 `exitCode: 0`。
    - 非 GUI 测试：`ctest -R "^tsticonproperties$"` **1/1 Passed**（`0.21s`，`exitCode: 0`）。
  - **Qt 5.15.2（MSVC Debug）**：
    - 编译通过：`tsticonproperties`（重编 `AnimatedWidgetsWidgets` / `lineedit.cpp`）、`tststage4theme`（仅编译，GUI 主题消费方），均 `exitCode: 0`。
    - 非 GUI 测试：`ctest -R "^tsticonproperties$"` **1/1 Passed**（`0.19s`，`exitCode: 0`）。
  - **沿用的未失效前序验证结果**：第二轮双 Qt 的 `tstthemeresolver`（1/1 Passed）、第一轮双 Qt 的 `tstbuttonstatecolors`（1/1 Passed），以及第二轮双 Qt 的 `tststage5theme`、`animatedwidgets-styleeditor`、`animatedwidgets-gallery` 编译结果持续有效。
- **待验证边界**：本轮按项目约定未新增或运行 GUI、交互、焦点、悬停及离屏测试；真实事件循环下的持续振荡与过滤器移除后再设色运行期观测，以及独立 `demo/` 构建，留待后续集成验证。

### S07.1 · 单行输入框族完整原生接入（第三轮待复审交付）

- **阶段与状态**：S07.1 · 第三轮待修正（源码起始基线 `3797d6e`，D-063 持续振荡路径仍开放）。
- **本轮增量修改范围（1 个源码文件 + 2 个文档文件；无新增或删除文件）**：
  - 单行输入框调色板同步：`src/animatedwidgets/inputs/lineedit.cpp`（D-063）。
  - 文档：`docs/style_system_review.md`、`docs/theme_public_api_design.md`。
- **D-063 剩余问题修正说明**：
  - **根因**：`LineEdit::updateTextPalette()` 在最多 `kMaxPalettePasses = 4` 轮同步合并循环结束后，退出守卫无条件清除 `m_paletteSyncPending`。当第 4 次 `PaletteChange` 回调继续修改有效文字颜色或状态并停止后（例如红 → 蓝 → 绿 → 黄 → 紫），最新解析目标已更新为紫色，但实际 `QPalette::Text` 仍停留在第 4 轮写入的黄色，且因 `m_appliedVisualStates` 未变化，同状态重绘不会重新补刷。
  - **修正方案**：
    - 保留 `kMaxPalettePasses = 4` 同步轮次上限，抽取 `LineEdit::Private::resolveTextPaletteTargets()` 与 `paletteMatchesTargets()` 复用同一套 `Active`/`Inactive`/`Disabled` 文本色与透明 `Base` 目标计算及比对逻辑。
    - 新增 `bool m_deferredPaletteSyncScheduled = false;` 合并调度标志。同步轮次耗尽且 `m_paletteSyncPending` 仍为真时，在当前对象存活（未在 `setPalette()` 回调中销毁）的前提下，重新按最新 `currentStyleStates()` 与 `m_resolvedStyle` 计算有效目标并与当前 `palette()` 比对；若实际调色板仍落后于最新目标且尚未排队补刷，则置位 `m_deferredPaletteSyncScheduled = true` 并通过 `QTimer::singleShot(0, this, ...)` 调度单次延迟补刷。
    - 延迟补刷触发时先清除 `m_deferredPaletteSyncScheduled = false`，再调用 `updateTextPalette()` 实时读取最新解析目标并核对当前 `palette()`；若目标已一致则直接返回、不重复调用 `setPalette()`；无关 `QPalette` 角色全程保持不变；由于以 `this` 作为 `QObject` 上下文，输入框在补刷前销毁时由 Qt 自动取消回调投递；若外部回调在同步期间嵌套事件循环触发延迟回调，重入分支仅置位 `m_paletteSyncPending = true` 交由外层统一收敛。
  - **关键源码位置**：`src/animatedwidgets/inputs/lineedit.cpp:23`（`#include <QTimer>`）、`366–394`（`TextPaletteTargets`、`resolveTextPaletteTargets()`、`paletteMatchesTargets()`）、`418–420`（`m_updatingPalette`、`m_paletteSyncPending`、`m_deferredPaletteSyncScheduled`）、`1118–1168`（`LineEdit::updateTextPalette()`）。
  - **八条验收路径静态推演**：
    1. **普通单次文字颜色更新**：`pass = 0` 写入目标颜色后 `m_paletteSyncPending` 为假直接返回，仅执行一次 `setPalette()`，不触发定时器调度。
    2. **`PaletteChange` 回调内再次修改颜色**：`pass = 0` 触发重入置位 `m_paletteSyncPending = true`，`pass = 1` 读取最新目标写回并退出，同步收敛。
    3. **前四次回调均修改颜色（红 → 蓝 → 绿 → 黄 → 紫）随后停止**：4 轮同步依次写入红、蓝、绿、黄，第 4 次回调将解析目标更新为紫并置位 `m_paletteSyncPending = true`；循环退出后比对当前 `palette()`（黄）与最新目标（紫）不一致，调度 1 次 `QTimer::singleShot(0, this, ...)`；下一轮事件循环执行补刷写入紫色，过滤器停止后 `m_paletteSyncPending` 为假收敛结束，最终 `QPalette::Text` 与解析目标均为紫色。
    4. **达到同步上限后产生新的有效目标**：若在延迟补刷前已有新更新同步落盘且未再触及上限，后续触发的延迟回调检测到 `paletteMatchesTargets` 为真后直接返回，无多余 `setPalette()`；若再次触及上限，因 `m_deferredPaletteSyncScheduled == true` 合并复用已排队的同一次补刷。
    5. **延迟补刷前再次更新主题或实例颜色**：延迟回调不捕获任何旧颜色值，触发时重新调用 `updateTextPalette()` 实时读取最新 `m_resolvedStyle` 与 `currentStyleStates()`，不会以旧目标覆盖新值。
    6. **延迟补刷前销毁输入框**：`QTimer::singleShot(0, this, ...)` 绑定 `this` 生命周期，控件析构时 Qt 自动断开并取消投递；同步路径保留 D-062 的 `QPointer<LineEdit> selfGuard` 校验。
    7. **只读、错误、焦点及禁用状态改变文字目标**：`resolveTextPaletteTargets()` 分别按 `currentStates.without(StyleState::Disabled)` 与 `ResolvedStyleV2::normalizeStates(currentStates | StyleState::Disabled)` 求解 `Active`/`Inactive` 与 `Disabled` 文本色，同步覆盖 `setReadOnly`/`setError`/`Focus`/`Disabled` 变更并保留无关角色。
    8. **持续重复修改/振荡场景**：单次同步调用严格有界于 4 轮，未执行期间最多只存在 1 个待派发的合并单次定时器，不产生无限递归栈增长或无界事件队列堆积。
- **最小双 Qt 验证结果**：
  - **Qt 6.8.3（MSVC Debug）**：
    - 编译通过：`tsticonproperties`（重新编译 `AnimatedWidgetsWidgets` / `lineedit.cpp`）、`tststage4theme`（仅编译，GUI 主题消费方），均 `exitCode: 0`。
    - 非 GUI 测试：`ctest -R "^tsticonproperties$"` **1/1 Passed**（`0.22s`，`exitCode: 0`）。
  - **Qt 5.15.2（MSVC Debug）**：
    - 编译通过：`tsticonproperties`（重新编译 `AnimatedWidgetsWidgets` / `lineedit.cpp`）、`tststage4theme`（仅编译，GUI 主题消费方），均 `exitCode: 0`。
    - 非 GUI 测试：`ctest -R "^tsticonproperties$"` **1/1 Passed**（`0.27s`，`exitCode: 0`）。
  - **沿用的未失效前序验证结果**：第二轮双 Qt 的 `tstthemeresolver`（1/1 Passed）、第一轮双 Qt 的 `tstbuttonstatecolors`（1/1 Passed），以及第二轮双 Qt 的 `tststage5theme`、`animatedwidgets-styleeditor`、`animatedwidgets-gallery` 编译结果（本轮未修改 Style/按钮/编辑器代码，结果持续有效）。
- **待验证边界**：本轮按项目约定未新增或运行 GUI、交互、焦点、悬停及离屏测试；真实事件循环下安装有限次/持续振荡 `PaletteChange` 过滤器的运行期观测，以及独立 `demo/` 构建，归入后续集成验证阶段。

### S07.1 · 单行输入框族完整原生接入（第二轮待复审交付）

- **阶段与状态**：S07.1 · 第二轮待修正（源码起始基线 `3797d6e`，D-063 仍开放）。
- **本轮增量修改范围（11 个修改文件 + 2 个文档文件；无新增或删除文件）**：
  - 布局与描边线宽：`include/animatedwidgets/inputs/inputlayoutoption.h`（D-064）。
  - 主题托管同步通道：`include/animatedwidgets/theme/themebinding.h`、`src/animatedwidgets/theme/themebinding.cpp`（D-066）。
  - 单行输入框族：`include/animatedwidgets/inputs/lineedit.h`、`src/animatedwidgets/inputs/lineedit.cpp`、`src/animatedwidgets/inputs/iconlineedit.cpp`、`include/animatedwidgets/inputs/searchlineedit.h`、`src/animatedwidgets/inputs/searchlineedit.cpp`（D-062、D-063、D-064、D-065、D-066）。
  - 非 GUI 回归与测试适配：`tests/tstthemeresolver.cpp`、`tests/tsticonproperties.cpp`、`tests/tststage4theme.cpp`（D-064、D-066）。
  - 文档：`docs/style_system_review.md`、`docs/theme_public_api_design.md`。
- **D-062 至 D-066 逐项修正说明**：
  - **D-062（P1 · 更新内容边距的同步回调后可能访问已释放的输入框）**：
    - **根因**：`LineEdit::updateContentMargins()` 是可重写虚函数，`updateTextPalette()` 同步触发 `PaletteChange`；若派生类在更新边距后同步发射信号并由直连槽销毁输入框，返回后继续经 `Private` 访问 `m_owner` 或外层 `updateGeometry()` / `update()` / `refreshInputState()` 会访问已释放对象。
    - **修正方案**：在 `Private::recomputeLocalResolvedStyle()` 与 `Private::applyResolvedStyle()` 中复用 `QPointer<LineEdit> ownerGuard`，提前将 `anyApplied` / `immediateRefresh` / `refreshNeeded` / `glassChanged` 保存于栈上并在 `updateContentMargins()`、`refreshInputState()`、`onThemeGlassChanged()` 后立即校验 `ownerGuard`，失效时适配器返回 `AdapterApplyResult::Destroyed`、局部重算立即退出；在 `setInputRenderer()`、`resetThemeOverrides()`、`setBorderWidth()`、`setBorderVisible()`、`setCornerRadius()`、`setContentPadding()`、`event()`（`LayoutDirectionChange`、`StyleChange`、`Polish`）及 `IconLineEdit` 的图标尺寸/可见性/间距 setter 与 `resizeEvent()` 中统一于 `updateContentMargins()` / `updateTextPalette()` 返回后校验 `QPointer` 存活再进行后续访问。
    - **关键源码位置**：`src/animatedwidgets/inputs/lineedit.cpp`、`src/animatedwidgets/inputs/iconlineedit.cpp`。
    - **反例复核（静态推演）**：派生输入框覆写 `updateContentMargins()` 并在调用基类后同步 `delete this` 时，`applyResolvedStyle()` 在 `updateContentMargins()` 返回后立即命中 `!ownerGuard` 返回 `Destroyed`，不经已释放的 `Private` 读取 `m_owner`；`recomputeLocalResolvedStyle()`、尺寸/渲染器 setter、`StyleChange`/`Polish` 在 `updateTextPalette()` 或 `updateContentMargins()` 销毁控件后立即中止。
    - **实际验证**：Qt 5.15.2 / Qt 6.8.3 双版本编译链接通过 + 完整调用链静态推演。
    - **尚未验证**：运行期覆写 `updateContentMargins()` 销毁控件的 GUI 场景。
  - **D-063（P2 · `PaletteChange` 重入时丢失最新文字颜色）**：
    - **根因**：`LineEdit::updateTextPalette()` 在 `m_updatingPalette == true` 时直接返回，导致一次性 `PaletteChange` 事件过滤器中重入修改文字颜色或状态时，仅更新了 `m_resolvedStyle` 而丢失 `QPalette::Text` 写回。
    - **修正方案**：新增 `m_paletteSyncPending` 标记，重入进入 `updateTextPalette()` 时仅置位 `m_paletteSyncPending = true` 立即返回；外层采用有界循环（最多 4 轮）配合 `QPointer` 守卫的 RAII 标志恢复，每轮结束后检查 `selfGuard` 与 `m_paletteSyncPending`，若期间发生重入修改则按最新 `currentStyleStates()` 与 `m_resolvedStyle` 补刷 `Active`/`Inactive`/`Disabled` 组的 `Text` 与透明 `Base`，无关 `QPalette` 角色保持不变；自发无修改 `PaletteChange` 仍由 `!d->m_updatingPalette` 屏蔽，不发生无限递归。
    - **关键源码位置**：`src/animatedwidgets/inputs/lineedit.cpp`（`LineEdit::updateTextPalette()`、`LineEdit::event()`）。
    - **反例复核（静态推演）**：无主题输入框装一次性 `PaletteChange` 过滤器，外层 `setTextColor(红)` 触发 `setPalette(红)` → 过滤器调用 `setTextColor(蓝)` 更新 `m_resolvedStyle` 并置 `m_paletteSyncPending = true` → 外层返回后进入第 2 轮读得蓝色并执行 `setPalette(蓝)`，随后退出，最终 `QPalette::Text` 与 `m_resolvedStyle` 均为蓝色；过滤器改状态或销毁控件均安全收敛或退出。
    - **实际验证**：Qt 5.15.2 / Qt 6.8.3 双版本编译链接通过 + 重入路径静态推演。
    - **尚未验证**：运行期安装 `PaletteChange` 事件过滤器验证真实 `QPalette::Text` 颜色。
  - **D-064（P2 · 浮点边框宽度在进入实际绘制前被取整）**：
    - **根因**：`InputLayoutOption::borderWidth` 及 `LineEdit` 的 `m_borderWidth`、`m_activeBorderWidth`、`borderWidth()` 均使用 `int` 并调用 `qRound()`，导致 `0.4` 变 `0` 跳过边框、`2.5` 变 `3`。
    - **修正方案**：将 `InputLayoutOption::borderWidth` 升级为 `qreal borderWidth = 1.0;`（共用消费者 `CompositeInputBase`、`MultilineInputAppearance`、`SpinBoxAppearance` 与 `InputStylePainter::layout()` 保持无缝兼容），将 `LineEdit` 的 `Q_PROPERTY(qreal borderWidth ...)`、`borderWidth()`/`setBorderWidth(qreal)`、`LineEditDefaults::borderWidth`、`m_borderWidth`、`m_activeBorderWidth` 全链路改为 `qreal`，以 `qFuzzyCompare` 判定变化并以 `option.borderWidth > 0.0` 判断描边可见性；仅在整数尺寸计算处（`sizeHint()` / `minimumSizeHint()`）使用 `qCeil(2.0 * d->m_borderWidth)` 取整；同步适配 `tests/tststage4theme.cpp:722`。
    - **关键源码位置**：`include/animatedwidgets/inputs/inputlayoutoption.h`、`include/animatedwidgets/inputs/lineedit.h`、`src/animatedwidgets/inputs/lineedit.cpp`、`src/animatedwidgets/inputs/internal/inputstylepainter.cpp`、`tests/tststage4theme.cpp`。
    - **反例复核**：常态/状态线宽 `0.0` 产出 `NoPen`；`0.4` 保留 `surface.borderWidth = 0.4` 且非 `NoPen`；`1.5` 与 `2.5` 无损传入 `InputLayoutOption`、`InputPaintOption` 与 `InputStylePainter::layout()`，在 2x DPR 下 `borderPen.widthF()` 精确为 `1.5` 和 `2.5`；状态线宽变化仅更新 `m_activeBorderWidth` 与重绘，不触发 `updateGeometry()` 布局抖动。
    - **实际验证**：`tests/tstthemeresolver.cpp` 验证 `0.0`/`0.4`/`1.5`/`2.5` 解析结果、`tests/tsticonproperties.cpp::inputFloatBorderWidthGeometryPreservation()` 验证 `LineEdit::borderWidth` 元属性类型为 `Double` 及 `InputStylePainter::layout()` 在 1x/2x DPR 下的实际描边几何，Qt 5.15.2 与 Qt 6.8.3 均实跑 **Passed**。
    - **尚未验证**：高 DPI 真实窗口下 `LineEdit` 绘制像素观测。
  - **D-065（P2 · `SearchLineEdit` 修改高亮样式重建建议模型导致选中项丢失）**：
    - **根因**：仅修改 `highlightEnabled`/`highlightColor`/`highlightBold` 时调用了 `rebuildSuggestionModel()`，其 `clear()` 清空所有行并使 `QAbstractItemView::currentIndex()` 与滚动位置失效，按回车时回退到第 0 行激活错误候选。
    - **修正方案**：新增 `SearchLineEdit::updateSuggestionHighlights()` 仅遍历已有模型行计算最新 `HighlightRole`（关闭高亮或失配时写入空 `QVariant()` 清除旧角色）并按需调用 `item->setData()`，不清空模型行，完整保留选中条目、`currentIndex` 与滚动位置；每次 `setData()` 前后均使用 `QPointer` 核对 `SearchLineEdit`、`PopupMenu` 与 `QStandardItemModel` 存活及身份；候选数据变更（`setSuggestions()`）继续走 `rebuildSuggestionModel()`。
    - **关键源码位置**：`include/animatedwidgets/inputs/searchlineedit.h`、`src/animatedwidgets/inputs/searchlineedit.cpp`（`applyInputThemeStyle()`、`updateSuggestionHighlights()`）。
    - **反例复核（静态推演）**：打开候选列表并键盘选中第 2 条后切换仅改变 `highlightColor`/`highlightBold`/`highlightEnabled` 的主题，触发 `updateSuggestionHighlights()` 原位更新各行 `HighlightRole`，`view->currentIndex()` 仍指向第 2 行，按回车准确激活第 2 条；若 `dataChanged` 槽销毁弹层或输入框，循环立即安全退出。
    - **实际验证**：Qt 5.15.2 / Qt 6.8.3 双版本编译链接通过 + 源码路径静态推演。
    - **尚未验证**：运行期打开建议弹层、键盘选择第 2 条并动态切换主题后按回车验证的 GUI 交互。
  - **D-066（P2 · `IconLineEdit` 图标提示结果依赖子按钮历史状态及来源归属混淆）**：
    - **根因**：`IconLineEdit` 此前通过普通公共 setter 同步内部 `HoverIconButton`，且仅在子按钮当前值与目标值不等时才同步，导致父级显式设置 `leadingIconHint = false` 时因与子按钮初值相同被跳过；后续主题增加 `HoverIconButtonStyle.iconHint = true` 后子按钮独立绑定覆盖为 `true`，同时普通 setter 同步也会把父级下发误记为子按钮的用户实例覆盖。
    - **修正方案**：在 `ThemeBinding` 新增通用父级托管属性通道（`find()`、`hostManagedProperties()`、`setHostManagedProperties()`、`editHostManagedProperties()`、`clearHostManagedProperties()`），按“子控件主题/作用域 → 父级托管属性（`m_hostManagedProperties`）→ 子控件用户显式覆盖（`m_explicitOverrides`）”顺序在 `effectiveInstanceOverrides()` 中合成，不污染 `explicitOverrides()`，且可供 S07.3 组合控件直接复用；`IconLineEdit` 移除构造期普通 setter 锁定，统一由 `IconButtonHostSyncUtils::buildHostManagedProperties()` 将父级归属的全部图标属性（`iconHint`、动画时长、缓动曲线、前后置图标前景与背景色，包括显式 `false` 与透明色）无条件写入子按钮 `m_hostManagedProperties` 并同步。
    - **关键源码位置**：`include/animatedwidgets/theme/themebinding.h`、`src/animatedwidgets/theme/themebinding.cpp`、`src/animatedwidgets/inputs/iconlineedit.cpp`。
    - **反例复核**：
      1. 主题 A 显式 `IconLineEditStyle.leadingIconHint = false`：父级将 `iconHint = false` 写入子按钮 `m_hostManagedProperties`（不因初值相等跳过）；主题 B 增加 `HoverIconButtonStyle.iconHint = true` 后，子按钮 `effectiveInstanceOverrides()` 仍以 `m_hostManagedProperties` 压过 `HoverIconButtonStyle`，两侧均保持 `false`。
      2. 父级调用 `setLeadingIconHint(true)` / `clearLeadingIconHintOverride()` 或反向切换主题：更新父级 `explicitOverrides()` 后统一下发最新 `m_hostManagedProperties`，绝不残留旧值；子按钮 `explicitOverrides()` 保持为空，若用户直接改子按钮再调用子按钮 `resetThemeOverrides()`，可清晰恢复父级托管值。
      3. 图标颜色、背景色、动画时长与缓动曲线均经同一托管通道同步，免受外部 `HoverIconButtonStyle` 污染。
    - **实际验证**：`tests/tstthemeresolver.cpp` 补充 `hostManaged` 压过 `HoverIconButtonStyle.iconHint = true` 纯数据断言，`tests/tsticonproperties.cpp` 验证图标元属性，Qt 5.15.2 与 Qt 6.8.3 均实跑 **Passed**；完整 `ThemeBinding` 托管合成与 `IconLineEdit` 同步链经双 Qt 编译与静态推演验证。
    - **尚未验证**：运行期在 `IconLineEdit` 真实控件实例上切换主题 A → 主题 B 及清除覆盖的 GUI 行为。
- **Qt 5 / Qt 6 最终验证结果**（均基于本轮最终代码执行；未受本轮影响的 `tstbuttonstatecolors` 复用第一轮双 Qt 3/3 通过结果）：
  - **Qt 6.8.3（MSVC Debug）**：
    - 构建通过（`exitCode: 0`）：`tstthemeresolver`、`tsticonproperties`、`tststage4theme`、`tststage5theme`（含全部样式编辑器插件）、`animatedwidgets-styleeditor`、`animatedwidgets-gallery`。
    - 非 GUI 测试：CTest `^(tstthemeresolver|tsticonproperties)$` **2/2 Passed**。
  - **Qt 5.15.2（MSVC Debug）**：
    - 构建通过（`exitCode: 0`）：上述全部 6 个目标编译链接通过。
    - 非 GUI 测试：CTest `^(tstthemeresolver|tsticonproperties)$` **2/2 Passed**。
  - **静态边界与格式核对**：`AnimatedWidgetsStyle` 零 `QWidget` / `QtWidgets` / `QApplication` 依赖；`git diff --check` 通过。
- **待验证事项**：
  - 按项目 GUI 验证约定，本轮未新增或运行 GUI / 交互 / 焦点 / 悬停 / 离屏测试；D-062 虚边距回调销毁、D-063 `PaletteChange` 过滤器重入、D-064 高 DPI 实际像素描边、D-065 键盘选第 2 条切主题回车、D-066 `IconLineEdit` 控件实例主题切换与独立 `demo/` 构建记为**待验证**。

### S07.1 · 单行输入框族完整原生接入（第一轮待复审交付）

- **阶段与状态**：S07.1 · 第一轮待修正（源码起始基线 `3797d6e`；D-062 至 D-066 已在第二轮交付中处理）。
- **本阶段修改范围（2 个新增文件 + 20 个修改文件；保留既有未提交工作区改动 `AGENTS.md`、`demo/`、`docs/AGENT_GUIDE.md`、`docs/api/`、`docs/surface_effects_review.md`、`docs/todo.md`）**：
  - 新增 Style 公共样式文件（2）：`include/animatedwidgets/style/inputstyles.h`、`src/animatedwidgets/style/inputstyles.cpp`。
  - Style 纯数据与解析扩展（9）：`CMakeLists.txt`、`include/animatedwidgets/style/styleprimitives.h`、`src/animatedwidgets/style/styleprimitives.cpp`、`include/animatedwidgets/style/stylederivation.h`、`src/animatedwidgets/style/stylederivation.cpp`、`include/animatedwidgets/style/styleresolverv2.h`、`src/animatedwidgets/style/styleresolverv2.cpp`、`include/animatedwidgets/style/resolvedstylev2.h`、`src/animatedwidgets/style/resolvedstylev2.cpp`。
  - 输入框绘制与填充支撑（3）：`include/animatedwidgets/inputs/inputpaintoption.h`、`src/animatedwidgets/utils/inputsurfacefillstate.h`、`src/animatedwidgets/utils/inputsurfacefillstate.cpp`。
  - 四个单行输入框迁移（8）：`include/animatedwidgets/inputs/{lineedit,iconlineedit,passwordlineedit,searchlineedit}.h` 与 `src/animatedwidgets/inputs/{lineedit,iconlineedit,passwordlineedit,searchlineedit}.cpp`。
  - 非 GUI 回归测试与文档（3）：`tests/tstthemeresolver.cpp`、`docs/style_system_review.md`、`docs/theme_public_api_design.md`。
- **1. 四个单行输入框接入矩阵**：

| 控件 | 类型链 | 默认语义映射（`standardInputBindings`） | 构造默认值 | 特有主题属性与能力 |
| --- | --- | --- | --- | --- |
| `LineEdit` | `LineEdit → Input` | 背景←`backgroundColor`；常态边框←`borderColor`（排除 `Focus|Error|Disabled` 基础回落）；聚焦边框←`accentColor`；错误边框←`errorColor`（排除 `Disabled`）；文字←`textColor`（排除 `Disabled` 基础回落）；圆角/线宽/时长/缓动←全局 | 白底、聚焦白底、错误 `#fff8f8`、禁用 `#f3f5f7`；边框常态 `#c8cdd5` / 悬停 `#8da3c0` / 聚焦 `#3478f6` / 错误 `#e5484d` / 禁用 `#d5dae0`；正文 `#20242a` / 禁用 `#9298a2`；线宽 `1`、圆角 `6`、内边距 `10`、时长 `300ms`、`OutCubic` | `StateSet` 完整状态查询与覆盖、`contentPadding`、`easingCurve`、`InputRenderer`、`GlassStyle`、`VisualEffect` |
| `IconLineEdit` | `IconLineEdit → LineEdit → Input` | 继承 `LineEdit` | 继承 `LineEdit` + `iconSpacing = 6`、`leadingIconHint/trailingIconHint = false`、前置图标 `#64748b` / 透明悬停底、后置图标 `#64748b` / 悬停 `#3478f6` / 悬停底 `#e9effb` | `iconSpacing`、`leadingIconHint`/`trailingIconHint`、14 项前后置图标前景与背景色及对应清除接口 |
| `PasswordLineEdit` | `PasswordLineEdit → IconLineEdit → LineEdit → Input` | 继承 `IconLineEdit` | 继承 `IconLineEdit` + 密码显示/隐藏内置 SVG 图标与自动隐藏计时器 | 完整继承图标输入框样式、角色优先、状态组合与显隐交互 |
| `SearchLineEdit` | `SearchLineEdit → IconLineEdit → LineEdit → Input` | 继承 `IconLineEdit` | 继承 `IconLineEdit` + `highlightEnabled = true`、`highlightColor = #1778ff`、`highlightBold = true` | 匹配高亮 3 项主题属性与 `clearHighlightOverride()`；保留建议弹层锚点与首次弹出前同步 |

- **2. 五个新增公开样式类及调用形式（均归属 `AnimatedWidgetsStyle`，零 `Qt::Widgets` 依赖）**：
  - 首次公开：`InputStyle`、`LineEditStyle`、`IconLineEditStyle`、`PasswordLineEditStyle`、`SearchLineEditStyle`，复用 CRTP `InputStyleBase<Derived>`、`IconInputStyleBase<Derived>` 与左值限定非拥有代理 `InputStateProxy`（支持 `hover()` / `focus()` / `readOnly()` / `error()` / `disabled()` 任意顺序链式组合，右值代理已 `= delete` 防止悬垂引用）。
  - 调用形式示例：
    - `theme.add(InputStyle().setCornerRadius(10).setContentPadding(12).focus().setBorderWidth(2.0));`
    - `IconLineEditStyle s("danger"); s.readOnly().focus().setBorderColor(QColor("#7c3aed")); s.setLeadingIconColor(QColor("#dc2626")); theme.add(s);`
    - `theme.add(SearchLineEditStyle().setHighlightColor(QColor("#f59e0b")).setHighlightBold(false).add(GlassStyle().setBlurRadius(12.0)));`
  - 新增内置属性键（`StylePropertyNames`）全部纳入 `StyleResolverV2` 严格类型校验（如拒绝负 `contentPadding` 与无效 `QColor`）和 `StyleDiffV2` 类别分类。
- **3. 类型链与构造初始化方案**：
  - `LineEdit` 与 `IconLineEdit` 引入受保护委托构造标签 `InitMode { Standalone, Subclassed }`；直接构造时传 `Standalone` 立即调用 `initThemeBinding()`，派生类构造基类时传 `Subclassed` 跳过基类绑定，待最派生类（`IconLineEdit` / `PasswordLineEdit` / `SearchLineEdit`）成员全部就绪后在构造末尾调用一次 `initThemeBinding()`。
  - 彻底规避 C++ 构造期虚函数分派限制：每个实例有且仅有唯一有效 `ThemeBinding`，类型链准确（4 级完整匹配），`captureInputThemeDefaults()` 捕获完整派生默认值且在构造结束前即接入已存在的全局主题和作用域，支持隐藏同步而不依赖首次绘制；外部用户直接继承公开 `LineEdit(parent)` / `IconLineEdit(parent)` 亦自动安全初始化。
- **4. 输入状态从实际控件到解析、动画、绘制的数据流**：
  - `LineEdit::currentStyleStates()` 采集 `Disabled`、`Error`、`ReadOnly`、`Focus`、`Hover` 并经 `ResolvedStyleV2::normalizeStates()` 规范化，不枚举组合也不构造全量状态表。
  - 状态变更事件（`Enter` / `Leave` / `FocusIn` / `FocusOut` / `EnabledChange` / `ReadOnlyChange` / `Show` / `StyleChange` / `Polish` / `setHasError()`）及 `paintEvent()` 入口 O(1) 位掩码差量同步驱动 `refreshInputState()`，直接从不可变 `ResolvedStyleV2` 查询当前 `StateSet` 的 `borderColor(states)`、`backgroundFill(states)`、`borderWidth(states)` 与 `textColor(states)`，更新 `m_borderTransition`、`m_backgroundFill.setTargetFill()`、`m_activeBorderWidth` 与文本调色板。
  - 绘制热路径仅读稳定布局输入（`initLayoutOption()`）与当前帧视觉快照（`initPaintOption()` 写入 `option.states` 与 `option.state`），不重建样式树、不重建静态特效、同状态重绘不重启动画。
- **5. `Focus`、`Error`、`ReadOnly` 的默认语义及组合优先级**：
  - `SemanticPropertyBinding` 扩展 `requiredStates` 与 `excludedStates`：`borderColor` 在语义层分别映射常态 `borderColor`（排除 `Focus|Error|Disabled` 基础回落）、`Focus → accentColor`、`Error → errorColor`（排除 `Disabled`），`textColor` 排除 `Disabled` 基础回落但仍允许 `theme.disabled().setTextColor(...)` 显式生效；S06 按钮绑定两字段为空，行为完全保持不变。
  - `ReadOnly` 允许与 `Focus` / `Hover` / `Error` 组合；`Disabled` 清除 `Hover` / `Focus` 但保留 `ReadOnly` 与 `Error`。背景采用 S02 专用交互背景顺序（含 `AutoDerivationConfig::forInput()` 默认 110 悬停步长与深色负向系数提亮），边框与文字沿用 S02 / S06 通用显式子集优先级（状态数降序 + `Disabled > Pressed > Focus > Error > ReadOnly > Checked > Selected > Hover`），缺失时再推导。
- **6. 实例覆盖与默认值恢复**：
  - 不可变 `LineEditDefaults`（及 `IconLineEdit` / `SearchLineEdit` 派生默认）与用户实例显式覆盖、当前 `ResolvedStyleV2`、当前动画视觉值四层彻底分离。
  - 全部公开实例 setter（边框、背景、文字、圆角、线宽、内边距、时长、缓动、图标间距/提示/14 项图标颜色、高亮开关/颜色/加粗、渲染器、Glass/特效）仅在 `!isApplyingTheme()` 时记录所改单字段；提供 `clearBackgroundOverride(StateSet)`、`clearBorderOverride(StateSet)`、`clearTextOverride(StateSet)`、`clearCornerRadiusOverride()`、`clearBorderWidthOverride(StateSet)`、`clearContentPaddingOverride()`、`clearAnimationDurationOverride()`、`clearEasingCurveOverride()`、`clearRendererOverride()`、`IconLineEdit::clear*Override()`、`SearchLineEdit::clearHighlightOverride()` 与 `resetThemeOverrides()`，支持无主题首次同步前恢复控件默认及 Inherit / Replace 作用域即时恢复。
- **7. Palette、图标、Renderer、特效和布局接入情况**：
  - **Palette**：`LineEdit::updateTextPalette()` 仅按当前状态文字色和禁用状态文字色差量更新 `QPalette::Base`（透明）与 `QPalette::Text`，保留选区、光标、占位文字与输入法角色；配合 `QPointer` 守卫的 `m_updatingPalette` RAII 标志防止 `PaletteChange` 无限刷新。
  - **图标与布局**：`IconLineEdit::applyInputThemeStyle()` 将 `iconSpacing`、`leadingIconHint`/`trailingIconHint`、14 项图标颜色及动画时长/缓动统一同步至内部前后置 `HoverIconButton`；`cornerRadius` / 常态 `borderWidth` / `contentPadding` / `iconSpacing` / `renderer` 变化触发 `updateContentMargins()` + `updateGeometry()`，纯颜色、动画推进与仅状态态 `borderWidth` 变化不触发布局抖动。
  - **Renderer 与特效**：保留 `SurfacePipeline`、`PipelineEffectSync`、`SurfaceEffects`、帧内 `InputRenderer` 强引用及 S03 静态特效整份覆盖/禁用/稳定顺序契约；`applyResolvedStyle()` 在虚回调（`applyInputThemeStyle`、`onThemeGlassChanged`、`refreshInputState`）与工厂调用后均检查 `QPointer<LineEdit>` 存活。
- **8. `SearchLineEdit` 弹层的阶段边界**：
  - S07.1 聚焦 `SearchLineEdit` 输入框本体与匹配高亮主题接入；完整保留现有建议弹层的 `anchorWidget` 作用域继承、首次弹出前 `ThemeBinding::ensureCurrentOutcome(d->popup, this, true)` 同步、`effects()->glassStyle()` 基底继承、回调销毁守卫与现有 `DefaultPopupMenuStyle` / `DefaultPopupMenuListStyle` 覆盖行为；完整 `PopupStyle` / `PopupMenuStyle → IPopupMenuStyle` 迁移留至 S07.6。
- **9. 其他 `InputThemeSync` 消费者影响情况**：
  - `InputThemeSync`（`src/animatedwidgets/inputs/internal/inputthemesync.{h,cpp}`）与 `InputSurfaceFillState` 原有 5 态方法完整保留，未修改多行输入框（`MultilineInputAppearance`，S07.2）与 `ComboBox`（S07.7）的既有同步行为；`InputSurfaceFillState` 仅增量提供 `setEasingCurve()` 与直接目标入口 `setTargetFill()` 供单行输入框绕过旧 5 态二次推导。
- **10. 双 Qt 构建及非 GUI 测试实际结果**：
  - 新增非 GUI 纯数据回归用例 `tests/tstthemeresolver.cpp::v2Stage7SingleLineInputsChainSemanticsStatesAndOverrides()`：覆盖 5 个新样式类稀疏 API 与严格校验、`Focus`/`Error`/`Disabled` 语义映射与深色负向推导、空白主题重置、4 级输入框类型链与角色优先、`ReadOnly|Focus|Hover` 双候选正反顺序冲突与 `Disabled|ReadOnly`/`Disabled|Error` 规范化、无主题与作用域实例覆盖恢复及 `StyleDiffV2` 类别分类。
  - **Qt 6.8.3（MSVC Debug）**：
    - 构建通过（`exitCode: 0`）：`tstthemeresolver`、`tsticonproperties`、`tstbuttonstatecolors`、`tststage4theme`、`tststage5theme`（含全部样式编辑器插件）、`animatedwidgets-styleeditor`、`animatedwidgets-gallery`。
    - 非 GUI 测试：CTest `^(tstthemeresolver|tsticonproperties|tstbuttonstatecolors)$` **3/3 Passed**。
  - **Qt 5.15.2（MSVC Debug）**：
    - 构建通过（`exitCode: 0`）：上述全部 7 个目标均编译链接通过。
    - 非 GUI 测试：CTest `^(tstthemeresolver|tsticonproperties|tstbuttonstatecolors)$` **3/3 Passed**。
  - **静态边界与格式核对**：`AnimatedWidgetsStyle` 零 `QWidget` / `QtWidgets` / `QApplication` 依赖；4 个单行输入框零旧 `InputThemeSync` / V1 补丁引用；`git diff --check` 通过。
- **11. 尚未验证事项**：
  - 按项目 GUI 验证约定，本轮未新增或运行 GUI、交互、焦点、悬停或离屏测试；4 个单行输入框在真实窗口事件下的 `ReadOnly|Focus|Error` 动画视觉绘制、原生文本输入/选区/输入法/密码切换/前后置图标点击/搜索建议弹层运行期表现、`PaletteChange`/`StyleChange` 实际回调与独立 `demo/` 构建均记为**待验证**。

### S06 · 按钮族完整原生接入（第三轮待复审交付）

- **阶段与状态**：S06 · [已通过](#s06-第三轮结论)。以下保留第三轮交付记录。
- **本轮增量修改范围（仅 2 个代码/测试文件 + 2 个文档文件；未新增文件，未更改公共接口，保留既有工作区其他修改）**：
  - 按钮基类：`src/animatedwidgets/buttons/animatedbuttonbase.cpp`（`AnimatedButtonBase::hasBackgroundFill()`）。
  - 非 GUI 回归测试：`tests/tstthemeresolver.cpp`（`v2Stage6ButtonFamilyMatrixDangerTraceAndCombinedStates()`）。
  - 文档：`docs/style_system_review.md`、`docs/theme_public_api_design.md`。
- **D-059 剩余项修正说明（未选中时漏查仅由主题推导的 `Checked` 背景）**：
  - **根因**：`HoverButton` 与 `HoverIconButton` 在 `StyleResolverV2::standardButtonBindings()` 中将 `backgroundColor` 的全局语义绑定标记为 `interactiveStatesOnly = true`，`styleresolverv2.cpp` 允许 `Hover`、`Pressed`、`Checked` 三个状态在常态透明且无显式状态声明时直接由全局 `backgroundColor` / `surfaceColor` 与系数推导；但 `AnimatedButtonBase::hasBackgroundFill()` 此前仅主动探测了 `Hover` 与 `Pressed`，而 `declaredStatesForProperty()` 仅收集显式声明状态键，导致可选中且未选中的 `HoverButton` / `HoverIconButton` 在配置 `backgroundColor` + `checkedIntensity` 且清空 `Hover` / `Pressed` 背景后，未选中时 `hasBackgroundFill()` 返回 `false`，选中后才因查询 `currentStyleStates()` 变为 `true`。
  - **修正方案**：将 `StyleState::Checked` 纳入 `AnimatedButtonBase::hasBackgroundFill()` 的独立可推导单态探测列表（`{StyleState::Hover, StyleState::Pressed, StyleState::Checked}`），同时完整保留 `declaredStatesForProperty(StylePropertyNames::backgroundColor())` 稀疏状态键遍历与 `clearBackgroundFills()` 批量清空逻辑，不枚举状态组合全集、不改动状态优先级和颜色推导公式。
  - **源码依据**：`src/animatedwidgets/buttons/animatedbuttonbase.cpp`（`AnimatedButtonBase::hasBackgroundFill()`、`AnimatedButtonBase::clearBackgroundFills()`）、`src/animatedwidgets/style/styleresolverv2.cpp`（`tryButtonLegacyAutoChecked()`、`matchInSemanticLayer()`、`collectDeclaredStatesForProperty()`、`standardButtonBindings()`）。
  - **控件查询入口静态核对与反例推演**：
    1. *未选中 / 已选中 `HoverButton` 与 `HoverIconButton`*：全局主题设实色 `backgroundColor` 与 `setCheckedIntensity(0.2)`，调用 `clearBackgroundFill(ButtonState::Hover)` 与 `clearBackgroundFill(ButtonState::Pressed)` 后，`Normal`、`Hover`、`Pressed`、`Disabled` 均为空，`declaredStatesForProperty()` 不含 `Checked`；`hasBackgroundFill()` 探测 `StateSet(StyleState::Checked)` 命中由全局背景与 `checkedIntensity` 推导的非空填充，选中前后均稳定返回 `true`。
    2. *批量清空*：调用 `clearBackgroundFills()` 将常态、`{Hover, Pressed, Checked, Focus, Disabled}`、全部稀疏声明键及已有背景覆盖键写入 `SurfaceFill::none()` 后，`hasBackgroundFill()` 对常态、当前状态、`Hover`/`Pressed`/`Checked` 及稀疏键全部读得空填充，返回 `false`。
    3. *清除覆盖恢复继承*：移除常态与状态背景覆盖（或调用 `resetThemeOverrides()`）后，`Checked` 恢复从主题推导的非空填充，`hasBackgroundFill()` 恢复返回 `true`；`Focus` 与显式组合状态背景（如 `Checked | Hover`）的稀疏清除与同状态非背景字段保留保持不变。
- **最小回归断言与双 Qt 验证结果**（基于本轮最终代码执行；复用未失效的第二轮 `tstbuttonstatecolors` 及其他 GUI/插件/应用目标验证结果）：
  - 新增非 GUI 纯数据断言（`tests/tstthemeresolver.cpp::v2Stage6ButtonFamilyMatrixDangerTraceAndCombinedStates()`）：同时覆盖 `HoverButton` 与 `HoverIconButton` 类型链，在无显式 `Checked` 声明且清空 `Hover`/`Pressed` 覆盖时，验证 `Normal`/`Hover`/`Pressed`/`Disabled` 为空、`declaredStatesForProperty(backgroundColor)` 不含 `Checked`、`backgroundFill(Checked)` 非空且等于 `SurfaceFill::solid(globalBg).withIntensity(0.2)`，并验证批量清空后 `Checked` 变空、移除批量覆盖后恢复主题推导填充。
  - **Qt 6.8.3（MSVC Debug，`cmake-build-debug-qt6`）**：`tstthemeresolver`、`tstbuttontheme`（含重建 `AnimatedWidgetsWidgets`，仅编译不运行）编译链接通过（`exitCode: 0`）；CTest `^tstthemeresolver$` **1/1 Passed**。
  - **Qt 5.15.2（MSVC Debug，`cmake-build-debug-qt5`）**：`tstthemeresolver`、`tstbuttontheme`（含重建 `AnimatedWidgetsWidgets`，仅编译不运行）编译链接通过（`exitCode: 0`）；CTest `^tstthemeresolver$` **1/1 Passed**。
  - **静态检查**：`git diff --check` 通过，无无关重构或接口变更。
- **待验证事项**：按项目 GUI 验证约定，本轮未新增或运行 GUI / 交互 / 焦点 / 悬停 / 离屏测试；`HoverButton` / `HoverIconButton` 实例上运行期调用 `hasBackgroundFill()` / `clearBackgroundFills()` 及前序记录的 GUI 渲染行为与独立 `demo/` 构建仍记为**待验证**。

### S06 · 按钮族完整原生接入（第二轮待复审交付）

- **阶段与状态**：S06 · 第二轮待修正（源码起始基线 `cbadb4d`；D-056、D-057、D-058、D-060、D-061 通过，D-059 剩余项已在第三轮交付中处理）。
- **本轮增量修改范围（在第一轮 27 个代码/测试文件基础上新增修改 `src/animatedwidgets/style/internal/resolvedstateplan.h`，总计 28 个代码/测试文件 + 2 个文档文件；保留既有未提交工作区修改 `AGENTS.md`、`demo/`、`docs/AGENT_GUIDE.md`、`docs/api/`、`docs/surface_effects_review.md`、`docs/todo.md`）**：
  - Theme 绑定层：`src/animatedwidgets/theme/themebinding.cpp`（D-056）。
  - Style 纯数据层：`include/animatedwidgets/style/resolvedstylev2.h`、`src/animatedwidgets/style/internal/resolvedstateplan.h`、`src/animatedwidgets/style/resolvedstylev2.cpp`、`src/animatedwidgets/style/styleresolverv2.cpp`（D-058、D-059）。
  - 按钮基类与 8 个具体按钮：`include/animatedwidgets/buttons/animatedbuttonbase.h`、`src/animatedwidgets/buttons/animatedbuttonbase.cpp`、`src/animatedwidgets/buttons/{filledbutton,fillediconbutton,outlinebutton,outlineiconbutton,borderedbutton,borderediconbutton,hoverbutton,hovericonbutton}.cpp`（D-057、D-059、D-060、D-061）。
  - 非 GUI 回归测试：`tests/tstthemeresolver.cpp`（D-058、D-059）。
  - 文档：`docs/style_system_review.md`、`docs/theme_public_api_design.md`。
- **D-056 至 D-061 逐项修正说明**：
  - **D-056（P1 · 适配器返回后解引用可能已销毁的主题上下文）**：
    - **根因**：`ScopeSnapshot::context` 为裸指针，`ThemeBinding::syncNow()` 在 `m_adapter->applyResolvedStyle()` 返回后、再次读取 `snapshot.context->themeManager().currentSnapshot()` 回填 `m_appliedGlobalSnapshot`，若派生按钮在 `updateAnimationTargets()` 中同步销毁独立 `ThemeContext`（但保留按钮）将发生悬空指针解引用，若回调在同一上下文内切换主题则会导致本轮 `m_lastAppliedStyle` 与新主题快照错配。
    - **修正方案**：在 `ThemeBinding::syncNow()` 组装 `StyleResolveInputV2` 前一次性捕获不可变 `const ThemeSnapshotPtr capturedGlobalSnapshot`，投影输入与回调后的 `m_appliedGlobalSnapshot` 回填均复用同一次捕获，回调返回后绝不解引用旧 `snapshot.context`；同时基于实时存活的 `postApplySnapshot.context` 读取 `postGlobalRev`，在 `snapshot.dependsOnGlobalTheme && postGlobalRev != currentGlobalRev` 时立刻进入重同步循环。
    - **源码依据**：`src/animatedwidgets/theme/themebinding.cpp`（`ThemeBinding::syncNow()`）。
    - **验收反例（静态推演）**：
      1. 回调销毁独立 `ThemeContext` 但保留按钮：`handleContextDestroyed()` 重绑至新上下文，`postApplySnapshot.context != snapshot.context` 命中（仅指针比较，不解引用旧 `snapshot.context`），本轮已应用状态安全配对 `capturedGlobalSnapshot` 并立即以新上下文重同步。
      2. 回调在同一存活 `ThemeContext` 上切换新主题：`postGlobalRev != currentGlobalRev` 命中，本轮 `m_lastAppliedStyle` 保持与 `capturedGlobalSnapshot` 配对后立即按新主题重算，不出现样式与快照错配。
    - **实际验证**：Qt 5.15.2 / Qt 6.8.3 双版本编译链接通过 + 源码调用链静态推演。
    - **尚未验证**：运行期在派生按钮 `updateAnimationTargets()` 回调中真实销毁独立 `ThemeContext` 的 GUI 场景（按项目约定未运行 GUI 测试）。
  - **D-057（P1 · 刷新动画目标后继续访问已释放的按钮）**：
    - **根因**：`refreshButtonState()` 末尾调用可重写虚函数 `updateAnimationTargets()`，若派生按钮在该回调中同步销毁按钮，`Private::applyResolvedStyle()`、`Private::recomputeLocalResolvedStyle()`、外层 setter（`setIconHint()`、`setButtonCornerRadius()`、`setButtonBorderWidth()`、`setButtonIconSpacing()`、`resetThemeOverrides()`、`setStyleRole()`）以及 8 个具体按钮中顺序调用多个 setter 的 `set*Style()` 会在返回后继续访问已释放的 `Private` 或 `this`。
    - **修正方案**：
      1. `Private::applyResolvedStyle()` 将 `updateGeometry()` / `update()` 及 `anyChanged` / `immediateRefresh` 局部变量提前至 `refreshButtonState()` 之前，调用 `refreshButtonState()` 后立即检查 `if (!ownerGuard) return AdapterApplyResult::Destroyed;`，不再触碰任何 `this` 成员。
      2. `Private::recomputeLocalResolvedStyle()` 将 `updateGeometry()` / `update()` 提前至 `refreshButtonState()` 之前，确保 `refreshButtonState()` 为函数尾部最后一步。
      3. 外层 setter（`setIconHint()`、`setButtonCornerRadius()`、`setButtonBorderWidth()`、`setButtonIconSpacing()`、`resetThemeOverrides()`）统一先执行 `updateGeometry()` / `update()` 再调用 `recomputeLocalResolvedStyle()`；`setStyleRole()`、`resetThemeOverrides()`、`event()` 在可能同步触发信号/回调的入口之后使用 `QPointer<AnimatedButtonBase>` 守卫。
      4. `AnimatedButtonBase` 新增受保护批处理方法 `applyButtonStateStyle(ButtonState, const ButtonStateStyle&, ButtonStateStyleMask)`（使用命名工厂 `backgroundAndContent()` / `borderAndContent()` / `all()` / `hoverDisabled()`，无连续未命名 `bool` 参数），全部 8 个具体按钮的 `setNormalStyle()` / `setHoverStyle()` / `setPressedStyle()` / `setDisabledStyle()` / `setCheckedStyle()` 在单次 `editExplicitOverrides()` 后仅在末尾调用一次 `recomputeLocalResolvedStyle()`，消除跨 setter 的二次访问窗口。
    - **源码依据**：`include/animatedwidgets/buttons/animatedbuttonbase.h`、`src/animatedwidgets/buttons/animatedbuttonbase.cpp`、8 个具体按钮 `src/animatedwidgets/buttons/*button.cpp`。
    - **验收反例（静态推演）**：派生按钮覆写 `updateAnimationTargets()` 并同步 `delete this` 时，`applyResolvedStyle()` 立即返回 `AdapterApplyResult::Destroyed`，`recomputeLocalResolvedStyle()`、尺寸 setter、`set*Style()` 与 `event()` 均直接退出，无悬空成员读写。
    - **实际验证**：Qt 5.15.2 / Qt 6.8.3 双版本编译链接通过 + 完整调用链静态推演。
    - **尚未验证**：运行期覆写 `updateAnimationTargets()` 销毁控件的 GUI 动态测试。
  - **D-058（P2 · 组合边框颜色与宽度命中不同规则）**：
    - **根因**：`StyleResolverV2::resolvePropertyForStates()` 对全部 `derivableProperties`（含 `borderColor` 与启用 `animateContentColor` 时的 `textColor`）直接进入背景专用的 `matchDerivableInteractive()`，优先筛选含 `Hover` 交互位的多态子集，导致在 `Checked | Focus | Hover` 下同层 `borderColor` 命中 `Focus | Hover` 而非 `Checked | Focus`，与 `borderWidth` 及设计稿第 151–160 行不一致。
    - **修正方案**：将 `matchDerivableInteractive()` 严格限定为背景属性（`isBackgroundProperty()`：`backgroundColor` / `surfaceColor`），完整保留 S02 背景交互推导顺序；对于非背景属性（含可推导的 `borderColor` 与 `textColor`），统一先按通用显式状态子集优先级（状态数降序 + `Disabled > Pressed > Focus > Error > ReadOnly > Checked > Selected > Hover`）匹配，当前层无显式子集命中时再经公共辅助 `deriveInteractiveFromBase()` 执行既定自动推导。未引入组合状态枚举或全量组合表。
    - **源码依据**：`src/animatedwidgets/style/styleresolverv2.cpp`（`isBackgroundProperty()`、`deriveInteractiveFromBase()`、`resolvePropertyForStates()`）。
    - **验收反例**：同层配置 `Checked | Focus`（红边框、线宽 3、金文字）与 `Focus | Hover`（蓝边框、线宽 1.5、青文字），在正反两种声明顺序下查询 `Checked | Focus | Hover`：`borderColor`、`borderWidth`、`textColor` 均一致命中 `Checked | Focus`（红 / 3.0 / 金），`backgroundColor` 保持 S02 专用交互规则命中 `Focus | Hover`，缺省显式 `Hover` 时 `borderColor` / `textColor` 仍按既定系数推导。
    - **实际验证**：`tests/tstthemeresolver.cpp::v2Stage6ButtonFamilyMatrixDangerTraceAndCombinedStates()` 新增双候选正反声明顺序非 GUI 回归断言，Qt 5.15.2 与 Qt 6.8.3 均实跑 **Passed**。
    - **尚未验证**：按钮在真实窗口叠加 `Checked | Focus | Hover` 下的运行期视觉描边。
  - **D-059（P2 · 批量清除与查询遗漏焦点和组合背景）**：
    - **根因**：`AnimatedButtonBase::clearBackgroundFills()` 与 `hasBackgroundFill()` 仅遍历常态与旧四个单态（`Hover`/`Pressed`/`Checked`/`Disabled`），忽略了 `Focus` 及 `Checked | Hover` 等组合状态键。
    - **修正方案**：在纯数据层新增 `ResolvedStyleV2::declaredStatesForProperty(const QString& name)` 与 `ResolvedStatePlan::collectDeclaredStatesForProperty()`，直接遍历已编译层与实例覆盖中的实际稀疏状态包收集声明键（零幂集展开）；`hasBackgroundFill()` 检查常态、当前激活状态、`Hover`/`Pressed`（覆盖语义交互态）及全部 `declaredStatesForProperty(backgroundColor)`；`clearBackgroundFills()` 将常态、支持单态、全部 `declaredStatesForProperty(backgroundColor)` 及实例覆盖中已声明背景的状态键写入 `SurfaceFill::none()`，保留同状态下 `borderColor` 等非背景字段，并保持与 `clearBackgroundOverride()` 恢复下层继承的语义边界。
    - **源码依据**：`include/animatedwidgets/style/resolvedstylev2.h`、`src/animatedwidgets/style/internal/resolvedstateplan.h`、`src/animatedwidgets/style/resolvedstylev2.cpp`、`src/animatedwidgets/style/styleresolverv2.cpp`、`src/animatedwidgets/buttons/animatedbuttonbase.cpp`。
    - **验收反例**：配置 `Focus` 与 `Checked | Hover` 背景及同状态 `Checked | Hover` 边框后，未激活状态下 `declaredStatesForProperty(backgroundColor)` 精确返回 `{Focus, Checked|Hover}`（不含未声明组合）；清空背景后常态、`Focus`、`Checked | Hover` 均为空且 `Checked | Hover` 边框保留；移除常态与 `Checked | Hover` 覆盖后立即恢复下层主题 `Checked | Hover` 背景，而 `Focus` 维持清空。
    - **实际验证**：纯数据稀疏键收集与清除/保留/恢复路径在 `tests/tstthemeresolver.cpp`（Qt 5.15.2 / Qt 6.8.3）实跑 **Passed**；按钮侧调用链经双 Qt 编译与静态推演验证。
    - **尚未验证**：控件实例上运行期调用 `setBackgroundFill(StateSet, ...)` → `hasBackgroundFill()` → `clearBackgroundFills()` → `resetThemeOverrides()` 的 GUI 行为。
  - **D-060（P2 · 程序化按下与拖动时动画目标可能落后于实际状态）**：
    - **根因**：`QAbstractButton::setDown(bool)` 与 `animateClick()` 为非虚实现，仅修改内部按下位并请求重绘而不发出鼠标/键盘事件或 `toggled` 信号；按住鼠标拖出再拖回依赖 `MouseMove` 更新 `State_Sunken`。原有 `event()` 监听未覆盖这些无信号路径，导致绘制时 `initPaintOption()` 读到 `Pressed` 而动画目标仍停留在上一状态。
    - **修正方案**：在 `AnimatedButtonBase::Private` 记录上次已同步动画目标的状态位掩码 `m_appliedVisualStates` / `m_hasAppliedVisualStates`（在 `refreshButtonState()` 入口更新）；构造函数连接 `QAbstractButton::pressed` 与 `released` 信号；`event()` 新增 `QEvent::MouseMove` 与 `QEvent::Show` 差量同步；`paintEvent()` 在 `preparePaint()` 前执行一次 O(1) 状态位比较（`!m_hasAppliedVisualStates || m_appliedVisualStates != currentStyleStates()`），仅在状态实际变化时调用 `refreshButtonState()`（附 `QPointer` 存活守卫），不重建主题树、不重复解析规则、不重建静态特效，同状态重复绘制零重启动画开销。
    - **源码依据**：`src/animatedwidgets/buttons/animatedbuttonbase.cpp`（`AnimatedButtonBase()`、`refreshButtonState()`、`paintEvent()`、`event()`）。
    - **验收反例（静态推演）**：零动画时长可见按钮执行普通帧 → `setDown(true)` 触发重绘（`m_appliedVisualStates` 由 `Normal` 变 `Pressed`，当帧即同步动画目标为按下背景并更新 `m_appliedVisualStates`）→ 再次同态重绘（位掩码相等直接跳过，不重启动画）→ `setDown(false)` / `animateClick()` / 按住拖出拖入 / 按下期间禁用均按最新 `currentStyleStates()` 保持一致。
    - **实际验证**：Qt 5.15.2 / Qt 6.8.3 双版本编译链接通过 + 事件/绘制路径静态推演。
    - **尚未验证**：运行期真实 `setDown()`、`animateClick()`、按住拖出再拖回及零时长过渡的 GUI 帧观测。
  - **D-061（P2 · 无效边框色被计入布局宽度）**：
    - **根因**：Qt 中无效 `QColor()` 的 `alpha()` 默认为 `255`，原 `syncScalarPropertiesFromStyle()`、`applyResolvedStyle()` 与 `initLayoutOption()` 直接判断 `borderColor().alpha() > 0`，导致默认 `drawsBorder == false` 且 `normalBorder` 无效的按钮（如无主题 `FilledIconButton`）在测量阶段传入 `option.borderWidth = 1.0`，而绘制阶段因透明化退回 `0.0`。
    - **修正方案**：在 `AnimatedButtonBase::Private` 统一提取 `isVisibleColor(const QColor&)`（`color.isValid() && color.alpha() > 0`）与 `hasBaseBorder(const ResolvedStyleV2&)`（`m_defaults.drawsBorder || isVisibleColor(style.borderColor())`），在 `syncScalarPropertiesFromStyle()`、`applyResolvedStyle()`、`recomputeLocalResolvedStyle()` 与 `initLayoutOption()` 四处统一调用，`initPaintOption()` 同步复用 `isVisibleColor()`；并在 `recomputeLocalResolvedStyle()` 中跟踪 `prevHasBaseBorder != nextHasBaseBorder` 触发 `updateGeometry()`。
    - **源码依据**：`src/animatedwidgets/buttons/animatedbuttonbase.cpp`（`Private::isVisibleColor()`、`Private::hasBaseBorder()`、`syncScalarPropertiesFromStyle()`、`recomputeLocalResolvedStyle()`、`applyResolvedStyle()`、`initLayoutOption()`、`initPaintOption()`）。
    - **验收反例（静态推演）**：无主题 `FilledIconButton`（`drawsBorder == false`、`borderColor()` 无效）与显式透明边框在 `initLayoutOption()` 均得到 `borderWidth = 0.0`（测量与绘制完全一致）；`OutlineButton` / `BorderedButton`（`drawsBorder == true`）保留 `borderWidth = m_borderWidth`；仅配置 `Focus` 状态边框不改变基础边框存在性，焦点切换无布局抖动；为 `FilledButton` 启用或清除常态可见边框时 `prevHasBaseBorder != nextHasBaseBorder` 正确触发 `updateGeometry()`。
    - **实际验证**：Qt 5.15.2 / Qt 6.8.3 双版本编译链接通过 + 测量/绘制入口静态推演。
    - **尚未验证**：运行期自定义 `ButtonRenderer::contentInsets()` 测量与 `sizeHint()` 像素尺寸核对。
- **Qt 5 / Qt 6 最终验证结果**（均基于本轮最终代码执行）：
  - **Qt 6.8.3（MSVC Debug，`cmake-build-debug-qt6`）**：
    - 非 GUI 构建与测试：`tstthemeresolver`、`tstbuttonstatecolors` 编译链接通过（`exitCode: 0`）；CTest `^(tstthemeresolver|tstbuttonstatecolors)$` **2/2 Passed**。
    - 受影响 GUI / 应用 / 插件目标（仅编译不运行）：`tstbuttontheme`、`tsteffecttheme`、`tststage4theme`、`tststage5theme`（含样式编辑器全部插件）、`animatedwidgets-styleeditor`、`animatedwidgets-gallery` 全部编译链接通过（`exitCode: 0`）。
  - **Qt 5.15.2（MSVC Debug，`cmake-build-debug-qt5`）**：
    - 非 GUI 构建与测试：`tstthemeresolver`、`tstbuttonstatecolors` 编译链接通过（`exitCode: 0`）；CTest `^(tstthemeresolver|tstbuttonstatecolors)$` **2/2 Passed**。
    - 受影响 GUI / 应用 / 插件目标（仅编译不运行）：`tstbuttontheme`、`tsteffecttheme`、`tststage4theme`、`tststage5theme`（含样式编辑器全部插件）、`animatedwidgets-styleeditor`、`animatedwidgets-gallery` 全部编译链接通过（`exitCode: 0`）。
  - **静态边界与格式核对**：`AnimatedWidgetsStyle` 零 `Qt::Widgets` / `QWidget` 依赖；`buttons/` 零旧版 `ButtonStateColorUtils` / `ThemeTokens` / `StyleRulePatch` / `StyleSelector` / `RendererSpec` / `LegacyThemeProjection` 引用；`git diff --check` 通过。
- **待验证事项**：
  - 上述 D-056、D-057、D-059、D-060、D-061 涉及的真实窗口事件、回调销毁、程序化按下/拖动帧状态、自定义渲染器像素边距测量、按钮组合态视觉渲染及 `tstbuttontheme` 运行期断言，按项目 GUI 验证约定仅完成双 Qt 编译、纯数据非 GUI 回归与静态路径推演，运行期 GUI 行为与独立 `demo/` 构建记为**待验证**。

### S06 · 按钮族完整原生接入（第一轮待复审交付）

- **阶段与状态**：S06 · 第一轮待修正（源码起始基线 `cbadb4d`；覆盖审查问题 D-002、D-003、D-006、D-007、D-010；D-056 至 D-061 已在第二轮交付中处理）。
- **本轮改动范围（28 个修改文件，无新增文件；保留既有未提交工作区修改 `AGENTS.md`、`demo/`、`docs/AGENT_GUIDE.md`、`docs/api/`、`docs/surface_effects_review.md`、`docs/todo.md`）**：
  - Style 纯数据层（4）：`include/animatedwidgets/style/resolvedstylev2.h`、`src/animatedwidgets/style/resolvedstylev2.cpp`、`include/animatedwidgets/style/styleresolverv2.h`、`src/animatedwidgets/style/styleresolverv2.cpp`。
  - Theme 绑定层（2）：`include/animatedwidgets/theme/themebinding.h`、`src/animatedwidgets/theme/themebinding.cpp`。
  - 按钮基类与绘制选项（3）：`include/animatedwidgets/buttons/buttonpaintoption.h`、`include/animatedwidgets/buttons/animatedbuttonbase.h`、`src/animatedwidgets/buttons/animatedbuttonbase.cpp`。
  - 8 个具体按钮（16）：`include/animatedwidgets/buttons/{filledbutton,fillediconbutton,outlinebutton,outlineiconbutton,borderedbutton,borderediconbutton,hoverbutton,hovericonbutton}.h` 与对应 `src/animatedwidgets/buttons/*.cpp`。
  - 非 GUI 回归测试（2）：`tests/tstbuttonstatecolors.cpp`、`tests/tstthemeresolver.cpp`。
  - 文档（2）：`docs/style_system_review.md`、`docs/theme_public_api_design.md`。
- **八个按钮接入矩阵**：

| 控件 | 类型链 | 默认语义映射（`standardButtonBindings`） | 构造默认值（`ButtonDefaults`） | 几何/图标特有属性 |
| --- | --- | --- | --- | --- |
| `FilledButton` | `FilledButton → Button` | `backgroundColor ← accentColor`；圆角/线宽/时长/缓动 ← 全局 | 背景 `#3478f6`、禁用背景 `#e4e7ed`、文字 `#ffffff`、禁用文字 `#9298a2`、圆角 `6`、间距 `6` | `iconHint`、`iconSpacing`、`iconPlacement`、`iconVisible`、`iconRotation*`、`contentAlignment`、`content*Padding` |
| `FilledIconButton` | `FilledIconButton → FilledButton → Button` | 同 `FilledButton` | 同 `FilledButton`（`supportsIconSpacing = false`） | `iconHint`、`shape`（`Circle` / `RoundedRectangle`）、`cornerRadius` |
| `OutlineButton` | `OutlineButton → Button` | `borderColor ← accentColor`、`textColor ← accentColor`；圆角/线宽/时长/缓动 ← 全局 | 透明背景、边框 `#3478f6`、禁用边框 `#c8ccd4`、文字 `#3478f6`、禁用文字 `#9298a2`、线宽 `1.0`、圆角 `6`、间距 `6` | 同 `FilledButton` + `borderWidth` |
| `OutlineIconButton` | `OutlineIconButton → OutlineButton → Button` | 同 `OutlineButton` | 同 `OutlineButton`（`supportsIconSpacing = false`） | `iconHint`、`shape`、`cornerRadius`、`borderWidth` |
| `BorderedButton` | `BorderedButton → Button` | `backgroundColor ← backgroundColor`、`borderColor ← borderColor`、`textColor ← textColor`；圆角/线宽/时长/缓动 ← 全局 | 背景 `#ffffff`、禁用背景 `#f2f3f5`、边框 `#c8ccd4`、禁用边框 `#e0e2e6`、文字 `#202124`、禁用文字 `#9298a2`、线宽 `1.0`、圆角 `6`、间距 `6` | 同 `OutlineButton` |
| `BorderedIconButton` | `BorderedIconButton → BorderedButton → Button` | 同 `BorderedButton` | 同 `BorderedButton`（`supportsIconSpacing = false`） | 同 `OutlineIconButton` |
| `HoverButton` | `HoverButton → Button` | `textColor ← textColor`；`backgroundColor ← backgroundColor/surfaceColor`（`interactiveStatesOnly = true`，仅 `Hover`/`Pressed`/`Checked` 生效，保持 `Normal`/`Focus`/`Disabled` 透明）；圆角/线宽/时长/缓动 ← 全局 | 常态/禁用透明背景、默认悬停背景 `#3478f6`、文字 `#202124`、禁用文字 `#9298a2`、圆角 `6`、间距 `6` | 同 `FilledButton` |
| `HoverIconButton` | `HoverIconButton → HoverButton → Button` | 同 `HoverButton` | 同 `HoverButton`（`supportsIconSpacing = false`） | `iconHint`、`shape`、`cornerRadius`、内嵌图标旋转（供 `IconLineEdit`） |

- **原有状态与颜色推导逻辑迁移情况**：
  - 彻底移除 `AnimatedButtonBase` 内固定五状态数组 `std::array<SurfaceFill, 5> m_backgroundFills` 与二次推导方法 `resolveBackgroundFill()`，以及 8 个具体按钮中全部 5 色成员变量、`backgroundForState()` / `borderForState()` / `contentForState()` 与 `ButtonStateColorUtils` 调用（`include/animatedwidgets/buttons/` 与 `src/animatedwidgets/buttons/` 静态扫描零引用 `ButtonStateColorUtils`、`ThemeTokens`、`StyleRulePatch`、`StyleSelector`、`RendererSpec`、`LegacyThemeProjection`）。
  - `StyleResolverV2` 作为唯一颜色/填充推导引擎：
    - `SemanticPropertyBinding` 新增 `bool interactiveStatesOnly = false`（参与 `operator==` 与 `ResolvedStatePlan::structurallyEquals()`），使 `HoverButton` / `HoverIconButton` 在 V2 主题下保持常态/焦点/禁用透明、同时悬停/按下/选中态按全局 `backgroundColor`（回落 `surfaceColor`）与双向强度系数或 `AutoDerivationConfig` 推导。
    - `StyleResolverV2::matchDerivableInteractive()` 补齐非持续非交互子集（如 `Focus` 边框/焦点环）匹配：当其按冲突优先级高于当前交互态（如 `Focus > Hover`）时直接命中，低于交互态（如 `Pressed > Focus`）时在无显式交互态规则的情况下作为回退优先于常态基础推导。
    - `AnimatedButtonBase` 的 `derivableProperties` 固定包含 `backgroundColor`、`borderColor`，并由 `animateContentColor()` 控制是否将 `textColor` 纳入自动推导（默认关闭时不自动压暗白色文字，但显式状态文字色如 `disabled` / `checked` / `hover` / `focus` 始终直接生效）。
    - 原有 `ButtonStateColorUtils` 与 `ColorPalette` 按 S00.2 计划保留至 S12 统一清理，不破坏既有 `tstbuttonstatecolors` 单元测试。
- **`StateSet` 从交互状态到实际绘制的数据流**：
  - `AnimatedButtonBase::currentStyleStates()` 从 `QStyleOptionButton` 采集 `Disabled`、`Pressed`、`Checked`、`Hover`、`Focus` 位并经 `ResolvedStyleV2::normalizeStates()` 规范化（不枚举组合、不构造组合枚举或全量笛卡尔积表）。
  - 交互事件（`Enter`/`Leave`/`MouseButton*`/`Key*`/`FocusIn`/`FocusOut`/`EnabledChange`/`PaletteChange`/`StyleChange`/`toggled`）触发 `refreshButtonState()`，直接向不可变按需计划 `d->m_resolvedStyle` 查询当前 `StateSet` 的 `backgroundFill(states)`、`borderColor(states)`、`borderWidth(states)`、`textColor(states)`，驱动 `m_backgroundTransition`、`m_backgroundFillTransition`、`m_borderTransition`、`m_contentTransition` 与 `m_activeBorderWidth`。
  - `paintEvent()` 仅读取稳定布局输入（`initLayoutOption()` 使用常态 `m_borderWidth` / `m_cornerRadius` / `m_iconSpacing` 供 `contentInsets()` 与 `sizeHint()` 共享）和当前帧视觉快照（`initPaintOption()` 写入 `option.states`、`option.state`、状态感知的 `option.borderWidth` 及四个动画当前值），经 `ButtonStylePainter::draw()` 与 `SurfacePipeline` 完成分层绘制，绘制热路径零样式树解析。
- **`danger` 角色 `FilledIconButton` 完整优先级追踪**：
  - 由 `ThemeBinding` 传入 `typeChain = { "FilledIconButton", "FilledButton", "Button" }` 与 `role = "danger"`，在 `StyleResolverV2` 严格按以下自高向低顺序逐属性匹配：
    1. `InstanceOverride`（实例显式 setter 写入 `ThemeBinding::explicitOverrides()`；`clear*Override()` / `resetThemeOverrides()` 即时回落至下一层）。
    2. `ScopePatch`（内层 → 外层，遇最近 `Replace` 截断外层作用域与全局主题；同层内 `FilledIconButton.danger > FilledButton.danger > Button.danger > FilledIconButton > FilledButton > Button`）。
    3. `ThemeRule`（同主题内无视添加顺序，有角色规则先于无角色变体规则：`FilledIconButton.danger > FilledButton.danger > Button.danger > FilledIconButton > FilledButton > Button`，未指定字段逐项继承）。
    4. `SemanticGlobal`（`backgroundColor ← accentColor`，圆角/线宽/时长/缓动 ← 全局）。
    5. `WidgetDefault`（`FilledIconButton::buttonDefaults()` 构造常量默认值：背景 `#3478f6`、文字 `#ffffff`、圆角 `6` 等）。
  - 完整优先级及 `StyleResolveTrace` 来源记录已在 `tstthemeresolver::v2Stage6ButtonFamilyMatrixDangerTraceAndCombinedStates()` 中通过纯非 GUI 断言验证。
- **实例覆盖、默认值、动画目标与当前视觉值的四层分工**：
  1. **控件构造默认值**：由各按钮 `buttonDefaults()` 返回纯值 `ButtonDefaults`，在 `initThemeBinding()` 一次性捕获至 `ThemeBinding::m_defaults`，不受后续 setter、主题切换或动画状态污染。
  2. **用户实例显式覆盖**：仅在 `!isApplyingTheme()` 时由公共 setter 写入 `ThemeBinding::explicitOverrides()`；无主题或有主题下执行单字段修改通过 `ThemeBinding::resolveStyleForCurrentOverrides()`（基于最近成功应用的主题/作用域快照 `m_appliedGlobalSnapshot` / `m_appliedScopeLayers`）纯数据刷新 `m_resolvedStyle`，不触发渲染器工厂重调，也不破坏预检失败回退契约；清除覆盖走 `syncNow(true)` 即时恢复下层有效值。
  3. **当前解析目标样式**：`AnimatedButtonBase::Private::m_resolvedStyle`（`ResolvedStyleV2`），隐藏控件经 `ThemeScope::apply()` 同步后目标值与动画目标立即可读。
  4. **当前动画视觉值**：`m_backgroundTransition`、`m_backgroundFillTransition`、`m_borderTransition`、`m_contentTransition` 持有的当前帧插值结果，仅由过渡器推进并供 `initPaintOption()` 读取，永不回写为样式配置或实例覆盖。
- **Renderer、Glass、VisualEffect 与布局接入情况**：
  - `Renderer`：保留 `RendererRef` 默认、注册 ID、类型及运行时句柄语义，帧内强引用 `buttonRenderer()`，支持在 `ButtonStylePainter` 统一调度下独立替换各绘制元素。
  - `Glass` 与 `VisualEffect`：复用 `AnimatedButtonBase` 的 `SurfacePipeline` + `PipelineEffectSync` + `SurfaceEffects`，保持 S03 静态配置、整份覆盖、禁用/继承与稳定顺序；普通交互状态切换仅调用 `refreshButtonState()`，不重建特效实例。
  - 布局与尺寸：`cornerRadius`、`borderWidth`（基础线宽或基础边框有无变化）、`iconSpacing`、`renderer` 变化时触发 `updateGeometry()`；纯颜色、动画推进或仅状态态边框宽变化不触发无意义布局重算；`iconHint` 接入主题与实例覆盖并同步 `ButtonPaintOption::content.iconHint`。
- **公开 API 变更与调用方迁移清单**：
  - `ButtonPaintOption` 新增 `StateSet states`（保留 `ButtonState state`）。
  - `ResolvedStyleV2` 新增便捷读取 `iconHint(bool fallback = false)`、`iconSpacing(int fallback = 6)`；`SemanticPropertyBinding` 新增 `bool interactiveStatesOnly = false`。
  - `ThemeBinding` 新增 `setDerivableProperties(const QStringList&)` 与纯数据辅助 `resolveStyleForCurrentOverrides()`。
  - `AnimatedButtonBase` 新增 `Q_PROPERTY(QEasingCurve::Type easingCurve ...)`、`easingCurve()` / `setEasingCurve()`、`currentStyleStates()`、`resolvedStyle()`、`resolvedBackgroundFill(StateSet)`、`resolvedBorderColor(StateSet)`、`resolvedBorderWidth(StateSet)`、`resolvedContentColor(StateSet)`、`setBackgroundFill(StateSet, const SurfaceFill&)`，以及 `clearBackgroundOverride(StateSet)`、`clearBorderOverride(StateSet)`、`clearContentOverride(StateSet)`、`clearBorderWidthOverride(StateSet)`、`clearEasingCurveOverride()`、`clearIconHintOverride()`、`clearIconSpacingOverride()`；原有 `ButtonState`、`ButtonStateStyle`、`background*`、`border*`、`content*`、`darkerStep`、`animateContentColor` 接口保持兼容，全部已有控件插件、编辑器、示例与测试零破坏直接编译通过。
- **非 GUI 回归断言与双 Qt 验证结果**：
  - 新增非 GUI 回归用例：
    - `tests/tstbuttonstatecolors.cpp::resolverV2ButtonDerivationParityAndHoverSemantics()`：验证 `StyleResolverV2` 按钮推导与 `ButtonStateColorUtils::resolve()` 一致性，及 `HoverButton` 在浅色正系数、深色负系数、零系数下的透明常态与悬停/按下派生语义。
    - `tests/tstthemeresolver.cpp::v2Stage6ButtonFamilyMatrixDangerTraceAndCombinedStates()`：验证 `danger` 角色 `FilledIconButton` 全链路优先级与 `StyleResolveTrace`、组合状态 `Checked|Hover|Focus` / `Checked|Pressed` / `Hover|Focus` / `Disabled|Checked` 跨属性独立命中、`animateContentColor` 开关语义、`iconHint` / `iconSpacing` / `easingCurve` / 状态 `borderWidth` 与 `StyleDiffV2` 分类，以及 `OutlineIconButton` / `BorderedIconButton` 默认语义映射。
  - **Qt 6.8.3（MSVC Debug，`cmake-build-debug-qt6`）**：
    - 非 GUI 构建与运行：`tstthemeresolver`、`tstbuttonstatecolors` 编译通过；CTest `^(tstthemeresolver|tstbuttonstatecolors)$` **2/2 Passed**。
    - 受影响 GUI / 应用 / 插件目标（仅编译不运行）：`tstbuttontheme`、`tsteffecttheme`、`tststage4theme`、`tststage5theme`（含 `tststage5plugin` 及全部 12 个分类插件含 `animatedwidgets-styleeditor-buttons`）、`animatedwidgets-styleeditor`、`animatedwidgets-gallery` 全部编译链接通过（`exitCode: 0`）。
  - **Qt 5.15.2（MSVC Debug，`cmake-build-debug-qt5`）**：
    - 非 GUI 构建与运行：`tstthemeresolver`、`tstbuttonstatecolors` 编译通过；CTest `^(tstthemeresolver|tstbuttonstatecolors)$` **2/2 Passed**。
    - 受影响 GUI / 应用 / 插件目标（仅编译不运行）：上述全部 GUI / 插件 / 应用目标编译链接通过（`exitCode: 0`）。
  - 静态边界核对：`AnimatedWidgetsStyle` 零 `Qt::Widgets` 依赖；按钮源码零旧版 `ButtonStateColorUtils` / `ThemeTokens` / `StyleRulePatch` / `StyleSelector` / `RendererSpec` / `LegacyThemeProjection` 引用；`git diff --check` 通过。
- **待验证事项与后续阶段衔接**：
  - 8 个具体按钮在真实窗口事件下的组合态视觉绘制、动画过渡中断与重启、焦点环描边、高 DPI 图标布局、特效运行态稳定性与 `tstbuttontheme` 运行期断言，按项目 GUI 验证约定未执行 GUI/离屏运行测试，记为**待验证**；独立 `demo/` 未单独构建。
  - S06 复审通过后，本阶段采用的“不可变 `Defaults` + `ThemeBinding::resolveStyleForCurrentOverrides()` + 单一 `ResolvedStyleV2` 目标源 + `StateSet` 按需查询 + 分层绘制”模式将作为 S07（输入、选择、弹出及容器控件，含 `CheckBox`、`RadioButton`）与 S08 的参考实现；`ButtonStateColorUtils` 与 `ColorPalette` 留待 S12 随孤立旧文件统一核销。

### S05 · 作用域、绑定与刷新（第四轮待复审交付）

- **阶段与状态**：S05 · [已通过](#s05-第四轮结论)。以下保留第四轮交付记录。
- **本轮修改范围**：
  - `src/animatedwidgets/theme/thememanager.cpp`（允许跨其他作用域去重，并将前序状态变更屏障收敛至真正的主题变更操作，修正 D-048 多作用域共用完成槽队列持续增长）。
  - `include/animatedwidgets/theme/themescope.h`、`src/animatedwidgets/theme/themescope.cpp`（将可同步派发事件的注册与初始化迁出构造函数，由 `createAndInitialize()` 在构造完成并建立 `QPointer` 弱引用后统一执行 `initializeAfterConstruct()`，修正 D-050）。
  - `src/animatedwidgets/style/internal/legacythemeprojection.cpp`（`EffectOperation::Disable` 对已在 `removedIds` 中的特效直接忽略、不再解除移除标记，修正 D-052）。
  - `tests/tstthemeresolver.cpp`（在 `v2LegacyProjectionRemoveEffectClearRendererAndAutoDerivationStep()` 中补充 `Remove -> Disable -> Patch(enabled=true)`、`Remove -> Disable -> Patch -> Add` 及同规则 `Add -> Add -> Remove -> Disable -> Patch -> Add` 投影与 V2 解析回归断言；未新增或运行任何 GUI / 交互 / 离屏测试）。
- **D-048、D-050、D-052 逐项修正与源码依据**：
  - **D-048（P1 · 多个独立作用域共用 `commitCompleted` 直连槽时队列持续增长）**：
    - `ThemeManager::commitScopeInternal()` 逆序扫描 `m_pendingOps` 去重时不再在遇到其他作用域的 `ApplyScope` 时提前停止，仅在遇到主题变更操作（`AddTheme`、`SetThemeSnapshot`、`SetThemeByName`、`ResetTheme`、`RemoveTheme`、`ClearThemes`）或同一作用域修订号不一致时停止；同作用域同修订号的重复显式请求直接返回 `queued = false`、`shortCircuited = true`，待执行的同修订号自动刷新则原地升级为 `ExplicitApply` + `EmitCommitCompleted` 并返回 `queued = true`。
    - 将触发本事务尝试记录（`m_attemptedScopesInTransaction`）与 `hasPendingWorkFor()` 检查的前序屏障收敛为 `hasPrecedingThemeMutation`（仅检测上述主题变更操作），避免无关作用域的待执行请求屏蔽当前作用域已经在本事务尝试并满足的记录。
    - 保留真实前序主题变更顺序（如 `[A, SetTheme(theme2), A]`）、作用域修订号变化、渲染器/特效注册表修订变化、新增子树绑定、单作用域持续失败保护、自动刷新升级为显式隐藏同步及已确认 `queued` 请求的 D-055 完成通知语义，未引入任何队列长度截断、循环次数硬编码或额外重入标志。
  - **D-050（P1 · 构造期间动态属性回调可释放正在构造的 `ThemeScope`）**：
    - `ThemeScope::ThemeScope(QWidget* root, Mode mode, const Theme& theme)` 收敛为纯成员初始化，不再在构造函数内注册 `scopeRegistry()`、绑定上下文、安装事件过滤器、写入 `_aw_themeScope`、同步子作用域 QSS 或重挂子树上下文。
    - 两个 `ThemeScope::create()` 重载共用私有工厂 `ThemeScope::createAndInitialize()`：先完成 `new ThemeScope(...)` 并立即建立 `QPointer<ThemeScope> created` 与 `QPointer<QWidget> rootGuard`，再调用 `initializeAfterConstruct(explicitContext)`。
    - `initializeAfterConstruct()` 入口先核对 `selfGuard` / `rootGuard` 存活与同根是否已被其他作用域占用；在 `rootGuard->setProperty("_aw_themeScope", ...)`、`syncDescendantInheritStyleSheets()`、`ThemeManager::rebindSubtreeContextsOnly()` 三个可触发同步回调的边界之后均立即校验 `selfGuard && rootGuard && !isDetached() && m_root.data() == rootGuard.data()`，一旦失效即中止初始化且不再访问成员，`createAndInitialize()` 返回 `nullptr`；末尾仅在无显式上下文、`Mode::Inherit` 且初始化回调期间未产生局部修改（`!m_hasPendingChanges && m_revision == 1`）时标记基线已提交。原有 `ChildRemoved` 递归移除防护、先脱离再解绑父子、按 `selfId` / 指针归属清理注册表与动态属性以及旧任务取消语义完整保留。
  - **D-052（P2 · `LegacyThemeProjection` 中 `Disable` 提前撤销 `Remove` 标记）**：
    - `LegacyThemeProjection::projectEffects()` 中 `EffectOperation::Disable` 改为 `if (removedIds.contains(id)) break; out.disableEffect(id);`，统一状态转换语义：
      - `Remove` → `Remove`：保持已移除（仍位于 `removedIds`，遍历结束后输出 `disableEffect` 屏蔽族规则）。
      - `Remove` → `Disable`：忽略 `Disable`，保持已移除。
      - `Remove` → `Patch`：忽略 `Patch`，保持已移除。
      - `Remove` → `Disable` → `Patch(enabled=true)`：依次忽略 `Disable` 与 `Patch`，保持已移除。
      - `Remove` → `Disable` → `Patch` → `Add`：忽略中间 `Disable` / `Patch`，仅由显式 `Add` 清除 `removedIds` 并以 `Add` 参数重新建立特效。
      - 无前置 `Remove` 时的独立 `Disable` 及 `Disable` → `Patch` 继续保持原有语义。
    - 在 `tests/tstthemeresolver.cpp::v2LegacyProjectionRemoveEffectClearRendererAndAutoDerivationStep()` 补充 `button:outline-icon`（`Remove -> Disable -> Patch(enabled=true)` 仍屏蔽 `sheen`）、`button:hover-icon`（`Remove -> Disable -> Patch -> Add` 以 `duration = 750` 重新启用）与同规则 `reorderDraft`（`Add -> Add -> Remove -> Disable -> Patch -> Add` 忽略中间项并将 `sheen` 置于声明顺序末尾）的纯非 GUI 断言。
- **重点路径静态推演结论**：
  - **D-048 多作用域共用 `commitCompleted` 队列逐步变化**：
    - *两作用域无绑定（复现场景）*：A、B 各改圆角（`rev = 2`），全局 `setTheme(T1)` 触发 `commitCompleted` 直连槽（`A->apply(); B->apply();`）。
      1. `setTheme(T1)` 完成通知：A 尚未尝试且 `rev 2 != 1` → 入队（`queued = true`）；B 尚未尝试且 `rev 2 != 1` → 入队（`queued = true`）；队列 `[A, B]`。
      2. 出队 A（剩余 `[B]`）：A 标记已提交并写入 `m_attempted[A](rev=2, globalRev=1)`，发射 `A->changed` 与 `commitCompleted` → 槽内 `A->apply()` 跳过 B、无前序主题变更且命中 `m_attempted[A]` 短路（`queued = false`）；`B->apply()` 在队列中找到 `B(rev=2, ExplicitApply)` 去重短路（`queued = false`）；队列仍为 `[B]`。
      3. 出队 B（剩余 `[]`）：B 标记已提交并写入 `m_attempted[B](rev=2, globalRev=1)`，发射 `B->changed` 与 `commitCompleted` → 槽内 `A->apply()` 命中 `m_attempted[A]` 短路，`B->apply()` 命中 `m_attempted[B]` 短路；队列 `[]`，事务结束清空 `m_attempted`。总通知 3 次，与 2 次 `queued = true` 一一对应。
    - *多作用域含正常绑定与持续失败绑定（A 正常、B 持续失败、C 正常）*：初始队列 `[A, B, C]` → 出队 A 后剩余 `[B, C]`（A 命中 `m_attempted[A]`，B/C 命中队列去重）→ 出队 B 后 B 将失败绑定记入 `m_attempted[B].failedBindings` 并发射含 `partialFailure = true` 的 `commitCompleted`，剩余 `[C]`（A 命中 `m_attempted[A]`，B 命中 `m_attempted[B]` 且 `hasUnattemptedScopeBindings == false` 短路，C 命中队列去重）→ 出队 C 后剩余 `[]`，全部短路并收敛；事务结束后主动调用 `B->apply()` 正常重试失败绑定。
    - *回调内新增修改或插入主题变更*：若在 B 的完成槽中修改 `A->setCornerRadius(24)`（`A.rev` 变为 `3`），`m_attempted[A].scopeRevision != 3`，A 正常入队新批次；若队列中存在 `SetTheme(T2)`，则 `SetTheme(T2)` 之后的 `A->apply()` 遇到主题变更屏障后按 FIFO 入队并在 `T2` 生效后执行。
  - **D-050 动态属性回调期间存活与注册归属**：
    - *首次创建 / 移除后重建*：构造函数仅初始化成员，构造完成并建立 `QPointer` 后进入 `initializeAfterConstruct()`；正常路径完成注册、事件过滤、属性写入、QSS 同步与上下文绑定并返回指针。
    - *初始化期间 `DynamicPropertyChange` 调用 `ThemeScope::remove(root)`*：`remove()` 通过已注册的 `scopeRegistry()` 找到已构造完整的对象，走 `detachFromRoot(DetachOrigin::Remove, true)` 并释放对象，`selfGuard` 与工厂 `created` 同步置空；`setProperty()` 返回后首条检查即命中 `!selfGuard` 并立即退出，无任何失效成员访问，工厂返回 `nullptr`。
    - *初始化期间 `DynamicPropertyChange` 移除并立即同根重建 `S2`*：`S1` 脱离并释放后 `S2` 写入自身注册表项与 `_aw_themeScope`；回到 `S1` 的 `initializeAfterConstruct()` 时 `selfGuard` 为空直接返回，不触碰 `root` 或 `scopeRegistry()`，`S2` 的注册与属性归属完全保留。
    - *初始化期间销毁根控件*：`root` 的 `destroyed` 信号与子对象析构将 `rootGuard`、`selfGuard` 同步置空，回调返回后立即中止并返回 `nullptr`。
- **Qt 5 / Qt 6 最终验证结果**（均基于本轮最终代码执行）：
  - **Qt 6.8.3（MSVC Debug，`cmake-build-debug-qt6`）**：
    - 非 GUI 构建与测试：`tstthemeresolver`、`tstthemecodec`、`tstthememanager` 编译链接通过（`exitCode: 0`）；CTest `^(tstthemeresolver|tstthemecodec|tstthememanager)$` **3/3 Passed**。
    - 受影响 GUI / 应用 / 插件目标（仅编译不运行）：`tstbuttontheme`、`tsteffecttheme`、`tststage4theme`、`tststage5theme`、`animatedwidgets-styleeditor`、`animatedwidgets-gallery` 全部编译链接通过（`exitCode: 0`）。
  - **Qt 5.15.2（MSVC Debug，`cmake-build-debug-qt5`）**：
    - 非 GUI 构建与测试：`tstthemeresolver`、`tstthemecodec`、`tstthememanager` 编译链接通过（`exitCode: 0`）；CTest `^(tstthemeresolver|tstthemecodec|tstthememanager)$` **3/3 Passed**。
    - 受影响 GUI / 应用 / 插件目标（仅编译不运行）：`tstbuttontheme`、`tsteffecttheme`、`tststage4theme`、`tststage5theme`、`animatedwidgets-styleeditor`、`animatedwidgets-gallery` 全部编译链接通过（`exitCode: 0`）。
  - **模块依赖边界与格式核对**：`AnimatedWidgetsStyle` 头文件及实现文件静态扫描未引入 `Qt::Widgets` / `QWidget` / `QApplication`；`git diff --check` 无空白或冲突标记错误。
- **待验证事项**：
  - D-048 多作用域共用直连槽的运行期队列交互、D-050 `DynamicPropertyChange` / `ChildRemoved` 同步事件回调下的控件生命周期以及独立 `demo/` 的实际编译运行，按项目 GUI 验证约定仅完成静态路径推演、纯数据层非 GUI 回归断言及双 Qt 编译验证，运行期 GUI 行为与独立 demo 构建记为待验证。

### S05 · 作用域、绑定与刷新（第三轮待复审交付）

- **阶段与状态**：S05 · 第三轮待修正（源码起始基线 `6b49b88`，D-048、D-050、D-052 仍开放）。
- **本轮修改范围**：
  - `include/animatedwidgets/theme/thememanager.h`、`src/animatedwidgets/theme/thememanager.cpp`（统一事务内作用域尝试记录与排队完成责任，修正 D-048、D-055，保持 D-051 跨上下文隐藏绑定同步）。
  - `include/animatedwidgets/theme/themescope.h`、`src/animatedwidgets/theme/themescope.cpp`（前置脱离状态并按移除/析构来源安全解绑父子与动态属性，修正 D-050；移除已被管理器事务记录取代的冗余校验失败字段）。
  - `src/animatedwidgets/style/internal/legacythemeprojection.cpp`（`Remove` 后接 `Patch` 忽略而非复活特效，修正 D-052）。
  - `include/animatedwidgets/theme/themebinding.h`、`src/animatedwidgets/theme/themebinding.cpp`（复用 `m_lastAppliedStyle` 区分从未解析与已写回默认派生状态，修正 D-054）。
  - `tests/tstthemeresolver.cpp`（在 `v2LegacyProjectionRemoveEffectClearRendererAndAutoDerivationStep()` 中补充 D-052 `Remove -> Patch`、`Remove -> Patch -> Add` 与同规则重排断言，以及 D-054 无主题空覆盖 `15 -> 0 -> 30` 步长差异断言；未新增或运行任何 GUI / 交互 / 离屏测试）。
- **D-048、D-050、D-052、D-054、D-055 逐项修正与源码依据**：
  - **D-048（P1 · 绑定持续失败时重入 `apply()` 无限循环）**：
    - `ThemeManager` 新增事务作用域尝试表 `m_attemptedScopesInTransaction`（键为 `const ThemeScope*`，值 `ScopeAttemptRecord` 通过 `QPointer<ThemeScope>` 防地址复用，记录 `scopeRevision`、`globalRevision`、`rendererRegistryRevision`、`effectRegistryRevision`、`explicitApply`、`validationFailed`、`partialFailure`、`failedCount` 与本轮已尝试仍失败的 `failedBindings`），在 `runTopLevelOperation()` 入口与退出时清空。
    - `executeApplyScope()` 在发射 `scope->emitChanged()` 与 `commitCompleted(report)` **之前**写入 `m_attemptedScopesInTransaction`（涵盖校验失败、短路、成功及存在持续失败绑定的提交）。
    - `commitScopeInternal()` 在 `m_inTransaction == true` 且无前序状态变更操作时，对照 `m_attemptedScopesInTransaction` 与 `hasUnattemptedScopeBindings()`：若版本、主题修订、渲染器与特效注册表修订均未变化，且触发级别已覆盖且子树无新增脏/未尝试失败绑定，则直接返回 `queued = false`、`shortCircuited = true` 并保留 `ok` / `partialFailure` / `failedCount`，不再入队。
    - 事务结束后 `m_attemptedScopesInTransaction` 清空，用户主动再次 `apply()` 正常重试失败绑定；回调中若修改作用域配置、切换主题、更新注册表、新增子树绑定或将自动刷新升级为显式隐藏同步，均正常入队并保持 FIFO 顺序。
  - **D-055（P2 · 已返回 `queued` 的请求丢失 `commitCompleted` 完成报告）**：
    - 在 `ThemeManager` 中以显式枚举 `ScopeCommitTrigger`（`AutoFlush` / `ExplicitApply`）、`ScopeCompletionMode`（`CallerReadsReturn` / `EmitCommitCompleted`）与请求结构 `ScopeCommitRequest` 明确完成通知责任，消除连续布尔参数；`PendingOperation` 保存 `scopeRevision`、`scopeTrigger` 与 `completion`。
    - 建立统一不变量：只要 `apply()` 向调用方返回 `queued = true`，对应操作即持有 `EmitCommitCompleted` 责任，直至由最终负责的管理器恰好发射一次 `commitCompleted`（或该管理器自身销毁）：
      - **路径一（跨管理器转交 A → 空闲/忙碌 B）**：`executeApplyScope()` 在校验前或 QSS 同步后发现 `activeCtx != &m_context` 时不发射本端通知，而是携带原 `request.completion` 转交 `activeCtx->themeManager().commitScopeInternal(forwarded)`；空闲 B 在 `runTopLevelOperation()` 中按 `op.completion == EmitCommitCompleted` 传入完成责任，校验失败、上下文上限、作用域脱离、短路或正常应用均由 B 发射且仅发射一次 `commitCompleted`；若 B 正在执行事务，转交请求保留 `EmitCommitCompleted` 入队 B 的 `m_pendingOps`，待 B 排空时负责通知；若目标上下文缺失或正在销毁，则由当前管理器发射失败报告。
      - **路径二（同一次事务连续两次调用同一作用域 `apply()`）**：`commitScopeInternal()` 接收直调重入请求时逆序扫描尾部队列（遇主题变更或其他作用域 `ApplyScope` 即停以维护 FIFO），若已有相同作用域且相同 `scopeRevision` 的显式排队请求，则第二次直接返回 `queued = false`、`shortCircuited = true` 不重复入队；若已有自动刷新排队请求则原地升级为 `ExplicitApply` + `EmitCommitCompleted` 并返回 `queued = true`。
      - **出队短路与 D-048 防循环协同**：若已确认排队的请求在出队时因前序操作或作用域脱离而短路，`executeApplyScope()` 仍通过 `finishWithoutApply()` 发射一次 `commitCompleted(shortCircuit)`，同时先记录 `m_attemptedScopesInTransaction`，从而直连槽再次 `apply()` 在接收阶段即被 D-048 短路，不会重新入队形成循环。
  - **D-050（P1 · `ThemeScope::remove()` 解除 QObject 父子关系时的重入窗口）**：
    - `ThemeScope::detachFromRoot(DetachOrigin origin, bool notifySubtree)` 在调用任何可同步派发事件的 Qt API 之前先原子建立脱离状态：`m_detached = true`、`m_removing = true`、`cancelPendingFlush()`、按指针归属移除 `scopeRegistry()`、清空 `m_root`、向 `m_explicitManager` 注销并交换 `m_nativeStyleSheetController` 至局部对象。
    - `ThemeScope::find(const QWidget* root)` 在局部注册表与 `_aw_themeScope` 动态属性回退两条路径均过滤 `isDetached()` 对象，确保脱离开始瞬间嵌套 `remove(root)` 幂等返回且不会命中原对象。
    - `DetachOrigin::Remove`（由 `ThemeScope::remove()` 调用）在 `setParent(nullptr)` 前先移除事件过滤器并按 `selfId` 匹配清除 `_aw_themeScope`，避免 `ChildRemoved` 回调显式删除旧作用域后再调用 `find(root)` 触碰悬空属性；若 `DynamicPropertyChange` 销毁了 `root`，`QPointer<ThemeScope> selfGuard` 立即感知并跳过 `setParent(nullptr)` 与后续析构。`DetachOrigin::Destructor`（直接 `delete scope`）先 `setParent(nullptr)` 再清理属性，防止析构期间 `DynamicPropertyChange` 销毁 `root` 引发二次析构；`m_root` 的 `destroyed` 回调与属性清理均核对当前指针归属，避免覆盖同根重建的新作用域。
  - **D-052（P2 · `LegacyThemeProjection` 中 `Remove` 后接 `Patch` 复活特效）**：
    - `LegacyThemeProjection::projectEffects()` 在 `EffectOperation::Patch` 分支中先检查 `if (removedIds.contains(id)) break;`，保留 `Remove` 屏蔽语义直至显式 `EffectOperation::Add`（与旧 `StyleResolver` 对不存在特效忽略 `Patch` 一致）。
    - 在 `tests/tstthemeresolver.cpp::v2LegacyProjectionRemoveEffectClearRendererAndAutoDerivationStep()` 补充断言：`button:outline`（`Remove -> Patch`）继续屏蔽族 `sheen` 且保留继承 `spotlight`；`button:hover`（`Remove -> Patch -> Add`）忽略中间 `Patch` 的 `duration = 900` 并按 `Add` 的 `duration = 700` 重新启用；同规则 `reorderDraft`（`Add -> Add -> Remove -> Patch -> Add`）忽略 `Patch` 且将重新添加的 `sheen` 置于声明顺序末尾。
  - **D-054（P2 · 清除最后一项实例覆盖后再修改 `darkerStep` 仍读取旧步长）**：
    - `ThemeBinding` 复用既有 `m_lastAppliedStyle` 增加辅助方法 `hasAppliedResolvedSnapshot()`（检查 `statePlan != nullptr || !baseProperties.isEmpty() || !states.isEmpty()`），无需引入额外状态标志即可区分“从未解析的全新无主题控件”与“曾写回默认派生值的无主题控件”。
    - `ThemeBinding::setAutoDerivation()` 在 `m_hasAppliedStyle || hasAppliedResolvedSnapshot()` 为真时设置 `m_explicitRestoreRequested = true` 并执行 `syncNow(true)`，使“无主题 FilledButton → 设置圆角覆盖 → 清除最后一项圆角覆盖 → `setDarkerStep(0)` → `setDarkerStep(30)`”与反向顺序均按最新步长刷新派生状态填充，同时保持未解析控件构造默认值、显式状态色及主题推导系数优先级不变。
- **重点路径静态推演结论**：
  - **持续绑定失败下直连 `apply()`**：首次 `executeApplyScope()` 将失败绑定记录于 `m_attemptedScopesInTransaction` 后发射 `changed` / `commitCompleted` → 直连槽调用 `scope->apply()` 在 `commitScopeInternal()` 命中同事务未变化记录并立即返回 `queued = false`、`shortCircuited = true`、`partialFailure = true` → 事务结束清空记录，后续用户主动 `apply()` 可正常重试。
  - **`ChildRemoved` 回调递归 `remove()` / 同根重建 / 销毁根控件**：`m_detached`、注册表清理与 `_aw_themeScope` 清除均先于 `setParent(nullptr)`；递归 `remove(root)` 查得 `nullptr` 幂等返回；同根 `create(root)` 注册新指针且不被旧实例清理误删；销毁 `root` 或旧作用域由 `QPointer` 守卫且不再访问失效成员。
  - **跨管理器转交后校验失败与忙碌目标**：A 排空 `EmitCommitCompleted` 请求并转交空闲 B 时，B 经 `runTopLevelOperation()` 保持 `EmitCommitCompleted`，B 校验失败时仅由 B 发射一次 `commitCompleted`；转交至忙碌 B 时入队 B 并在 B 排空时发射一次 `commitCompleted`。
  - **同事务连续两次 `apply()`**：首次入队返回 `queued = true`；第二次命中队列尾部去重直接返回 `queued = false`、`shortCircuited = true`；若其间修改了配置导致两次均入队，第二次出队短路时仍通过 `finishWithoutApply()` 发射 `commitCompleted` 且不触发 D-048 循环。
  - **无主题清除最后覆盖后动态改步长**：清除最后圆角覆盖后 `m_lastAppliedStyle.statePlan != nullptr`，后续 `setDarkerStep(0)` 与 `setDarkerStep(30)` 均触发 `syncNow(true)` 刷新派生状态槽；从未解析的新建按钮仍保持 `hasAppliedResolvedSnapshot() == false`，不提前写死状态槽。
- **Qt 5 / Qt 6 最终验证结果**（均基于本轮最终代码执行）：
  - **Qt 6.8.3（MSVC Debug，`cmake-build-debug-qt6`）**：
    - 非 GUI 构建与测试：`tstthemeresolver`、`tstthemecodec`、`tstthememanager` 编译链接通过（`exitCode: 0`）；CTest `^(tstthemeresolver|tstthemecodec|tstthememanager)$` **3/3 Passed**。
    - 受影响 GUI / 应用 / 插件目标（仅编译不运行）：`tstbuttontheme`、`tsteffecttheme`、`tststage4theme`、`tststage5theme`、`animatedwidgets-styleeditor`、`animatedwidgets-gallery` 全部编译链接通过（`exitCode: 0`）。
  - **Qt 5.15.2（MSVC Debug，`cmake-build-debug-qt5`）**：
    - 非 GUI 构建与测试：`tstthemeresolver`、`tstthemecodec`、`tstthememanager` 编译链接通过（`exitCode: 0`）；CTest `^(tstthemeresolver|tstthemecodec|tstthememanager)$` **3/3 Passed**。
    - 受影响 GUI / 应用 / 插件目标（仅编译不运行）：`tstbuttontheme`、`tsteffecttheme`、`tststage4theme`、`tststage5theme`、`animatedwidgets-styleeditor`、`animatedwidgets-gallery` 全部编译链接通过（`exitCode: 0`）。
  - **模块依赖边界与格式核对**：`AnimatedWidgetsStyle` 头文件及实现文件静态扫描未引入 `Qt::Widgets` / `QWidget` / `QApplication`；`git diff --check` 无空白或冲突标记错误。
- **待验证事项**：
  - D-048、D-050、D-054、D-055 涉及的 `QWidget` 事件过滤器（`ChildRemoved` / `DynamicPropertyChange`）、直连信号回调重入、跨上下文 `ThemeScope` 同步与按钮运行期 `setDarkerStep()` 状态刷新，按项目 GUI 验证约定仅完成静态路径推演、纯数据层非 GUI 回归断言及双 Qt 编译验证，运行期 GUI 行为记为待验证；独立 `demo/` 无既有构建配置，保持前序静态核对范围。

### S05 · 作用域、绑定与刷新（第二轮待复审交付）

- **阶段与状态**：S05 · 第二轮待修正（源码基线 `6b49b88`，D-048、D-050、D-052、D-054、D-055 仍开放）。
- **本轮修改范围**：
  - `include/animatedwidgets/theme/themescope.h`、`src/animatedwidgets/theme/themescope.cpp`（修正 D-048、D-049、D-050）。
  - `include/animatedwidgets/theme/thememanager.h`、`src/animatedwidgets/theme/thememanager.cpp`（修正 D-048、D-051）。
  - `src/animatedwidgets/style/widgetstyledata.cpp`、`src/animatedwidgets/style/internal/legacythemeprojection.cpp`（修正 D-052、D-053）。
  - `include/animatedwidgets/theme/themebinding.h`、`src/animatedwidgets/theme/themebinding.cpp`、`src/animatedwidgets/buttons/animatedbuttonbase.cpp`（修正 D-054）。
  - `tests/CMakeLists.txt`、`tests/tstthemeresolver.cpp`（补充 D-052、D-053 投影到 `StyleResolverV2` 解析及 D-054 `AutoDerivationConfig` 步长切换的纯非 GUI 回归用例，无新增或运行任何 GUI / 交互 / 离屏测试）。
- **D-048 至 D-054 逐项修正与源码依据**：
  - **D-048（P1 · 无变化重入 `apply()` 事务无限循环）**：
    - `ThemeScope` 新增已提交批次状态 `m_committedRevision`、`m_committedHiddenSynced` 与校验失败记录 `m_lastFailedValidationRevision` / `m_lastFailedSchemaRevision` / `m_hasFailedValidation`，并提供 `markCommitted()`、`markValidationFailed()`、`hasFailedValidationFor()`、`hasPendingWorkFor(ThemeContext*, bool explicitApply)`；纯 `Inherit` 且无显式上下文的新建作用域在构造完成时初始化为当前版本已满足状态。
    - `ThemeManager::commitScopeInternal()` 在 `m_inTransaction == true` 且队列前序不含主题/作用域变更操作时，先检查是否存在重复校验失败或 `!scope->hasPendingWorkFor(&m_context, explicitApply)`；已满足的重入请求直接返回 `shortCircuited = true` 且不入队、不发射信号。
    - `ThemeManager::executeApplyScope()` 在无脏/失败绑定、无新批次（`revision == committedRevision`）且不需要从自动延迟升级为显式隐藏同步时直接短路返回，不重复发射 `changed()` 与 `commitCompleted()`；对存在实际工作或新批次的提交，在同步绑定完成后、发射 `changed()` / `commitCompleted()` **之前**调用 `scope->markCommitted(targetRevision, allHiddenSynced)`，确保直连槽中无修改的二次 `apply()` 立即短路，同时保留自动提交升级为显式隐藏同步（`!committedHiddenSynced`）、前序队列有 `setTheme` 变更以及回调内修改配置产生新批次时的 FIFO 行为。
  - **D-049（P1 · 同根切换上下文后返回悬空指针）**：
    - `ThemeScope::create(QWidget* root, ThemeContext* explicitContext)` 在调用 `existing->setExplicitContext(explicitContext)` 前捕获 `QPointer<ThemeScope> existingGuard(existing)`，回调返回后核对 `existingGuard && !existingGuard->isDetached() && existingGuard->rootWidget() == root`，若 `changed()` 槽移除了原作用域则返回 `nullptr`；同步加固 `create(root, theme, explicitContext)` 及两处 `new ThemeScope(...)` 返回路径和构造函数在 `syncDescendantInheritStyleSheets()` 之后的存活检查。
  - **D-050（P1 · 移除作用域时根控件销毁导致重复释放）**：
    - `ThemeScope::remove(QWidget* root)` 先以 `QPointer<ThemeScope> existingGuard(find(root))` 捕获目标，在执行任何可能触发同步回调的清理前先调用 `existingGuard->setParent(nullptr)` 解除根控件父子所有权，再执行 `detachFromRoot(true)`，返回后仅在 `existingGuard` 仍存活时执行 `delete`；`~ThemeScope()` 入口在 `!m_rootDestroyed && parent()` 时同样先 `setParent(nullptr)`。
    - `ThemeScope::detachFromRoot(bool notifySubtree)` 增加幂等状态 `m_detached`，先完成状态置位、`cancelPendingFlush()`、移除注册表项与管理器注册，并将 `m_nativeStyleSheetController` 交换至局部 `QScopedPointer`；随后仅通过 `QPointer<QWidget> rootGuard` 与局部变量执行 `removeEventFilter()`、清除 `_aw_themeScope` 动态属性、QSS 释放、子作用域样式表同步与子树拓扑通知，回调后不再访问失效成员，也不存在重入或根控件销毁导致的二次释放。
  - **D-051（P2 · 排队后切换上下文丢失隐藏绑定同步）**：
    - `ThemeManager::executeApplyScope()` 在校验前以及 `syncSelfAndDescendantStyleSheets()` 返回后两次核对 `scope->context()`。当作用域已切换至其他上下文 `activeCtx != &m_context` 时，不再使用旧上下文的 schema 校验或短路丢弃，而是转发至 `activeCtx->themeManager().commitScopeInternal(scope.data(), explicitApply, hopCount + 1)`，在当前管理器上按其 schema 校验并保留 `explicitApply` / `HiddenBindingPolicy::SyncHidden` 语义；引入转发上限 `kMaxScopeContextHops = 4` 防止对抗性上下文乒乓并报告明确 `context` 字段诊断。
  - **D-052（P2 · V1 变体移除特效语义在投影中丢失）**：
    - `LegacyThemeProjection::projectEffects()` 在处理 `EffectOperation::Remove` 时先从局部 `out` 移除（保留同规则内先 `remove` 后 `add` 移至声明序列末尾的顺序语义），并记录未再添加的 `removedIds`；遍历结束后对仍在 `removedIds` 中的特效调用 `out.disableEffect(id)`，使变体规则在 `StyleResolverV2` 中准确屏蔽来自族规则的继承特效，同时不影响其他未移除该特效的变体。
  - **D-053（P2 · V1 显式 `clearRenderer()` 被当作未配置）**：
    - `WidgetStyleData::setRenderer()` 改为直接保存 `renderer.detachedCopy()`（包括显式 `RendererRef::none()`），将“显式指定默认渲染器”与“未配置/恢复继承（`clearRenderer()`）”明确区分。
    - `LegacyThemeProjection::projectRenderer()` 对 `renderer.isClear()` 显式写入 `out.setRenderer(RendererRef::none())`，使 `button:filled` 的 `clearRenderer()` 在 `StyleResolverV2` 中屏蔽 `button` 族渲染器并恢复默认渲染器，未配置时继续向上继承。
    - 在 `tests/tstthemeresolver.cpp` 新增 `v2LegacyProjectionRemoveEffectClearRendererAndAutoDerivationStep()`，纯非 GUI 验证 D-052（变体移除、其他变体继承、同规则先移除再添加顺序）与 D-053（`clearRenderer()` 屏蔽族渲染器、未配置继续继承）。
  - **D-054（P2 · 运行时 `setDarkerStep()` 后重新解析沿用旧步长）**：
    - `ThemeBinding` 新增 `setAutoDerivation(const AutoDerivationConfig& config)`：当配置变化时更新 `m_spec.autoDerivation`、递增 `m_mutationCounter` 并标记 `markLocalDirty()`；若已应用样式（`m_hasAppliedStyle == true`）则立即执行 `syncNow(true)` 刷新派生状态槽（`StyleDiffV2` 已按 `prevPlan.autoDerivation != nextPlan.autoDerivation` 标记 `statePlanChanged` 与 `Fill` 类别）。
    - `AnimatedButtonBase::setDarkerStep(int step)` 在步长实际变化时通过 `QPointer<AnimatedButtonBase>` 保护同步调用 `d->m_themeBinding->setAutoDerivation(AutoDerivationConfig::forButton(d->m_darkerStep))`，随后刷新按钮状态；显式状态色及主题推导系数继续优先于 `autoDerivation`。在 `v2LegacyProjectionRemoveEffectClearRendererAndAutoDerivationStep()` 中补充步长 `15 -> 0 -> 30` 的 `StyleDiffV2` 失效及显式状态色/主题系数优先级回归断言。
- **Qt 5 / Qt 6 最终验证结果**（均基于本轮最终代码执行）：
  - **Qt 6.8.3（MSVC Debug，`cmake-build-debug-qt6`）**：
    - 非 GUI 构建与测试：`tstthemeresolver`、`tstthemecodec`、`tstthememanager` 编译链接通过（`exitCode: 0`）；CTest `^(tstthemeresolver|tstthemecodec|tstthememanager)$` **3/3 Passed**。
    - 受影响 GUI / 应用 / 插件目标（仅编译不运行）：`tstbuttontheme`、`tsteffecttheme`、`tststage4theme`、`tststage5theme`（含 `tststage5plugin` 与全部 12 个分类插件）、`animatedwidgets-styleeditor`、`animatedwidgets-gallery` 全部编译链接通过（`exitCode: 0`）。
  - **Qt 5.15.2（MSVC Debug，`cmake-build-debug-qt5`）**：
    - 非 GUI 构建与测试：`tstthemeresolver`、`tstthemecodec`、`tstthememanager` 编译链接通过（`exitCode: 0`）；CTest `^(tstthemeresolver|tstthemecodec|tstthememanager)$` **3/3 Passed**。
    - 受影响 GUI / 应用 / 插件目标（仅编译不运行）：`tstbuttontheme`、`tsteffecttheme`、`tststage4theme`、`tststage5theme`（含 `tststage5plugin` 与全部 12 个分类插件）、`animatedwidgets-styleeditor`、`animatedwidgets-gallery` 全部编译链接通过（`exitCode: 0`）。
- **待验证事项**：
  - D-048、D-049、D-050、D-051 及 D-054 涉及的 QWidget / 信号直连回调重入、根控件销毁、跨上下文隐藏同步与按钮控件运行期状态刷新，按项目 GUI 验证约定仅完成静态路径推演、纯数据层非 GUI 断言及双 Qt 编译验证，运行期 GUI 行为记为待验证；独立 `demo/` 无既有构建树，沿用第一轮静态核对结果。

### S05 · 作用域、绑定与刷新（待复审交付）

- **阶段与状态**：S05 · 第一轮待修正（起始提交基线 `6b49b88`，D-048 至 D-054）。
- **新增与修改范围**：
  - 新增（2）：`src/animatedwidgets/style/internal/legacythemeprojection.h`、`src/animatedwidgets/style/internal/legacythemeprojection.cpp`（过渡期纯数据投影器，将携带 V1 `LegacyThemePayload` 的不可变 `ThemeSnapshot` 投影为带弱引用缓存的 V2 `ThemeSnapshotPtr`，不引入 `Qt::Widgets` 依赖，随 V1 载荷在 S10 统一删除）。
  - 修改（61 个已跟踪文件 + 2 个独立 `demo/` 文件同步）：
    - 构建与基础数据：`CMakeLists.txt`、`include/animatedwidgets/style/rendererref.h`、`src/animatedwidgets/style/rendererref.cpp`（补充 `isNone()` / `isRuntimeHandle()` / `isTypeLookup()` 谓词）、`src/animatedwidgets/style/glassstyle.cpp`（支持过渡期 `enabled=false` 预置玻璃参数保留，同时保持 `disable<GlassStyle>()` 整体重置语义）。
    - 主题核心层：`include/animatedwidgets/theme/themescope.h`、`src/animatedwidgets/theme/themescope.cpp`、`include/animatedwidgets/theme/themebinding.h`、`src/animatedwidgets/theme/themebinding.cpp`、`include/animatedwidgets/theme/thememanager.h`、`src/animatedwidgets/theme/thememanager.cpp`、`include/animatedwidgets/theme/rendererregistry.h`、`src/animatedwidgets/theme/rendererregistry.cpp`、`src/animatedwidgets/theme/internal/pipelineeffectsync.h`、`src/animatedwidgets/theme/internal/pipelineeffectsync.cpp`。
    - 特效与全量已接入控件适配器：`src/animatedwidgets/effects/surfaceeffects.cpp`；按钮族 9 组头/实现文件（`animatedbuttonbase`、`filledbutton`、`fillediconbutton`、`outlinebutton`、`outlineiconbutton`、`borderedbutton`、`borderediconbutton`、`hoverbutton`、`hovericonbutton`）；阴影/卡片/弹出 3 组头/实现文件（`shadowwidget`、`cardbox`、`popupmenu`）；输入与下拉（`inputthemesync.h/.cpp`、`lineedit.cpp`、`multilineinputappearance.h/.cpp`、`combobox.cpp`）；其余已接入控件（`tagwidget.cpp`、`switch.cpp`、`scrollbar.cpp`、`progressbar2.cpp`、`sliderthemesync.h/.cpp`、`slider2.cpp`、`rangeslider.cpp`）。
    - 编辑器与独立示例：`styleeditor/preview/stylepreviewcanvas.cpp`、`styleeditor/themes/stylethememanager.cpp`；独立参考示例 `demo/01_buttons.cpp`、`demo/10_containers.cpp`。
    - 测试：`tests/tstthemeresolver.cpp`、`tests/tstthememanager.cpp`（新增纯非 GUI 回归用例）；`tests/tstbuttontheme.cpp`、`tests/tsteffecttheme.cpp`、`tests/tststage4theme.cpp`、`tests/tststage5theme.cpp`（仅做 S05 公开 API 切换与编译适配，未新增或运行任何 GUI/交互/离屏测试）。
- **公开 API 切换与旧接口调用点清理**：
  - `ThemeScope` 切换为唯一公开签名：`create(QWidget*, ThemeContext* = nullptr)`、`create(QWidget*, const Theme&, ThemeContext* = nullptr)`、`find(const QWidget*)`、`remove(QWidget*)`、`setExplicitContext(ThemeContext*)`、`apply()`，并提供直接公共属性 Setter、`Inherit` 单项恢复、`hover()/pressed()/checked()/disabled()/focus()/selected()/readOnly()/error()` 状态代理（`ThemeScopeGlobalStateProxy`）以及 `add()/disable()/remove()/contains()/clear()`；移除退出接口 `ensure()`、`updatePatch()`、`updatePatchFor()`、`clearPatch()`、`clearPatchFor()`、`setCustomizer()`、`fixedPatch()`、`themePatches()`、`setMode()`、`setTheme()`、`clearTheme()`。
  - `ThemeBinding` 与 `IThemeStyleAdapter` 主路径切换至 `StyleResolverV2`、`ThemeWidgetDefaults`、`ResolvedStyleV2`、`StyleDiffV2`、`StyleApplyOptions` 与 `WidgetThemeSpec`；`RendererRegistry` 全部 9 组 `create*Renderer()` 切至 `RendererRef`；`SurfaceEffects` 与 `PipelineEffectSync` 彻底移除对 `GlassPatch` 的运行期依赖，改用 `GlassFieldOverrides` / `ShadowFieldOverrides` 维护单字段实例锁定与恢复。
  - 全仓库静态检索确认 `include/`、`src/`、`styleeditor/`、`plugins/`、`examples/`、`tests/` 及 `demo/` 中已无任何 `ThemeScope::ensure`、`updatePatch`、`clearPatch`、`setCustomizer`、`notifyScopeChanged` 或 `RendererRegistry` 消费 `RendererSpec` 的残留调用点；`AnimatedWidgetsStyle` 保持零 `Qt::Widgets` / `QWidget` 依赖。旧版 `StyleRulePatch`、`ThemePatch`、`ThemeTokens`、`GlassPatch`、`RendererSpec` 及 V1 `ThemeCodec` 按 S00.2 计划保留至 S10 统一删除。
- **D-003、D-005、D-008 解决方式及源码依据**：
  - **D-003（实例覆盖清除后立即恢复，含未应用主题前恢复默认值）**：
    - `ThemeBinding` 在构造时通过 `IThemeStyleAdapter::captureThemeDefaults()` 捕获只读的构造默认值 `m_defaults`，后续业务 Setter 与主题同步均不修改 `m_defaults`；各控件 Setter 均通过 `!m_themeBinding->isApplying()` 防止内部主题同步误写为实例覆盖。
    - `ThemeBinding::editExplicitOverrides(..., true)`、`editExplicitGlassOverrides(..., true)`、`editExplicitShadowOverrides(..., true)` 及 `resetExplicitOverrides()`（`src/animatedwidgets/theme/themebinding.cpp`）设置 `m_explicitRestoreRequested = true` 并调用 `syncNow(true)`。当 `syncNow()` 处于无全局主题、无局部作用域且从未应用过样式的状态时，若 `m_explicitRestoreRequested` 为真则绕过未着色提前返回，走完整 `StyleResolverV2::resolve()`（基底为 `m_defaults`，叠加剩余未清除的显式覆盖）并立即写回控件，确保清除单项或全部覆盖后立即恢复下层解析值或控件构造默认值，同时保留未清除的其他显式覆盖。
    - 输入与下拉控件（`LineEdit`、`MultilineInputAppearance`、`ComboBox`）原生使用 `StyleState::Focus` / `StyleState::Error`，`ShadowWidget` 完整承接 `ResolvedShadowV2` 的浮点半径、偏移与 `Qt::Edges` 并按 D-040 要求在调用 `DropShadowEffect` Setter 期间对宿主与阴影实例均加 `QPointer` 存活守卫。
  - **D-005（作用域嵌套、重挂父节点、同根复用与上下文切换）**：
    - `ThemeScope::create(root, explicitContext)` 对同一 `root` 复用唯一实例并保留已有 `Mode`、替换主题与局部配置，仅在显式传入不同非空 `explicitContext` 时切换上下文并重绑子树；`create(root, theme, explicitContext)` 复用已有实例并切换为 `Mode::Replace` 更新独立基底主题，同时保留局部稀疏配置。
    - `ThemeScope::find(root)` 仅查直接作用域；`ThemeScope::remove(root)` 先立即将作用域从全局表与 `_aw_themeScope` 属性摘除并取消待处理刷新，再释放本地 QSS 并触发子树拓扑重算，保留嵌套子作用域自身规则。
    - `ThemeBinding::syncNow()` 沿祖先链收集同上下文有效 `ThemeScope` 并由 `StyleResolverV2` 按最近 `Replace` 截断外层全局主题与外层作用域，内部 `Inherit` 作用域自动继承该 `Replace` 基底与局部覆盖；`ThemeScope::eventFilter()` 监听 `QEvent::ParentChange`，重挂父节点后同步刷新样式表与子树绑定上下文及作用域链。
  - **D-008（合并刷新、显式 `apply()` 与统一发布事务）**：
    - `ThemeScope` 的全部稀疏 Setter 与 `add()/disable()/remove()/clear()` 立即更新内部 `m_patch`、失效 `m_patchSnapshot`、递增修订号树（供 `ensureCurrent()` 同步读取最新值），并通过带单调令牌 `m_flushToken` 的 `QTimer::singleShot(0)` 将同轮连续修改合并为一次有效子树刷新；`apply()`、`remove()`、`detachFromRoot()` 及容器销毁均通过 `cancelPendingFlush()` 递增 `m_flushToken` 立即作废已排队任务。
    - `ThemeManager` 新增 `HiddenBindingPolicy { DeferHidden, SyncHidden }` 与 `ThemeCommitOptions` 结构（消除 `commitTargets()` 连续匿名 `bool` 参数），并新增 `PendingOperation::Kind::ApplyScope` 与 `commitScope(ThemeScope*, bool explicitApply)`，使作用域自动刷新与显式 `apply()` 共用 S04 的单一 FIFO 发布事务队列，避免形成两套嵌套事务。
    - 自动合并刷新采用 `HiddenBindingPolicy::DeferHidden`（允许延迟隐藏控件）；显式 `apply()` 先作废待执行定时刷新，再以 `HiddenBindingPolicy::SyncHidden` 同步提交全部受影响的可见及隐藏绑定并返回 `ThemeCommitReport`，提交后隐藏控件样式立即可读；事务期间重入调用 `apply()` 入队并立即返回 `queued = true` 报告，待当前事务完成后按 FIFO 顺序出队并重新校验作用域存活与最新快照。
- **验收场景核对（20 项）**：
  - 纯数据/非 GUI 已运行验证覆盖：场景 5（多层 `Inherit` 逐层继承）、6（`Replace` 截断外层主题与作用域）、7（`Replace` 内嵌 `Inherit` 继承独立基底）、8/9（实例覆盖优先、单项/全量清除恢复下层及未着色默认值的数据路径）、16（同名独立预览与全局主题隔离）、18（特效按类型整体覆盖、预置禁用玻璃参数保留与清除恢复）、19（S02 组合状态与角色优先级按需解析）、20（S03 静态特效与稳定顺序），以及 `RendererRef` 注册表查找与 `commitScope(nullptr)` 防御，均已纳入 `tstthemeresolver` 与 `tstthememanager` 非 GUI 回归并在双 Qt 下实测通过。
  - GUI / QWidget 运行期交互场景（场景 1–4 同根复用/更新基底/保留模式/上下文切换、8–9 控件级构造默认值恢复、10–15 合并定时刷新/提前 `apply()` 作废队列/隐藏绑定同步可读/重入 `apply()` 排队/移除销毁取消刷新/重挂父节点、17 绑定失败与重试）：已通过源码实现核对、静态生命周期/重入推演及 4 个 GUI 测试目标双 Qt 编译链接验证；按项目 GUI 验证约定未运行 GUI/离屏测试，运行期行为列为待验证。
- **Qt 5 / Qt 6 最终验证结果**（均基于最终代码版本执行）：
  - **Qt 6.8.3（MSVC Debug，`cmake-build-debug-qt6`）**：
    - 非 GUI 构建与测试：`tstthemeresolver`、`tstthemecodec`、`tstthememanager` 编译链接通过（`exitCode: 0`）；CTest `^(tstthemeresolver|tstthemecodec|tstthememanager)$` **3/3 Passed**。
    - 受影响 GUI / 应用 / 插件目标（仅编译不运行）：`tstbuttontheme`、`tsteffecttheme`、`tststage4theme`、`tststage5theme`（含 `tststage5plugin` 与全部 12 个分类插件）、`animatedwidgets-styleeditor`、`animatedwidgets-gallery` 全部编译链接通过（`exitCode: 0`）。
  - **Qt 5.15.2（MSVC Debug，`cmake-build-debug-qt5`）**：
    - 非 GUI 构建与测试：`tstthemeresolver`、`tstthemecodec`、`tstthememanager` 编译链接通过（`exitCode: 0`）；CTest `^(tstthemeresolver|tstthemecodec|tstthememanager)$` **3/3 Passed**。
    - 受影响 GUI / 应用 / 插件目标（仅编译不运行）：`tstbuttontheme`、`tsteffecttheme`、`tststage4theme`、`tststage5theme`（含 `tststage5plugin` 与全部 12 个分类插件）、`animatedwidgets-styleeditor`、`animatedwidgets-gallery` 全部编译链接通过（`exitCode: 0`）。
- **待验证事项与后续阶段衔接**：
  - **待验证**：4 个 `QTEST_MAIN` 主题 GUI 测试（`tstbuttontheme`、`tsteffecttheme`、`tststage4theme`、`tststage5theme`）及上述 QWidget 级作用域合并刷新、重入 `apply()`、隐藏绑定即时同步、父子重挂与控件级 D-003 恢复的运行期行为，按项目规则未执行 GUI/离屏测试，待显式授权后运行验证；独立 `demo/` 未纳入根构建且无既有构建目录，已完成语法与接口同步静态核对，独立构建记为待验证。
  - **留给后续阶段**：S06–S08 将逐控件族补齐强类型 `WidgetStyle` 与完整状态/派生/语义映射，移除对 `LegacyThemeProjection` 的依赖；S09 新增 `ThemeBinding::attach()` 与通用自定义控件/渲染器扩展；S10 实现完整 JSON V2 编解码并统一删除 `LegacyThemeProjection`、`StyleRulePatch`、`ThemePatch`、`ThemeTokens`、`GlassPatch`、`RendererSpec` 及 V1 `ThemeCodec`；S11 完成 StyleEditor 与独立 `demo/` 的全面新版 API 升级。

### S04 · 主题注册、发布与上下文隔离（第三轮待复审交付）

- **阶段与状态**：S04 · [已通过](#s04-第三轮结论)。以下保留第三轮交付记录。
- **本轮修改范围**：
  - `styleeditor/preview/stylepreviewcanvas.h`、`styleeditor/preview/stylepreviewcanvas.cpp`（修正 D-047）。
  - `src/animatedwidgets/style/themecodec.cpp`（修正 D-045）。
  - `tests/tstthemecodec.cpp`（补充 D-045 两类带旧载荷场景的最小非 GUI 回归测试，覆盖对象和字节两个入口，无新增或运行任何 GUI / 交互 / 离屏测试）。
- **D-047 与 D-045 修正说明及源码依据**：
  - **D-047（P1 · 策略回调后的生命周期与过期写入保护）**：
    - `styleeditor/preview/stylepreviewcanvas.h` 新增私有状态 `enum class ScopeSyncState { Synced, Superseded, Destroyed }`，并将原未充分利用的 `m_previewThemeApplySerial` 精简为单调递增同步序号 `m_previewThemeSyncSerial`，同时移除 `setPreviewTheme()` 中未使用的局部变量 `applySerial`。
    - `StylePreviewCanvas::syncScopeToCommittedTheme()` 在调用 `setNativeStyleSheetPolicy()` 之前捕获 `QPointer<StylePreviewCanvas> selfGuard`、`QPointer<ThemeScope> scopeGuard`、本次 `syncSerial`、当前管理器 `committedRevision` 及已提交快照 `committed`。
    - `scopeGuard->setNativeStyleSheetPolicy(targetPolicy)` 返回后立即按序检查：`!selfGuard`（返回 `Destroyed`，不再访问任何成员）、`m_previewThemeSyncSerial != syncSerial || revision() != committedRevision`（返回 `Superseded`，已被新预览或直接管理器更新取代，停止写入作用域）、`!scopeGuard || scopeGuard != m_previewThemeScope`（目标作用域已销毁或替换，安全停止写入不解引用空指针）。
    - 在 `scopeGuard->setTheme()` / `clearTheme()` 返回后再次执行 `selfGuard` 及序号/版本检查，防止 `ThemeScope::changed` 回调销毁画布或同步切换新主题后继续用旧上下文执行绑定同步或回滚。
    - 正常提交路径与 `syncPreviewBindings()` 失败回退路径共用同一套 `syncScopeToCommittedTheme()` 保护逻辑；绑定同步返回后同样校验存活及同步序号/版本，避免被新预览取代的外层调用用旧 `previousTheme` 回滚覆盖新结果。
    - 静态路径核对覆盖：正常设置、正常清空、策略冲突回调销毁作用域、策略冲突回调销毁画布、策略冲突回调同步切换到新主题、策略冲突回调提交非法主题失败（不递增 `m_previewThemeSyncSerial`，外层仍完成已提交主题的作用域同步）、绑定同步失败正常回退以及回退期间再次发生销毁或重入切换。
  - **D-045（P2 · V1 编码器剩余两类带旧载荷有损往返）**：
    - `src/animatedwidgets/style/themecodec.cpp` 的 `ThemeCodec::themeToJsonObject()` 在编码前增加 `snap->colorScheme() == ColorScheme::Unspecified` 检查：因 V1 仅含布尔 `isDark` 字段无法无损表达 `Unspecified`，返回空 `QJsonObject` 并在字段 `"colorScheme"` 报告诊断；`ThemeCodec::themeToJson()` 复用 `themeToJsonObject()` 同步返回空 `QByteArray` 并透传同一诊断。
    - 对 `nativeStyleSheet`：`themeToJsonObject()` 改为按 `snap->hasNativeStyleSheet()` 决定是否写入 `"nativeStyleSheet"` 键（显式设置空字符串时写出 `"nativeStyleSheet": ""`，未设置时继续省略）；`themeFromJsonObject()` 同步记录 `object.contains("nativeStyleSheet")`，在存在空字符串键时调用 `result.setNativeStyleSheet(QString())` 完整保留 `hasNativeStyleSheet() == true` 语义，未包含该键时保持 `hasNativeStyleSheet() == false`。
    - 在 `tests/tstthemecodec.cpp` 的 `rejectsV2SparseAndMixedThemesInV1Codec()` 中补充两条非 GUI 回归：覆盖 `LegacyThemeBridge::makeLight()` 后 `setColorScheme(Inherit)` 在 `themeToJsonObject` / `themeToJson` 均返回空结果及 `"colorScheme"` 诊断，以及 `LegacyThemeBridge::makeLight()` 后 `setNativeStyleSheet(QString())` 在对象和字节两套入口均实现无损往返（同时验证未设置 QSS 的默认 V1 主题仍省略该键并保持 `hasNativeStyleSheet() == false`）。完整新版 V2 JSON 格式继续留至 S10。
- **Qt 5 / Qt 6 最小构建与非 GUI 验证结果**（均基于本轮最终代码执行）：
  - **Qt 6.8.3（MSVC Debug）**：
    - 非 GUI 构建与测试：`tstthemecodec` 编译链接通过（`exitCode: 0`）；CTest `^tstthemecodec$` **1/1 Passed**。
    - 受影响编辑器与关联 GUI 目标（按约定仅编译不运行）：`animatedwidgets-styleeditor`（含全部 12 个分类插件）、`tststage5theme`（含 `tststage5plugin`）编译链接通过（`exitCode: 0`）。
  - **Qt 5.15.2（MSVC Debug）**：
    - 非 GUI 构建与测试：`tstthemecodec` 编译链接通过（`exitCode: 0`）；CTest `^tstthemecodec$` **1/1 Passed**。
    - 受影响编辑器与关联 GUI 目标（按约定仅编译不运行）：`animatedwidgets-styleeditor`（含全部 12 个分类插件）、`tststage5theme`（含 `tststage5plugin`）编译链接通过（`exitCode: 0`）。
  - **复用未失效的前序验证结果**：本轮未修改 `Theme` 值语义、`ThemeManager`、`StyleResolver`、`tstthemeresolver` 与 `tstthememanager`，第二轮已通过的 Qt 6.8.3 / Qt 5.15.2 `tstthemeresolver`、`tstthememanager` 以及第一轮已通过的双 Qt `animatedwidgets-gallery`、`tstbuttontheme`、`tsteffecttheme`、`tststage4theme` 编译结果继续有效。
- **待验证事项**：
  - `StylePreviewCanvas::setPreviewTheme()` 与 `nativeStyleSheetConflict` 回调的运行期 UI 重入/销毁行为及各 `QTEST_MAIN` 主题 GUI 测试的运行期交互，按项目约定仅完成静态推演与双 Qt 编译验证，运行期行为记为待验证。
  - 独立 `demo/` 无既有构建树，沿用第一轮静态核对结果，独立构建记为待验证。

### S04 · 主题注册、发布与上下文隔离（第二轮待复审交付）

- **阶段与状态**：S04 · 第二轮待修正（源码基线 `788f588`，D-045、D-047 仍开放）。
- **本轮修改范围**：
  - `include/animatedwidgets/theme/thememanager.h`、`src/animatedwidgets/theme/thememanager.cpp`（修正 D-041、D-042、D-043、D-044）。
  - `src/animatedwidgets/style/themecodec.cpp`（修正 D-045）。
  - `src/animatedwidgets/style/theme.cpp`（修正 D-046）。
  - `styleeditor/preview/stylepreviewcanvas.h`、`styleeditor/preview/stylepreviewcanvas.cpp`（修正 D-047）。
  - `tests/tstthememanager.cpp`、`tests/tstthemecodec.cpp`、`tests/tstthemeresolver.cpp`（仅补充覆盖 D-041 至 D-046 的最小非 GUI 回归用例，无新增或运行任何 GUI/离屏测试）。
- **D-041 至 D-047 逐项修正与源码依据**：
  - **D-041（P1 · 排队空重试无限循环）**：在 `src/animatedwidgets/theme/thememanager.cpp` 中新增基于 `QPointer<ThemeManager>` 的 RAII 守卫 `ManagerFlagGuard`，并在 `executeRetryFailedBindings()` 入口即启用 `ManagerFlagGuard retryGuard(this, m_inRetry)`，使递归保护覆盖无失败绑定时的 `commitCompleted(report)` 信号发射。直连槽内嵌套调用 `retryFailedBindings()` 命中 `m_inRetry` 直接短路返回且不再入队，其余正常 FIFO 操作（如 `setTheme`/`addTheme`）仍正常排队执行；若回调销毁 `ThemeContext`，`QPointer` 守卫跳过析构写回并立即安全退出。回归用例 `reentrantQueuedEmptyRetryDoesNotLoopAndPreservesFifo` 设置了回调次数上限（`kCallbackCap = 10`），覆盖空重试短路、后续 FIFO 切换及回调销毁上下文三条路径。
  - **D-042（P1 · 跨线程拒绝分支竞态读取）**：`ThemeManager::makeOffThreadReport()` 移除对非原子 `m_revision` 与 `currentThemeName()`（`m_currentSnapshot`）的读取，跨线程拒绝统一仅依据调用参数与约定缺省值（`ok = false`、`queued = false`、`revision = 0`、`themeName` 取调用入参或空字符串、`field = "thread"`）构造报告；核对全部入口（`addTheme`、`setTheme`、`resetTheme`、`retryFailedBindings`、`removeTheme`、`clearThemes`、`setNativeStyleSheetPolicy`、`notifyScopeChanged`、`releaseApplicationStyleSheet`），确保 `!isGuiThread()` 均先于任何可变成员读取返回，且全程不引入通知期持锁。在 `offThreadCallsRejectedWithoutSideEffects` 中补充报告字段断言及并发 GUI 发布与工作线程拒绝交错回归。
  - **D-043（P1 · 按名称激活绕过当前特效校验）**：提取共用校验函数 `ThemeManager::validateSnapshot()`，在 `executeSetThemeByName()` 查到注册条目后按当前上下文实时 `m_context.effectSchemas()` 重新校验该注册快照（同时覆盖 V2 稀疏校验与过渡期 V1 载荷校验）。无论直接调用还是重入排队出队执行，schema 收窄导致校验失败时均拒绝提交并保持当前主题、关联来源、版本号和注册表不变，排队失败通过 `commitCompleted` 报告。新增非 GUI 用例 `setThemeByNameRevalidatesAgainstCurrentEffectSchema` 覆盖直接与排队两条路径。
  - **D-044（P2 · 注册关联名与队列名共享外部缓冲）**：`ThemeManager::normalizeThemeName()` 改为使用 `QString(trimmed.constData(), trimmed.size())` 构造独立拥有缓冲的字符串；全部入队 `PendingOperation::targetName`、排队返回报告 `themeName` 均走独立深复制，`executeSetThemeByName()` 与 `publishSnapshotChange()` 均写入注册项自有独立名称。新增非 GUI 用例 `externalRawStringBufferMutationCannotCorruptAssociationOrQueue`，覆盖 `QString::fromRawData` 缓冲改写后的同名自动刷新、排队切换与排队移除。
  - **D-045（P2 · V1 JSON 编码静默丢失新版配置）**：`ThemeCodec::themeToJsonObject()` 在编码前检查快照的 `globalProperties`、`globalStateProperties`、`widgetStyles`、`themeEffects` 及 `LegacyThemeBridge::hasPayload(*snap)`；凡含 V1 Schema 无法无损表达的新版字段或缺少 V1 载荷（含纯新版空白主题与新旧混合主题），均返回空 `QJsonObject`（`themeToJson()` 同步返回空 `QByteArray`）并输出具体字段诊断，保留既有 V1 主题无损往返，完整 V2 JSON 格式继续留至 S10。新增非 GUI 用例 `rejectsV2SparseAndMixedThemesInV1Codec`。
  - **D-046（P2 · `LegacyThemeBridge` 可写引用破坏 `Theme` 值语义）**：在 `Theme::Private` 中增加 `bool legacyRefExposed = false` 并在 `LegacyThemeBridge::editTokens()` / `editRules()`（含 `editRule()`）返回可写引用时标记；`Theme(const Theme&)` 与 `Theme::operator=(const Theme&)` 在源对象已暴露旧载荷引用时主动深拷贝 `Private`（连同 `tokens.detachedCopy()` 与 `rules.detachedCopy()` 及独立字符串，新副本 `legacyRefExposed = false`），`Theme::clear()` 同步重置该标记；纯 V2 主题保持零额外拷贝开销。在 `tstthemeresolver.cpp` 的 `snapshotIsolationAcrossBuilderMutations` 中补充先取 `editTokens`/`editRule`/自定义 token 引用后再复制构造、赋值及派生的回归断言。
  - **D-047（P2 · 预览重入后作用域与管理器状态分离）**：`StylePreviewCanvas` 新增 `syncScopeToCommittedTheme()` 与 `m_previewThemeApplySerial`；`setPreviewTheme()` 在收到 `commitReport.queued == true` 时不再提前写入 `m_previewThemeScope`；外层事务排空全部队列后统一以 `m_previewThemeContext.themeManager().currentSnapshot()` 同步作用域主题与 `NativeStyleSheetPolicy`，并在绑定同步失败时同时回退管理器与作用域；静态核对重入切换、重入清空、失败回退及作用域回调再次重入四条路径，保证作用域与管理器状态一致。
- **Qt 5 / Qt 6 最小构建与非 GUI 验证结果**（均基于本轮最终代码执行）：
  - **Qt 6.8.3（MSVC Debug）**：
    - 非 GUI 构建与测试：`tstthemeresolver`、`tstthemecodec`、`tstthememanager` 编译通过（`exitCode: 0`）；CTest `^(tstthemeresolver|tstthemecodec|tstthememanager)$` **3/3 Passed**。
    - 本轮受影响 GUI / 应用 / 插件目标（按约定仅编译不运行）：`tststage5theme`（含 `tststage5plugin` 与 12 个分类插件）、`animatedwidgets-styleeditor` 编译链接通过（`exitCode: 0`）。
  - **Qt 5.15.2（MSVC Debug）**：
    - 非 GUI 构建与测试：`tstthemeresolver`、`tstthemecodec`、`tstthememanager` 编译通过（`exitCode: 0`）；CTest `^(tstthemeresolver|tstthemecodec|tstthememanager)$` **3/3 Passed**。
    - 本轮受影响 GUI / 应用 / 插件目标（按约定仅编译不运行）：`tststage5theme`（含 `tststage5plugin` 与 12 个分类插件）、`animatedwidgets-styleeditor` 编译链接通过（`exitCode: 0`）。
  - 注：第一轮已通过的双 Qt `animatedwidgets-gallery`、`tstbuttontheme`、`tsteffecttheme`、`tststage4theme` 编译结果继续参考；本轮未新增或运行任何 GUI/交互/离屏测试。
- **待验证事项**：
  - `StylePreviewCanvas::setPreviewTheme()` 的运行期重入 UI 行为（D-047）及 4 个 `QTEST_MAIN` 主题 GUI 测试的运行期控件交互，按项目约定仅完成静态推演与双 Qt 编译验证，运行期行为记为待验证。
  - 独立 `demo/` 无既有构建树，沿用第一轮静态核对结果，独立构建记为待验证。

### S04 · 主题注册、发布与上下文隔离（待复审交付）

- **阶段与状态**：S04 · 待修正（第一轮 D-041 至 D-047）（起始源码基线 `788f588`；保留工作区既有的 `AGENTS.md`、`demo/`、`docs/AGENT_GUIDE.md`、`docs/api/`、`docs/surface_effects_review.md`、`docs/todo.md`）。
- **新增、删除与修改范围**：
  - 新增（2）：`tests/tstthememanager.cpp`（纯非 GUI `QTEST_GUILESS_MAIN` 单元测试，覆盖 `Theme` 值语义、注册表、来源隔离、D-001 校验拒绝、跨线程拒绝、D-012 事务与 FIFO 重入队列、回调销毁上下文及双上下文隔离）、`tests/testlegacythemehelper.h`（仅限测试目录使用的 V1 过渡构造辅助，不进入公开安装头文件）。
  - 删除（2）：`include/animatedwidgets/style/themedata.h`、`src/animatedwidgets/style/themedata.cpp`（`ThemeData` 直接统一重设为公开值类型 `Theme`，消除重复存储与机械转发）。
  - 修改：
    - `CMakeLists.txt`、`tests/CMakeLists.txt`（移除 `themedata.h/.cpp`，注册非 GUI 目标 `tstthememanager`）。
    - `include/animatedwidgets/style/theme.h`、`src/animatedwidgets/style/theme.cpp`（公开值类型 `Theme`、`ThemeSnapshot`、`ThemeSnapshotPtr`、`ThemeGlobalStateProxy`；移除 `ThemePtr`、`ThemeBuilder`、`Theme::light()`、`Theme::dark()`、`Theme::lightBuilder()`、`Theme::darkBuilder()`）。
    - `include/animatedwidgets/style/themepatch.h`、`include/animatedwidgets/style/styleresolver.h`、`src/animatedwidgets/style/styleresolver.cpp`、`include/animatedwidgets/style/styleresolverv2.h`、`src/animatedwidgets/style/internal/resolvedstateplan.h`、`include/animatedwidgets/style/themecodec.h`、`src/animatedwidgets/style/themecodec.cpp`（新增随 S10 退场的过渡辅助 `LegacyThemeBridge` 承载仍有消费者的 V1 `ThemeTokens`/`ThemePatch` 载荷；`StyleResolveInput`/`ScopeLayer` 切至 `ThemeSnapshotPtr`；`ThemeCodec` 返回/接收值类型 `Theme`）。
    - `include/animatedwidgets/theme/thememanager.h`、`src/animatedwidgets/theme/thememanager.cpp`（完整实现注册表、应用来源追踪、`ThemeCommitReport`、五步发布事务、FIFO 重入队列与生命周期守卫）。
    - `include/animatedwidgets/theme/themescope.h`、`src/animatedwidgets/theme/themescope.cpp`、`include/animatedwidgets/theme/themebinding.h`、`src/animatedwidgets/theme/themebinding.cpp`（最小签名切离 `ThemePtr`，改接 `Theme` / `ThemeSnapshotPtr`）。
    - `examples/main.cpp`、`include/animatedwidgets/styleeditor/api/styleeditorplugin.h`、`styleeditor/themes/stylethememanager.cpp`、`styleeditor/preview/stylepreviewcanvas.h`、`styleeditor/preview/stylepreviewcanvas.cpp`（完成 `ThemePtr`/`ThemeBuilder` 与 `resetTheme()` 切换）。
    - `tests/tstthemeresolver.cpp`、`tests/tstthemecodec.cpp`、`tests/tstbuttontheme.cpp`、`tests/tsteffecttheme.cpp`、`tests/tststage4theme.cpp`、`tests/tststage5theme.cpp`、`tests/tststage5plugin.cpp`（全量迁离 `ThemePtr`/`ThemeBuilder`/`ThemeData`）。
    - 独立 `demo/01_buttons.cpp` 至 `demo/12_calendars.cpp`（全部 12 个文件同步切离 `ThemePtr`/`ThemeBuilder`/`Theme::lightBuilder()`，消除 S04–S11 构建空档）。
- **公共接口切换结果与旧类型清理**：
  - `include/animatedwidgets/style/theme.h` 正式公开值类型 `Theme`（`Theme::create(name)`、`Theme::create(name, base)`、`fromSnapshot()`、`isValid()`、`name()`、`colorScheme()`、`hasNativeStyleSheet()`/`nativeStyleSheet()`、全部定稿顶层属性 setter 及 `Inherit` 重载、`hover()`..`error()` 状态代理、`add`/`disable`/`contains`/`remove`/`clear` 与 `snapshot()`），沿用 S01 已验证的 `QSharedDataPointer` COW 值语义、深隔离快照与 `&`/`&&` 引用限定规则。
  - `include/animatedwidgets/style/theme.h` 保持零 V1 补丁/令牌依赖，仅通过私有前向声明 `std::unique_ptr<LegacyThemePayload>` 与友元 `LegacyThemeBridge`（声明于 S10 统删的 `themepatch.h`）衔接尚未迁移的 V1 控件与 V1 `ThemeCodec`，纯 V2 主题零额外分配。
  - 静态扫描确认 `CMakeLists.txt`、`include/`、`src/`、`examples/`、`styleeditor/`、`plugins/`、`tests/` 与 `demo/` 全范围零残留 `ThemePtr`、`ThemeBuilder`、`Theme::light()`、`Theme::dark()`、`Theme::lightBuilder()`、`Theme::darkBuilder()`、`ThemeData` 及 `themedata.h`；`AnimatedWidgetsStyle` 仍保持与 `Qt::Widgets` 零耦合。
- **注册主题与独立快照关联规则**：
  - `ThemeManager` 初始状态注册表为空、无当前主题、`revision() == 0`；名称按 `trimmed()` 规范化，区分大小写并保留 Unicode 与内部空格，空或纯空白名称无效；同名 `addTheme()` 原位替换快照并保留首次注册顺序，不发 `themeListChanged()`；`theme(name)` 与 `currentTheme()` 均通过 `Theme::fromSnapshot()` 返回可独立编辑的副本。
  - 内部以显式 `ActiveSource { None, IndependentSnapshot, RegisteredTheme }` 与 `m_activeRegisteredName` 追踪应用来源：`setTheme(theme)` 直接发布独立快照且不自动注册、解除原有注册关联；`setTheme(name)` 激活注册项并建立关联，后续同名 `addTheme()` 替换成功时按 `themeUpdated` → `themeChanged` → `commitCompleted` 自动刷新；同名独立预览处于活跃态时，同名 `addTheme()` 仅更新注册表并发出 `themeUpdated` / `commitCompleted`，不覆盖当前预览。
  - `removeTheme(name)` 移除当前关联项或 `clearThemes()` 清空注册表时，保留当前显示快照并转为 `IndependentSnapshot` 解除关联；`resetTheme()` 清空当前快照与关联、递增 `revision()` 并发出 `themeChanged("")`，同时保留注册表。
- **发布事务与重入处理机制（D-001、D-012）**：
  - 变更入口统一返回 `ThemeCommitReport`（含 `ok`、`queued`、`revision`、`themeName`、`syncedCount`、`deferredHiddenCount`、`deferredReentrantCount`、`failedCount`、`partialFailure`、`shortCircuited`、`validationErrors`、`diagnostics`）。
  - **D-001**：`setTheme(Theme{})` 等无效主题、校验失败（同时运行 `StyleResolverV2::validateSnapshot()` 与过渡期 `LegacyThemeBridge::validate()`）、未知主题名称或跨线程调用均直接返回 `ok = false`、`partialFailure = false`、`validationErrors` 非空，严禁将无效主题解释为 `resetTheme()`，且对注册表、当前快照、更新关联、版本与界面零副作用。
  - **D-012**：严格执行五步事务顺序（1. 校验输入 → 2. 一次性提交注册表/当前快照/更新关联与版本号 → 3. 同步应用 QSS、Inherit 作用域与受影响控件绑定，含事务中新增绑定拓扑收敛 → 4. 按序发送本批通知 → 5. FIFO 处理重入队列）。所有在 `m_inTransaction` 期间重入的 `addTheme`、`setTheme(Theme)`、`setTheme(QString)`、`resetTheme`、`removeTheme`、`clearThemes` 与 `retryFailedBindings` 均保留操作类型、目标名称及入队时深分离的 `Theme` 副本，按接收顺序排队（返回 `ok = true`、`queued = true`、`deferredReentrantCount = 1`），外层通知批次结束后逐个出队并基于实时注册表与 schema 重新校验执行，执行完成时发出 `commitCompleted`；其中 `themeUpdated` 直连槽切换同名独立预览会在外层批次完成后安全生效且不被外层覆盖。
- **生命周期与上下文隔离**：
  - 每个 `ThemeContext` 独立持有 `ThemeManager`（及其注册表、当前快照、关联状态、版本号、重入队列）、`EffectRegistry` 与 `RendererRegistry`，保留原生 `qApp` QSS 单一所有权与冲突回退契约。
  - `ThemeManager` 在每次绑定同步和每次信号发射前后均以 `QPointer<ThemeManager> selfGuard` 优先校验存活与 `!m_destroying`；`ThemeContext` 析构时 `detachAllOnContextDestroy()` 置位 `m_destroying`、清空待处理重入队列与注册表、释放应用 QSS 并安全通知关联 `ThemeScope` / `ThemeBinding` 退回外层或默认上下文。
- **Qt 5 / Qt 6 验证结果**：
  - **Qt 6.8.3（MSVC Debug）**：
    - 非 GUI 构建与测试：`tstthemeresolver`、`tstthemecodec`、`tstthememanager` 编译链接通过（`exitCode: 0`）；CTest `^(tstthemeresolver|tstthemecodec|tstthememanager)$` **3/3 Passed**。
    - 受影响应用、插件与 GUI 测试（按约定仅编译不运行）：`animatedwidgets-gallery`、`animatedwidgets-styleeditor`（含全部 12 个分类插件与 `AnimatedWidgetsPreviewCatalog`）、`tstbuttontheme`、`tsteffecttheme`、`tststage4theme`、`tststage5theme`（含 `tststage5plugin`）全部编译链接通过（`exitCode: 0`）。
  - **Qt 5.15.2（MSVC Debug）**：
    - 非 GUI 构建与测试：`tstthemeresolver`、`tstthemecodec`、`tstthememanager` 编译链接通过（`exitCode: 0`）；CTest `^(tstthemeresolver|tstthemecodec|tstthememanager)$` **3/3 Passed**。
    - 受影响应用、插件与 GUI 测试（按约定仅编译不运行）：`animatedwidgets-gallery`、`animatedwidgets-styleeditor`（含全部 12 个分类插件与 `AnimatedWidgetsPreviewCatalog`）、`tstbuttontheme`、`tsteffecttheme`、`tststage4theme`、`tststage5theme`（含 `tststage5plugin`）全部编译链接通过（`exitCode: 0`）。
- **待验证事项与后续阶段衔接**：
  - **待验证**：`tstbuttontheme`、`tsteffecttheme`、`tststage4theme`、`tststage5theme` 属 `QTEST_MAIN` GUI 测试（含带真实 `QWidget` 绑定的 `partialFailure`、隐藏控件延迟、绑定拓扑变化与原生 QSS 运行期交互），按约定本阶段仅完成双 Qt 编译校验，运行期交互行为记为待验证；独立 `demo/` 无既有构建树，已完成全部 12 个源文件静态核对与符号清零检查，独立编译记为待验证。
  - **后续阶段衔接**：
    - S05：`ThemeScope` 切换为 `create/find/remove/apply` 合并刷新接口与 V2 稀疏补丁，`ThemeBinding` 接入 `StyleResolverV2` 并完善隐藏控件同步与实例覆盖恢复。
    - S06–S08：各控件族原生接入 V2 解析与双向推导，落地 `ThemePresets::light()` / `dark()` 并清理 `effectbuilders.h`。
    - S10：切换 JSON V2 `ThemeCodec` 与文件/目录批量读写，连同 `LegacyThemeBridge` 及 `ThemeTokens`/`ThemePatch`/`StyleRulePatch`/`GlassPatch`/`ShadowPatch`/`EffectSpec`/`RendererSpec` 与 `tests/testlegacythemehelper.h` 统一删除。
    - S11：全面升级 `styleeditor/`、`examples/` 与 `demo/` 至完整 V2 演示。

### S03 · 特效配置、整体覆盖与稳定顺序（第三轮待复审交付）

- **阶段与状态**：S03 · [已通过](#s03-第三轮结论)。以下保留第三轮交付记录。
- **本轮修改范围**：
  - `src/animatedwidgets/effects/surfacepipeline.cpp`（新增 `m_destroying` 标志；`~SurfacePipeline()` 在解绑前移出活动特效列表并先全部断开信号，再按 `attached && m_host` 逐个调用 `detachHost()`；析构期间拒绝 `insertEffect()` 新挂接、`resolveGlass()` 新分配、`syncHostHooks()`、`emitEffectsChangedDeferred()` 与 `changed`/`updated` 转发）。
  - `tests/tsteffecttheme.cpp`（移除本阶段未经明确授权新增的 2 个 GUI 测试槽及其多余头文件，相对基线 `66b37d8` 仅保留既有 GUI 用例对 `GlassStyle&` 的必要接口适配）。
  - `src/animatedwidgets/theme/internal/pipelineeffectsync.h`、`src/animatedwidgets/theme/internal/pipelineeffectsync.cpp`（移除未接入真实宿主的 `PipelineEffectSync::applyShadowV2()` 声明、实现与多余头文件，完整保留 `ResolvedShadowV2`、`StyleResolverV2`、`StyleDiffV2` 及纯数据回归测试）。
- **D-036（析构剩余项）、D-039、D-040 逐项修正与源码依据**：
  - **D-036（P1 · `SurfacePipeline` 析构重入安全）**：
    - `SurfacePipeline::Private` 新增 `bool m_destroying = false`，`~SurfacePipeline()` 首行置 `d->m_destroying = true` 并先注销宿主事件过滤器，随后以 `std::vector<Private::Entry> active; active.swap(d->m_effects);` 将全部活动条目移出到局部所有权。
    - 析构时先遍历 `active` 对全部实例执行 `item.effect->disconnect(this)`，再遍历 `active` 仅对 `item.attached && d->m_host` 的实例调用 `item.effect->detachHost(d->m_host)`，最后清理 `active` 与 `d->m_retiredEffects`。
    - `insertEffect()` 在 `m_destroying` 为真时直接返回 `nullptr`（拒绝新特效挂接并释放入参），`resolveGlass()` 返回 `nullptr`，`syncHostHooks()`、`emitEffectsChangedDeferred()` 及 `VisualEffect::changed`/`updated` 回调均在 `m_destroying` 为真时直接返回。
    - 四条重入路径静态推演：
      1. **回调移除自身**（`detachHost` 内调用 `removeEffect(id)` / `removeThemeManagedEffect(id)`）：`d->m_effects` 已提前置空，查找返回 `false`，不发生迭代器失效，不重复调用 `detachHost`。
      2. **回调清空其他特效**（`clearEffects()` / `clearThemeManagedEffects()`）：`d->m_effects` 为空，立即返回；外层析构循环继续对 `active` 中其余已挂接实例各调用一次 `detachHost`。
      3. **回调再次添加特效**（`addEffect()` / `addThemeManagedEffect()`）：`insertEffect()` 命中 `m_destroying` 守卫立即返回 `nullptr`，新特效不入表、不连接、不调用 `attachHost`。
      4. **宿主销毁触发管线析构**（含原位替换中途尚未完成 `attachHost` 的新实例）：未挂接条目 `item.attached == false` 仅断开信号并释放而不调用 `detachHost`；已挂接条目借助 `QPointer<QWidget> m_host` 最多解绑一次；外层 `retireEffect()` / `insertEffect()` 经 `QPointer<SurfacePipeline> self` 立即终止，不再访问已失效私有成员。
    - 保留第一、二轮已通过的原位替换顺序、`attached` 配对、延迟销毁与 `BatchGuard` 批处理机制。
  - **D-039（P2 · GUI 测试范围与生命周期）**：
    - 核对 `git diff 66b37d8 -- tests/tsteffecttheme.cpp`，移除本阶段自行新增的 `s03PipelineInPlaceReplaceProtectedShadowAndV2SyncReuse` 与 `s03GlassAlgorithmOverridesLazyInheritAndPipelineReentrancy`（含其中生命周期短于管线的计数器测试）以及仅服务于这两个用例的 7 个头文件。
    - 保留原有 GUI 测试槽对 `GlassStyle&` / 链式 setter 的必要接口适配，以及 `tests/tstthemeresolver.cpp` 中已获授权的纯数据非 GUI 回归用例；本轮未新增或运行任何 GUI / 交互 / 离屏测试。
  - **D-040（P2 · 移除未接入的阴影同步辅助函数并记录后续契约）**：
    - 移除 `src/animatedwidgets/theme/internal/pipelineeffectsync.h` 与 `.cpp` 中尚无调用方的 `PipelineEffectSync::applyShadowV2()` 及 `ShadowStyle` / `DropShadowEffect` 头文件引用，全局 `git grep` 确认 0 残留。
    - 保留 `ResolvedShadowV2`（完整保留 `Qt::Edges`、`qreal blurRadius`、`QPointF offset`、`affectsGeometryComparedTo()`）、`StyleResolverV2`、`StyleDiffV2` 与 `tests/tstthemeresolver.cpp` 中的全部纯数据回归断言。
    - **S05 / S07 真实宿主接入契约记录**：`DropShadowEffect` 的 `setColor()`、`setBlurRadius()`、`setOffset()`、`setEdges()`、`setEnabled()` 等 setter 会经 `VisualEffect::changed()` 同步触发信号，直连槽可能在任意一次 setter 调用期间销毁宿主或阴影实例；后续在 `ShadowWidget` 等真实宿主接入 `ResolvedShadowV2` 时，必须在完整同步批次内同时持有宿主与阴影实例的 `QPointer` 存活守卫并配合 `SurfacePipeline::BatchGuard`，每次可能触发信号的写操作后校验存活状态再继续后续属性写入与边距重算。
  - **V1 `ThemeCodec` 边界**：按本轮约束未扩展 V1 `ThemeCodec`，`blurAlgorithm` / `blurOutput` 的序列化往返与错误路径统一在 S10 V2 `ThemeCodec` 落地。
- **Qt 5 / Qt 6 最小构建与验证结果**：
  - **Qt 6.8.3（MSVC Debug）**：本轮直接受影响的 `tsteffecttheme` 目标（重编 `AnimatedWidgetsWidgets` 含 `surfacepipeline.cpp` 与 `pipelineeffectsync.cpp`，以及 `tsteffecttheme.cpp`）编译链接通过（`status: "passed", exitCode: 0`，按约定 GUI 目标仅编译不运行）。
  - **Qt 5.15.2（MSVC Debug）**：本轮直接受影响的 `tsteffecttheme` 目标（重编 `AnimatedWidgetsWidgets` 与 `tsteffecttheme.cpp`）编译链接通过（`status: "passed", exitCode: 0`，按约定仅编译不运行）。
  - **复用未失效的前序非 GUI 验证结果**：本轮未改动 `AnimatedWidgetsStyle`、`tests/tstthemeresolver.cpp`、`tests/tstthemecodec.cpp`、`stylecodegenerator` 与 `stylewidgetbindings`，第二轮已通过的 Qt 6.8.3 / Qt 5.15.2 `tstthemeresolver` 与 `tstthemecodec`（各 **2/2 Passed**）及第一轮已通过的 `tststylepropertybuilder`（Qt 6.8.3 / Qt 5.15.2 各 **1/1 Passed**）继续有效；`tstglass`、`tststage4theme`、`tststage5theme`（含 12 个分类插件与 `tststage5plugin`）、`tstsurfacefill` 编译结果继续有效。
- **待验证项与限制**：
  - `tsteffecttheme` 属 `QTEST_MAIN` GUI 测试，按项目约定仅完成 Qt 5 / Qt 6 编译验证，运行时交互与重入行为记为待验证。
  - 独立 `demo/` 无现成构建目录，按约定不强制新建构建树，继续复用第二轮的静态核对结果，独立构建校验记为待验证。

### S03 · 特效配置、整体覆盖与稳定顺序（第二轮待复审交付）

- **阶段与状态**：S03 · [待修正](#s03-第二轮结论)。以下保留第二轮交付记录。
- **本轮修改范围**：
  - `demo/01_buttons.cpp`、`demo/03_labels.cpp`、`demo/04_switches.cpp`、`demo/05_inputs.cpp`、`demo/06_comboboxes.cpp`、`demo/07_progressbars.cpp`、`demo/08_sliders.cpp`、`demo/10_containers.cpp`、`demo/11_popups.cpp`（9 个文件、10 处 `setGlass` 回调同步迁移至 `GlassStyle&` 与链式 setter，保留其余 V1 主题规则及 `GlassPatch` 依赖）。
  - `include/animatedwidgets/style/shadowstyle.h`、`include/animatedwidgets/style/resolvedstylev2.h`、`src/animatedwidgets/style/resolvedstylev2.cpp`、`include/animatedwidgets/style/styleresolverv2.h`、`src/animatedwidgets/style/styleresolverv2.cpp`、`src/animatedwidgets/theme/internal/pipelineeffectsync.h`、`src/animatedwidgets/theme/internal/pipelineeffectsync.cpp`（新增 `ResolvedShadowV2` 完整保留 `Qt::Edges`、`qreal blurRadius`、`QPointF offset`，贯通 `StyleResolverV2`、`StyleDiffV2` 与 `PipelineEffectSync::applyShadowV2()`）。
  - `include/animatedwidgets/style/glasspatch.h`、`src/animatedwidgets/style/styleresolver.cpp`、`src/animatedwidgets/effects/surfaceeffects.cpp`（将 `blurAlgorithm` 与 `blurOutput` 纳入 `GlassPatch`、`StyleResolver`、`PipelineEffectSync` 及 `SurfaceEffects` 统一实例覆盖链路，并在 `applyGlassDiff()` 中按清除后的最终有效状态判定 `GlassSurface` 惰性分配）。
  - `src/animatedwidgets/effects/surfacepipeline.cpp`（`Entry` 记录 `attached` 状态，重入安全的 `retireEffect()`、`insertEffect()`、`removeEffect()`、`removeThemeManagedEffect()`、`clearThemeManagedEffects()`、`clearEffects()` 及析构与绘制/事件分发路径）。
  - `include/animatedwidgets/style/glassstyle.h`、`src/animatedwidgets/style/glassstyle.cpp`（新增 `isValidBlurAlgorithm()` / `isValidBlurOutput()`，统一强类型枚举、整数、字符串校验，保留越界枚举至校验诊断，并在 `sanitized()` 中安全兜底）。
  - `tests/tstthemeresolver.cpp`、`tests/tsteffecttheme.cpp`（补充 D-034、D-035、D-036、D-037、D-038 专项回归用例）。
- **D-033 至 D-038 逐项修正与源码依据**：
  - **D-033（P1 · 独立 `demo/` 接口同步）**：9 个文件全部 10 处旧 `setGlass([](GlassPatch& g) { ... })` 回调（`01_buttons.cpp:260`、`03_labels.cpp:253`、`04_switches.cpp:152`、`05_inputs.cpp:293`、`06_comboboxes.cpp:287`、`07_progressbars.cpp:259`、`08_sliders.cpp:321`、`10_containers.cpp:138` 与 `181`、`11_popups.cpp:192`）均已迁移为 `GlassStyle&` 与链式 `setXxx()` 调用，同步更新 `01_buttons.cpp:259` 注释，保留 V1 主题规则中的 `GlassPatch` 用法与其他既有改动。静态扫描确认 `demo/` 全目录 0 残留 `setGlass([](GlassPatch` 与旧 `glass/glassstyle.h`。因独立 `demo/CMakeLists.txt` 无现成构建目录，按项目约定不强制新建或重配构建树，其编译校验记为待验证。
  - **D-034（P1 · 内置阴影参数完整保留）**：在 `include/animatedwidgets/style/shadowstyle.h` 新增 `ResolvedShadowV2`（完整保留 `visible`、`color`、`qreal blurRadius`、`QPointF offset`、`Qt::Edges edges` 与 `affectsGeometryComparedTo()`）；`ResolvedStyleV2::shadow`、`StyleResolveInputV2::defaultShadow`、`StyleDiffV2::shadow` 与 `StyleResolverV2::materializeResolvedEffects()` 统一切换为 `ResolvedShadowV2`，内置阴影（`handlesShadowBuiltIn = true`）与普通视觉特效（`handlesShadowBuiltIn = false`）产出完全一致的参数；`StyleDiffV2` 对仅改边、仅改小数半径、仅改小数偏移均准确标记 `Shadow | Geometry`，仅改颜色仅标记 `Shadow`；受保护内置阴影层序策略明确为宿主独占 `RenderPass::BehindSurface`（默认 `zOrder = -100`），并提供 `PipelineEffectSync::applyShadowV2()` 供宿主无损同步 `DropShadowEffect` 及重算边距。
  - **D-035（P1 · 玻璃算法与输出模式实例覆盖保持）**：`GlassPatch`（`include/animatedwidgets/style/glasspatch.h`）补充 `blurAlgorithm` 与 `blurOutput`，`StyleResolver`（`src/animatedwidgets/style/styleresolver.cpp`）补充 `TokenConverter::convert`、`FieldProcessor::checkConstraint` 与 `processField`，`PipelineEffectSync::mergeGlassPatch()` / `sanitizedResolvedGlass()` 与 `SurfaceEffects::applyGlassDiff()` 统一所有 12 个 `GlassStyle` 字段的整份替换、单字段回调、同值锁定、单字段 `Inherit` 恢复、主题切换与 `forceFullSync` 同步路径，覆盖 `AnimatedButtonBase` 等全部控件的 `PipelineEffectSync::applyGlass()` 入口。
  - **D-036（P1 · `SurfacePipeline` 原位替换重入安全）**：`SurfacePipeline::Private::Entry` 增加 `bool attached = false`，仅在 `attachHost()` 实际调用前才置 `true`；`retireEffect()` 先持 `QPointer<SurfacePipeline> self(m_owner)`，仅当 `wasAttached && m_host` 时调用 `detachHost()`，回调后仅在 `self` 存活时压入 `m_retiredEffects`；`insertEffect()` 先完成原位槽位写入与拓扑版本递增，调用 `retireEffect()` 后校验 `self` 及 `findEntryByPointer(added.data())`，若旧特效 `detachHost()` 期间移除了同 ID 新实例、再次替换为新实例或销毁了宿主/管线，外层立即返回 `nullptr`，绝不连接或 `attachHost()` 已退出实例；`removeEffect()`、`removeThemeManagedEffect()`、`clearThemeManagedEffects()`、`clearEffects()` 与析构函数同步按 `attached` 与 `self` 守卫，`paintPass()` / `eventFilter()` / `syncHostHooks()` 跳过未完成 `attachHost()` 的条目，保证 `attachHost` / `detachHost` 严格配对与原位声明顺序。
  - **D-037（P2 · 玻璃惰性分配）**：`SurfaceEffects::applyGlassDiff()` 先向 `ThemeBinding` 写入清除/合并覆盖并在需要时同步下层主题；未触发主题同步时先在值层面合并计算 `nextStyle`，仅当 `hasGlass()` 已为真或 `nextStyle != GlassStyle{}` 时才调用 `ensureGlassInitialized()` 分配 `GlassSurface`。无主题无玻璃时仅执行 `setBlurRadius(Inherit)` 等清除操作保持 `hasGlass() == false`，有启用玻璃的主题时仍正常触发同步恢复。
  - **D-038（P2 · 枚举校验一致性）**：`GlassStyle::parseBlurAlgorithm()` 与 `parseBlurOutput()` 对强类型枚举、各类整数（含越界检查与防溢出）和字符串名称统一执行合法范围校验；`GlassStyle::styleData()` 遇到越界强类型枚举时保留原始枚举值而非静默转为 `"Auto"` / `"FullResolution"`，使 `StyleResolverV2::validateSnapshot()` 与 `resolve()` 准确报告 `effects.glass.blurAlgorithm` / `effects.glass.blurOutput` 诊断；`GlassStyle::sanitized()` 对运行期越界枚举安全兜底。
- **Qt 5 / Qt 6 最小构建与非 GUI 测试验证结果**（均基于第二轮最终代码执行）：
  - **Qt 6.8.3（MSVC Debug）**：
    - 非 GUI 构建与测试：`tstthemeresolver`（含 D-034、D-035、D-038 新增纯数据回归用例）、`tstthemecodec` 编译通过（exitCode 0）；CTest `^(tstthemeresolver|tstthemecodec)$` **2/2 Passed**。
    - 受影响 GUI 目标（按约定仅编译）：`tsteffecttheme`（含 `AnimatedWidgetsStyle`、`AnimatedWidgetsWidgets` 及新增 D-035/D-036/D-037 回归用例）编译链接通过（exitCode 0）。
  - **Qt 5.15.2（MSVC Debug）**：
    - 非 GUI 构建与测试：`tstthemeresolver`、`tstthemecodec` 编译通过（exitCode 0）；CTest `^(tstthemeresolver|tstthemecodec)$` **2/2 Passed**。
    - 受影响 GUI 目标（按约定仅编译）：`tsteffecttheme`（含 `AnimatedWidgetsStyle`、`AnimatedWidgetsWidgets`）编译链接通过（exitCode 0）。
  - 注：本轮未改动 `stylecodegenerator` / `stylewidgetbindings` / `blurprocessor`，复用第一轮已通过的 `tststylepropertybuilder`（Qt 5/6 各 1/1 Passed）及 `tstglass`、`tststage4theme`、`tststage5theme`、`tstsurfacefill`、12 个分类插件编译结果。
- **待验证行为与环境限制**：
  - `tsteffecttheme` 属 `QTEST_MAIN` GUI 测试（含 D-035 按钮运行时主题切换、D-036 `detachHost` 三条重入路径、D-037 无主题惰性分配用例），按项目约定仅完成 Qt 5 / Qt 6 编译校验，运行时行为列为待验证。
  - 独立 `demo/` 无现成构建目录，按项目约定未新建构建树，已完成全部 12 文件静态扫描与语法/接口核对，独立构建校验列为待验证。

### S03 · 特效配置、整体覆盖与稳定顺序（待复审交付）

- **阶段与状态**：S03 · [待修正](#s03-第一轮结论)。以下保留首次交付记录。
- **新增、删除与修改范围**：
  - 新增（2）：`include/animatedwidgets/style/glassstyle.h`、`src/animatedwidgets/style/glassstyle.cpp`（`GlassStyle`、`GlassConstraints`、`ResolvedGlass` 上移至 `AnimatedWidgetsStyle`，新增链式 `&`/`&&` `setXxx()` 与 `InheritTag` 重载、`Field`/`Fields` 显式与清除掩码、`styleData()`、`sanitized()`、`toResolved()`、`fromResolved()`、`resolveFromEffectData()`、`validateEffectData()` 及枚举解析工具）。
  - 删除（1）：`include/animatedwidgets/glass/glassstyle.h`。
  - 修改（22）：
    - `CMakeLists.txt`：`glassstyle.h`/`.cpp` 移入 `animatedwidgets_style_sources`（`Q_GADGET` moc 唯一归属 `AnimatedWidgetsStyle`）；`ANIMATEDWIDGETS_GLASS_HAS_AVX2` 由 `PUBLIC` 降级为 `AnimatedWidgetsWidgets` 的 `PRIVATE` 宏。
    - `include/animatedwidgets/style/glasspatch.h`：包含 `style/glassstyle.h`，按 S00.2 保留 `GlassPatch` 完整定义供 `StyleRulePatch` 与 V1 `ThemeCodec` 消费至 S10。
    - `include/animatedwidgets/style/effectschema.h`、`src/animatedwidgets/style/effectschema.cpp`：新增纯数据 `EffectSchemaTable::builtIn()`（提供 `sheen`、`spotlight`、`animatedwidgets.dropshadow` 的内置默认参数、约束与默认 `zOrder`，不依赖 `Qt::Widgets`）。
    - `include/animatedwidgets/style/resolvedstyle.h`、`src/animatedwidgets/style/resolvedstyle.cpp`：`GlassDiff` 同步覆盖 `blurAlgorithm` 与 `blurOutput`。
    - `include/animatedwidgets/style/resolvedstylev2.h`、`src/animatedwidgets/style/resolvedstylev2.cpp`：`ResolvedStyleV2` 新增 `glass`（`ResolvedGlass`）、`shadow`（`ResolvedShadow`）、`resolvedEffects`（`QVector<ResolvedEffect>`）及查询辅助；`StyleDiffV2` 按类别隔离 `Glass`、`Shadow`（含几何变动时的 `Geometry`）与 `Effects` 变更，保持 `applyTo()` 闭环。
    - `include/animatedwidgets/style/styleresolverv2.h`、`src/animatedwidgets/style/styleresolverv2.cpp`：`StyleResolveInputV2` 新增 `effectSchemas`（缺省回退 `EffectSchemaTable::builtIn()`）、`defaultGlass`、`defaultShadow` 与 `handlesShadowBuiltIn`；`validateSnapshot()` 扩展至主题与控件特效校验；`resolve()` 完成玻璃、阴影及注册视觉特效的整体替换物化与默认参数恢复。
    - `src/animatedwidgets/glass/internal/blurprocessor.h`、`src/animatedwidgets/glass/internal/blurprocessor.cpp`：新增 `BlurProcessor::hasSimdGaussianSupport()`，在运行层将 `BlurAlgorithm::Auto` 按运行时 CPU AVX2 能力映射至 `SimdGaussian` 或 `OptimizedGaussian`，无 AVX2 时 `SimdGaussian` 安全回退标量实现。
    - `include/animatedwidgets/glass/glasssurface.h`、`src/animatedwidgets/glass/glasssurface.cpp`、`src/animatedwidgets/effects/internal/pipelineglassutils.h`、`src/animatedwidgets/utils/imageblurutils.h`：切换至 `style/glassstyle.h`，`GlassSurface` 复用 `GlassStyle::sanitized()`。
    - `include/animatedwidgets/effects/surfacepipeline.h`、`src/animatedwidgets/effects/surfacepipeline.cpp`：同类型 `insertEffect()` 改为原地替换以保留首次声明位置；新增管线级 `setEffectProtected()`/`isEffectProtected()` 保护宿主内置特效。
    - `include/animatedwidgets/effects/surfaceeffects.h`、`src/animatedwidgets/effects/surfaceeffects.cpp`：公开接口切离 `GlassPatch`，统一为 `setGlass(const GlassStyle&)` 与 `setGlass(Fn&&)` 回调（支持链式 `setXxx()` 同值锁定与 `setXxx(Inherit)` 单字段恢复继承）；桥接同步 `protectedEffectIds` 至 `SurfacePipeline`。
    - `src/animatedwidgets/theme/effectregistry.cpp`：禁止注册保留 ID `"glass"`，避免与 `GlassStyle` 冲突。
    - `src/animatedwidgets/theme/internal/pipelineeffectsync.h`、`src/animatedwidgets/theme/internal/pipelineeffectsync.cpp`：切至 `style/glassstyle.h`，同步 `blurAlgorithm`/`blurOutput`，新增 `resolveInheritedGlass()`，全路径尊重 `SurfacePipeline::isEffectProtected()`。
    - `include/animatedwidgets/shadow/shadowwidget.h`、`src/animatedwidgets/shadow/shadowwidget.cpp`：切至 `style/glassstyle.h` 并移除对 `glasspatch.h` 的直接依赖，继续通过受保护内置 `DropShadowEffect` 维护阴影渲染与布局边距。
    - `plugins/styleeditor/utils/stylewidgetbindings.h`、`styleeditor/utils/stylecodegenerator.h`、`styleeditor/utils/stylecodegenerator.cpp`：切离 `GlassPatch`，改用 `GlassStyle` 链式 setter 回调预览并合并生成 `widget->effects()->setGlass([](animatedwidgets::GlassStyle& style) { ... });`。
    - `tests/tstthemeresolver.cpp`、`tests/tsteffecttheme.cpp`、`tests/tstglass.cpp`、`tests/tststylepropertybuilder.cpp`、`tests/tststage4theme.cpp`、`tests/tststage5theme.cpp`、`tests/tstsurfacefill.cpp`：同步调用方与测试，补充 S03 专项回归用例。
- **新旧特效配置模型的衔接方式**：
  - 统一特效数据模型由 `EffectStyleData`、`EffectPolicy`（`Inherit` / `Enable` / `Disable`）与强类型 `GlassStyle`（`"glass"`）、`ShadowStyle`（`"animatedwidgets.dropshadow"`）、`SheenStyle`（`"sheen"`）、`SpotlightStyle`（`"spotlight"`）构成，全部继承 `EffectStyleTag` 并直接接入 `ThemeData` / `ButtonStyleBase` 的 `add()`、`disable<T>()`、`remove<T>()` 与 `contains<T>()`。
  - `StyleResolverV2` 输出结构化的 `ResolvedStyleV2::glass`、`ResolvedStyleV2::shadow` 与 `ResolvedStyleV2::resolvedEffects`（`QVector<ResolvedEffect>`），可直接接入 `PipelineEffectSync` 与 `SurfacePipeline`；`ShadowWidget` 等自带内置阴影的宿主通过 `handlesShadowBuiltIn = true` 仅从 `ResolvedStyleV2::shadow` 消费阴影，避免与通用视觉特效栈冲突。
  - 旧 V1 `GlassPatch` 仅随按值持有它的 `StyleRulePatch` 与 V1 `ThemeCodec` 保留至 S10；`SurfaceEffects`、`ShadowWidget`、`plugins/styleeditor` 与 `styleeditor` 已在本阶段完成与 `GlassPatch` 公开依赖的剥离。
- **整体覆盖与默认参数恢复机制**：
  - `StyleResolverV2` 按从低到高的完整优先级（`defaults` → 有效 Replace 基底/全局主题及外到内作用域的 `themeEffects` → 无角色类型链〔族→具体→变体〕→ 同角色类型链 → `instanceOverrides`）执行 `EffectStyleData::upsertInOrder()`，高优先级同类型声明整份替换低优先级条目，不跨层合并任何参数。
  - 物化阶段：`"glass"` 从全新 `GlassStyle{}` 默认值（`enabled = true`）出发仅覆写命中层显式字段；视觉特效与阴影从 `EffectSchema::defaultPropertyValues()` 及 `schema->defaultZOrder` 出发仅覆写命中层显式字段。显式添加空配置（如 `GlassStyle()`、`SheenStyle()`）即按该特效完整默认值生效；`disable<T>()` 阻断低优先级规则；`remove<T>()` 清除当前层条目并恢复向下继承。
- **特效实例复用与失效条件**：
  - `PipelineEffectSync` 对已挂载且 `ThemeEffectOrigin { registryIdentity, factoryGeneration }` 一致的 `ThemeManaged` 特效执行原地复用，不销毁或重建实例；`EffectRegistry::applyValidatedProperties()` 对等值属性跳过写入，保留进行中的扫描/淡入动画与阴影缓存；重复应用相同解析结果返回 `AdapterApplyResult::Unchanged`。
  - 仅在特效从目标列表移除、被禁用/抑制，或 `EffectRegistry` 上下文/工厂代数（`ThemeEffectOrigin`）变更时才卸载或重建实例。`ExplicitOwned` 实例与宿主通过 `SurfacePipeline::setEffectProtected()` 标记的内置特效（如 `ShadowWidget` 的 `DropShadowEffect`）均不受主题同步覆盖、移除或抑制。
  - `GlassSurface::setGlassStyle()` 与 `PipelineEffectSync::applyGlass()` 对等值 `GlassStyle` 短路，避免无意义缓存失效；未启用玻璃时保持惰性分配。
- **特效声明顺序与实际绘制顺序**：
  - 声明层（`EffectStyleData::upsertInOrder`）与管线层（`SurfacePipeline::insertEffect`）采用一致规则：首次添加追加至末尾；同类型覆盖原地替换并保留首次出现的位置；禁用标记在声明序列中保留原位置，若更高层重新启用则沿用该位置；移除后重新添加追加到当前声明序列末尾。
  - 运行时 `SurfacePipeline::reorderEffects()` 将 `ThemeManaged` 特效按解析后的稳定声明顺序排列，其后保持 `ExplicitOwned` 实例的相对声明顺序。
  - 实际绘制阶段 `SurfacePipeline::paintPass()` 在每个 `RenderPass` 内仅收集该阶段启用的活动特效，并使用 `std::stable_sort` 按 `zOrder` 升序排序，相同 `zOrder` 严格保持声明顺序；玻璃在 `paintBackdrop()` 与 `paintBorderEffects()` 独立绘制，静态特效配置不参与交互状态组合或插值。
- **`GlassStyle` 模块归属与 AVX2 处理**：
  - `GlassStyle`、`GlassConstraints` 与 `ResolvedGlass` 统一归属 `AnimatedWidgetsStyle`（`include/animatedwidgets/style/glassstyle.h`），`Q_GADGET` moc 仅在 `AnimatedWidgetsStyle` 生成一次，旧路径 `include/animatedwidgets/glass/glassstyle.h` 已删除。
  - 公开头文件彻底移除 `#ifdef ANIMATEDWIDGETS_GLASS_HAS_AVX2`，无条件声明 `BlurAlgorithm { Auto, OriginalGaussian, OptimizedGaussian, BoxGaussian, SimdGaussian }` 并以 `Auto` 为默认值。
  - `ANIMATEDWIDGETS_GLASS_HAS_AVX2` 降为 `AnimatedWidgetsWidgets` 的 `PRIVATE` 编译定义；运行时由 `BlurProcessor::hasSimdGaussianSupport()` 保留 `supportsAvx2()` CPU 能力检测，在无 AVX2 构建或不支持 AVX2 的 CPU 上安全回退至 `OptimizedGaussian`。
- **Qt 5 / Qt 6 最小构建与非 GUI 测试验证结果**（均基于最终代码版本执行）：
  - **Qt 6.8.3（MSVC Debug）**：
    - 非 GUI 构建与测试：`tstthemeresolver`（含 `AnimatedWidgetsStyle` 与新增 `v2EffectsWholeReplacementDisableInheritStableOrderAndGlass`）、`tststylepropertybuilder` 构建均通过（exitCode 0）；CTest `^(tstthemeresolver|tststylepropertybuilder)$` **2/2 Passed**。
    - 受影响 GUI 与插件目标（按约定仅编译）：`tsteffecttheme`（含 `AnimatedWidgetsWidgets`）、`tstglass`、`tststage4theme`、`tststage5theme`（含 `AnimatedWidgetsPreviewCatalog`、12 个 `animatedwidgetsstyleeditor*` 分类插件与 `tststage5plugin`）、`tstsurfacefill` 均编译链接通过（exitCode 0）。
  - **Qt 5.15.2（MSVC Debug）**：
    - 非 GUI 构建与测试：`tstthemeresolver`、`tststylepropertybuilder` 构建均通过（exitCode 0）；CTest `^(tstthemeresolver|tststylepropertybuilder)$` **2/2 Passed**。
    - 受影响 GUI 与插件目标（按约定仅编译）：`tsteffecttheme`、`tstglass`、`tststage4theme`、`tststage5theme`（含 12 个分类插件与 `tststage5plugin`）、`tstsurfacefill` 均编译链接通过（exitCode 0）。
  - 静态边界核对：`include/` 与 `tests/` 零残留 `ANIMATEDWIDGETS_GLASS_HAS_AVX2`；全仓非 `demo/` 零残留 `glass/glassstyle.h`；`AnimatedWidgetsStyle` 零 `Qt::Widgets` / `QWidget` / `VisualEffect` / `Theme*` 代码依赖；`SurfaceEffects`、`ShadowWidget`、`stylewidgetbindings.h`、`stylecodegenerator.cpp` 零 `GlassPatch` 公开依赖。
- **待验证与后续阶段范围**：
  - `tsteffecttheme`、`tstglass`、`tststage4theme`、`tststage5theme`、`tstsurfacefill` 为 `QTEST_MAIN` GUI 测试，按项目约定本阶段仅完成双版本编译校验，其运行时行为列为待验证（或按需由用户显式授权运行）。
  - `Theme` 公开值类型切换、`ThemeManager`/`ThemeContext`（S04）、`ThemeScope`/`ThemeBinding` V2 绑定（S05）、全库控件族迁离 V1 补丁（S06–S08）及 `GlassPatch` 最终删除（S10）按分阶段计划留待后续阶段实施。

### S02 · 分层解析、组合状态与颜色推导（第三轮待复审交付）

- **阶段与状态**：S02 · [已通过](#s02-第三轮结论)。以下保留第三轮交付记录。
- **本轮差异范围**：
  - `src/animatedwidgets/style/internal/resolvedstateplan.h`：移除 `relevantStateKeys`，新增线程安全的 `cachedStateCount()`、`cachedStateKeys()`、`copyCachedState()` 与结构属性收集 `collectDeclaredStateProperties()`。
  - `include/animatedwidgets/style/resolvedstylev2.h`、`src/animatedwidgets/style/resolvedstylev2.cpp`：
    - 移除 `relevantStates()` 及基于采样键的相等与差异计算；新增只读 `cachedStateCount()`；
    - `ResolvedStyleV2::operator==` 按解析模式直接比较：双按需模式比较 `ResolvedStatePlan::structurallyEquals()`，双显式模式比较 `states`，跨模式返回 `false`；全程不触发未访问状态求值或缓存填充；
    - `StyleDiffV2` 新增 `replaceStates` 与 `replacementStates`，并将 `!statePlanChanged` 与 `!replaceStates` 纳入 `isEmpty()`；按四种模式切换（按需→按需、按需→显式、显式→按需、显式→显式）分别处理，确保 `applyTo()` 严格闭环还原目标快照。
  - `src/animatedwidgets/style/styleresolverv2.cpp`：彻底删除 `computeRelevantStates()` 交叉组合生成逻辑；实现 `ResolvedStatePlan` 缓存查询与结构属性收集。
  - `include/animatedwidgets/style/stylederivation.h`：将 `AutoDerivationConfig::forButton()` 默认步长由 `8` 对齐为现有按钮默认值 `15`（S06 仍按实例 `darkerStep()` 显式传入）。
  - `tests/tstthemeresolver.cpp`：新增 `v2PlanStructuralDiffModeSwitchAndZeroSpeculativeCache`，覆盖 D-030、D-031、D-032 全部回归场景及 `forButton()` 默认步长校验。
  - `docs/theme_public_api_design.md`、`docs/style_system_review.md`：更新 S02 状态为“待复审”并更新复杂度与交接记录。
- **针对第二轮问题的逐项修正结果**：
  - **D-030（P1 · 组合结果变化时的相等、空差异与类别失效）**：`ResolvedStyleV2::operator==` 在按需模式下直接比较解析计划结构（涵盖候选层序列、每层属性/状态包、语义绑定、支持状态与推导参数），同层与跨层 `Focus`/`Checked` 规则分属不同结构，立即判不等；`StyleDiffV2::isEmpty()` 纳入 `statePlanChanged`，结构变化时按变更计划中声明的状态属性及推导字段标记 `StyleChangeCategories`（如 `borderColor` 标 `Color`），仅对 `previous` 已缓存的活跃状态重算增量，`applyTo()` 原子替换 `statePlan` 并失效旧缓存。覆盖冷缓存、已缓存组合、等价计划重建及跳过空差异的真实调用路径。
  - **D-031（P1 · 四种解析模式切换闭环）**：
    - 按需 → 显式：置 `statePlanChanged = true`、`statePlan = nullptr`、`replaceStates = true` 并深拷贝完整 `next.states` 到 `replacementStates`，`applyTo()` 整体替换 `target.states`，彻底杜绝同值字段在切至显式表时丢失；
    - 显式 → 按需：置 `statePlanChanged = true`、`statePlan = next.statePlan`，`applyTo()` 挂载新计划并清空 `target.states`，且 `compute()` 过程不预热新计划缓存；
    - 显式 → 显式：保持精确增量差异（含同值、部分修改、空状态包与状态移除）；
    - 按需 → 按需：等价结构快速短路，结构变化时替换计划并按需重算已缓存活跃状态。
  - **D-032（P2 · 彻底移除交叉组合预生成）**：完全删除 `computeRelevantStates()` 及其 `P × M` / `P × I` 交叉组合尝试循环；`resolve()`、`operator==` 与冷缓存下的 `StyleDiffV2::compute()` 均执行 **0 次**未访问状态求值，双方 `cachedStateCount()` 保持为 `0`。
  - **非阻塞对齐**：`AutoDerivationConfig::forButton()` 默认 `darkerStep` 统一为 `15`（与现有 `AnimatedButtonBase::m_darkerStep` 一致）。
- **更新后的精确算法复杂度说明**：
  设活跃候选层数为 $L$、活跃层声明的总属性与状态包条目规模为 $M$（单层均值 $S_L$ 个状态包）、基础属性数为 $P_b$、状态属性数为 $P_s$、缓存中已访问的不同规范状态数为 $K$（冷缓存时 $K = 0$）、显式模式下的请求状态数为 $R$：
  - **计划构建（`StyleResolverV2::resolve()`）**：时间 $O(L + P_b \cdot L + M)$（按需模式零组合预生成；显式模式另加 $O(R \cdot L \cdot S_L \cdot P_s)$），空间 $O(L + P_b + M)$（不随状态数 $N$ 指数增长）。
  - **首次查询某规范状态（冷命中）**：时间 $O(L \cdot S_L \cdot P_s)$，额外缓存空间 $O(P_s)$。
  - **缓存命中查询**：时间 $O(\log K)$（`std::map` 指针稳定查找），额外空间 $O(1)$。
  - **结构比较（`operator==` / `structurallyEquals`）**：按需模式时间 $O(L + M)$、额外空间 $O(1)$，不访问或填充任何状态缓存；显式模式时间 $O(R \cdot P_s)$。
  - **差异计算（`StyleDiffV2::compute()`）**：
    - 按需 → 按需（结构等价短路）：时间 $O(P_b + L + M)$，额外空间 $O(1)$，缓存增长 $0$；
    - 按需 → 按需（结构变化）：结构属性分类 $O(M)$ + 仅重算 `previous` 已缓存活跃状态 $O(K \cdot L \cdot S_L \cdot P_s)$，冷缓存下 $K = 0$ 时缓存增长 $0$；
    - 按需 → 显式：时间 $O(P_b + M + R \cdot P_s)$，空间 $O(R \cdot P_s)$；
    - 显式 → 按需：时间 $O(P_b + M + R \cdot P_s)$，新计划缓存增长 $0$；
    - 显式 → 显式：时间 $O(P_b + R \cdot P_s)$，空间 $O(R \cdot P_s)$。
- **Qt 5 / Qt 6 最小构建与非 GUI 测试结果**：
  - Qt 6.8.3（MSVC Debug）：构建 `tstthemeresolver`（含 `AnimatedWidgetsStyle`）通过（exitCode 0）；运行 CTest `^tstthemeresolver$` **1/1 Passed**。
  - Qt 5.15.2（MSVC Debug）：构建 `tstthemeresolver`（含 `AnimatedWidgetsStyle`）通过（exitCode 0）；运行 CTest `^tstthemeresolver$` **1/1 Passed**。
  - 注：本轮未改动 `surfacefill.*` 或 `AnimatedWidgetsWidgets`，复用上一轮已通过的 `tstsurfacefill` 编译校验结果。
- **待验证项与下一阶段依赖**：
  - 待复审项：独立复审者复核 D-030、D-031、D-032 修正、复杂度说明与回归验证。S03 待 S02 复审通过后启动。

### S02 · 分层解析、组合状态与颜色推导（第二轮待复审交付）

- **阶段与状态**：S02 · [待修正](#s02-第二轮结论)。以下保留第二轮交付记录。
- **本轮差异范围**：
  - 新增内部头（1）：`src/animatedwidgets/style/internal/resolvedstateplan.h`（定义不可变按需解析计划 `ResolvedStatePlan`、`CompiledCandidateLayer`、`CachedStateEntry`，以 `std::map` + `QMutex` 提供线程安全且指针稳定的按需状态缓存）。
  - 修改文件（7）：
    - `include/animatedwidgets/style/stylederivation.h`、`src/animatedwidgets/style/stylederivation.cpp`：新增 `AutoFallbackPolicy { BaseOnly, ButtonLegacy }`、`AutoDerivationConfig::forButton()` 及 `StyleDerivationUtils::deriveAutoFactor()`。
    - `src/animatedwidgets/style/surfacefill.cpp`：提取共享 `compositeImageOverlay()`（Porter-Duff source-over），由 `SurfaceFill::adjusted()` 与 `SurfaceFill::withIntensity()` 共用，保留无前置遮罩时的原 Auto 结果并在已有遮罩上正确合成。
    - `include/animatedwidgets/style/resolvedstylev2.h`、`src/animatedwidgets/style/resolvedstylev2.cpp`：`ResolvedStyleV2` 与 `StyleResolveTrace` 挂载不可变 `QSharedPointer<const ResolvedStatePlan>`；新增 `isStateResolved()`、`relevantStates()`；`StyleResolveTrace::find()` 与 `ResolvedStyleV2::property()` 共用同一套支持状态过滤、互斥归一化与基础属性回退逻辑；`StyleDiffV2` 基于 `relevantStates()` 集合计算状态差异并在 `applyTo()` 时原子切换 `statePlan`。
    - `include/animatedwidgets/style/styleresolverv2.h`、`src/animatedwidgets/style/styleresolverv2.cpp`：空 `requestedStates` 默认挂载 `ResolvedStatePlan`（非空 `requestedStates` 保留为显式预计算与限定范围入口）；实现同层 `ButtonLegacy` Auto 回退策略；按内置属性目标类型重写 `validateSnapshot()` 并支持 `CustomPropertyValidator` 扩展钩子；`resolveCoefficient()` 改用严格数值解析，拒绝错类型静默归零。
    - `CMakeLists.txt`：将 `src/animatedwidgets/style/internal/resolvedstateplan.h` 注册至 `animatedwidgets_style_sources`。
    - `tests/tstthemeresolver.cpp`：新增 `v2OnDemandCombinedStatesAutoFallbackImageOverlayStrictValidationAndTrace` 回归测试槽，逐项覆盖 D-025 至 D-029。
    - `docs/theme_public_api_design.md`、`docs/style_system_review.md`：将 S02 更新为“待复审”并补充本轮架构说明与验证结果。
- **D-025 架构设计与复杂度说明**：
  - **通用组合状态解析算法**：`StyleResolverV2::resolve()` 在一次解析中先完成候选层构建（截断最近 `Replace`、按角色优先与类型链排序、对局部 `defaults`/`instanceOverrides` 做深隔离拷贝、对主题与作用域快照仅持不可变 `ThemeSnapshotPtr`）与系数求解，生成不可变的 `ResolvedStatePlan`。任意组合状态 `S` 经统一的 `normalizeStates(S, supportedStates)`（过滤不支持位、`Disabled` 屏蔽 `Hover`/`Pressed`/`Focus`、`Pressed` 取代 `Hover`）后，按位掩码子集匹配（`effectiveStates.containsAll(bagStates)`）、冲突序比较（状态数多者优先，同数按 `disabled > pressed > focus > error > readonly > checked > selected > hover`）及 4 步可推导交互背景规则（含交互态多状态 → 匹配持续态推导 → 单一交互态 → 基础背景推导）按需逐层求解，全程无硬编码控件分支、无枚举组合表。
  - **是否需要预生成状态组合**：**否**。默认空 `requestedStates` 不预生成任何状态幂集（零 2^N 展开）。`requestedStates` 保留为显式预计算/范围限定优化入口，且非空时可通过 `isStateResolved()` 明确区分“未请求求解”与“已求解并回退基础值”。
  - **时间与空间复杂度**：设候选层数为 $L$、活跃层显式声明的状态包总数为 $E$（单层均值 $S_L$）、状态属性数为 $P_s$、支持的基础状态数为 $N$、已查询的不同规范组合数为 $K$：
    - `resolve()` 构建计划：$O(L + P_b + N + E)$ 时间与空间（$P_b$ 为基础属性数）；不生成 $2^N$ 幂集。
    - 首次按需查询某一规范组合状态：$O(L \cdot S_L \cdot P_s)$ 时间；写入缓存占 $O(P_s)$ 空间。
    - 命中缓存的后续查询：$O(\log K)$ 查找（`std::map` 节点容器），避免在绘制或 getter 中反复执行完整分层解析。
    - `StyleDiffV2::compute()` 与 `operator==`：仅对 `relevantStateKeys`（由支持单态、活跃层显式声明状态包、持续态×交互态推导集及跨层持续态×多态交互并集构成，规模 $O(N + E)$）求并对比，时间 $O((N + E) \cdot L \cdot S_L \cdot P_s)$、空间 $O(N + E)$，杜绝指数级爆炸。
  - **缓存设计、生命周期、失效策略与线程安全边界**：
    - 缓存（`std::map<quint16, CachedStateEntry>`）内嵌于不可变 `ResolvedStatePlan` 中，由 `QSharedPointer<const ResolvedStatePlan>` 共享管理；因计划构建后永不修改，缓存条目在计划生命周期内始终有效，无需手动清理单条缓存。
    - 主题、作用域、覆盖或推导系数任一变化均通过重新 `resolve()` 生成新 `ResolvedStatePlan` 并在 `StyleDiffV2::applyTo()` 中整体替换指针，旧计划及其缓存随最后一个引用自动释放，杜绝陈旧缓存。
    - `ResolvedStatePlan::resolveState()` 使用 `QMutex` 保护缓存读写；`std::map` 节点稳定性保证插入新状态时不会令已返回的 `const ResolvedStateStyle*` 与 `const PropertyResolveTrace*` 指针失效，且已有键按需补填 trace 时原地填充不移动 `ResolvedStateStyle`。
  - **新增状态或新控件的接入成本**：
    - 新增控件：仅需声明 `typeChain`、支持的单态集合 `supportedStates`、`semanticBindings` 及 `autoDerivation`（如按钮选用 `AutoDerivationConfig::forButton()`），无需维护任何组合状态表。
    - 新增 `StyleState` 枚举位：仅需在 `styleprimitives.cpp` 键表、`kConflictPriorityOrder`（及 `kPersistentMask`/`kInteractiveMask` 分类）各追加一项，所有组合匹配、规范化、缓存与 `StyleDiffV2` 自动生效。
- **D-025 至 D-029 回归验证结果**：
  - **D-025**：空 `requestedStates` 下验证 `checked:hover` 显式命中、仅设 `checked` 时 `checked:hover`/`checked:pressed`/`checked:disabled` 按需推导、`focus:hover` 与 `checked:focus:hover` 冲突裁决、`error`/`readonly`/`selected` 及 `error:hover`/`readonly:focus`/`selected:disabled`、不支持状态过滤、仅改组合状态色产出非空 `Fill` `StyleDiffV2` 及 `applyTo()` 闭环、等价计划产出空 `StyleDiffV2`，以及非空 `requestedStates` 下 `isStateResolved()` 区分未求解状态（Qt 6 & Qt 5 均通过）。
  - **D-026**：`AutoDerivationConfig::forButton(15)` 下验证同层 `Normal=red + Hover=blue` 时 `Pressed`/`Checked` 均从 `Hover` 推导一级（115）；同层新增 `Pressed=purple` 时 `Checked` 直接复用 `Pressed`；仅 `Normal` 时按两级（130）推导；显式设置 `pressedIntensity(0.0)`/`checkedIntensity(0.0)` 时跳过同层兄弟回退保持 `Normal`；跨层时高优先级 Scope 仅设 `Normal=red` 绝不借用下层 Theme 的 `Hover=blue`（Qt 6 & Qt 5 均通过）。
  - **D-027**：验证无前置遮罩图片 `adjusted(108)` 保持原 `QColor(0, 0, 0, 12)`；显式 `checkedIntensity = -0.5`（白色遮罩 Alpha 128）叠加 Auto `Hover` / Auto `Pressed` 后经 source-over 保留白色选中反馈且与普通 `Hover`/`Pressed` 区分；原图自带彩色遮罩叠加 Auto `Hover` 时正确保留原色调并叠加 Alpha（Qt 6 & Qt 5 均通过）。
  - **D-028**：验证合法零值（`0` / `0.0`）零报错；`hoverIntensity`/`borderWidth` 写入 `QColor`、`pressedIntensity` 写入字符串、`disabledOpacity` 写入 `NaN`、`cornerRadius` 写入小数 `1.6`、`animationDuration` 写入 `uint64` 溢出、`accentColor` 写入整数、`iconHint` 写入整数、自定义属性经 `CustomPropertyValidator` 校验失败均精确返回对应字段路径；且运行期遇到错类型 `QColor` 系数时保持 `std::nullopt` 回退 Auto 而非归零（Qt 6 & Qt 5 均通过）。
  - **D-029**：验证 `trace.find()` 对 `Disabled | Hover`、`Pressed | Hover`、被 `supportedStates` 过滤的状态（如不支持的 `Checked`）及静态基础属性（`Hover` 下查 `cornerRadius`）与 `ResolvedStyleV2::property()` / `backgroundFill()` 返回值完全一致（Qt 6 & Qt 5 均通过）。
- **Qt 5 / Qt 6 最小构建与测试结果**：
  - Qt 6.8.3（MSVC Debug）：构建 `tstthemeresolver`（含 `AnimatedWidgetsStyle`）通过（exitCode 0）；运行 CTest `^tstthemeresolver$` **1/1 Passed**；编译校验 `tstsurfacefill`（GUI 测试仅编译）通过（exitCode 0）。
  - Qt 5.15.2（MSVC Debug）：构建 `tstthemeresolver`（含 `AnimatedWidgetsStyle`）通过（exitCode 0）；运行 CTest `^tstthemeresolver$` **1/1 Passed**；编译校验 `tstsurfacefill`（GUI 测试仅编译）通过（exitCode 0）。
- **待验证项与下一阶段依赖**：
  - 待复审项：独立复审者复核 D-025 至 D-029 修正与回归验证。S03 待 S02 复审通过后启动。

### S02 · 分层解析、组合状态与颜色推导（待复审交付）

- **阶段与状态**：S02 · [待修正](#s02-复审)。以下保留首次交付记录。
- **起始基线及本阶段差异范围**：
  - 起始基线：S01 第三轮已通过工作区（源码基线 `bf543af`）。
  - 新增文件（6，全部位于 `AnimatedWidgetsStyle` 纯数据层）：
    - `include/animatedwidgets/style/stylederivation.h`、`src/animatedwidgets/style/stylederivation.cpp`：`AutoDerivationConfig`、`DerivationCoefficients`、`StyleDerivationUtils`（双向显式强度 / 单次禁用透明度 / 未设系数回退 Auto 行为）。
    - `include/animatedwidgets/style/resolvedstylev2.h`、`src/animatedwidgets/style/resolvedstylev2.cpp`：`StyleSourceLayer`、`ResolveValueOrigin`、`PropertyResolveTrace`、`StyleResolveTrace`、`ResolvedStateStyle`、`ResolvedStyleV2`（含规范化状态查找）与闭环 `StyleDiffV2`。
    - `include/animatedwidgets/style/styleresolverv2.h`、`src/animatedwidgets/style/styleresolverv2.cpp`：`SemanticPropertyBinding`、`ScopeLayerV2`、`StyleResolveInputV2`、`StyleResolveResultV2`、`StyleResolverV2`（`resolve()`、`validateSnapshot()`、`normalizeStates()`、`isHigherStatePriority()`、`standardButtonBindings()`）。
  - 修改文件（5）：
    - `include/animatedwidgets/style/surfacefill.h`、`src/animatedwidgets/style/surfacefill.cpp`：新增 `SurfaceFill::deriveColor()`、`applyDisabledOpacity()`、`withIntensity()`（显式有符号双向曲线，支持纯色/线性/径向/锥形/网格/Aurora/图片遮罩合成，纯黑可稳定提亮、完全透明保持透明）与 `withDisabledOpacity()`（仅缩放整体 `m_opacity` 一次，不重复缩放色标 Alpha）。
    - `CMakeLists.txt`：将上述 6 个文件注册至 `animatedwidgets_style_sources`（保持 `AnimatedWidgetsStyle` 仅依赖 `AnimatedWidgetsCore` 与 `Qt::Gui`）。
    - `tests/tstthemeresolver.cpp`：新增 4 组 S02 纯数据非 GUI 单元测试槽函数，覆盖 D-002、D-004、D-006、D-007、D-013、D-018 及 `StyleDiffV2` / `StyleResolveTrace` / `validateSnapshot()`。
    - `docs/theme_public_api_design.md`、`docs/style_system_review.md`：更新 S02 状态为“待复审”并登记本交付记录。
- **关键设计决策**：
  - **保留来源层的逐属性解析（D-002、D-007）**：按 `InstanceOverride > ScopePatch（内→外，每层先显式控件规则后作用域全局语义映射，在最近 Replace 处截断外层与全局主题）> ThemeRule（角色优先、变体→具体类型→控件族，独立于 add() 顺序）> SemanticGlobal（支持主/备全局属性回落如 `surfaceColor -> backgroundColor`）> WidgetDefault` 逐候选层匹配，禁止提前扁平化。
  - **两阶段系数与状态求解（D-004、D-013）**：Pass 1 先跨层解析四个推导系数（显式 `0.0` 覆盖继承、`Inherit` 清除并回落外层、全缺省保留 Auto），Pass 2/3 再用最终系数解析基础属性与组合状态；仅改系数时相关派生状态重算并在 `StyleDiffV2` 中标记 `StyleChangeCategory::Fill`。
  - **组合状态规范化、冲突裁决与 4 步背景专用顺序（D-006）**：`Disabled` 屏蔽 `Hover`/`Pressed`/`Focus` 并保留持续态，`Pressed` 取代 `Hover`，`ReadOnly` 保留 `Focus`；等状态数冲突按 `disabled > pressed > focus > error > readonly > checked > selected > hover` 裁决；可推导交互背景严格执行“含当前交互态的显式多状态 → 匹配持续态推导 → 显式单一交互态 → 本层基础背景推导（含 `Checked` 先推导再叠交互态）”。
  - **双向颜色曲线与 D-018 单次禁用倍率**：`intensity ∈ [-1, 1]` 显式正值恒向黑混合、负值恒向白混合（纯黑 `#000000` 可提亮、完全透明保持透明、图片叠黑/白半透明遮罩并支持叠加合成）；`disabledOpacity ∈ [0, 1]` 对 `SurfaceFill` 仅缩放 `m_opacity` 一次（整体 `0.8` × 色标 `0.5` × 倍率 `0.45` = 有效 Alpha `0.18`），对独立 `QColor` 仅缩放自身 Alpha 一次。
  - **兼容性与模块边界**：保持 V1 `StyleResolver` / `ResolvedStyle` / `StyleDiff` / `Theme` 等现有实现零破坏，S01 值语义/快照隔离/特效顺序完全保留；静态扫描确认 `style/` 无 `Qt::Widgets` / `QWidget` / `VisualEffect` 依赖。
- **验收场景 → 实现入口 → 静态或运行证据**：
  - 双向曲线、纯黑/透明/多类型填充、Auto 回退与 D-018 单次倍率（`0.8 × 0.5 × 0.45 = 0.18`） → `SurfaceFill::{deriveColor,applyDisabledOpacity,withIntensity,withDisabledOpacity}` / `StyleDerivationUtils` → `tstthemeresolver::v2BidirectionalColorAndFillDerivation`（Qt 6 & Qt 5 均通过）
  - D-002 规则优先于语义映射、角色优先与 `add()` 顺序无关、D-007 五行红底蓝悬停表、跨层 Scope/Replace 截断、透明 vs `Inherit` 与 `surfaceColor` 回退 → `StyleResolverV2::resolve()` → `tstthemeresolver::v2LayeredPriorityRoleFirstTypeChainAndOrderIndependence`（Qt 6 & Qt 5 均通过）
  - 状态规范化、D-006 四行冲突表（`checked+disabled`、`checked+pressed`、`checked+focus+hover` 背景与边框）、`checked+hover` 级联推导与 `error+hover` → `StyleResolverV2::{normalizeStates,isHigherStatePriority,resolve}` → `tstthemeresolver::v2CombinedStatesConflictResolutionAndBackgroundRule`（Qt 6 & Qt 5 均通过）
  - 仅改系数触发重算与差异、D-013 显式零覆盖与 `Inherit` 恢复、闭环 `StyleDiffV2`、`StyleResolveTrace` 与 `validateSnapshot()` → `StyleDiffV2` / `StyleResolveTrace` / `StyleResolverV2::validateSnapshot()` → `tstthemeresolver::v2CoefficientChangeDiffTraceAndValidation`（Qt 6 & Qt 5 均通过）
- **Qt 5 / Qt 6 最小构建与测试结果**：
  - Qt 6.8.3（MSVC Debug）：构建 `tstthemeresolver`（含 `AnimatedWidgetsStyle`）通过（exitCode 0）；运行 CTest `^tstthemeresolver$` **1/1 Passed**；编译校验 `tstsurfacefill`（含 `AnimatedWidgetsWidgets`，GUI 测试仅编译）通过（exitCode 0）。
  - Qt 5.15.2（MSVC Debug）：构建 `tstthemeresolver`（含 `AnimatedWidgetsStyle`）通过（exitCode 0）；运行 CTest `^tstthemeresolver$` **1/1 Passed**；编译校验 `tstsurfacefill`（含 `AnimatedWidgetsWidgets`，GUI 测试仅编译）通过（exitCode 0）。
- **待验证项、已知限制和下一阶段依赖**：
  - 待复审项：独立复审者按 S02 范围及 D-002、D-004、D-006、D-007、D-013、D-018 核对实现、单测与交接记录。
  - 待后续阶段验证项：统一特效启用/禁用/默认参数展开、`GlassStyle` 上移及 `SurfacePipeline` 接入属 S03；公开值类型 `Theme` 切换、`ThemeManager` 事务发布及空白渲染器标识发布校验语义属 S04；控件绑定接入与实际绘制验证属 S05–S08；`tstsurfacefill` 属 GUI 测试，按约定本阶段仅完成编译验证。

### S01 · 稀疏样式数据与公共 API（第三轮待复审交付）

- **阶段与状态**：S01 · [已通过](#s01-第三轮复审结论)。以下保留第三轮交付记录。
- **本轮差异范围**：
  - `include/animatedwidgets/style/surfacefill.h`、`src/animatedwidgets/style/surfacefill.cpp`：新增 `SurfaceFill::detachedCopy() const`，直接分离 `m_imageSource`（经 `StyleSnapshotUtils::detachedString`）与内部容器（`m_stops` / `m_meshPoints` / `m_auroraRibbons` 的 `.detach()`），不调用有副作用的公开 `setImageSource()`，保留原始 `m_type`、`m_image`（及其 `cacheKey`）及全部有效字段。
  - `src/animatedwidgets/style/internal/stylesnapshotutils.h`、`src/animatedwidgets/style/internal/stylesnapshotutils.cpp`：公开内部静态方法 `StyleSnapshotUtils::detachedString()` 供 style 层复用；移除原 `detachedSurfaceFill` 迂回实现，在 `detachedValue()` 中直接委托 `SurfaceFill::detachedCopy()`。
  - `src/animatedwidgets/style/styleprimitives.cpp`：`StyleTargetKey::make()` 对 `widgetType` 与 `role` 在写入边界做字符串独立拷贝。
  - `src/animatedwidgets/style/rendererref.cpp`：`RendererRef::byId()` 与 `detachedCopy()` 对 `m_rendererId` 做字符串独立拷贝。
  - `src/animatedwidgets/style/effectstyledata.cpp`：`EffectStyleData::enabled()`、`disabled()`、`setProperty()`（键）、`detachedCopy()` 与 `upsertInOrder()` 对 `effectId` 及属性键做字符串独立拷贝。
  - `src/animatedwidgets/style/widgetstyledata.cpp`：`StatePropertyBag::setProperty()`（键）、`WidgetStyleData::setProperty()`（键）与 `WidgetStyleData::detachedCopy()`（`StyleTargetKey::make()`）在写入与复制边界完成字符串分离。
  - `src/animatedwidgets/style/themedata.cpp`：`ThemeData::create(name)`、`ThemeData::create(name, base)`、`setNativeStyleSheet()`（改为复用 `StyleSnapshotUtils::detachedString`）与 `setGlobalProperty()`（键）在入口处分离字符串。
  - `tests/tstthemeresolver.cpp`：补充 4 组最小回归验证（图片路径缓冲修改隔离；主题名/派生名/角色名/特效 ID/渲染器 ID/属性键缓冲修改隔离与原键查找；`Image -> Solid` 与 `Image -> None` 经写入、派生与快照往返保持类型与有效内容）。
  - `docs/theme_public_api_design.md`、`docs/style_system_review.md`：更新 S01 状态为“待复审”并登记本轮交付记录。
- **针对第二轮问题的逐项修正结果**：
  - **D-022（剩余项 · P1）**：通过共享 `StyleSnapshotUtils::detachedString()` 与 `SurfaceFill::detachedCopy()` 彻底消除图片路径（不再经 `setImageSource` 的等值跳过分支）以及主题名、`StyleTargetKey` 类型/角色、`EffectStyleData::effectId`、`RendererRef::rendererId` 和属性映射键的外部 `QString::data()` 共享缓冲污染；且仅在入口与快照复制边界分离，无冗余深拷贝。
  - **D-024（P1）**：`SurfaceFill::detachedCopy()` 直接分离内部数据而不修改 `m_type`，`Image -> Solid` 与 `Image -> None` 写入主题、派生及 `fromSnapshot()` 往返均保持精确类型与有效值。
- **Qt 5 / Qt 6 最小构建与测试结果**：
  - Qt 6.8.3（MSVC Debug）：构建 `tstthemeresolver`（含 `AnimatedWidgetsStyle`）通过（exitCode 0）；运行 CTest `^tstthemeresolver$` **1/1 Passed**。
  - Qt 5.15.2（MSVC Debug）：构建 `tstthemeresolver`（含 `AnimatedWidgetsStyle`）通过（exitCode 0）；运行 CTest `^tstthemeresolver$` **1/1 Passed**。
- **待验证项与下一阶段依赖**：
  - 待复审项：独立复审者复核 D-022 剩余项与 D-024 修正及回归测试。S02 待 S01 复审通过后启动。

### S01 · 稀疏样式数据与公共 API（第二轮待复审交付）

- **阶段与状态**：S01 · [待修正](#第二轮结论)。以下保留第二轮交付记录。
- **本轮差异范围**：
  - `include/animatedwidgets/style/stateproxy.h`：为 `StateStyleProxy` 新增 `rebind()` 辅助以返回同存储、同 `StateSet` 的新 prvalue 视图。
  - `include/animatedwidgets/style/buttonstyles.h`、`src/animatedwidgets/style/buttonstyles.cpp`：`ButtonStyleBase` 全部链式 setter / `setRenderer` / `add` / `disable` / `remove` 区分 `&`（返回 `Derived&`）与 `&&`（返回 `Derived&&`）；`ButtonStateProxy` 全部 setter 区分 `&`（返回 `ButtonStateProxy&`）与 `&&`（按值返回新 prvalue）。
  - `include/animatedwidgets/style/themedata.h`、`src/animatedwidgets/style/themedata.cpp`：`ThemeData` 全部顶层 setter / `add` / `disable` / `clear` 区分 `&` 与 `&&` 保留值类别；`ThemeGlobalStateProxy` 全部 setter 区分 `&`（返回左值引用）与 `&&`（按值返回新 prvalue）；`setNativeStyleSheet()` 对输入 `QString` 独立拷贝防底层共享缓冲改写。
  - `include/animatedwidgets/style/effectstyledata.h`、`src/animatedwidgets/style/effectstyledata.cpp`、`include/animatedwidgets/style/shadowstyle.h`、`src/animatedwidgets/style/shadowstyle.cpp`、`include/animatedwidgets/style/sheenstyle.h`、`src/animatedwidgets/style/sheenstyle.cpp`、`include/animatedwidgets/style/spotlightstyle.h`、`src/animatedwidgets/style/spotlightstyle.cpp`：`EffectStyleBase` 及三个内置特效样式的所有链式 setter 同步保留值类别（`&` / `&&`）；`EffectStyleData::upsertInOrder()` 入口将 `EffectPolicy::Inherit` 统一归一为移除（`removeFromList`）。
  - `src/animatedwidgets/style/internal/stylesnapshotutils.cpp`：`detachedValue()` 对 `SurfaceFill`（深拷贝含 `imageSource` / `stops` / `meshPoints` / `auroraRibbons`）、`QString`、`QByteArray`、`QStringList`、`QImage` 建立独立载荷，其余有效 `QVariant` 叶子通过 `QVariant(value.metaType(), raw)`（Qt 6）/ `QVariant(type, raw)`（Qt 5）重建独立载荷，隔离调用方先前经 `QVariant::data()` 持有的堆地址；`detachedMap()` / `detachedHash()` 同步分离键字符串。
  - `tests/tstthemeresolver.cpp`：扩充 D-021（覆盖 setter / `add` / `disable` / `remove` / `setRenderer` / `clear` 右值拦截及右值代理 setter 返回 prvalue 的 `static_assert`，同时验证合法右值入 `add()` 与左值组合）、D-022（覆盖顶层与嵌套 `SurfaceFill`、大自定义 metatype、`QString` 保留可写地址改写后的原主题/派生主题/快照隔离）、D-023（主题层与按钮样式层均验证 `Inherit` 归一移除、重加顺延至末尾及 `disable` 保留原位）。
  - `docs/theme_public_api_design.md`、`docs/style_system_review.md`：更新 S01 状态为“待复审”并登记本轮交付记录。
- **针对第一轮问题的逐项修正结果**：
  - **D-021（P1）**：所有返回所有者的链式方法均保留调用方值类别，临时对象经 `setCornerRadius` / `add` / `disable` / `remove` / `setRenderer` / `clear` 后仍为右值，后续调用 `.hover()` 等状态选择器直接命中 `&& = delete` 在编译期拦截；右值代理上的 setter 按值返回新 prvalue，禁止 `auto& p = button.hover().setBorderWidth(2);` 绑定悬垂左值引用；同时完整保留左值组合与 `theme.add(FilledButtonStyle(...).setCornerRadius(12).add(...))` 合法用法。
  - **D-022（P1）**：在 `StyleSnapshotUtils::detachedValue()` 及 `setNativeStyleSheet()` 为共享叶子与 `QVariant` 堆载荷建立独立副本，覆盖顶层与嵌套属性。调用方保留 `static_cast<SurfaceFill*>(value.data())`、自定义大结构体指针或 `QString::data()` 并改写原值后，原主题、派生副本和已发布快照均保持原值，Qt 5 与 Qt 6 行为一致。
  - **D-023（P2）**：`EffectStyleData::upsertInOrder()` 遇到 `EffectPolicy::Inherit` 直接执行移除，不再在列表或快照中残留条目；主题与控件两层均已验证 `[A, B]` 清除 `A` 后仅剩 `[B]`、重新添加 `A` 得到 `[B, A]`，且 `disable` 继续保留原声明槽位。
  - **非阻塞说明备忘**：`RendererRef::byId("")` 空白 ID 的诊断与显式 `Inherit` 区分保留至 S02/S04 发布校验接口定稿时统一明确。
- **Qt 5 / Qt 6 构建目标、最小测试用例及结果**：
  - Qt 6.8.3（MSVC Debug）：构建 `tstthemeresolver`（含 `AnimatedWidgetsStyle`）通过（exitCode 0）；运行 CTest `^tstthemeresolver$` **1/1 Passed**；编译校验 `AnimatedWidgetsWidgets` 通过（up-to-date，exitCode 0）。
  - Qt 5.15.2（MSVC Debug）：构建 `tstthemeresolver`（含 `AnimatedWidgetsStyle`）通过（exitCode 0）；运行 CTest `^tstthemeresolver$` **1/1 Passed**；编译校验 `AnimatedWidgetsWidgets` 通过（up-to-date，exitCode 0）。
- **待验证项与下一阶段依赖**：
  - 待复审项：独立复审者复核 D-021、D-022、D-023 修正与单测。S02 待 S01 复审通过后启动。

### S01 · 稀疏样式数据与公共 API（待复审交付）

- **阶段与状态**：S01 · [待修正](#s01-复审)。以下保留首次交付记录。
- **起始基线及本阶段差异范围**：
  - 起始提交：`bf543af`（沿用 S00 已通过基线及工作区既有未提交项）。
  - 新增文件（19）：
    - `include/animatedwidgets/style/styleprimitives.h`、`src/animatedwidgets/style/styleprimitives.cpp`：`InheritTag` / `Inherit`、`ColorScheme`、`StyleState`、`StateSet`（含 `operator|`、规范化键 `toKey()`/`fromKey()`）、`StyleTargetKey`、`StylePropertyNames`、`WidgetStyleTag`、`EffectStyleTag`。
    - `include/animatedwidgets/style/rendererref.h`、`src/animatedwidgets/style/rendererref.cpp`：`RendererRef`（支持 `None` / `RegisteredId` / `TypeLookup` / `RuntimeHandle`、深拷贝隔离与值相等比较）。
    - `include/animatedwidgets/style/effectstyledata.h`、`src/animatedwidgets/style/effectstyledata.cpp`：`EffectPolicy`、`EffectStyleData`（含有序原位替换与移除辅助）、`EffectStyleBase<Derived>`。
    - `include/animatedwidgets/style/shadowstyle.h`、`src/animatedwidgets/style/shadowstyle.cpp`：`ShadowStyle`（无冲突特效样式，ID `animatedwidgets.dropshadow`）。
    - `include/animatedwidgets/style/sheenstyle.h`、`src/animatedwidgets/style/sheenstyle.cpp`：`SheenStyle`（无冲突特效样式，ID `sheen`，纯数据 `Trigger` 枚举）。
    - `include/animatedwidgets/style/spotlightstyle.h`、`src/animatedwidgets/style/spotlightstyle.cpp`：`SpotlightStyle`（无冲突特效样式，ID `spotlight`）。
    - `include/animatedwidgets/style/widgetstyledata.h`、`src/animatedwidgets/style/widgetstyledata.cpp`：`StatePropertyBag`、`WidgetStyleData`（基础/状态稀疏映射、空状态包自动清理、有序特效原位替换、`RendererRef` 槽与 `encodeFillColor`）。
    - `include/animatedwidgets/style/stateproxy.h`：`StateStyleProxy<Derived, StorageT>`（非拥有轻量状态代理基类，禁用拷贝/移动/赋值，链式组合返回新 prvalue）。
    - `include/animatedwidgets/style/buttonstyles.h`、`src/animatedwidgets/style/buttonstyles.cpp`：`ButtonStateProxy`、`ButtonStyleBase<Derived>` 与 9 个按钮族样式类（`ButtonStyle`、`FilledButtonStyle`、`OutlineButtonStyle`、`BorderedButtonStyle`、`HoverButtonStyle`、`FilledIconButtonStyle`、`OutlineIconButtonStyle`、`BorderedIconButtonStyle`、`HoverIconButtonStyle`）。
    - `include/animatedwidgets/style/themedata.h`、`src/animatedwidgets/style/themedata.cpp`：`ThemeGlobalStateProxy`、`ThemeSnapshot` / `ThemeSnapshotPtr`、`ThemeData`（`QSharedDataPointer` 值语义、`create(name)` / `create(name, base)` / `fromSnapshot()`、全套顶层可继承 setter、`clear()`、同键整条替换、不可变深隔离快照）。
  - 修改文件（5）：
    - `src/animatedwidgets/style/internal/stylesnapshotutils.h`、`src/animatedwidgets/style/internal/stylesnapshotutils.cpp`：补充 Qt 5 / Qt 6 一致的 `variantsEqual()` 与 `mapsEqual()`（处理 `SurfaceFill`、`TokenRef`、浮点、`QColor` 及嵌套 `QVariantMap`/`QVariantHash`/`QVariantList`）。
    - `CMakeLists.txt`：将全部 S01 新增头文件与源文件注册至 `animatedwidgets_style_sources`（保持 `AnimatedWidgetsStyle` 仅依赖 `AnimatedWidgetsCore` 与 `Qt::Gui`）。
    - `tests/tstthemeresolver.cpp`：新增 5 组 S01 纯数据非 GUI 单元测试槽函数。
    - `docs/theme_public_api_design.md`、`docs/style_system_review.md`：更新 S01 状态为“待复审”并登记本交付记录。
- **关键设计决策**：
  - **严格遵守 S00.1 第 3 项无冲突清单**：仅公开基础稀疏类型、9 个按钮样式和 3 个无冲突特效样式（`ShadowStyle`、`SheenStyle`、`SpotlightStyle`）；不在公开头文件声明与现存类型冲突的 `GlassStyle`、`PopupMenuStyle`、`CalendarStyle`、`TagStyle`、`ProgressBarStyle`、`SliderStyle`、`ScrollBarStyle`；保留现有 `Theme` / `ThemeBuilder` / `ThemePtr` / `ThemePatch` / `ThemeTokens` / `ThemeCodec` 直至 S04 / S10 切点。
  - **稀疏存储区分未设置、显式零、透明色、无效色与 `Inherit` 清除**：显式零值（`0` / `0.0` / `false`）与空 `nativeStyleSheet` 写入稀疏映射；有效透明色 `QColor(Qt::transparent)` 编码为 `SurfaceFill::solid(...)`；无效 `QColor()` 保留为原始 `QColor` 以便后续校验诊断；`setXxx(Inherit)` 仅移除目标单字段并在 `StatePropertyBag` 为空时自动清理该状态键。
  - **状态代理生命周期与顺序无关性**：`ButtonStyleBase` 与 `ThemeData` 上的状态选择器均采用 `&` 左值限定并显式 `&& = delete`，编译期阻止 `FilledButtonStyle().hover()` 等临时对象悬垂引用；`StateStyleProxy` 禁用拷贝/移动/赋值并持有不可变 `StateSet`，子状态链式调用通过 C++17 强制拷贝消除返回新 prvalue，避免串联复用时污染既有代理的状态集合；`StateSet` 以位掩码为键，保证 `checked().hover()` 与 `hover().checked()` 完全等价。
  - **值语义复制、派生与嵌套容器快照隔离**：`ThemeData` 使用 `QSharedDataPointer` 并在 COW 复制、写入、`fromSnapshot()` 与 `snapshot()` 边界统一通过 `StyleSnapshotUtils` 递归分离嵌套 `QVariantMap` / `QVariantHash` / `QVariantList`，确保调用方持有内部引用修改时无法污染已写入样式或已发布快照；`add(WidgetStyle)` 对相同 `(widgetType, role)` 执行整条替换，`add(EffectStyle)` / `disable<Effect>()` 按声明顺序原位替换。
  - **纯数据依赖边界**：静态扫描确认 `include/animatedwidgets/style/` 与 `src/animatedwidgets/style/` 零 `QWidget` / `Qt::Widgets` / `VisualEffect` / `ThemeContext` / `ThemeManager` / `ThemeScope` / `ThemeBinding` 依赖。
- **验收场景 → 实现入口 → 静态或运行证据**：
  - 命名空白主题、名称规范化与 `clear()` → `ThemeData::create()` / `clear()` → `tstthemeresolver::sparseNamedBlankThemeAndValidation`（Qt 6 & Qt 5 均通过）
  - 未设置 / 显式零 / 透明色 / 无效色 / 空 QSS 与 `Inherit` 单项清除（D-013） → `ThemeData` / `ButtonStyleBase` / `ButtonStateProxy` / `WidgetStyleData` → `tstthemeresolver::sparseExplicitZeroTransparentAndInheritRestore`（Qt 6 & Qt 5 均通过）
  - 状态集合顺序无关、右值状态代理编译期拦截与链式不污染 → `StateSet` / `StateStyleProxy` / `ButtonStateProxy` / `ThemeGlobalStateProxy` → `tstthemeresolver::stateSetOrderIndependenceAndProxyLifetimeContracts`（含 `static_assert`，Qt 6 & Qt 5 均通过）
  - 值复制、派生、嵌套容器隔离与不可变快照独立性 → `ThemeData` / `ThemeSnapshot` / `StyleSnapshotUtils` → `tstthemeresolver::sparseThemeCopyDerivationAndSnapshotIsolation`（Qt 6 & Qt 5 均通过）
  - 同 `(widgetType, role)` 整条替换、9 个按钮样式、有序特效原位替换与 `RendererRef` → `buttonstyles.{h,cpp}` / `shadowstyle` / `sheenstyle` / `spotlightstyle` / `rendererref` → `tstthemeresolver::sparseWholeReplacementButtonStylesEffectsAndRendererRef`（Qt 6 & Qt 5 均通过）
- **Qt 5 / Qt 6 构建目标、最小测试用例及结果**：
  - Qt 6.8.3（MSVC Debug）：构建 `tstthemeresolver`（含 `AnimatedWidgetsStyle`）通过（exitCode 0）；运行 CTest `^tstthemeresolver$` **1/1 Passed**；编译校验 `AnimatedWidgetsWidgets` 通过（exitCode 0，无命名冲突或回归）。
  - Qt 5.15.2（MSVC Debug）：构建 `tstthemeresolver`（含 `AnimatedWidgetsStyle`）通过（exitCode 0）；运行 CTest `^tstthemeresolver$` **1/1 Passed**；编译校验 `AnimatedWidgetsWidgets` 通过（exitCode 0）。
- **待验证项、已知限制和下一阶段依赖**：
  - 待复审项：独立复审者按 S01 范围与 D-004、D-013 核对实现、单测与交接记录。
  - 待后续阶段验证项：分层解析、状态色双向推导、状态冲突裁决与 `disabledOpacity` 单次倍率属 S02；特效解析管线与 `GlassStyle` 上移属 S03；公开值类型 `Theme` 切换与 `ThemeManager` 事务发布属 S04。

### S00 · 接口定稿、依赖与调用方清单（第三轮待复审交付）

- **阶段与状态**：S00 · [已通过](#第三轮复审结论)。以下保留第三轮提交时的交接记录。
- **起始基线及本阶段差异范围**：
  - 起始提交：`bf543af`（已有工作区未提交项：`AGENTS.md` 修改，以及未跟踪的 `demo/`、`docs/AGENT_GUIDE.md`、`docs/api/`、`docs/style_system_review.md`、`docs/surface_effects_review.md`、`docs/theme_public_api_design.md`、`docs/todo.md`）
  - 本轮差异范围（纯文档变更，无功能代码修改）：`docs/theme_public_api_design.md`（更新 S00 状态为“待复审”，仅修订 S00.2、S00.3、S00.4 对应 D-014 与 D-020 条款）、`docs/style_system_review.md`（保留全部既有审查历史与 D-001 至 D-020，更新本 S00 交接记录）
- **本轮针对 D-014 与 D-020 的修正结果**：
  - **D-014（1 · `GlassPatch` 消费者与最终删除阶段）**：在 S00.2 与 S00.4 补齐 `StyleRulePatch`（`stylerule.h` 按值持有 `m_glass` 并暴露 `glass()`）、`stylerule.cpp` 与 `tstthemeresolver.cpp` 为 `GlassPatch` 的直接公开消费者；明确 S03 仅将 `SurfaceEffects` / `ShadowWidget` / 编辑器与插件切离 `GlassPatch`，`GlassPatch` 完整定义随 `StyleRulePatch` 与 V1 `ThemeCodec` 保留至 **S10** 统一删除（保留 `GlassConstraints` 与 `ResolvedGlass`）。
  - **D-014（2 · `ThemeTokens` / `ThemePatch` 等旧类型统一延至 S10 删除）**：因 `themecodec.h` 公开的 `patchToJson*`/`patchFromJson*` 签名与 `tstthemecodec` 仍直接消费 `ThemePatch` 和 `ThemeTokens`（且 `StyleRulePatch` 间接持有 `GlassPatch` / `ShadowPatch` / `EffectSpec` / `RendererSpec`），将这组旧类型的删除阶段从 S08 统一调整至 **S10**（S06–S08 仅完成控件迁离；S08 仅删除无 `ThemeCodec` 依赖的 `effectbuilders.h`），并同步更新 S00.2、S00.3（`tstthemeresolver` 增加 S10 阶段，`tstthemecodec` 保持 `S04、S10`）与 S00.4。
  - **D-014（3 · 独立 `demo/` 最小切点前移）**：将独立 `demo/`（12 文件）中 `ThemePtr`/`ThemeBuilder` 的最小接口切换前移至 **S04**（消除 S04 删除 `ThemePtr` 后至 S11 的构建空档），S05/S08/S10 随对应切点同步最小调用（`ThemeScope`、`effectbuilders.h`、V1 类型），S11 保留完整演示升级；同步更新 S00.2、S00.3 与 S00.4。
  - **D-020（4 · S11 与 S12 测试范围收敛为最小影响集合与结果复用）**：将 S00.2 与 S00.3 中 S11 的 9 个 StyleEditor 测试与 S12 的 22 个非 GUI 测试（16 `QTEST_APPLESS_MAIN` + 6 `QTEST_GUILESS_MAIN`）统一标为**候选非 GUI 范围**，明确按直接影响选择最小用例并复用未失效的前序通过结果，默认不执行全量非 GUI 回归；保留 8 个 `QTEST_MAIN` GUI 目标与插件按需编译的约定。
- **验收场景 → 实现入口 → 静态或运行证据**：
  - 旧符号消费者与删除阶段闭包核对 → `docs/theme_public_api_design.md` S00.2、S00.4 → 静态确认 S03 不提前删除 `GlassPatch`、S08 不提前删除 `ThemePatch`/`ThemeTokens`/`StyleRulePatch`、S04 覆盖根目标与 `demo/` 全部 `ThemePtr`/`ThemeBuilder` 调用点，S10 随 V2 `ThemeCodec` 统一删除全部 V1 补丁与令牌类型
  - 测试范围一致性与口径核对 → `docs/theme_public_api_design.md` S00.2、S00.3 → 静态确认无“全部 9 个”或“全量非 GUI 回归”措辞，与第 986 行“最小非 GUI 用例 + 复用前序结果”完全一致，54/54 目标与 65/65 控件/基类全覆盖且无敏感路径
- **Qt 5 / Qt 6 构建目标、最小测试用例及结果**：纯文档阶段，按约定仅执行静态核对，未改动代码、未触发编译或测试
- **待验证项、已知限制和下一阶段依赖**：
  - 待复审项：独立复审者复核 D-014（S03/S04/S08/S10 依赖闭包与 `demo/` 切点）与 D-020（S11/S12 验证口径）
  - 下一阶段依赖（S01）：待 S00 复审通过后按 S00.1.3 启动（保持 S03 实施 D-017 时保留 `blurprocessor.cpp` 的运行时 CPU 能力检查）

## 对外 API 方案复审（原设计基线 `e422339f`）

草案已给出 D-001 的发布失败语义、D-002 的默认映射优先级、D-003 的即时恢复要求、D-004 的状态色推导和 D-005 的作用域复用约定。D-007 和 D-008 会直接影响这些约定能否落地。以下行号对应本轮设计基线。

### D-006 · P1 · 选中与禁用同时命中时，背景有两个合法结果

同层显式设置绿色 checked 和灰色 disabled，省略组合背景。草案第 147 行按单状态优先级选灰色，第 148 行要求从绿色推导禁用色。checked 与 pressed 也有同样冲突。建议明确背景专用顺序优先于通用排序，沿用已讨论的“显式组合、持续态推导、显式交互态、基础色推导”。增加 checked + focus + hover 的同字段冲突表，覆盖两条等长组合同时匹配的情形。

现有 `include/animatedwidgets/style/patchvalue.h:232` 只有五个互斥槽，`src/animatedwidgets/buttons/animatedbuttonbase.cpp:540` 提前返回 Disabled。实现需将有效状态集合传到逐属性解析阶段。

### D-007 · P1 · 扁平化会丢失状态色来源

草案第 52–62 行要求同层红色基础背景加显式蓝色 hover 得到蓝色。若蓝色来自主题、红色来自局部覆盖，结果应由红色推导。现有解析器逐层写入同一组槽，两种输入都变成红色 normal 加蓝色 hover，按钮优先读取蓝色。

建议按目标属性保留各层候选，先确定推导系数和当前层的有效背景，再决定是否向下查找。把上述两组输入列为成对验收场景，另覆盖仅改系数时的重新推导。证据见 `src/animatedwidgets/style/styleresolver.cpp:512`、第 718–742 行和 `src/animatedwidgets/buttons/animatedbuttonbase.cpp:271`。

### D-008 · P1 · 显式 apply 后隐藏控件仍可能读到旧值

草案第 370 行允许调用后同步读取。窗口显示前设置圆角 12 并调用 apply，当前提交路径跳过隐藏绑定，圆角 getter 直接读取成员。重入同步还会返回 Deferred。建议显式 apply 同步覆盖隐藏绑定，自动批处理继续延迟隐藏控件。返回报告区分完成、延迟和失败，明确只有完成的绑定保证可读。

证据见 `src/animatedwidgets/theme/thememanager.cpp:517`、`src/animatedwidgets/theme/themebinding.cpp:449`、`src/animatedwidgets/buttons/filledbutton.cpp:183`。

### D-009 · P1 · JSON 对象无法保存同序特效的叠加顺序

草案第 549 行按 ID 保存特效对象。同一绘制阶段、同一 zOrder 下，先加 zGlow 再加 aTint，JSON 工具重排键后可能反转透明层的顺序。现有 V1 使用数组，绘制管线保留同序项的相对位置。

建议沿用有序数组，或保留对象并增加显式顺序字段。明确同 ID 覆盖是否保留原位置，并比较 C++ 配置与 JSON 往返后的实际绘制序列。证据见 `src/animatedwidgets/style/themecodec.cpp:1404` 和 `src/animatedwidgets/effects/surfacepipeline.cpp:497`、第 572 行。

### D-010 · P2 · 毛玻璃默认值与整体覆盖语义冲突

草案第 217–237 行规定空配置启用、整份替换。现有公开 `GlassStyle` 默认关闭，解析器逐字段写入玻璃参数。主题设置饱和度 1.2，按钮只设置半径 24，直接套用现有补丁会保留 1.2，预期为自身默认值 1.15。

建议在主题层分别表示继承、禁用、启用并携带配置。命中启用配置时从特效默认值构造完整目标，再应用显式字段。保留现有实例接口的默认行为。证据见 `include/animatedwidgets/glass/glassstyle.h:48` 和 `src/animatedwidgets/style/styleresolver.cpp:544`。

### D-011 · P2 · 独立编解码缺少上下文选择规则

草案第 267、471、529、566、601 行允许不同上下文为同一类型注册不同标识。发布前调用 setRenderer<T>() 和 toJson() 时，类型本身不能决定写入哪个标识。严格加载也需要选择注册表。建议显式标识随样式值保存，为需要类型查找的编解码提供上下文参数。无参入口使用默认上下文，管理器入口使用所属上下文。验收同一类型在两个上下文分别注册不同名称的往返结果。

证据见 `include/animatedwidgets/theme/themecontext.h:30` 和 `include/animatedwidgets/style/themecodec.h:18`。

### D-012 · P2 · 同名更新重入时可能覆盖独立预览

草案第 287、313 行允许在注册项更新后通知界面。若 themeUpdated 的直连槽切换到同名独立预览，外层继续发布旧请求可能覆盖预览。现有重入队列仅记录 ThemePtr，缺少按名关联与独立应用的区分。

建议在 GUI 线程先提交注册表、当前快照及关联，再发出同批通知。对重入操作记录来源与目标，通知结束后处理。验收在更新槽中切换到预览，再次替换注册项时预览继续独立。证据见 `src/animatedwidgets/theme/thememanager.cpp:178`、第 192、239、290 行。

### D-013 · P2 · 公共属性缺少单项恢复继承的入口

草案第 82、163–176、370 行要求区分显式零与缺省值。作用域设置 hoverIntensity 为 0 后想恢复外层强度，同时保留局部圆角，重新添加控件样式只能替换某条控件规则，删除作用域会连带清除其他配置。

建议给公共 setter 增加统一的恢复继承参数，或提供按属性清除的单一入口。验收清除后外层强度变化能传入，局部圆角保留，导出时省略已清除字段。现有逐状态解除覆盖可参考 `src/animatedwidgets/buttons/animatedbuttonbase.cpp:674`。

## 原有易用性问题

## D-001 · P1 · 构建失败可能清空当前主题

在已有主题时，若将 `builder.build()` 直接传给 `setTheme()`，非法选择器或错误的令牌引用会让构建返回空指针。管理器接受空指针作为切回默认外观的请求。调用方若只检查提交报告，就拿不到构建阶段的字段错误。示例的品牌主题与 Default 分支也可能因此传入同一个空值。

建议提供接收 builder 的发布入口，校验失败时返回字段诊断并保留当前主题和版本。现有调用可先传入错误容器，确认构建成功再提交。

证据见 `src/animatedwidgets/style/theme.cpp:371`、`src/animatedwidgets/theme/thememanager.cpp:201`、`examples/main.cpp:67` 和第 86、89 行。

## D-002 · P2 · 内置 primary 规则遮住品牌色

在 `Theme::lightBuilder()` 上设置 `button.primary` 的常态背景，对角色为 primary 的 FilledButton 无效。解析顺序为族、变体、角色、变体加角色。最后命中的 `button:filled.primary` 再次写入 Accent。图标版有独立的同类规则。普通 filled 与 primary 的三种背景绑定原本相同。

当前可分别改写 `button:filled.primary` 和 `button:filled-icon.primary`。建议评估移除重复的内置 primary 背景声明，保留组合选择器优先级。兼容性检查需覆盖依赖 primary 独立于普通 filled 配色的主题。

证据见 `src/animatedwidgets/style/theme.cpp:76`、第 109 行和 `src/animatedwidgets/style/styleresolver.cpp:657`。

## D-003 · P2 · 首次应用主题前清除覆盖只解除锁定

新按钮没有主题和作用域补丁时，设置红色常态背景后调用 `clearBackgroundOverride(ButtonState::Normal)` 或 `resetThemeOverrides()`，背景仍为红色。setter 同时写入控件及补丁，清除只修改补丁。首次应用样式前，同步逻辑有意保留直接赋值。由此，同一个重置操作的可见效果取决于之前是否应用过主题。

建议明确区分解除覆盖和恢复默认外观。需要即时恢复时，仅恢复被清除的字段，并保留其他直接赋值。仅强制调用 syncNow 仍会进入无主题分支。

证据见 `src/animatedwidgets/buttons/animatedbuttonbase.cpp:405`、第 652、674 行和 `src/animatedwidgets/theme/themebinding.cpp:272`、第 473 行。

## D-004 · P2 · 主色与交互状态需分开维护

仅将浅色主题的 accent 改为紫色，填充按钮悬停和按下时仍使用蓝色。描边按钮也分别读取 accentHover 和 accentPressed。示例手动写了三个值。建议增加成组设置入口，支持从主色派生状态色并允许逐项指定。

证据见 `include/animatedwidgets/style/themetokens.h:21`、`src/animatedwidgets/style/theme.cpp:77` 和 `examples/main.cpp:63`。

## D-005 · P2 · 重复获取作用域时配置参数仅首次生效

先调用 `ThemeScope::ensure(panel)`，再调用 `ensure(panel, Mode::Replace, &context)`，已有作用域会直接返回，仍沿用原模式和上下文。两个模块的初始化顺序会影响结果。

建议在声明处标明创建参数的生效条件，提供显式配置入口。当前调用方可取回作用域后调用 `setExplicitContext()` 和 `setMode()`。

证据见 `include/animatedwidgets/theme/themescope.h:34` 和 `src/animatedwidgets/theme/themescope.cpp:76`。
