# 主题系统对外 API 调整设计

状态为设计草案。主题从命名空白配置开始。基础公共属性直接通过 `Theme` 的 setter 设置，控件样式和特效通过 `add()` 添加。控件自动继承主题属性并推导交互状态色。下文代码展示拟议接口，具体签名尚未定稿。

本轮允许破坏性调整主题 API、类结构和文件格式。库内控件、示例、插件、编辑器和测试直接采用新接口。旧 API 适配层、弃用过渡期和旧文件转换器均排除在实施范围外。Qt 5 与 Qt 6 均使用同一套新接口。

## 创建与应用

`Theme::create(name)` 创建一个具名主题。名称由调用方指定，可以创建任意数量的主题。新主题只包含名称，令牌、控件规则、特效和原生样式表均为空。

```cpp
auto ocean = Theme::create("Ocean");
ocean.setAccentColor(QColor("#0ea5e9"));

auto& manager = ThemeManager::instance();
manager.setTheme(ocean);
```

仅设置主色即可更新使用该语义颜色的控件。只想修改一类控件时，也可以跳过全局配置。

```cpp
auto rounded = Theme::create("Rounded");
rounded.add(FilledButtonStyle().setCornerRadius(20));
manager.setTheme(rounded);
```

从 Ocean 切换到 Rounded 后，填充按钮的圆角为 20。先前由 Ocean 提供的主色退出解析，相关颜色回落到控件默认值。局部作用域和实例显式覆盖继续按各自的优先级生效。

## 全局属性与自动继承

公共接口直接使用背景色、主色、文字色和边框色。控件在内部声明各属性的继承来源，调用方无需选择 Token 或 TokenId。

```cpp
auto theme = Theme::create("Ocean");
theme.setBackgroundColor(QColor("#f8fafc"));
theme.setAccentColor(QColor("#0284c7"));
theme.setTextColor(QColor("#172033"));
theme.setBorderColor(QColor("#cbd5e1"));

theme.add(FilledButtonStyle("danger").setBackgroundColor(QColor("#dc2626")));
```

普通表面继承背景色，正文继承文字色，普通描边继承边框色。强调区域按控件用途继承主色。只改变危险按钮背景时，其余属性仍各自继承当前主题。控件保留完整默认外观，空白主题下也能独立绘制。

| 控件 | 继承主色的属性示例 |
| --- | --- |
| FilledButton | 常态背景 |
| OutlineButton | 常态边框 |
| Slider | 已完成部分的颜色 |
| CheckBox | 选中背景 |

### 状态色推导与优先级

全局和控件级基础背景均支持自动推导悬停、按下等状态色。逐属性从高优先级到低优先级查找，在当前层完成状态匹配和颜色推导后，仍缺失的属性继续向下查找。所有层都缺失时，使用控件原有的对应状态值。

| 配置 | 危险按钮悬停时的背景 |
| --- | --- |
| 主题主色为蓝色，指定了深蓝色的主色悬停态 | 继承深蓝色 |
| 在此基础上为危险按钮设置红色背景 | 从红色推导，避免悬停时跳回蓝色 |
| 再为危险按钮指定暗红色悬停背景 | 使用暗红色，按下色仍从红色推导 |
| 清除危险按钮的悬停背景 | 恢复从红色推导 |
| 继续清除危险按钮的基础背景 | 重新继承主题的深蓝色悬停态 |

推导在解析时进行。主题只保存显式配置，基础色变化后重新计算。同一对象上基础色和状态色的设置顺序不影响结果。文字和边框等独立属性分别查找，透明色也算显式设置。

解析器保留每个候选的来源层和完整状态集合，先解析有效推导系数，再逐层匹配目标属性，最后生成 `ResolvedStyle` 和 `StyleDiff`。只改变系数也要重算依赖它的状态色。控件直接使用解析结果进行动画和绘制，避免二次推导。

### 双向背景推导系数

主题通过有符号强度分别控制悬停、按下和选中背景。正值加深，负值提亮，绝对值越大变化越强。显式指定方向后，深浅背景都遵循同一符号约定。深色主题可以手动选择提亮方向。

```cpp
auto midnight = Theme::create("Midnight");
midnight.setBackgroundColor(QColor("#18181b"));
midnight.setHoverIntensity(-0.15);
midnight.setPressedIntensity(-0.30);
midnight.setCheckedIntensity(-0.20);
midnight.setDisabledOpacity(0.45);
```

| 参数 | 范围 | 语义 |
| --- | --- | --- |
| `setHoverIntensity()`、`setPressedIntensity()`、`setCheckedIntensity()` | [-1, 1] | 负值提亮，零保留基础填充，正值加深 |
| `setDisabledOpacity()` | [0, 1] | 乘以基础填充的不透明度，1 保留原不透明度 |

系数按属性独立继承。未设置时沿用上层配置，所有层都缺省时保留控件现有的 Auto 行为。显式零值覆盖继承的强度。系数仅在需要推导时生效，显式命中的状态色直接使用。选中后悬停或按下时，以选中背景为基础，复用对应的悬停或按下强度。

实现时需区分默认 Auto 与显式方向。现有 `SurfaceFill::adjusted()` 对极深色会自动提亮，显式正值应始终沿加深方向调整。负值提亮需覆盖纯黑背景，完全透明处保持透明。

### 显式覆盖

```cpp
auto ocean = Theme::create("Ocean");
ocean.setAccentColor(QColor("#0ea5e9"));
FilledButtonStyle danger("danger");
danger.setBackgroundColor(QColor("#dc2626"));
danger.hover().setBackgroundColor(QColor("#b91c1c"));
danger.pressed().setBackgroundColor(QColor("#991b1b"));
ocean.add(danger);
```

普通填充按钮跟随主色，角色为 `danger` 的填充按钮使用指定的三种红色。

下列层级由低到高排列。解析某个属性时从最高层开始查找。每个主题或局部补丁内部按角色优先规则匹配控件样式。

1. 控件自身的默认值。
2. 控件按用途继承的主题全局属性。
3. 主题中的显式控件规则。
4. 生效的局部作用域补丁，按从外到内的顺序叠加。遇到 Replace 边界时，以替换主题重新确定基底。
5. 控件实例通过 setter 设置的显式覆盖。

默认映射独立于选择器规则。这样内置的主色映射就不会抢在用户的 `button.primary` 规则之后再次写入背景。清除实例覆盖后，应立即显示当前下层解析结果，包括首次使用主题之前的控件默认值。

### 控件样式继承与角色优先

图标按钮继承对应普通按钮的样式。对每个属性，先查找匹配当前角色的规则，再查找无角色规则。两组内部都按变体、具体类型、控件族的顺序查找。未指定角色时直接查找无角色规则。

以角色为 `danger` 的 `FilledIconButton` 为例，按表格从上到下、每行从左到右查找。

| 匹配组 | 变体 | 具体类型 | 控件族 |
| --- | --- | --- | --- |
| 当前角色 | `FilledIconButtonStyle("danger")` | `FilledButtonStyle("danger")` | `ButtonStyle("danger")` |
| 无角色 | `FilledIconButtonStyle()` | `FilledButtonStyle()` | `ButtonStyle()` |

```cpp
theme.add(ButtonStyle("danger").setCornerRadius(8));
theme.add(FilledIconButtonStyle().setCornerRadius(20));
```

危险图标按钮的圆角为 8，普通图标按钮的圆角为 20。交换两次 `add()` 的顺序，结果相同。若将第一条规则改为只设置红色背景，危险图标按钮也会继承圆角 20。若再用 `FilledButtonStyle("danger")` 指定圆角 12，则危险填充按钮及其图标版都使用 12。

## 交互状态与组合

控件样式直接设置基础属性。状态方法返回绑定到当前样式的配置对象，后续 setter 只写入选定的状态集合。每次从原样式对象开始调用时重新选择状态。

```cpp
FilledButtonStyle button;
button.setBackgroundColor(QColor("#64748b"));
button.hover().setTextColor(QColor("#ffffff"));
button.checked().setBackgroundColor(QColor("#16a34a"));
button.checked().hover().setBackgroundColor(QColor("#22c55e"));
button.focus().setBorderColor(QColor("#f59e0b")).setBorderWidth(2);
theme.add(button);
```

状态按集合匹配，调用顺序无关。`checked().hover()` 与 `hover().checked()` 指向同一条规则。按钮同时选中、悬停并获得焦点时，背景来自选中悬停组合，文字来自悬停规则，边框颜色和宽度来自焦点规则。

### 同层匹配规则

1. 每种控件仅暴露支持的状态和可按状态变化的属性。按下时以 `pressed()` 取代 `hover()`。禁用时屏蔽悬停、按下和焦点，保留选中状态。只读控件仍可获得焦点。
2. 逐属性匹配当前有效状态的子集，优先采用包含更多匹配状态的显式规则。相同数量的状态发生冲突时，按禁用、按下、焦点、选中（`checked()` 或 `selected()`）、悬停的顺序比较。显式的 `focus().hover()` 边框优先于单独的焦点或悬停边框。
3. 可推导的交互背景优先执行专用规则。先找含当前交互态的显式多状态背景，再从匹配的持续态背景推导，再取显式单一交互态背景，最后从本层基础背景推导。交互态包括悬停、按下和禁用。每一步存在多个候选时应用第 2 条排序。其他属性按第 2 条回退到本层基础值。
4. 当前层未提供目标属性时，再查找下一层。主题发布时对不可达组合提供诊断，例如 `disabled().pressed()`。

| 有效状态 | 同层候选 | 命中结果 |
| --- | --- | --- |
| checked + disabled | 绿色 checked 背景、灰色 disabled 背景 | 从绿色推导禁用背景 |
| checked + disabled | 上述配置再加显式组合背景 | 显式组合背景 |
| checked + focus + hover | checked:hover 和 focus:hover 都指定背景 | focus:hover 背景 |
| checked + focus + hover | checked:focus 和 focus:hover 都指定边框 | checked:focus 边框 |

### 特效配置与状态切换

第一版特效采用静态样式。主题与控件样式通过 `add()` 配置特效，状态配置对象仅提供状态选择和属性设置。悬停、按下、选中等变化期间，特效实例、启用配置和样式参数保持稳定，样式系统无需在两套特效配置之间执行动画过渡。特效自身的动画和输入响应仍由特效管理。

## 拟议的公共接口

### 属性命名与组合

主题、控件样式和特效样式统一使用 `setXxx()` 设置属性。相同含义的属性沿用同一名称，例如 `Theme` 和 `ButtonStyle` 都使用 `setCornerRadius()`。样式对象的 setter 返回自身引用，支持逐条设置和链式调用。`add()` 用于添加完整的样式或特效对象。

### 单项恢复继承

`Theme`、`ThemeScope`、控件样式及状态配置对象的可继承属性支持 `setXxx(Inherit)`。该标记清除当前目标和状态下的单个声明，下次解析按正常顺序查找，包括本层可用的基础色推导。保存时省略已清除字段。零值和透明色仍是显式值。特效继续通过 `remove<T>()` 整体恢复继承。

```cpp
scope->setCornerRadius(12);
scope->setHoverIntensity(0.0);
scope->setHoverIntensity(Inherit);
style.hover().setBackgroundColor(Inherit);
```

### 属性读取与配置管理

第一版中，`Theme`、控件样式和特效样式通过 `setXxx()` 声明显式配置，暂不为每个样式属性提供 `xxx()`、`hasXxx()` 或 `resetXxx()`。

同一份 `FilledButtonStyle` 可以用于多个主题。假设它只设置了背景色，在两个主题中分别继承圆角 8 和 12，样式对象本身就没有唯一的圆角值。需要读取实际生效的圆角时，在主题应用后调用控件实例的 `button->cornerRadius()`。控件实例沿用 Qt 的属性读写约定。

`Theme` 保留 `name()` 等元信息查询。集合操作建议提供 `contains<T>()`、`remove<T>()` 和 `clear()`。查询和移除针对当前层显式添加的配置，匹配规则与 `add()` 一致。要撤销控件样式中的部分覆盖，可以重新添加仅包含保留字段的同类型、同角色样式。

```cpp
theme.add(FilledButtonStyle().setBackgroundColor(QColor("#dc2626")).setCornerRadius(12));
theme.add(FilledButtonStyle().setCornerRadius(12));
```

第二次添加后，圆角仍为 12，背景色恢复继承。样式编辑器需要区分显式配置、继承来源和推导结果，这类查询由后续独立的样式诊断接口设计处理。

### 编辑与发布

`Theme` 采用可编辑值语义，常规调用只需创建、配置和应用。构建、校验和不可变快照由发布入口管理。

```cpp
auto theme = Theme::create("Forest");
theme.setAccentColor(QColor("#16a34a"));
theme.setCornerRadius(8);
theme.setAnimationDuration(200);

auto report = manager.setTheme(theme);
theme.setCornerRadius(12);
```

首次发布成功后，界面仍使用圆角 8，重新提交才应用 12。构建校验失败时，报告应包含选择器、字段和原因，当前主题与版本保持原值。清除主题应有明确入口。发布后个别控件同步失败仍由提交报告单独记录。

### 公共属性、控件样式与特效

主题顶层的样式 setter 仅用于跨控件的基础属性，例如主色、背景色、文字色、边框色、圆角和动画时长。控件专属属性由对应的样式类型提供。毛玻璃模糊半径、阴影偏移等参数由特效类型提供。

```cpp
auto theme = Theme::create("Ocean");
theme.setAccentColor(QColor("#0284c7"));
theme.setCornerRadius(8);

theme.add(ButtonStyle().setCornerRadius(12));
theme.add(GlassStyle().setBlurRadius(16).setSaturation(1.2));
theme.add(FilledButtonStyle().add(GlassStyle().setBlurRadius(24)));
theme.add(OutlineButtonStyle().setBorderWidth(2));
```

主题级 `add()` 为当前主题下所有支持该特效的控件自动启用并配置特效。控件样式中的 `add()` 仅作用于匹配的控件。两者都遵循样式优先级。

例中填充按钮继承按钮族圆角 12，毛玻璃采用填充按钮的整份配置，半径为 24，饱和度使用 `GlassStyle` 自身默认值。其他支持毛玻璃且仅命中主题级配置的控件自动启用毛玻璃，半径为 16，饱和度为 1.2。

### 特效启用、禁用与恢复继承

每层对同一类型特效保留一种状态。按优先级从高到低查找，首次命中启用配置或禁用标记时停止。

| 操作 | 当前层状态 | 解析行为 |
| --- | --- | --- |
| `add(GlassStyle())` | 启用 | 使用该类型的默认参数，替换本层先前的配置或禁用标记 |
| `disable<GlassStyle>()` | 禁用 | 阻止较低优先级的毛玻璃配置生效 |
| `remove<GlassStyle>()` | 未指定 | 清除本层配置或禁用标记，继续查找较低优先级的规则 |

```cpp
auto theme = Theme::create("Frosted");
theme.add(GlassStyle().setBlurRadius(16));
theme.add(ButtonStyle().disable<GlassStyle>());
theme.add(FilledButtonStyle().add(GlassStyle().setBlurRadius(24)));
```

按钮族禁用毛玻璃，填充按钮及其图标版通过更具体的规则重新启用，半径为 24。移除填充按钮层的毛玻璃配置后，按钮族的禁用标记生效。再移除按钮族的禁用标记，按钮恢复主题级半径 16。

### 特效按类型整体覆盖

普通样式逐属性解析，特效按类型独立查找整份配置。

1. 同一层级、同一目标重复 `add()` 同类型特效时，仅保留最后一份配置。
2. 跨层级时沿用样式优先级和角色优先规则。不同层级的添加顺序不影响结果。
3. 命中的配置整体生效，省略的参数使用该特效自身默认值。同类型特效的参数不跨配置合并。显式添加空配置 `GlassStyle()` 也算命中。
4. 各类特效分别解析。按钮覆盖毛玻璃时，阴影仍可来自按钮族样式。

```cpp
FilledButtonStyle filled;
filled.add(GlassStyle().setBlurRadius(12).setSaturation(1.5));
filled.add(GlassStyle().setBlurRadius(24));
```

第二次添加后，模糊半径为 24，饱和度恢复为特效自身默认值。移除该层毛玻璃配置后，重新查找下一份匹配的完整配置。

特效声明分别表示继承、禁用、启用并携带参数。启用时从该类型默认值构造完整目标，再写入本次声明的参数。`GlassStyle` 等类型可重新设计，启用状态由组合操作决定。

控件样式以类型和角色共同标识。同一类型的默认规则与 `danger` 角色规则可同时存在。相同类型和角色重复添加时整体替换，包括随样式添加的特效。

### 预设与派生

Light 和 Dark 从 `Theme` 的创建接口移出。建议通过独立的 `ThemePresets` 提供，与自定义主题使用相同的应用和派生方式。

```cpp
manager.setTheme(ThemePresets::dark());

auto ocean = Theme::create("Ocean", ThemePresets::dark());
ocean.setAccentColor(QColor("#0ea5e9"));

auto compact = Theme::create("OceanCompact", ocean);
compact.setCornerRadius(4);
```

建议派生时复制源主题的配置。派生完成后，两个主题可独立编辑。

## 主题注册与切换 ThemeManager

每个 `ThemeContext` 独立持有注册表、当前主题快照和发布版本。`ThemeManager::instance()` 访问默认上下文，其他上下文通过 `context.themeManager()` 访问。初始注册表为空，当前主题为空，发布版本为 0。控件使用自身默认外观。Light、Dark 等预设由应用按需注册。

### 按名称切换与临时预览

```cpp
auto& manager = ThemeManager::instance();
auto ocean = Theme::create("Ocean");
ocean.setAccentColor(QColor("#0284c7"));
manager.addTheme(ocean);
manager.setTheme("Ocean");

auto preview = ocean;
preview.setAccentColor(QColor("#7c3aed"));
manager.setTheme(preview);

ocean.setAccentColor(QColor("#16a34a"));
manager.addTheme(ocean);
manager.setTheme("Ocean");
```

`setTheme(name)` 按名称应用已注册的主题，后续同名替换会自动刷新界面。`setTheme(theme)` 直接发布独立快照，解除原有注册关联，注册表保持原样。示例中，预览和注册主题都叫 Ocean。重新注册绿色版本时，预览仍为紫色。最后一次按名称切换才显示绿色。更新关联由调用方式决定，仅凭当前名称无法判断关联状态。

### 名称与注册表

主题名称是上下文内的唯一标识。名称支持 Unicode 和内部空格，去除首尾空白后区分大小写。空名称和纯空白名称无效。按名称查找、切换和移除使用相同的规则。

| 接口 | 行为 |
| --- | --- |
| `addTheme(theme)` | 校验成功后保存不可变快照。首次注册追加到列表末尾，同名注册整体替换并保留原位置。仅当当前主题关联该注册项时重新发布 |
| `themeNames()` | 按首次注册顺序返回名称列表 |
| `containsTheme(name)` | 查询注册表中是否存在该名称 |
| `theme(name)` | 返回已注册主题的可编辑副本，查无此项时返回空值 |
| `currentTheme()` | 返回当前快照的可编辑副本，无当前主题时返回空值 |
| `currentThemeName()` | 返回当前快照的名称，无当前主题时返回空字符串 |
| `removeTheme(name)` | 移除指定注册项。移除当前关联项时保留界面和当前快照，解除关联 |
| `clearThemes()` | 清空注册表，保留当前快照并解除关联 |
| `resetTheme()` | 清除当前快照及关联，恢复控件默认外观和适用的局部配置，保留注册表 |

修改本地对象或查询得到的副本后，通过 `addTheme()` 更新注册项，或通过 `setTheme(theme)` 发布独立快照。注册或发布校验失败、切换到未知名称时，返回失败信息，保留原注册表、当前快照、更新关联和发布版本。已解除关联的快照需要再次按名称激活才能跟随更新。

具名空白主题仍参与按名称匹配的局部规则。`resetTheme()` 后当前主题名称为空，独立的 Replace 作用域继续使用各自的主题。

### 变更通知

注册项新增、替换和移除分别通过 `themeAdded(name)`、`themeUpdated(name)` 和 `themeRemoved(name)` 通知。名称列表变化时发出 `themeListChanged()`，便于同步主题选择器。同名替换保留列表顺序。

当前快照变化时发出 `themeChanged(name)`，重置后名称为空。替换当前关联项时，依次通知注册项更新和当前主题变化。仅移除注册关联时，当前快照保持有效，界面无需重新发布。

### 发布事务与重入

管理器和作用域的变更在 GUI 线程执行，跨线程请求返回诊断。先完成校验，再一次性提交注册表、当前快照及更新关联，随后同步控件并发送本批通知。同步或直连信号回调中产生的变更按接收顺序排队，当前通知批次结束后逐个处理。请求保留操作类型、目标名称或独立快照，执行时重新校验目标。按名激活与同名独立预览始终区分。

## 局部主题 ThemeScope

作用域覆盖指定容器及其子树。首次创建时通过是否传入主题选择继承或独立模式。局部样式沿用主题的 `setXxx()` 和 `add()` 接口。

### 继承外层主题

```cpp
auto ocean = Theme::create("Ocean");
ocean.setAccentColor(QColor("#0284c7"));
ocean.setTextColor(QColor("#172033"));
ThemeManager::instance().setTheme(ocean);

auto* scope = ThemeScope::create(ui->settingsPanel);
scope->setAccentColor(QColor("#7c3aed"));
scope->setCornerRadius(12);
scope->add(FilledButtonStyle().setBackgroundColor(QColor("#8b5cf6")));
```

`ThemeScope::create(root)` 创建继承作用域（Inherit）。设置面板使用局部主色、圆角和填充按钮背景，正文颜色继承 Ocean。全局主题切换后，正文跟随新主题，局部覆盖继续生效。

### 使用独立主题

```cpp
auto dark = Theme::create("DarkPanel");
dark.setBackgroundColor(QColor("#18181b"));
dark.setTextColor(QColor("#ffffff"));
ThemeScope::create(ui->previewPanel, dark);
```

`ThemeScope::create(root, theme)` 创建替换作用域（Replace）。假设预览面板位于设置面板内，预览区域以 DarkPanel 为基底，使用白色正文。DarkPanel 省略的圆角回落到控件自身默认值。切换全局主题或调整设置面板的圆角时，预览区域继续使用独立主题。

### 重复创建、查找与移除

每个容器最多持有一个直接绑定的作用域。已有作用域时，`create(root)` 返回原对象，保留当前模式、主题和局部配置。`create(root, theme)` 复用原对象，将模式设为 Replace，并以传入的主题作为新基底。

```cpp
auto* panel = ui->settingsPanel;
auto* first = ThemeScope::create(panel);
first->setCornerRadius(12);

auto* same = ThemeScope::create(panel);
same->setAccentColor(QColor("#0284c7"));
Q_ASSERT(first == same);
Q_ASSERT(ThemeScope::find(panel) == first);

ThemeScope::remove(panel);
Q_ASSERT(ThemeScope::find(panel) == nullptr);
```

`find(root)` 只查找直接绑定到该容器的作用域，缺失时返回 `nullptr`。`remove(root)` 移除该作用域，容器及其子树重新按外层主题解析，嵌套作用域继续遵循各自的继承或替换规则。

容器拥有作用域，销毁时自动释放。调用方借用 `create()` 和 `find()` 返回的指针，其有效期截至作用域移除或容器销毁。两种情况下均取消该作用域尚未执行的刷新。

### 合并刷新与立即应用

局部 setter 和 `add()` 立即写入配置。同一作用域在下一次事件循环前的连续修改合并为一次子树刷新。需要同步读取生效样式时，调用 `apply()` 立即提交待处理的修改。

```cpp
auto* scope = ThemeScope::create(ui->settingsPanel);
scope->setAccentColor(QColor("#0284c7"));
scope->setCornerRadius(12);
scope->setAnimationDuration(200);
ThemeCommitReport report = scope->apply();
```

自动刷新允许延迟隐藏控件。显式 `apply()` 同步处理作用域内受影响的可见和隐藏绑定，返回 `ThemeCommitReport`，区分已完成、延迟和失败。已完成的绑定可立即读取最新目标值。重入时报告延迟，由当前事务结束后处理。已提交批次的排队刷新随之取消，后续修改进入下一批次。

### 嵌套与更新

从控件向外查找最近的 Replace 作用域，以其主题为基底。若沿途只有 Inherit 作用域，则使用当前上下文的全局主题。自基底向内依次应用局部配置，普通属性逐项覆盖，特效按类型整体覆盖，控件实例的显式设置优先级最高。预览面板内再创建 Inherit 作用域时，该作用域继承 DarkPanel。

## 自定义控件、特效与渲染器

现有 `ThemeBinding`、`IThemeStyleAdapter`、`EffectRegistry` 和 `RendererRegistry` 提供绑定与注册机制。以下设计在这些机制上增加泛型样式、属性声明宏、自动属性绑定和统一的渲染器注册入口。

### 派生控件与自定义属性

派生控件自动沿用基类的主题绑定和视觉继承链。只增加业务逻辑时无需注册类型或编写适配器。需要区分派生类型时，在该类声明 `Q_OBJECT`，使用 `WidgetStyle<T>` 单独配置。

```cpp
class BadgeButton : public FilledButton {
    Q_OBJECT
    Q_PROPERTY(QColor badgeColor READ badgeColor WRITE setBadgeColor)
    Q_PROPERTY(int badgeRadius READ badgeRadius WRITE setBadgeRadius)
    AW_STYLE_PROPERTIES(badgeColor, badgeRadius)

public:
    using FilledButton::FilledButton;

    QColor badgeColor() const;
    void setBadgeColor(const QColor& color);

    int badgeRadius() const;
    void setBadgeRadius(int radius);
};

theme.add(FilledButtonStyle().setCornerRadius(12));
theme.add(WidgetStyle<BadgeButton>()
              .setProperty("badgeColor", QColor("#dc2626"))
              .setProperty("badgeRadius", 8));
```

BadgeButton 继承圆角 12，角标颜色和半径仅作用于该派生类型及其子类。同一角色组中，派生类型规则优先于基类规则。绑定在派生对象完成初始化后根据 Qt 元对象继承链确认最终类型并捕获新增属性的默认值。

`AW_STYLE_PROPERTIES` 通过 Qt 元信息列出允许主题管理的扩展属性。通用适配器只读写明确声明、可读且可写的 `Q_PROPERTY`，校验名称和类型，并在覆盖撤销后恢复继承值或初始值。属性 setter 负责更新绘制或布局。未声明的属性（例如 `visible`）应产生诊断。

### 独立 QWidget 与第三方控件

在控件初始化完成后调用拟议的 `ThemeBinding::attach()`，通过显式列表接入现有 Qt 属性。构造函数末尾可传入 `this`，外部接入时直接传入控件指针。

```cpp
auto* card = new ThirdPartyCard(parent);
ThemeBinding::attach(card, {"backgroundColor", "cornerRadius"});
theme.add(WidgetStyle<ThirdPartyCard>()
              .setProperty("backgroundColor", QColor("#ffffff"))
              .setProperty("cornerRadius", 12));
```

已通过宏声明属性的独立控件可调用 `ThemeBinding::attach(this)`。两种入口共用属性适配器。已有库内绑定的派生控件复用原绑定。需要自行处理批量更新、特殊绘制资源或布局同步时，可实现 `IThemeStyleAdapter`。

### 自定义特效与可选的强类型样式

自定义特效继承 `VisualEffect`，定义稳定的 `staticEffectId()` 和可读写的 Qt 属性。可默认构造的特效使用现有模板接口在目标上下文注册一次。自定义构造过程可使用现有工厂重载。

```cpp
context.effectRegistry().registerEffect<NeonEffect>();
theme.add(EffectStyle<NeonEffect>()
              .setProperty("glowColor", QColor("#00ffff"))
              .setProperty("glowRadius", 16));
context.themeManager().setTheme(theme);
```

控件和特效均可在通用属性接口上封装强类型 setter。`AW_STYLE_PROPERTY` 的三个参数依次为值类型、方法名后缀和 Qt 属性名。继承的 setter 返回最终样式类型的引用，支持与自定义 setter 连续调用。

```cpp
class BadgeButtonStyle : public CustomWidgetStyle<BadgeButton, BadgeButtonStyle> {
public:
    AW_STYLE_PROPERTY(QColor, BadgeColor, badgeColor)
    AW_STYLE_PROPERTY(int, BadgeRadius, badgeRadius)
};

class NeonStyle : public CustomEffectStyle<NeonEffect, NeonStyle> {
public:
    AW_STYLE_PROPERTY(int, GlowRadius, glowRadius)
};

theme.add(BadgeButtonStyle()
              .setCornerRadius(12)
              .setBadgeRadius(8)
              .add(NeonStyle().setGlowRadius(16)));
```

泛型与强类型写法使用相同的目标标识和属性名。自定义特效遵循静态配置、按类型整体覆盖及禁用规则。

### 自定义渲染器

拟议的 `registerRenderer<T>()` 根据渲染器接口选择现有控件族工厂，在当前上下文关联类型与稳定标识。样式可以按类型或注册标识引用渲染器。

```cpp
context.rendererRegistry().registerRenderer<MyButtonRenderer>("custom-button");
theme.add(FilledButtonStyle().setRenderer<MyButtonRenderer>());
theme.add(OutlineButtonStyle().setRenderer("custom-button"));
```

需要构造参数时沿用控件族工厂。主题文件保存稳定类型标识和属性名，加载时在目标上下文解析特效和渲染器。

## 主题 JSON 与自定义控件

内置控件和自定义控件共用 `widgets`。主题名称与显式设置的公共属性放在根节点。格式版本为 2，读取其他版本时返回包含 `version` 路径的版本错误。

```json
{
  "version": 2,
  "name": "Ocean",
  "accentColor": "#0284c7",
  "cornerRadius": 8,
  "hoverIntensity": 0.15,
  "effects": [
    { "type": "glass", "blurRadius": 16 }
  ],
  "widgets": {
    "FilledButton": {
      "cornerRadius": 12,
      "textColor": "#ffffff"
    },
    "BadgeButton": {
      "badgeColor": "#dc2626",
      "badgeRadius": 8,
      "states": {
        "hover": { "badgeColor": "#ef4444" },
        "checked:hover": { "badgeColor": "#22c55e" }
      },
      "roles": {
        "danger": {
          "backgroundColor": "#dc2626",
          "states": {
            "hover": { "backgroundColor": "#b91c1c" }
          }
        }
      },
      "effects": [
        { "type": "glass", "enabled": false },
        { "type": "spotlight" },
        { "type": "neon", "glowColor": "#00ffff", "glowRadius": 16 }
      ]
    }
  }
}
```

示例中的 BadgeButton 继承 FilledButton 的圆角 12 和白色文字。角标半径为 8，选中并悬停时角标变为绿色。该控件禁用主题级毛玻璃，启用默认聚光灯和已注册的 neon 特效。

### 类型名称与属性声明

按以下优先级确定控件节点名称，读写使用同一标识。

1. 在目标上下文显式注册或在绑定时指定的名称，例如 `context.registerWidgetStyle<ThirdPartyCard>("ThirdPartyCard")` 或 `ThemeBinding::attach(card, "ThirdPartyCard", {"cornerRadius"})`。
2. 控件自身的 `AW_STYLE_NAME` 声明。类或命名空间重命名时保留该值，已有主题仍可命中。
3. Qt 元对象的完整类名，例如 `MyWidgets::BadgeButton`。

在前述 BadgeButton 类中，配合已有的 `Q_PROPERTY` 使用以下声明。

```cpp
AW_STYLE_NAME("BadgeButton")
AW_STYLE_PROPERTIES(badgeColor, badgeRadius)
AW_STYLE_STATE_PROPERTIES(badgeColor)
```

扩展属性与继承属性直接并列。仅列入 `AW_STYLE_STATE_PROPERTIES` 的扩展属性可写入状态节点，例中 `badgeRadius` 仅支持静态配置。声明属性时检查与保留字段 `states`、`roles`、`effects`、`renderer` 的命名冲突。

### 状态、角色和特效

- `states` 以冒号连接组合状态，`checked:hover` 与 `hover:checked` 匹配同一状态集合。状态节点仅允许该控件支持的状态属性。
- `roles` 以角色名称为键，角色内部可定义属性、状态和静态特效。解析沿用 C++ 接口的角色优先及逐属性继承规则。
- `effects` 使用有序数组，`type` 为稳定标识，自定义特效沿用 `staticEffectId()`。省略某类型表示继承，`enabled: false` 表示禁用，仅指定 `type` 表示按默认参数启用。其余参数按整份配置覆盖。
- 同一绘制阶段内按 `zOrder` 升序排列，同值保留声明顺序。按从低到高的样式层级建立顺序，新类型追加，同类型替换保留首次出现的位置，禁用项跳过绘制。保存时保留各层声明顺序，C++ 与 JSON 采用同一规则。

### 属性值编码

根据声明的 Qt 属性类型转换和校验值。复杂自定义类型可通过注册编解码器扩展。

| Qt 类型 | JSON 表达 |
| --- | --- |
| `bool`、`int`、`qreal`、`QString` | 对应的布尔值、整数、数值或字符串 |
| `QColor` | `"#RRGGBB"` 或 `"#AARRGGBB"`，透明度在前 |
| `QPoint`、`QPointF`、`QSize` | `[x, y]` 或 `[width, height]` |
| `QMargins` | `[left, top, right, bottom]` |
| Qt 枚举与标志 | 枚举键名字符串或标志键名数组 |
| `SurfaceFill` | 复用现有背景填充编码 |

### 加载、校验与保存

默认模式加载时校验文件结构、基础字段和已知类型。未知控件的原始配置随快照保留，首次绑定时根据元对象及允许的属性列表校验。仅将校验通过的配置应用到控件。延迟校验结果按上下文解析，保持主题快照不可变。

严格模式要求预先声明所有引用的控件和扩展类型，加载时完成校验。两种模式均返回具体字段路径和原因，例如 `widgets.BadgeButton.states.hover.badgeRadius` 对应静态属性误用于悬停状态。

保存时只写入显式配置，继承值和自动推导值在应用时重新计算。未知扩展字段和待校验控件的原始 JSON 值随文件往返保留。未获授权的属性即使保留在文件中，也不得写入控件。

## 主题文件与内存读写

### 编解码上下文

`load()`、`fromJson()`、`save()` 和 `toJson()` 的无上下文重载使用纯数据内置类型表 `ThemeCodecContext::builtIn()`（不依赖 `ThemeContext` 是否已初始化，纯 `AnimatedWidgetsStyle` 场景可直接调用）。需要识别自定义控件、自定义特效、按类型引用的渲染器或执行自定义严格校验时，传入 `context.codecContext()`；`ThemeManager` 的文件读写入口始终使用所属 `ThemeContext` 的 `codecContext()`。显式指定的稳定标识随样式保存，按类型引用的渲染器在编码或发布时通过目标上下文查找标识，查找失败时报告类型与字段路径。

```cpp
ThemeLoadError error;
auto theme = Theme::load("ocean.json", context.codecContext(), &error);
if (theme.isValid()) {
    QByteArray data = theme.toJson(context.codecContext());
    theme.save("export.json", context.codecContext(), &error);
}
```

### 加载、编辑与保存

`Theme::load()` 从文件系统或 Qt 资源读取主题，返回可编辑的主题值。需要诊断时传入可选的 `ThemeLoadError*`。加载失败时，返回值的 `isValid()` 为 `false`。通过校验的具名空白主题仍是有效主题。

```cpp
ThemeLoadError error;
auto theme = Theme::load(":/themes/ocean.json", &error);
if (!theme.isValid()) {
    qWarning() << error.message();
    return;
}

theme.setAccentColor(QColor("#7c3aed"));
theme.save("violet.json");
```

`save(path)` 写入可写的文件系统路径。Qt 资源路径仅用于读取。另存文件时保留主题的 `name`，例如上述文件仍以 Ocean 注册。

### 内存中的 JSON

```cpp
auto theme = Theme::fromJson(jsonData);
if (theme.isValid()) {
    QByteArray data = theme.toJson();
}
```

`fromJson()` 和 `toJson()` 使用 UTF-8 编码的 `QByteArray`，沿用文件接口的格式、校验和保存规则。`fromJson(jsonData, &error)` 可获取加载诊断。文件和内存加载均由调用方决定何时注册或应用主题。

### 加载注册与批量导出

```cpp
auto& manager = ThemeManager::instance();
manager.loadTheme(":/themes/ocean.json");
manager.setTheme("Ocean");
```

`loadTheme(path)` 在管理器所属上下文中加载并注册单个主题。首次注册后可按名称激活。同名替换沿用 `addTheme()` 的规则，仅当当前主题关联该注册项时自动刷新。单个文件加载失败时保留该名称原有的注册快照和当前界面。

```cpp
manager.loadThemes(":/themes/");
manager.loadThemes("themes/");
manager.saveThemes("exported-themes/");
```

`loadThemes(directory)` 从文件系统目录或 Qt 资源目录批量加载并注册主题。示例先加载内置主题，再用外部目录中的同名主题覆盖。`saveThemes(directory)` 将注册表中的主题逐个导出到可写目录，独立预览快照可通过 `Theme::save()` 单独保存。

### 加载诊断

`ThemeLoadError::message()` 提供可直接记录的错误说明。文件读取错误包含来源和原因。字段校验错误在可用时附带 JSON 路径和原始值。延迟绑定时才发现的错误通过绑定诊断报告。

```text
File: ocean.json
Path: widgets.BadgeButton.states.hover.badgeColor
Reason: Invalid color value
Value: #123XYZ
```

## 类职责与待定事项

- `Theme` 表达可编辑的稀疏配置，发布入口负责校验并生成不可变快照。复制、派生及 JSON 往返均需区分缺省和显式默认值。
- `StyleResolver` 负责分层匹配与状态推导。状态集合、候选来源和最终绘制值分开表示。`ThemeBinding` 负责同步和差异应用。
- `ThemeManager` 统一按名称管理注册表和发布事务，`ThemeScope::create()` 统一创建和复用作用域。`ThemeCodec` 只读写新格式。

| 议题 | 负责阶段 | 定稿行为与待决产品歧义 |
| --- | --- | --- |
| 文件读写 | S10 | `Theme::save()` 返回 `bool` 并支持 `ThemeLoadError*` 诊断，经 `QSaveFile` 原子落盘；新增 `ThemeLoadMode { Lenient, Strict }`（默认 `Lenient`）；`loadThemes()` / `saveThemes()` 按文件名稳定排序并返回 `ThemeBatchReport`（含 `ok`、`succeededNames`、`skipped`、`errors`、`exportedFiles`），单文件失败不污染既有注册项；导出文件名按主题名清理非法字符，同批冲突附加稳定短哈希后缀 |
| 自定义属性 | S09（编辑器元数据 S11） | 普通 Qt 属性在未提供显式 setter 钩子时仅按值差异或显式 `ThemeBinding` 覆盖接口锁定；属性校验使用 `QMetaProperty` 类型/枚举/标志检查加可选约束表，编辑器分组元数据留在 `StyleEditorApi`；复杂类型通过 `ThemeContext::registerPropertyCodec<T>()` 注册纯数据编解码器。**待决产品歧义**：是否要求普通第三方 `Q_PROPERTY` 的同值重复赋值自动锁定（C++ 侧无拦截钩子时需明确显式调用契约） |
| 扩展类型标识 | S09（编解码 S10） | 同名异型或同型异名注册返回 `false` 并输出诊断（需先 `unregister*` 才允许替换；同名同型覆盖工厂）；`Lenient` 模式下未知特效或渲染器原样保留于不可变快照，绑定时跳过挂载并记非致命诊断，其余合法配置继续生效；`Strict` 模式加载即报错并返回完整 JSON 路径 |
| 状态色推导 | S02（控件接入 S06–S08） | `intensity ∈ [-1, 1]`：`0` 保持原填充；正值向黑混合 `rgb * (1 - k)`；负值向白混合 `rgb + (255 - rgb) * (-k)`（纯黑可稳定提亮，完全透明保持透明）；图片填充按 `k` 叠加半透明黑/白遮罩；`disabledOpacity ∈ [0, 1]` 仅对 `SurfaceFill::opacity()` 缩放**一次**（不重复缩放色标 Alpha），独立 `QColor` 仅缩放自身 Alpha 一次，确保最终有效透明度等于原始有效透明度乘以一次倍率（例：整体 `0.8`、色标 `0.5`、倍率 `0.45` 得有效 Alpha `0.18`）；未设系数时沿用控件 Auto 行为。**待决产品歧义**：强调背景上的文字对比度默认由显式/继承 `textColor` 决定，不自动反色，后续如需要再以独立开关扩展 |
| 状态冲突 | S02 | 等状态数冲突优先级固定为 `disabled > pressed > focus > error > readonly > checked > selected > hover`；交互背景继续执行专用 4 步顺序（含当前交互态的显式组合 → 持续态推导 → 单一交互态 → 基础色推导）；`error` 与 `readonly` 均属持续态，允许与 `focus`/`hover` 组合。**待决产品歧义**：输入框同时处于 `error` 与 `focus` 且未设 `error:focus` 时，若业务希望 `error` 边框优先于 `focus` 边框，可在 S02 确认是否在输入框映射层单独处理或提升 `error` 优先级 |
| 控件入口 | S01（基础/按钮样式）、S07–S08（其余样式与控件） | 样式对象通过构造函数可选参数传角色，例如 `FilledButtonStyle("danger")`、`WidgetStyle<BadgeButton>("danger")`；控件实例继续统一保留 `Q_PROPERTY(QString styleRole READ styleRole WRITE setStyleRole)`（兼容 C++、QSS 与 Qt Designer） |
| 明暗提示 | S01（API）、S08（预设）、S10（JSON） | `Theme` 提供可选 `ColorScheme { Unspecified, Light, Dark }`（默认 `Unspecified`，预设分别标为 `Light` / `Dark`），替代旧 `bool isDark()`。**待决产品歧义**：JSON V2 根节点是否输出可选字段 `"colorScheme": "light" \| "dark"`（默认 `Unspecified` 时省略） |
| 样式诊断 | S02（纯数据追踪）、S11（编辑器） | 与可编辑 `Theme` API 解耦；`StyleResolver` 提供可选 `StyleResolveTrace` 输出，`ThemeBinding::inspectStyle()` 返回只读逐属性诊断（生效值、来源层、命中规则、推导来源、是否实例覆盖）供样式编辑器与调试使用 |

## 变更设计与分阶段实施计划

当前阶段为 S09（待开始）。各阶段以本节的范围、本文对应设计条款和下方行为验收场景为准。问题编号沿用[样式系统审查记录](style_system_review.md)。

### 推进与复审

| 阶段 | 交付内容 | 状态 | 复审依据 |
| --- | --- | --- | --- |
| S00 | 接口定稿、依赖与调用方清单 | 已通过 | [第三轮复审结论](style_system_review.md#第三轮复审结论) |
| S01 | 稀疏样式数据与公共 API | 已通过 | D-004、D-013、[S01 第三轮复审结论](style_system_review.md#s01-第三轮复审结论) |
| S02 | 分层解析、组合状态与颜色推导 | 已通过 | D-002、D-004、D-006、D-007、D-013、D-018、[S02 第三轮结论](style_system_review.md#s02-第三轮结论) |
| S03 | 特效配置、整体覆盖与稳定顺序 | 已通过 | D-009、D-010、D-017、D-023、[D-033 至 D-040 第三轮结论](style_system_review.md#s03-第三轮结论) |
| S04 | 主题注册、发布与上下文隔离 | 已通过 | D-001、D-012、[D-041 至 D-047 第三轮结论](style_system_review.md#s04-第三轮结论) |
| S05 | 作用域、绑定与刷新 | 已通过 | D-003、D-005、D-008、[D-048 至 D-055 第四轮结论](style_system_review.md#s05-第四轮结论) |
| S06 | 按钮族完整接入 | 已通过 | D-002、D-003、D-006、D-007、D-010、[D-056 至 D-061 第三轮结论](style_system_review.md#s06-第三轮结论) |
| S07 | 输入、选择、弹出及容器控件 | 已通过 | [合并复审结论](style_system_review.md#s075s078-合并复审) |
| S08 | 其余控件与内置预设 | 已通过 | S00 能力清单、D-004 |
| S09 | 自定义控件、特效和渲染器 | 待开始 | D-011 |
| S10 | JSON V2、文件与批量读写 | 待开始 | D-009、D-011、D-013 |
| S11 | 编辑器、插件与示例 | 待开始 | S00 调用方清单 |
| S12 | 全链路复审与收尾 | 待开始 | D-001 至 D-013 |

#### S07 子阶段推进表

| 子阶段 | 交付内容 | 状态 | 复审依据 |
| --- | --- | --- | --- |
| S07.1 | 单行输入框（`LineEdit`、`IconLineEdit`、`PasswordLineEdit`、`SearchLineEdit`）与 `InputStyle` / `LineEditStyle` / `IconLineEditStyle` / `PasswordLineEditStyle` / `SearchLineEditStyle` | 已通过 | [D-062 至 D-066 第四轮结论](style_system_review.md#s071-第四轮结论) |
| S07.2 | 多行输入框及步进数值框（`PlainTextEdit`、`TextEdit`、`TextBrowser`、`SpinBox`、`DoubleSpinBox`） | 已通过 | [第五轮结论及非阻塞项 D-074](style_system_review.md#s072-第五轮结论) |
| S07.3 | 组合输入框（`CompositeInputBase`、`CompositeLineEdit`、`CompositePlainTextEdit`、`CompositeSpinBox`、`CompositeDoubleSpinBox`） | 已通过 | S00 能力清单、[D-074 至 D-080 第四轮结论](style_system_review.md#s073-第四轮结论) |
| S07.4 | 勾选与单选（`CheckBox`、`RadioButton`） | 已通过 | S00 能力清单、[S07.4 第三轮结论](style_system_review.md#s074-第三轮结论) |
| S07.5 | 阴影与卡片容器（`ShadowWidget`、`CardBox`） | 已通过 | [合并复审结论](style_system_review.md#s075s078-合并复审) |
| S07.6 | 弹层与菜单（`BasePopupDlg`、`PopupMenu`、`ComboListPopup`、`SearchPopupMenu`、`TreePopupMenu`、`CascaderPopupMenu`、`CascaderColumnView`） | 已通过 | [合并复审结论](style_system_review.md#s075s078-合并复审) |
| S07.7 | 下拉框与组合下拉框（`ComboBox`、`HierarchicalComboBox`、`SearchComboBox`、`CreatableComboBox`、`TreeComboBox`、`CascaderComboBox`、`MultiSelectComboBox`、`CompositeComboBox`） | 已通过 | [合并复审结论](style_system_review.md#s075s078-合并复审) |
| S07.8 | 日历选择器及弹层（4 选择器 + 5 弹层） | 已通过 | [合并复审结论](style_system_review.md#s075s078-合并复审) |

实施者将阶段状态从“待开始”改为“实施中”，交付后标为“待复审”。独立复审者按交付基线检查实际差异、验收结果和遗漏，更新同一份审查记录，沿用已有编号并为新问题分配新编号。发现阻塞项时标为“待修正”，修正后按原编号复审。复审通过后标为“已通过”并推进下一阶段。受环境限制的验证单列为“待验证”，记录受影响的行为和证据缺口。

### S00 · 接口与依赖定稿

- 对照根目录及各子目录的 CMake 目标，列出公开类型、声明位置、直接调用方、替代接口和负责阶段。逐族登记支持的属性、状态、语义颜色、特效、渲染器与实例覆盖。把清单附在本节，给每个控件指定唯一迁移阶段。
- 将上方待定事项逐项分配到负责阶段。先确定公共签名、类型归属、状态代理有效期、上下文依赖方向和错误报告。记录需要产品决策的歧义，避免各模块自行定义不同语义。
- `AnimatedWidgetsStyle` 当前依赖 Core 和 Qt Gui。明确纯数据编解码与 Widgets 上下文查询的分界，避免 Style 与 Widgets 双向依赖。按实际调用链确定破坏性接口的切换点，声明变更与所有直接调用点在同一阶段完成必要调整。可先引入内部实现，再一次切换公开入口。
- 验收采用静态核对。每个受影响的库、测试、示例和插件目标都有责任阶段，阶段交付时可独立构建。S00 仅更新设计与清单。

#### S00.1 核心公共签名、类型归属、依赖边界与命名定稿

1. **模块归属与严格单向依赖边界（禁止 Style ↔ Widgets 循环依赖）**
   - `AnimatedWidgetsCore`：仅依赖 `Qt::Core`（动画曲线与过渡器）。
   - `AnimatedWidgetsStyle`：仅依赖 `AnimatedWidgetsCore` 与 `Qt::Gui`，**禁止**依赖 `Qt::Widgets`、`QWidget`、`VisualEffect`、`ThemeContext`、`ThemeManager`、`ThemeScope`、`ThemeBinding`。
     - 归属类型：`InheritTag` / `inline constexpr InheritTag Inherit{}`、`StyleState` / `StateSet`、`ColorScheme`、`Theme`（可编辑值语义，内部共享不可变快照数据）、`ThemePresets`、`ThemeCodecContext`、`ThemeLoadMode`、`ThemeLoadError`、`ThemeCodec`、`StyleResolver`、`ResolvedStyle`、`StyleDiff`、`StyleResolveTrace`、`SurfaceFill` / `SurfaceFillPainter` / `SurfaceFillTransition`、`GlassStyle`（S03 上移）、`ShadowStyle`、`SheenStyle`、`SpotlightStyle`、内置控件样式类（按 S00.1.3 分阶段首次公开）、`WidgetStyleData` / `EffectStyleData` / `RendererRef`、`EffectSchema` / `EffectSchemaTable`。
   - `AnimatedWidgetsWidgets`：依赖 `AnimatedWidgetsStyle`、`Qt::Widgets`、`Qt::Svg`。
     - 归属类型：`ThemeContext`、`ThemeManager`、`ThemeCommitReport`、`ThemeCommitDiagnostic`、`ThemeBatchReport`、`ThemeScope`、`ThemeBinding`、`IThemeStyleAdapter`、`EffectRegistry`、`RendererRegistry`、`NativeStyleSheetPolicy`、`SurfaceEffects`、`SurfacePipeline`、泛型自定义模板（`WidgetStyle<T>`、`CustomWidgetStyle<W, S>`、`EffectStyle<T>`、`CustomEffectStyle<E, S>`、声明宏 `AW_STYLE_NAME` / `AW_STYLE_PROPERTIES` / `AW_STYLE_STATE_PROPERTIES` / `AW_STYLE_PROPERTY`）。

2. **`ThemeCodecContext` 确定性初始化契约与可编译签名（解决 D-016）**
   - **取消进程级全局默认 provider 钩子**，不依赖 `ThemeContext::defaultContext()` 的懒初始化或静态链接全局构造顺序，也不提供隐式转换运算符。
   - `AnimatedWidgetsStyle` 定义纯数据 `ThemeCodecContext`（聚合 `EffectSchemaTable`、双向 `std::type_index <-> QString` 渲染器标识映射、已知控件属性与状态白名单、自定义属性编解码器表），并提供只读确定性内置目录 `static const ThemeCodecContext& ThemeCodecContext::builtIn();`（函数局部静态对象，永不卸载，包含全部内置控件、内置特效与内置属性编解码器）。
   - `ThemeContext`（位于 `AnimatedWidgetsWidgets`）内部持有一份从 `ThemeCodecContext::builtIn()` 初始化的 `ThemeCodecContext` 成员，并在 `registerEffect` / `registerRenderer` / `registerWidgetStyle` / `registerPropertyCodec` 及对应注销操作时同步更新，对外提供显式访问器 `const ThemeCodecContext& codecContext() const;`。
   - `setRenderer<T>()` 在声明期仅将 `std::type_index(typeid(T))` 写入纯数据 `RendererRef`，无需访问 `RendererRegistry`；编码、严格校验或发布解析时由目标 `ThemeCodecContext` / `RendererRegistry` 解析。
   - **四条调用路径的确定注册表来源与寿命**：

| 调用路径 | 实际使用的编解码上下文 | 严格模式与自定义类型行为 | 寿命与卸载语义 |
| --- | --- | --- | --- |
| 纯 Style（未链接 Widgets） | 无参重载固定使用 `ThemeCodecContext::builtIn()`；显式重载使用调用方传入的 `ThemeCodecContext` | 内置类型直接通过校验；`Lenient` 保留未知扩展字段；`Strict` 校验自定义类型需显式传入已注册该类型的 `ThemeCodecContext` | `builtIn()` 随进程常驻；自定义 `ThemeCodecContext` 由调用方管理寿命 |
| Widgets 已链接、首次调用即 `Theme::load()`（`defaultContext()` 未初始化） | 与纯 Style 完全一致，无参重载固定使用 `ThemeCodecContext::builtIn()`，**无首次调用顺序依赖** | 内置主题与 `Lenient` 延迟绑定均正常工作；若需加载期即校验默认上下文的自定义注册项，应调用 `ThemeManager::instance().loadTheme(...)` 或显式传入 `ThemeContext::defaultContext().codecContext()` | 不触发全局钩子安装，静态库链接下行为 100% 确定 |
| 默认上下文已就绪 | `ThemeManager::instance().loadTheme/loadThemes/saveThemes` 或显式传入 `ThemeContext::defaultContext().codecContext()` | 识别内置类型 + 默认上下文注册的全部自定义控件/特效/渲染器/编解码器 | 与 `defaultContext()` 同寿命；插件卸载调用 `detachThemeContext()` 时仅移除该插件条目 |
| 显式独立 `ThemeContext` | `context.themeManager().loadTheme/...` 或显式传入 `context.codecContext()` | 严格隔离于 `defaultContext()` 与其他 `ThemeContext` | 与该 `ThemeContext` 同寿命，销毁时随宿主自动释放，无全局悬垂指针 |

3. **S01 实际公开类型清单与同名公开类型冲突消歧（解决 D-015）**
   - 严禁在 `namespace animatedwidgets` 中同时存在两份同名公开类定义。各具体 `*Style` 类型的首次公开落地阶段固定如下：
     - **S01 首次公开（全部无同名冲突）**：
       - 基础与稀疏数据：`InheritTag` / `Inherit`、`StyleState`、`StateSet`、`ColorScheme`、`RendererRef`、`StateStyleProxy`、`WidgetStyleData`、`EffectStyleData`、内部不可变快照模型（`ThemeData` / `ThemeSnapshot`）
       - 按钮族样式（9）：`ButtonStyle`、`FilledButtonStyle`、`OutlineButtonStyle`、`BorderedButtonStyle`、`HoverButtonStyle`、`FilledIconButtonStyle`、`OutlineIconButtonStyle`、`BorderedIconButtonStyle`、`HoverIconButtonStyle`
       - 无冲突特效样式（3）：`ShadowStyle`、`SheenStyle`、`SpotlightStyle`
       - 其余与现存公开类型同名的 7 个样式（`GlassStyle`、`PopupMenuStyle`、`CalendarStyle`、`TagStyle`、`ProgressBarStyle`、`SliderStyle`、`ScrollBarStyle`）在 S01 **仅以内部数据键与稀疏字段模型承载**，不在 `include/` 新增同名公开类。
     - **S03 首次公开 / 原位重设（1）**：`GlassStyle` 从 `include/animatedwidgets/glass/glassstyle.h` 原位上移至 `include/animatedwidgets/style/glassstyle.h`，删除旧头文件并同步更新全部消费者，**唯一 `Q_GADGET` moc 目标为 `AnimatedWidgetsStyle`**。
     - **S07 首次公开 / 原位重设（31）**：
       - 无冲突新增公开：`InputStyle`、`LineEditStyle`、`IconLineEditStyle`、`PasswordLineEditStyle`、`SearchLineEditStyle`、`PlainTextEditStyle`、`TextEditStyle`、`TextBrowserStyle`、`SpinBoxStyle`、`DoubleSpinBoxStyle`、`CompositeInputStyle`、`CompositeLineEditStyle`、`CompositePlainTextEditStyle`、`CompositeSpinBoxStyle`、`CompositeDoubleSpinBoxStyle`、`ComboBoxStyle`、`SearchComboBoxStyle`、`CreatableComboBoxStyle`、`TreeComboBoxStyle`、`CascaderComboBoxStyle`、`MultiSelectComboBoxStyle`、`CompositeComboBoxStyle`、`SelectionStyle`、`CheckBoxStyle`、`RadioButtonStyle`、`PopupStyle`、`SearchPopupMenuStyle`、`TreePopupMenuStyle`、`CascaderPopupMenuStyle`、`ShadowWidgetStyle`、`CardBoxStyle`。
       - 同名原位切换：`PopupMenuStyle`（原 `popups/popupmenustyle.h` 抽象回调接口改名为 `IPopupMenuStyle`，同步更新 `DefaultPopupMenuStyle` 与全部调用方，同阶段在 `AnimatedWidgetsStyle` 首次公开主题类 `PopupMenuStyle`）；`CalendarStyle`（原 `calendars/calendarstyle.h` 运行期外观结构体改名为 `CalendarAppearance` 并同步更新全部日历控件/测试/插件调用方，同阶段在 `AnimatedWidgetsStyle` 首次公开主题类 `CalendarStyle`）。
     - **S08 首次公开 / 原位重设（10 + 预设）**：
       - 无冲突新增公开：`SwitchStyle`、`LabelStyle`、`IconLabelStyle`、`ClickableIconLabelStyle`、`MultilineLabelStyle`、`MarqueeLabelStyle`、`ThemePresets`。
       - 同名原位切换：原 `TagStyle`、`ProgressBarStyle`、`SliderStyle`、`ScrollBarStyle` 运行期结构体分别改名为 `TagAppearance`、`ProgressBarAppearance`、`SliderAppearance`、`ScrollBarAppearance`（同步更新全部控件、插件与测试调用方），同阶段在 `AnimatedWidgetsStyle` 首次公开主题类 `TagStyle`、`ProgressBarStyle`、`SliderStyle`、`ScrollBarStyle`。
     - **S09 首次公开（扩展模板）**：`WidgetStyle<T>`、`CustomWidgetStyle<W, S>`、`EffectStyle<T>`、`CustomEffectStyle<E, S>` 与声明宏。

4. **`GlassStyle` 上移与 AVX2 条件编译解耦（解决 D-017）**
   - `include/animatedwidgets/style/glassstyle.h` 中的公开 `GlassStyle` **完全移除 `#ifdef ANIMATEDWIDGETS_GLASS_HAS_AVX2`**。
   - `GlassStyle::BlurAlgorithm` 无条件声明完整枚举集合：`{ Auto, OriginalGaussian, OptimizedGaussian, BoxGaussian, SimdGaussian }`，成员默认值改为 `BlurAlgorithm::Auto`。
   - `GlassStyle` 的 `Q_GADGET` moc 仅归属 `AnimatedWidgetsStyle`，无论构建是否开启 AVX2，`AnimatedWidgetsStyle`、`AnimatedWidgetsWidgets`、插件与测试看到的 `GlassStyle` 类型布局、内联默认值与 `QMetaEnum` 完全一致。
   - `ANIMATEDWIDGETS_GLASS_HAS_AVX2` 降级为 `AnimatedWidgetsWidgets` 的 `PRIVATE` 编译宏；具体算法分发留在运行层 `src/animatedwidgets/glass/internal/blurprocessor.cpp`（`Auto` 在 AVX2 构建下选 `SimdGaussian`、非 AVX2 构建下选 `OptimizedGaussian`；非 AVX2 构建显式请求 `SimdGaussian` 时安全回退至 `OptimizedGaussian`）。`tstglass` 改为查询运行时能力接口（如 `BlurProcessor::hasSimdGaussianSupport()`），不再依赖公开宏分支。

5. **顶层公共属性归属与核心公共签名定稿（解决 D-019）**
   - **顶层公共属性清单（`Theme` 与 `ThemeScope` 共用同名 setter，均支持值重载与 `InheritTag` 重载）**：

| 分类 | 保留在 `Theme` / `ThemeScope` 顶层的属性 | 语义与默认继承说明 | 不放在顶层的旧令牌与去向 |
| --- | --- | --- | --- |
| 核心表面与语义色 | `backgroundColor`、`surfaceColor`、`accentColor`、`textColor`、`borderColor` | `surfaceColor` 用于卡片/弹层等抬升表面，未设时回落至 `backgroundColor`；支持顶层状态视图 `hover()`/`pressed()`/`checked()`/`disabled()` 显式覆盖全局交互色 | `canvas`、`surfaceRaised`、`surfaceHover`、`surfacePressed`、`accentHover`、`accentPressed`、`borderHover`、`textSecondary`、`textDisabled`（由基础色 + 状态视图 + 推导系数替代） |
| 语义状态色 | `successColor`、`warningColor`、`errorColor` | 供进度条状态、输入框错误态及内置语义角色（如 `danger`/`success`）继承，未设时回落至控件默认值 | `focusRing`（归属控件 `focus()` 状态边框，未设时由 `accentColor` 半透明派生） |
| 几何与动效 | `cornerRadius`、`borderWidth`、`animationDuration`、`easingCurve`（`QEasingCurve::Type`） | 跨控件统一几何与过渡参数，`easingCurve` 纳入顶层可继承属性以便主题统一切换动效曲线 | — |
| 双向推导系数 | `hoverIntensity`、`pressedIntensity`、`checkedIntensity`、`disabledOpacity` | 强度范围 `[-1, 1]`，透明度倍率范围 `[0, 1]`；`disabledOpacity` 仅缩放 `SurfaceFill::opacity()` 一次（见 D-018） | — |
| 元信息与原生样式 | `colorScheme`（`ColorScheme { Unspecified, Light, Dark }`）、`nativeStyleSheet` | 替代旧 `bool isDark()`；空白主题默认 `Unspecified` | `shadow*` 迁至 `ShadowStyle`；`glass*` 迁至 `GlassStyle` |

   - **`Theme` 核心签名**：
     - `static Theme create(const QString& name);`
     - `static Theme create(const QString& name, const Theme& base);`
     - `bool isValid() const; QString name() const; ColorScheme colorScheme() const;`
     - `Theme& setColorScheme(ColorScheme scheme);` 及上述全部顶层公共属性 setter（值重载 + `InheritTag` 重载，返回 `Theme&`）
     - `add(const Style&)`、`add(const EffectStyle&)`、`disable<Effect>()`、`remove<Style>(const QString& role = {})`、`remove<Effect>()`、`contains<Style>(const QString& role = {}) const`、`contains<Effect>() const`、`clear()`
     - 编解码（纯数据，归属 `AnimatedWidgetsStyle`）：
       - `static Theme load(const QString& path, ThemeLoadMode mode = ThemeLoadMode::Lenient, ThemeLoadError* error = nullptr);`
       - `static Theme load(const QString& path, ThemeLoadError* error);`
       - `static Theme load(const QString& path, const ThemeCodecContext& context, ThemeLoadMode mode = ThemeLoadMode::Lenient, ThemeLoadError* error = nullptr);`
       - `static Theme load(const QString& path, const ThemeCodecContext& context, ThemeLoadError* error);`
       - `static Theme fromJson(const QByteArray& json, ThemeLoadMode mode = ThemeLoadMode::Lenient, ThemeLoadError* error = nullptr);`
       - `static Theme fromJson(const QByteArray& json, ThemeLoadError* error);`
       - `static Theme fromJson(const QByteArray& json, const ThemeCodecContext& context, ThemeLoadMode mode = ThemeLoadMode::Lenient, ThemeLoadError* error = nullptr);`
       - `static Theme fromJson(const QByteArray& json, const ThemeCodecContext& context, ThemeLoadError* error);`
       - `bool save(const QString& path, ThemeLoadError* error = nullptr) const;`
       - `bool save(const QString& path, const ThemeCodecContext& context, ThemeLoadError* error = nullptr) const;`
       - `QByteArray toJson(QJsonDocument::JsonFormat format = QJsonDocument::Indented, ThemeLoadError* error = nullptr) const;`
       - `QByteArray toJson(const ThemeCodecContext& context, QJsonDocument::JsonFormat format = QJsonDocument::Indented, ThemeLoadError* error = nullptr) const;`
   - **`ThemeManager` 唯一签名（消除互斥返回类型）**：
     - 变更入口统一返回 `ThemeCommitReport`：
       - `ThemeCommitReport addTheme(const Theme& theme);`
       - `ThemeCommitReport setTheme(const QString& name);`
       - `ThemeCommitReport setTheme(const Theme& snapshot);`
       - `ThemeCommitReport resetTheme();`
       - `ThemeCommitReport loadTheme(const QString& path, ThemeLoadMode mode = ThemeLoadMode::Lenient, ThemeLoadError* loadError = nullptr);`
       - `ThemeCommitReport loadTheme(const QString& path, ThemeLoadError* loadError);`
       - `ThemeCommitReport retryFailedBindings();`
     - 批量与查询入口：
       - `ThemeBatchReport loadThemes(const QString& directory, ThemeLoadMode mode = ThemeLoadMode::Lenient);`
       - `ThemeBatchReport saveThemes(const QString& directory) const;`
       - `QStringList themeNames() const;`、`bool containsTheme(const QString& name) const;`、`std::optional<Theme> theme(const QString& name) const;`、`std::optional<Theme> currentTheme() const;`、`QString currentThemeName() const;`、`bool removeTheme(const QString& name);`、`void clearThemes();`、`quint64 revision() const;`
     - 信号：`themeAdded(const QString& name)`、`themeUpdated(const QString& name)`、`themeRemoved(const QString& name)`、`themeListChanged()`、`themeChanged(const QString& name)`、`commitCompleted(const ThemeCommitReport&)`、`nativeStyleSheetConflict(const QString& reason)`。
   - **`ThemeCommitReport` 返回语义定稿**：
     - 字段：`bool ok = true`、`bool queued = false`、`quint64 revision = 0`、`QString themeName`、`int syncedCount = 0`、`int deferredHiddenCount = 0`、`int deferredReentrantCount = 0`、`int failedCount = 0`、`bool partialFailure = false`、`QVector<StyleValidationError> validationErrors`、`QVector<ThemeCommitDiagnostic> diagnostics`。
     - 行为语义：
       - **校验失败 / 文件加载失败 / 未知名称 / 跨线程调用**：`ok = false`、`queued = false`、`validationErrors` 非空（`loadTheme` 同时填充 `loadError`），注册表、当前快照、更新关联与 `revision` 保持原值。
       - **通知或事务重入排队**：`ok = true`、`queued = true`、`deferredReentrantCount >= 1`，请求按接收顺序入队并在外层批次结束后重新校验执行，执行完成时发出 `commitCompleted`。
       - **已提交但个别控件同步失败**：`ok = true`、`partialFailure = true`、`failedCount > 0`、`diagnostics` 列出失败控件详情；注册表与新快照已生效，可后续调用 `retryFailedBindings()`。
       - **注册未激活项（`addTheme` 非当前按名激活主题）**：`ok = true`、`queued = false`、`syncedCount = 0`、`partialFailure = false`。
   - **`ThemeBatchReport` 字段定稿**：
     - `struct SkippedEntry { QString source; QString reason; };`
     - `bool ok = true;`（仅当 `errors.isEmpty()` 为 `true`）、`QStringList succeededNames;`、`QVector<SkippedEntry> skipped;`（如 `loadThemes` 跳过的非 `.json` 文件或子目录）、`QVector<ThemeLoadError> errors;`、`QHash<QString, QString> exportedFiles;`（`saveThemes` 输出的主题名→文件路径映射）。
   - **`ThemeScope` 唯一签名与同根上下文冲突规则（防 D-005 复现）**：
     - `static ThemeScope* create(QWidget* root, ThemeContext* explicitContext = nullptr);`
     - `static ThemeScope* create(QWidget* root, const Theme& theme, ThemeContext* explicitContext = nullptr);`
     - `static ThemeScope* find(const QWidget* root);`
     - `static void remove(QWidget* root);`
     - `void setExplicitContext(ThemeContext* context);`、`ThemeCommitReport apply();`
     - **同根复用规则**：
       - 模式与基底：无 `theme` 重载保留已有模式与基底；带 `theme` 重载切换为 `Replace` 并更新基底主题。
       - 上下文冲突：`explicitContext == nullptr` 时保留已有上下文绑定；`explicitContext != nullptr` 且与既有 `explicitContext()` 不同时，**显式切换为传入的 `explicitContext` 并标记子树重新绑定**（等价于调用 `setExplicitContext(explicitContext)`），绝不静默丢弃调用方参数。
6. **状态代理（StateProxy）生命周期与引用边界**
   - `StateStyleProxy<OwnerT>` 是非拥有轻量视图，仅保存 `OwnerT& owner` 与当前组合 `StateSet states`。
   - `OwnerT` 上的所有状态选择方法（`hover()`、`pressed()`、`focus()`、`checked()`、`selected()`、`disabled()`、`readOnly()`、`error()`）均使用 **左值引用限定（`&`）**，防止对临时右值（如 `FilledButtonStyle().hover()`）形成悬垂引用；禁止拷贝赋值，仅在同一完整表达式内链式调用。
   - 代理上连续调用状态方法按位或合并 `StateSet`（顺序无关），属性 setter 写入 `(states, property)` 后返回 `StateStyleProxy&`。

#### S00.2 破坏性接口切换点、符号级依赖闭包与验证口径（解决 D-014、D-020）

重构期间允许按阶段保留尚有消费者的旧内部实现，待所有调用点完成切换后直接删除，全流程禁止通过排除 CMake 目标、关闭测试或引入长期兼容层来维持构建。

1. **旧符号生命周期与最终删除依赖闭包表**

| 旧符号 / 头文件 | 声明位置 | 全部直接消费者（根 CMake 目标 + 独立 `demo/`） | 首次可用替代 | 最小签名切换阶段 | 最终删除阶段（与最后消费者同步） |
| --- | --- | --- | --- | --- | --- |
| `ThemePtr`、`ThemeBuilder` | `include/animatedwidgets/style/theme.h` | `ThemeCodec`、`StyleResolver`、`ThemeManager`、`ThemeScope`、`ThemeBinding`、`examples/main.cpp`、`styleeditor`（`StyleThemeManager`、`StylePreviewCanvas`）、7 个主题测试、独立 `demo/`（12 文件） | S01（内部 `ThemeData`/`ThemeSnapshot`）→ S04（公开值类型 `Theme`） | **S04**：同步将全部根目标消费者与独立 `demo/`（12 文件）的 `ThemePtr`/`ThemeBuilder` 直接调用切换为值类型 `Theme`（含 `ThemeCodec` 返回/接收 `Theme`、`StyleResolver`/`ThemeScope`/`ThemeBinding` 最小签名切换） | **S04**（根目标与独立 `demo/` 均零残留；`demo/` 完整演示升级留至 S11） |
| `GlassStyle`（旧路径） | `include/animatedwidgets/glass/glassstyle.h` | `GlassSurface`、`SurfaceEffects`、`ShadowWidget`、`PopupMenu`、`plugins/styleeditor/utils/stylewidgetbindings.h`、`examples`、`tstglass`、`tstbuttontheme`、`tsteffecttheme`、`tststage4theme`、`tststage5theme`、`tstsurfacefill` | **S03**（`include/animatedwidgets/style/glassstyle.h`） | **S03**：全部 `#include` 与调用方同步切至新路径及 `Auto` 枚举 | **S03**（同阶段删除 `glass/glassstyle.h`，确保单一 moc 目标） |
| `GlassPatch` | `include/animatedwidgets/style/glasspatch.h` | `SurfaceEffects`、`ShadowWidget`、`plugins/styleeditor/utils/stylewidgetbindings.h`、`styleeditor/utils/stylecodegenerator.cpp`、`StyleRulePatch`（`include/animatedwidgets/style/stylerule.h` 按值持有 `m_glass` 并暴露 `glass()`）、`src/animatedwidgets/style/stylerule.cpp`、`StyleResolver`、`ThemeCodec`、`tests/tstthemeresolver.cpp` | **S03**（统一 `GlassStyle` + `EffectPolicy`） | **S03**：`SurfaceEffects`、`ShadowWidget`、`plugins/styleeditor` 与 `styleeditor` 切离 `GlassPatch`；`GlassPatch` 完整定义随 `StyleRulePatch` / V1 `ThemeCodec` 保留至最后一个公开消费者退出 | **S10**（随 `StyleRulePatch` 与 V1 `ThemeCodec` 统一删除；`GlassConstraints` 与 `ResolvedGlass` 保留） |
| `ThemeTokens`、`TokenId`、`TokenRef`、`ThemePatch`、`StyleRulePatch`、`StyleSelector`、`SurfaceStylePatch`、`EffectSpec`、`EffectOperation`、`ShadowPatch` | `include/animatedwidgets/style/{themetokens,patchvalue,themepatch,stylerule,effectspec,shadowpatch}.h` | `StyleResolver`、`ThemeCodec`（含 `themecodec.h` 公开的 `patchToJson*`/`patchFromJson*` 签名）、`ThemeBinding`、`ThemeScope`、S06–S08 各控件实现、`tests/tstthemeresolver.cpp`、`tests/tstthemecodec.cpp`（按值往返 `ThemePatch`）及其他主题测试、独立 `demo/` | S01–S03（稀疏模型、V2 解析、统一特效） | S06–S08 全部控件族与主题绑定迁离 V1 补丁；因 `ThemeCodec` 公开 patch 签名与 `tstthemecodec` 仍直接消费 `ThemePatch`/`ThemeTokens`（及 `StyleRulePatch` 间接持有 `GlassPatch`/`ShadowPatch`/`EffectSpec`），这组旧类型保留完整定义至 S10 随编解码器一起退场（`demo/` 于 S10 同步清零残留调用） | **S10**（切换 JSON V2 `ThemeCodec` 并同步更新 `tstthemecodec`、`tstthemeresolver`、`stylepreviewcanvas` 与 `demo/` 后统一删除） |
| `SheenSpecBuilder`、`SpotlightSpecBuilder`、`DropShadowSpecBuilder` | `include/animatedwidgets/theme/effectbuilders.h` | `tstbuttontheme`、`tsteffecttheme`、`tststage4theme`、`tststage5theme`、独立 `demo/` | **S01/S03**（`SheenStyle`、`SpotlightStyle`、`ShadowStyle`） | S04–S08 随 4 个主题测试与独立 `demo/` 切至新特效样式（不依赖 `ThemeCodec`） | **S08**（全部测试与 `demo/` 切换后立即删除） |
| `RendererSpec` | `include/animatedwidgets/style/rendererspec.h` | `StyleRulePatch`、`RendererRegistry`、`ThemeBinding`、已接入控件、`ThemeCodec`、主题测试 | S01（`RendererRef`） | **S05**（控件适配器与 `RendererRegistry` 切至 `RendererRef`）；随 `StyleRulePatch` / V1 `ThemeCodec` 保留至 S10 | **S10**（随 `StyleRulePatch` 与 V1 `ThemeCodec` 统一删除） |
| `PopupMenuStyle`、`CalendarStyle`（旧控件侧类型） | `popups/popupmenustyle.h`、`calendars/calendarstyle.h` | `PopupMenu` 族、`ComboBox` 族、`SearchLineEdit`、`Calendar*` 族、编辑器插件与测试 | **S07**（`IPopupMenuStyle`、`CalendarAppearance` + 主题样式类） | **S07**：同阶段原位改名全部调用方并首次公开新主题类 | **S07**（旧定义原位替换，无共存期） |
| `TagStyle`、`ProgressBarStyle`、`SliderStyle`、`ScrollBarStyle`（旧控件侧结构体） | `{labels,progressbars,sliders,scrollbars}/*style.h` | 对应控件、`MultiSelectComboBox`、多行输入框、弹层、编辑器插件与测试 | **S08**（`*Appearance` + 主题样式类） | **S08**：同阶段原位改名全部调用方并首次公开新主题类 | **S08**（旧定义原位替换，无共存期） |
| `WidgetTheme`、`ColorPalette` | `include/animatedwidgets/style/{widgettheme,colorpalette}.h` | `WidgetTheme` 无外部调用；`ColorPalette` 仅 `src/utils/buttonstatecolors.cpp` | S06（按钮颜色推导收敛） | S06 评估 `ColorPalette` 归属 | **S12**（随安装与导出核销清理） |

2. **关键切换点目标依赖闭包核验**
   - **S01–S03（内部增量 + `GlassStyle` 切点）**：
     - S01：仅新增无冲突公共头与内部稀疏模型；全部既有根目标与 `demo/` 零破坏。最小非 GUI 验证：`tstthemeresolver`。
     - S02：在 `AnimatedWidgetsStyle` 落地 V2 分层解析器、组合状态匹配、双向强度与 `disabledOpacity` 单次倍率推导（`SurfaceFill` 数学逻辑在纯 Style 侧验证）。最小非 GUI 验证：`tstthemeresolver`（含 `0.8 × 0.5 × 0.45 = 0.18` 纯色/渐变用例）；`tstsurfacefill` 属 GUI 测试，仅按需编译。
     - S03：落地 `GlassStyle` 上移 + AVX2 解耦 + 统一特效管线，同步更新 `SurfaceEffects`、`ShadowWidget`、`plugins/styleeditor/utils/stylewidgetbindings.h`、`styleeditor/utils/stylecodegenerator.cpp` 与测试；`GlassPatch` 因仍被 `StyleRulePatch` 按值持有而保留至 S10；`tsteffecttheme`、`tstglass` 属 GUI 测试，仅按需编译。
   - **S04（切点 A：`Theme` + `ThemeManager` + `ThemeContext`）**：
     - 依赖闭包：`AnimatedWidgetsStyle`（`Theme` 值语义、`StyleResolver`、`ThemeCodec` 最小签名返回/接收 `Theme`）→ `AnimatedWidgetsWidgets`（`ThemeManager` 完整重构、`ThemeContext`、`ThemeScope`/`ThemeBinding` 最小签名改接 `Theme`）→ `animatedwidgets-gallery`（`examples/main.cpp`）→ `animatedwidgets-styleeditor`（`StyleThemeManager`、`StylePreviewCanvas`）→ 7 个主题测试 → **独立 `demo/`（12 个文件同步完成 `ThemePtr`/`ThemeBuilder` 最小接口切换，消除 S04–S11 构建空档）**；全仓零残留引用已删的 `ThemePtr`/`ThemeBuilder`。
     - 最小非 GUI 验证：`tstthemeresolver`、`tstthemecodec`；GUI 主题测试（`tstbuttontheme`、`tsteffecttheme`、`tststage4theme`、`tststage5theme`）按需编译。
   - **S05（切点 B：`ThemeScope` + `ThemeBinding` + `IThemeStyleAdapter`）**：
     - 依赖闭包：`ThemeScope`（`create/find/remove/apply`）与 `ThemeBinding`（即时覆盖清除、显式 `apply()` 覆盖隐藏绑定）切换完成；全库既有控件适配器同阶段桥接至 V2 `IThemeStyleAdapter`；同步更新 `styleeditor`、主题测试与独立 `demo/` 中的 `ThemeScope` 调用，全目标可独立构建。
   - **S06–S08（控件逐族原生接入 + `ThemePresets`）**：
     - S06 按钮族接入（最小非 GUI 验证：`tstbuttonstatecolors`、`tstthemeresolver`；GUI 编译：`tstbuttontheme`）。
     - S07 输入/组合框/选择/弹层/日历/容器接入，完成 `IPopupMenuStyle` / `CalendarAppearance` 原位切换（最小非 GUI 验证：按受影响模块从 `tstcalendardateutils`、`tstcombopopupmodel`、`tstcombocreationutils`、`tsttreepathutils`、`tstdefaultpopupmenumodel`、`tstgroupedpopupmenumodel`、`tstpopupmenufiltermodel`、`tsticonproperties` 中选取；GUI 编译：`tststage4theme`）。
     - S08 滑块/进度条/滚动条/开关/标签接入 + `ThemePresets::light/dark()`，完成 `*Appearance` 原位切换并同步更新测试与 `demo/` 后删除 `effectbuilders.h`；`ThemeTokens`/`ThemePatch`/`StyleRulePatch`/`GlassPatch`/`ShadowPatch`/`EffectSpec`/`RendererSpec` 因仍被 `ThemeCodec` 公开签名与 `tstthemecodec` 直接消费，完整保留至 S10 统一删除。最小非 GUI 验证：`tstthemeresolver`；GUI 编译：`tststage5theme`、`tstsliders`、`tstprogressbars`。
   - **S09（扩展机制）**：`WidgetStyle<T>`、声明宏、`ThemeBinding::attach()`、`EffectStyle<T>`、`RendererRegistry::registerRenderer<T>()` 与 `ThemeCodecContext` 同步；受影响 GUI 目标按需编译。
   - **S10（切点 C：JSON V2 编解码与 V1 旧类型清零）**：`ThemeCodec` 替换为纯 JSON V2 实现（移除 V1 `patchToJson*`/`patchFromJson*` 公开签名），同步更新 `styleeditor/preview/stylepreviewcanvas.cpp`、`tstthemecodec`、`tstthemeresolver`、`tststage5theme` 与 `demo/` 中剩余 V1 引用后，**统一删除 `ThemeTokens`、`TokenId`、`TokenRef`、`ThemePatch`、`StyleRulePatch`、`StyleSelector`、`SurfaceStylePatch`、`GlassPatch`、`ShadowPatch`、`EffectSpec`、`EffectOperation`、`RendererSpec`**。最小非 GUI 验证：`tstthemecodec`、`tstthemeresolver`。
   - **S11（工具、插件、示例与独立 `demo/` 完整升级）**：全面升级 `animatedwidgets-styleeditor`、12 个分类插件、`AnimatedWidgetsPreviewCatalog`、`animatedwidgetsdesigner`、`animatedwidgets-gallery` 与独立 `demo/`（在 S04/S05/S08/S10 最小切点同步基础上升级为完整新 API 演示）。非 GUI 候选验证范围：9 个 StyleEditor 非 GUI 测试，**按本阶段实际改动直接影响选取最小用例并复用未失效的前序通过结果**；GUI 可执行程序与插件按需编译。
   - **S12（全链路复审与收尾）**：删除孤立旧文件（`widgettheme.h` 等）、核销 `AnimatedWidgetsTargets` 安装导出与跨模块生命周期复审。非 GUI 候选验证范围：22 个非 GUI 测试中**仅按最终清理与收尾改动直接影响选取最小用例，复用未失效的前序通过结果，默认不执行全量非 GUI 回归**；GUI 目标按需编译。

#### S00.3 全仓库 CMake 目标责任与验证类型清单（共 54 目标）

| CMake 目标 | 所属配置 | 类型 | 测试运行属性 | 主题相关影响 | 负责阶段 |
| --- | --- | --- | --- | --- | --- |
| `AnimatedWidgetsCore` | `CMakeLists.txt` | 库 | — | 无 API 变更（被 Style 依赖） | S12 复核 |
| `AnimatedWidgetsStyle` | `CMakeLists.txt` | 库 | — | 稀疏模型、V2 解析、双向推导、`GlassStyle`（唯一 moc）、`ThemeCodecContext`、JSON V2 与 S10 统一清零 V1 旧类型 | S01、S02、S03、S04、S07、S08、S10、S12 |
| `AnimatedWidgetsStyleEditorApi` | `CMakeLists.txt` | INTERFACE | — | `StyleEditorThemePlugin` 上下文契约与元数据对接 | S04、S11 |
| `AnimatedWidgetsWidgets` | `CMakeLists.txt` | 库 | — | 管理器、作用域、绑定、管线特效、AVX2 私有化与全部控件族接入 | S03、S04、S05、S06、S07、S08、S09 |
| `AnimatedWidgets` / `AnimatedWidgetsTargets` | `CMakeLists.txt` | INTERFACE / 安装导出 | — | 头文件安装与导出清单最终核销 | S12 |
| `animatedwidgetsdesigner` | `plugins/designer/CMakeLists.txt` | MODULE 插件 | 仅按需编译 | 核对 41 个 Designer 包装控件的 `styleRole` 与默认外观 | S11 |
| `AnimatedWidgetsPreviewCatalog` | `plugins/styleeditor/CMakeLists.txt` | 静态库 | — | 随 `stylewidgetbindings.h` 与 12 个分类插件更新 | S03、S07、S08、S11 |
| `animatedwidgetsstyleeditorplugins` + 12 个分类插件（`buttons`、`labels`、`selections`、`switches`、`progressbars`、`sliders`、`scrollbars`、`inputs`、`comboboxes`、`calendars`、`popups`、`containers`） | `plugins/styleeditor/*/CMakeLists.txt` | MODULE 插件（12） | 仅按需编译 | `GlassStyle`（S03）、`*Appearance` 改名同步（S07/S08）及完整编辑器适配（S11） | S03、S07、S08、S11 |
| `animatedwidgets-styleeditor` | `styleeditor/CMakeLists.txt` | 可执行程序 | 仅按需编译 | `StyleThemeManager`、`StylePreviewCanvas`、代码生成、主题管理页与导出 | S03/S04/S05/S10（切点同步）、S11（完整升级） |
| `animatedwidgets-gallery` | `examples/CMakeLists.txt` | 可执行程序 | 仅按需编译 | `examples/main.cpp` 主题切换与页面演示升级 | S04（切点同步）、S11（完整升级） |
| `tstthemeresolver` | `tests/CMakeLists.txt` | Style 单测 | **非 GUI（可运行，`QTEST_APPLESS_MAIN`）** | 稀疏模型、分层解析、组合状态、双向强度、`disabledOpacity` 单次倍率与 S10 V1 清理后验收 | S01、S02、S04、S08、S10 |
| `tstthemecodec` | `tests/CMakeLists.txt` | Style 单测 | **非 GUI（可运行，`QTEST_GUILESS_MAIN`）** | S04 切点签名同步；S10 切换 JSON V2 并清理 `ThemePatch`/`ThemeTokens` 往返用例 | S04、S10 |
| `tstanimationcontroller`、`tstvaluetransition` | `tests/CMakeLists.txt` | Core 单测（2） | **非 GUI（候选，`QTEST_GUILESS_MAIN`）** | 无直接变更，S12 仅在直接受影响时选跑，默认复用前序通过结果 | S12（按需复用） |
| `tstbuttonstatecolors` | `tests/CMakeLists.txt` | Widgets 单测 | **非 GUI（可运行，`QTEST_APPLESS_MAIN`）** | 按钮状态色与新推导逻辑一致性验收 | S06 |
| `tstcalendardateutils`、`tsticonproperties`、`tstdefaultpopupmenumodel`、`tstgroupedpopupmenumodel`、`tstcombopopupmodel`、`tstcombocreationutils`、`tsttreepathutils`、`tstpopupmenufiltermodel` | `tests/CMakeLists.txt` | Widgets 单测（8） | **非 GUI（候选，`QTEST_APPLESS_MAIN`）** | S07 控件接入与结构体改名时按直接影响选跑最小用例，S12 复用未失效结果 | S07、S12（按需复用） |
| `tststylepluginregistry`、`tststylepreviewprotocol`、`tststylethemeutils`、`tstscreencolorutils`、`tststyleicontreemodel`、`tststyleresourceutils`、`tststylepropertybuilder`、`tststyledocumentsession`、`tststylewidgettreemodel` | `tests/CMakeLists.txt` | StyleEditor 单测（9） | **非 GUI（候选，`APPLESS`/`GUILESS`）** | S03/S10/S11 按实际改动直接影响选取最小用例，复用未失效的前序通过结果 | S03/S10（受影响项）、S11（按影响选跑） |
| `tstsurfacefill`、`tstglass`、`tstbuttontheme`、`tsteffecttheme`、`tststage4theme`、`tststage5theme`（含 `tststage5plugin`）、`tstprogressbars`、`tstsliders` | `tests/CMakeLists.txt` | GUI 测试（8 + 1 插件） | **GUI（`QTEST_MAIN`，按约定仅按需编译验证，运行时校验需显式授权或记为待验证）** | 随 S02–S11 对应切点与控件族同步编译，保持 0 破坏 | S02、S03、S04、S05、S06、S07、S08、S09、S10、S11 |
| `AnimatedWidgetsStyleDemos`（`demo/`，未纳入根构建） | `demo/CMakeLists.txt` | 独立参考示例 | 按需独立语法/编译校验 | S04 完成 `ThemePtr`/`ThemeBuilder` 最小接口切换，S05/S08/S10 随切点同步，S11 完成完整演示升级 | S04（最小切换）、S05/S08/S10（随切点同步）、S11（完整升级） |

> 统计校准：根构建体系内共 53 个目标（5 个核心/接口库 + 1 个 Designer 插件 + 1 个预览目录静态库 + 1 个插件聚合目标 + 12 个分类插件 + 2 个可执行程序 + 31 个测试目标〔22 个非 GUI 测试（16 个 `QTEST_APPLESS_MAIN` + 6 个 `QTEST_GUILESS_MAIN`）+ 8 个仅按需编译的 `QTEST_MAIN` GUI 测试 + 1 个测试插件 `tststage5plugin`〕），加上独立 `demo/CMakeLists.txt` 中的 `AnimatedWidgetsStyleDemos`，全仓库共 **54 个 CMake 目标**。

#### S00.4 现有公开样式与主题类型迁移清单

| 公开类型 | 声明位置 | 直接调用方 | 替代接口 / 处置策略 | 负责阶段 |
| --- | --- | --- | --- | --- |
| `Theme`、`ThemeBuilder`、`ThemePtr` | `include/animatedwidgets/style/theme.h` | `style`、`theme`、`examples`、`styleeditor`、`demo`（12 文件）、7 个主题测试 | `Theme` 重设为可编辑值类型；S04 同步切换全部根目标消费者与独立 `demo/` 最小调用并删除 `ThemeBuilder`、`ThemePtr`；预设迁至 `ThemePresets`（S08） | S01（内部）、S04（切换并删除）、S08（预设） |
| `ThemeTokens`、`TokenId`、`TokenRef` | `include/animatedwidgets/style/themetokens.h`、`patchvalue.h` | `style`、`themecodec.h/.cpp`、`theme`、`demo`、`tstthemeresolver`、`tstthemecodec` | 控件与绑定于 S06–S08 迁离；因 `ThemeCodec` 公开签名与 `tstthemecodec` 仍直接依赖，保留完整定义至 **S10** 随 JSON V2 切换统一删除 | S01（内部替代）、S10（统一删除） |
| `ThemePatch`、`StyleRulePatch`、`StyleSelector`、`SurfaceStylePatch` | `include/animatedwidgets/style/themepatch.h`、`stylerule.h` | `style`、`themecodec.h/.cpp`、`theme`、接入控件、`tstthemeresolver`、`tstthemecodec`、`demo` | 替换为强类型 `WidgetStyle` 族 + 泛型 `WidgetStyle<T>` + `StateSet` + `Inherit`；控件于 S06–S08 迁离，因 `ThemeCodec` 公开 patch 签名与 `tstthemecodec` 仍直接消费，于 **S10** 统一删除 | S01、S02、S05、S10（统一删除） |
| `GlassPatch`、`GlassConstraints`、`ResolvedGlass` | `include/animatedwidgets/style/glasspatch.h` | `SurfaceEffects`、`GlassStyle`、`ShadowWidget`、`StyleRulePatch`（`stylerule.h/.cpp`）、`StyleResolver`、`ThemeCodec`、`tstthemeresolver`、`styleeditor`、插件 | `GlassConstraints` 与 `ResolvedGlass` 保留；`SurfaceEffects`/`ShadowWidget`/编辑器插件于 S03 切至 `GlassStyle`，`GlassPatch` 完整定义随按值持有它的 `StyleRulePatch` 与 V1 `ThemeCodec` 保留至 **S10** 统一删除 | S03（Widgets/插件切换）、S10（统一删除） |
| `GlassStyle` | `include/animatedwidgets/glass/glassstyle.h` | `effects`、`glass`、`shadow`、`popups`、`theme`、`plugins/styleeditor`、`examples`、`tests` | S03 原位上移至 `include/animatedwidgets/style/glassstyle.h`（唯一 moc 归属 `AnimatedWidgetsStyle`，移除 AVX2 宏条件编译），同阶段删除旧路径 | S03（上移并删除旧路径） |
| `ShadowPatch`、`ResolvedShadow` | `include/animatedwidgets/style/shadowpatch.h` | `style`、`StyleRulePatch`、`shadowwidget.cpp`、`ThemeCodec`、`tstthemeresolver` | 替换为 `ShadowStyle`（S01/S03）；`ShadowPatch` 随 `StyleRulePatch` 与 V1 `ThemeCodec` 保留至 **S10** 统一删除；`ResolvedShadow` 保留 | S01、S03、S10（统一删除） |
| `EffectSpec`、`EffectOperation` | `include/animatedwidgets/style/effectspec.h` | `style`、`StyleRulePatch`、`theme/effectbuilders.h`、`ThemeCodec`、`tstthemeresolver` | 替换为 `SheenStyle`/`SpotlightStyle`/`ShadowStyle`/`GlassStyle`/`EffectStyle<T>` 与 `EffectPolicy`；随 `StyleRulePatch` 与 V1 `ThemeCodec` 保留至 **S10** 统一删除 | S01、S03、S10（统一删除） |
| `EffectSchema`、`EffectPropertySchema`、`EffectSchemaTable`、`StyleValidationError` | `include/animatedwidgets/style/effectschema.h` | `style`、`theme/effectregistry.h`、`tstthemeresolver`、`tstthemecodec` | **保留并扩展**：纳入 `ThemeCodecContext`，补充 JSON 路径与原始值诊断字段 | S03、S09、S10 |
| `RendererSpec` | `include/animatedwidgets/style/rendererspec.h` | `StyleRulePatch`、`theme/rendererregistry.h`、接入控件、`ThemeCodec`、`tests` | 演进为 `RendererRef`（支持显式 ID、`std::type_index` 延迟解析与运行时句柄）；S05 切换控件适配器，随 `StyleRulePatch` 与 V1 `ThemeCodec` 保留至 **S10** 统一删除 | S01、S05、S09、S10（统一删除） |
| `ResolvedStyle`、`ResolvedSurface`、`ResolvedEffect`、`StyleDiff`、`StyleChangeCategory` | `include/animatedwidgets/style/resolvedstyle.h` | `style`、`theme`、接入控件、`tests` | 重构支持多状态集合解析结果、扩展自定义属性映射、特效稳定排序与可选 `StyleResolveTrace` | S02、S03、S05、S09 |
| `StyleResolver`、`ScopeMode`、`ScopeLayer`、`StyleResolveInput`、`StyleResolveResult` | `include/animatedwidgets/style/styleresolver.h` | `style`、`theme`、`tsteffecttheme`、`tstthemecodec`、`tstthemeresolver` | 重写为保留来源层的分层匹配 + 双向推导引擎；新增独立默认语义映射层（D-002）；S04 切换 `Theme` 值签名 | S02、S04、S05 |
| `ThemeCodec` | `include/animatedwidgets/style/themecodec.h` | `style`、`styleeditor/preview/stylepreviewcanvas.cpp`、`tstthemecodec`、`tststage5theme` | S04 最小签名切换返回/接收 `Theme`；S10 重写为 JSON V2 唯一编解码器并移除 V1 `patchToJson*`/`patchFromJson*` 签名与旧类型依赖 | S04（签名同步）、S10（V2 重写） |
| `SurfaceFill`、`SurfaceFillPainter`、`SurfaceFillTransition` | `include/animatedwidgets/style/surfacefill*.h` | 全部绘制控件、`styleeditor`、`tstsurfacefill`、`demo` | **保留并增强**：`SurfaceFill` 新增显式双向强度与单次 `disabledOpacity` 缩放接口（D-018） | S02 |
| `WidgetTheme`、`ColorPalette` | `include/animatedwidgets/style/widgettheme.h`、`colorpalette.h` | `WidgetTheme` 无外部调用；`ColorPalette` 仅 `src/utils/buttonstatecolors.cpp` | `WidgetTheme` 于 S12 移除；`ColorPalette` 随 S06 评估后于 S12 清理 | S06、S12 |
| `ThemeManager`、`ThemeCommitReport`、`ThemeCommitDiagnostic` | `include/animatedwidgets/theme/thememanager.h` | `theme`、`scrollbars`、`examples`、`styleeditor`、`demo`、5 个测试 | 切换为按名注册表 + 独立预览区分 + 事务通知队列 + 统一 `ThemeCommitReport` 与 `ThemeBatchReport` | S04、S10 |
| `ThemeContext` | `include/animatedwidgets/theme/themecontext.h` | `theme`、接入控件、`styleeditor`、`styleeditorplugin.h`、5 个测试 | 保留隔离语义，新增 `codecContext()`、`registerWidgetStyle<T>()`、`registerPropertyCodec<T>()` | S04、S09、S10 |
| `ThemeScope` | `include/animatedwidgets/theme/themescope.h` | `theme`、`styleeditor`、`demo`、3 个测试 | S04 最小签名切至 `Theme`；S05 切换为 `create/find/remove/apply` 与直设稀疏接口及同根上下文切换语义（同步 `demo/`） | S04（签名同步）、S05（完整切换） |
| `ThemeBinding`、`IThemeStyleAdapter`、`AdapterApplyResult` | `include/animatedwidgets/theme/themebinding.h` | `theme`、接入控件、`effects/surfaceeffects.cpp`、`styleeditor`、4 个测试 | S04 最小签名切至 `Theme`；S05 切换 V2 绑定/即时覆盖恢复/隐藏同步；S09 新增 `ThemeBinding::attach()` 与通用适配器 | S04、S05、S09 |
| `EffectRegistry`、`EffectPropertyConstraint` | `include/animatedwidgets/theme/effectregistry.h` | `theme`、`effects`、接入控件、2 个测试 | 保留注册接口，补充冲突诊断并同步更新所属 `ThemeContext::codecContext()` | S03、S09 |
| `RendererRegistry` | `include/animatedwidgets/theme/rendererregistry.h` | `theme`、接入控件、3 个测试 | 新增统一模板 `registerRenderer<T>(id)` 与类型→标识反查并同步 `codecContext()` | S09 |
| `SheenSpecBuilder`、`SpotlightSpecBuilder`、`DropShadowSpecBuilder` | `include/animatedwidgets/theme/effectbuilders.h` | `demo`、4 个测试 | 替换为 `SheenStyle`、`SpotlightStyle`、`ShadowStyle`；S08 同步切换 4 测试与 `demo/` 后立即删除头文件 | S03（替代）、S08（删除） |
| `NativeStyleSheetPolicy` | `include/animatedwidgets/theme/nativestylesheetpolicy.h` | `theme`、`styleeditor`、3 个测试 | **保留** | S04、S05 |
| `SurfaceEffects` | `include/animatedwidgets/effects/surfaceeffects.h` | 全部支持特效控件、`styleeditor`、`plugins/styleeditor`、4 个测试 | 保持实例门面，S03 内部对接统一 `GlassStyle` 与 V2 整体覆盖/稳定顺序 | S03 |

#### S00.5 全库控件族能力登记与唯一迁移阶段清单（解决 D-020）

**统计口径说明**：全库共 **12 个控件族**（按目录与编辑器分类一致：`buttons`、`selections`、`labels`、`switches`、`progressbars`、`sliders`、`scrollbars`、`inputs`、`comboboxes`、`calendars`、`popups`、`containers/shadow`），下表按能力与接入边界拆分为 **15 个控件分组**（另单列 1 行非控件的 `ThemePresets`），共计登记 **63 个公开可构造控件/基类/视图/控制器**（59 个具体控件与控制器 + 3 个可公开构造基类 `CompositeInputBase`、`HierarchicalComboBox`、`ComboListPopup` + 1 个宿主样式视图 `CascaderColumnView`）。受保护构造的抽象基类 `AnimatedButtonBase`（S06）与 `LabelBase`（S08）随对应族一并迁改，不重复计入具体控件数；数据模型、代理与动画辅助类（`ComboPopupModel`、`DefaultPopupMenuModel`、`GroupedPopupMenuModel`、`PopupMenuFilterModel`、`PopupMenuItemDelegate`、`PopupAnimation`、`FadeSlidePopupAnimation`）非控件且不独立接入 `ThemeBinding`（`PopupMenuItemDelegate` 随宿主 `PopupMenu` 样式接收配色）。

| 所属控件族与具体类型（12 族 / 15 分组 / 共 63 项） | 唯一迁移阶段 | 首次公开样式类阶段 | 样式类与继承链（`AW_STYLE_NAME`） | 支持的主题属性 | 支持的状态 | 语义全局属性默认继承 | 特效能力 | 渲染器 | 实例覆盖与子控件同步契约 |
| --- | :---: | :---: | --- | --- | --- | --- | --- | --- | --- |
| **1. buttons · 按钮族（8）**<br>`FilledButton`、`OutlineButton`、`BorderedButton`、`HoverButton`、`FilledIconButton`、`OutlineIconButton`、`BorderedIconButton`、`HoverIconButton`<br>（抽象基类 `AnimatedButtonBase` 同阶段迁改） | **S06** | **S01** | `ButtonStyle` → `{Filled,Outline,Bordered,Hover}ButtonStyle` → `*IconButtonStyle` | 背景填充、边框色、边框宽、文字/内容色、圆角、动画时长、缓动曲线、推导系数、图标提示/间距 | `normal`、`hover`、`pressed`、`checked`、`focus`、`disabled` 及合法组合 | `Filled*`：常态背景←`accentColor`，文字默认白；`Outline*`：边框/文字←`accentColor`；`Bordered*`：背景←`backgroundColor`，边框←`borderColor`，文字←`textColor`；`Hover*`：文字←`textColor`，悬停态按系数推导；全族圆角/线宽/时长/缓动←全局 | Glass + VisualEffect（`Sheen`、`Spotlight`、`Shadow`） | `ButtonRenderer` | 公共 setter 记录单字段实例覆盖；`clear*Override()` / `resetThemeOverrides()` 即时恢复下层值（含无主题默认值，D-003）；移除按钮内二次推导 |
| **2. inputs · 单行与多行输入框（7）**<br>`LineEdit`、`IconLineEdit`、`PasswordLineEdit`、`SearchLineEdit`、`PlainTextEdit`、`TextEdit`、`TextBrowser` | **S07** | **S07** | `InputStyle` → `LineEditStyle` / `IconLineEditStyle` / `PasswordLineEditStyle` / `SearchLineEditStyle` / `PlainTextEditStyle` / `TextEditStyle` / `TextBrowserStyle` | 背景填充、边框色、边框宽、文字色、圆角、内边距、动画时长、推导系数；`Icon*` 含前后置图标色；`SearchLineEdit` 含高亮色与弹窗锚定；多行框含内嵌滚动条联动 | `normal`、`hover`、`focus`、`readonly`、`error`、`disabled` 及组合 | 背景←`backgroundColor`；常态边框←`borderColor`；聚焦边框←`accentColor`；错误边框←`errorColor`；文字←`textColor`；圆角/线宽/时长←全局 | Glass + VisualEffect | `InputRenderer` | 实例 setter 仅锁定对应字段；多行框内嵌 `OverlayScrollBar` 与 `SearchLineEdit` 建议弹层通过 `anchorWidget` 继承作用域，内部同步不锁死子控件实例覆盖 |
| **2. inputs · 步进数值框（2）**<br>`SpinBox`、`DoubleSpinBox` | **S07** | **S07** | `InputStyle` → `SpinBoxStyle` / `DoubleSpinBoxStyle`（**新增接入 ThemeBinding**） | 同输入框基础属性 + 步进按钮图标/悬停背景色 | `normal`、`hover`、`focus`、`readonly`、`error`、`disabled` | 同输入框语义继承 | Glass + VisualEffect（已具备 `effects()`） | `InputRenderer` | 新增 `styleRole`、`themeContext`、`resetThemeOverrides()` 与单字段覆盖锁定 |
| **2. inputs · 组合输入框与公开基类（5）**<br>`CompositeInputBase`（公开可构造基类）、`CompositeLineEdit`、`CompositePlainTextEdit`、`CompositeSpinBox`、`CompositeDoubleSpinBox` | **S07** | **S07** | `CompositeInputStyle` → 4 个具体组合样式（外框**新增接入 ThemeBinding**；直接使用 `CompositeInputBase` 命中 `CompositeInputStyle`） | 外框背景/边框/分隔线/圆角/动画时长；内部编辑器按其自身类型继承 | `normal`、`hover`、`focus`、`readonly`、`error`、`disabled` | 外框继承输入框语义；内嵌 `editor()` 通过锚点与外框同步主题上下文 | 外框 Glass + VisualEffect | `InputRenderer` | 外框同步内部 `editor()` 时使用非锁定同步通道，不得把主题下发误记为内部编辑器的实例显式覆盖 |
| **3. comboboxes · 下拉选择框与层级基类（6）**<br>`ComboBox`、`HierarchicalComboBox`（公开可构造基类，直接沿用 `ComboBox` 绑定）、`SearchComboBox`、`CreatableComboBox`、`TreeComboBox`、`CascaderComboBox` | **S07** | **S07** | `ComboBoxStyle` → `{Search,Creatable,Tree,Cascader}ComboBoxStyle`（`HierarchicalComboBox` 沿用 `ComboBoxStyle`） | 背景填充、边框色、边框宽、文字色、圆角、箭头色、动画时长；子类含匹配高亮色、创建按钮色、内置搜索框色 | `normal`、`hover`、`focus`、`error`、`disabled` | 同输入框语义继承；弹层通过 `anchorWidget` 继承当前作用域的 `PopupStyle` | Glass + VisualEffect（弹层继承玻璃基底） | `ComboBoxRenderer` | 弹层首次弹出前调用同步并继承 `anchorWidget`；同步内部弹层样式不触发实例锁定 |
| **3. comboboxes · 组合下拉框（2）**<br>`MultiSelectComboBox`、`CompositeComboBox` | **S07** | **S07** | `CompositeInputStyle` / `ComboBoxStyle` → `MultiSelectComboBoxStyle`、`CompositeComboBoxStyle`（外框**新增接入 ThemeBinding**） | 外框背景/边框/圆角；`MultiSelect*` 含标签与清空按钮样式；`CompositeComboBox` 含内部 `ComboBox` | `normal`、`hover`、`focus`、`error`、`disabled` | 外框继承输入框语义；选中标签默认继承 `TagStyle` / 强调淡底语义 | 外框 Glass + VisualEffect（弹层继承玻璃） | `InputRenderer` / 内部 `ComboBoxRenderer` | 内部动态生成的标签与编辑器通过非锁定通道同步，允许用户单独覆盖外框或标签样式 |
| **4. selections · 勾选与单选（2）**<br>`CheckBox`、`RadioButton` | **S07** | **S07** | `SelectionStyle` → `CheckBoxStyle`、`RadioButtonStyle`（**新增接入 ThemeBinding**） | 勾选/未勾选/半选指示器颜色、文字色、动画时长 | `normal`、`hover`、`pressed`、`checked`（含半选）、`focus`、`disabled` | 选中指示器←`accentColor`；未选中边框/图标←`borderColor`；文字←`textColor`；时长←全局 | 无管线特效（保持轻量绘制） | 无 | 新增 `styleRole`、`themeContext`、`resetThemeOverrides()`；保持既有图标/QSS 属性兼容 |
| **5. popups · 弹层、菜单与列视图（7）**<br>`BasePopupDlg`、`PopupMenu`、`ComboListPopup`（公开可构造子类，沿用 `PopupMenu` 绑定）、`SearchPopupMenu`、`TreePopupMenu`、`CascaderPopupMenu`；以及 `CascaderColumnView`（**随宿主 `CascaderPopupMenu` 处理，不独立接入 ThemeBinding**） | **S07** | **S07**（`PopupMenuStyle` 原位替换，旧接口改名 `IPopupMenuStyle`） | `PopupStyle` → `PopupMenuStyle` → `{Search,Tree,Cascader}PopupMenuStyle`（`ComboListPopup` 沿用 `PopupMenuStyle`） | 外框背景/边框/圆角/阴影；菜单项常态/悬停/选中背景与文字色、分隔线色、分组标题色、搜索高亮色 | `normal`、`hover`、`selected`、`disabled` | 背景←`surfaceColor`；边框←`borderColor`；正文←`textColor`；选中项高亮←`accentColor`；圆角←全局 | Glass + 内置受保护 `Shadow` + VisualEffect（`CascaderColumnView` 随宿主） | `ShadowSurfaceRenderer` | 弹出前按 `anchorWidget` 同步作用域；`PopupMenu` 内部 `DefaultPopupMenuStyle`/`ListStyle` 与 `CascaderColumnView` 同步时不误锁用户自定义样式 |
| **6. calendars · 日历选择器与弹层（9）**<br>`CalendarDateSelector`、`CalendarMonthSelector`、`CalendarYearSelector`、`CalendarTimeSelector`、`CalendarDateSelectPopup`、`CalendarDateTimeSelectPopup`、`CalendarDateRangeSelectPopup`、`CalendarMonthSelectPopup`、`CalendarYearSelectPopup` | **S07** | **S07**（`CalendarStyle` 原位切换，原结构体改名 `CalendarAppearance`） | `CalendarStyle` → 4 选择器 + 5 弹层（**新增接入 ThemeBinding**） | 容器背景/边框/圆角、正文/禁用/邻月文字、悬停/选中/区间背景、今日描边、导航与动作按钮色、分隔线；5 弹层另含外框阴影/玻璃 | `normal`、`hover`、`selected`、`disabled` | 背景←`surfaceColor`；边框/分隔线←`borderColor`；文字←`textColor`；选中/今日/动作按钮←`accentColor`；圆角←全局 | 4 选择器无管线特效；5 弹层支持 Glass + 内置受保护 `Shadow` + VisualEffect | 5 弹层复用 `ShadowSurfaceRenderer` | 5 弹层向内部 `Calendar*Selector` 下发样式时走非锁定同步；用户显式配置记为实例覆盖并可重置 |
| **7. containers/shadow · 阴影与卡片容器（2）**<br>`ShadowWidget`、`CardBox` | **S07** | **S07** | `ShadowWidgetStyle`、`CardBoxStyle` | `ShadowWidget`：阴影参数、玻璃、特效；`CardBox` 另含背景填充、边框色、边框宽、圆角 | `normal`、`disabled` | `CardBox`：背景←`surfaceColor`，边框←`borderColor`，圆角/线宽←全局 | Glass + 内置受保护 `Shadow` + VisualEffect | `ShadowSurfaceRenderer` | 内置 `DropShadowEffect` 受宿主保护，禁止 `effects()->remove<DropShadowEffect>()` 破坏布局边距；支持 `clear*Override()` 与 `resetThemeOverrides()` |
| **8. sliders · 滑块族（3）**<br>`Slider`、`Slider2`、`RangeSlider` | **S08** | **S08**（`SliderStyle` 原位切换，原结构体改名 `SliderAppearance`） | `SliderStyle`（`Slider` **新增接入 ThemeBinding**，`Slider2`/`RangeSlider` 迁移至 V2） | 底轨填充、激活轨填充、手柄填充/边框/焦点环、刻度点与标签文字、气泡背景与文字、状态动画时长 | `normal`、`hover`、`pressed`、`focus`、`disabled` | 激活轨与手柄边框←`accentColor`；底轨←`borderColor`；刻度与装饰文字←`textColor`；时长←全局 | `Slider` 无管线特效；`Slider2`/`RangeSlider` 支持 Glass + VisualEffect | `Slider2`/`RangeSlider` 支持 `SliderRenderer` | 取消旧 `extras` 字符串键，改为强类型滑块属性；保留整体与单项覆盖及重置 |
| **9. progressbars · 进度条族（2）**<br>`ProgressBar`、`ProgressBar2` | **S08** | **S08**（`ProgressBarStyle` 原位切换，原结构体改名 `ProgressBarAppearance`） | `ProgressBarStyle`（`ProgressBar` **新增接入 ThemeBinding**，`ProgressBar2` 迁移至 V2） | 轨道填充/边框/圆角、常态/成功/警告/错误/禁用/缓冲填充、外部与内部文字色、状态动画时长 | `normal`、`disabled`（外加语义状态 `success`/`warning`/`error`） | 轨道←`borderColor`/`backgroundColor` 派生；主进度填充←`accentColor`；状态填充←`successColor`/`warningColor`/`errorColor`；正文←`textColor`；圆角/线宽/时长←全局 | `ProgressBar` 无管线特效；`ProgressBar2` 支持 Glass + VisualEffect | `ProgressBar2` 支持 `ProgressBarRenderer` | 取消旧 `extras` 键，改为强类型进度条属性；保留覆盖与重置 |
| **10. scrollbars · 滚动条族（2）**<br>`ScrollBar`、`OverlayScrollBar` | **S08** | **S08**（`ScrollBarStyle` 原位切换，原结构体改名 `ScrollBarAppearance`） | `ScrollBarStyle`（`OverlayScrollBar` 向内部 `ScrollBar` 透传角色与上下文） | 手柄填充、圆角、动画时长（几何/自动隐藏保留为布局与行为属性） | `normal`、`hover`、`pressed`、`disabled` | 手柄常态←`borderColor`/半透明中性色，按下←`accentColor`；时长←全局 | 仅 VisualEffect（明确不支持 Glass，`isGlassSupported() == false`） | `ScrollBarRenderer` | 宿主容器内的 `OverlayScrollBar` 同步内部水平/垂直 `ScrollBar` 不误锁实例覆盖；保留 `setCustomStyleSheet()` 回退通道 |
| **11. switches · 开关（1）**<br>`Switch` | **S08** | **S08** | `SwitchStyle` | 轨道填充、手柄填充、文字色、动画时长 | `normal`、`hover`、`pressed`、`checked`、`focus`、`disabled` | 选中轨道←`accentColor`；未选中轨道←`borderColor`；手柄常态默认白；时长←全局 | Glass + VisualEffect | `SwitchRenderer` | 取消旧 `thumb*` extras 键，改为强类型属性；保留单项与整体重置 |
| **12. labels · 标签族（5）**<br>`TagWidget`、`IconLabel`、`ClickableIconLabel`、`MultilineLabel`、`MarqueeLabel`<br>（抽象基类 `LabelBase` 同阶段迁改） | **S08** | **S08**（`TagStyle` 原位切换，原结构体改名 `TagAppearance`） | `LabelStyle` → `IconLabelStyle` / `ClickableIconLabelStyle` / `MultilineLabelStyle` / `MarqueeLabelStyle`；`TagStyle`（4 个普通标签**新增接入 ThemeBinding**，`TagWidget` 迁移至 V2） | `TagWidget`：背景填充/边框/边框宽/圆角/文字色；`IconLabel`/`ClickableIconLabel`：内容色（常态/悬停/按下/禁用）；`MultilineLabel`/`MarqueeLabel`：文字色与背景 | `TagWidget`：`normal`、`disabled`；`ClickableIconLabel`：`normal`、`hover`、`pressed`、`disabled`；其余：`normal`、`disabled` | 文字←`textColor`；`TagWidget` 背景←`surfaceColor`/`backgroundColor` 派生，边框←`borderColor`，圆角/线宽←全局 | `TagWidget` 支持 Glass + VisualEffect；其余 4 个标签无管线特效 | `TagWidget` 支持 `TagRenderer` | 保持既有 `Q_PROPERTY` 与 QSS 兼容；空白主题下所有标签回落到原生默认绘制 |
| **非控件 · 内置主题预设（2）**<br>`ThemePresets::light()`、`ThemePresets::dark()` | **S08** | **S08** | 独立预设工厂（`include/animatedwidgets/style/themepresets.h`） | 基于新公共 API 与双向推导系数构造完整 Light / Dark 预设 | 覆盖全库默认推导与反差 | `light()` 使用正向加深系数；`dark()` 使用负向提亮系数 | 按需配置默认阴影色与玻璃微调 | 默认渲染器 | 不作为 `Theme` 默认构造基底；可被 `Theme::create(name, ThemePresets::dark())` 独立派生 |

### S01–S03 · 数据与解析

| 阶段 | 实施范围 | 复审时验证 |
| --- | --- | --- |
| S01 | 在 style 层实现命名空白主题、值复制、派生、不可变快照、类型与角色键、链式 setter、状态集合及 `Inherit`。确定临时对象与状态代理的引用边界 | 空白、显式零、透明和清除可区分。副本编辑不会修改原值或已发布快照。同键替换只保留最后一份配置 |
| S02 | 重设 `StyleResolver`、`ResolvedStyle` 与差异计算。先解析系数，再逐层匹配。确定只读、选中冲突及双向颜色曲线，复用填充处理能力 | 对照同层与跨层红底蓝悬停案例、三状态冲突表、纯黑和透明填充。只改系数也能产生正确差异。优先核对 `tstthemeresolver` 相关用例 |
| S03 | 统一玻璃、阴影和注册特效的启用、禁用、继承及排序。将解析结果接入 `SurfacePipeline` 和特效同步逻辑 | 同类型覆盖恢复自身默认参数，保留同序项位置。禁用后移除可恢复继承。检查状态切换期间的实例复用及绘制阶段隔离 |

### S04–S06 · 发布到按钮的完整路径

| 阶段 | 实施范围 | 复审时验证 |
| --- | --- | --- |
| S04 | 实现 `ThemeContext` 独立注册表、名称规范、关联来源、发布事务、报告及通知队列 | 校验失败无副作用，同名预览保持独立。推演直连槽中切换、移除和销毁上下文后的后续访问 |
| S05 | 接入 `ThemeScope`、`ThemeBinding` 和实例覆盖恢复。处理嵌套、重挂父节点、合并刷新及显式提交 | 同根复用，Replace 截断外层，隐藏绑定同步可读。移除或销毁后取消排队刷新。清除首次发布前的覆盖恢复默认值 |
| S06 | 贯通 `AnimatedButtonBase`、各按钮类型和图标变体，从主题配置、实例覆盖到状态变化、布局、动画与绘制 | 以 danger 填充图标按钮追踪完整优先级。核对实际绘制入口、尺寸更新、渲染器和特效，排除二次推导。相关纯色逻辑可选 `tstbuttonstatecolors` 中直接受影响的用例 |

S06 复审通过后，将按钮族接入方式作为后续控件的参考。仅提取其他控件确实共用的逻辑。

### S07–S09 · 控件覆盖与扩展

| 阶段 | 实施范围 | 复审时验证 |
| --- | --- | --- |
| S07 | 按 S00 清单接入输入框、组合框、选择控件、弹出菜单、日历及容器，核对复合控件内部子控件与弹窗锚点 | 只读、错误、焦点、选中状态按各族能力生效。弹窗继承正确作用域，内部同步写入不会误锁定实例属性 |
| S08 | 接入滑块、进度条、滚动条、开关、标签和清单余项，完成独立 Light、Dark 预设 | 逐项核销清单。空白主题恢复各族原生外观，预设切换和单项覆盖不会留下旧值。核对未设置推导系数时的各族默认值 |
| S09 | 实现 `WidgetStyle<T>`、声明宏、通用属性适配器、`attach()`、特效与渲染器注册。确定扩展标识冲突、属性锁定及编辑器元数据 | 按 BadgeButton 和第三方控件示例核对初始化、白名单、类型检查、恢复和析构。两个上下文独立解析同一类型 |

### S10–S12 · 持久化、工具与最终复审

| 阶段 | 实施范围 | 复审时验证 |
| --- | --- | --- |
| S10 | 实现 V2 文件、内存和资源读写、目录注册导出、严格与延迟校验。确定错误报告、批量顺序、重名和写入失败语义 | 用本文 JSON 样例对照等价 C++ 配置。核对有序特效、未知字段、字段路径、上下文隔离及失败后原文件和注册项。选取 `tstthemecodec` 相关用例 |
| S11 | 统一 `styleeditor/`、`plugins/styleeditor/`、`plugins/designer/` 和 `examples/` 的编辑、预览、代码生成与导出入口。更新直接受影响的使用说明 | 同一配置的编辑器预览、生成代码和 JSON 语义一致。核对 `animatedwidgets-styleeditor`、受影响插件、`animatedwidgetsdesigner` 和 `animatedwidgets-gallery`。按改动选择现有非 GUI 用例 |
| S12 | 对照清单核销公开头文件、构建与安装导出、示例及测试调用点。跨模块复审主题生命周期、信号重入、回调销毁、跨上下文切换和缓存失效 | 将下方每个行为场景及 D-001 至 D-013 映射到实现入口和验证证据。复用前序有效结果，逐项记录已验证、待验证或需修正。完成后更新审查总状态 |

### 交付与验证约定

- 接手时读取当前工作区、仓库指引、上阶段复审结论及本阶段涉及的文件。记录起始提交、已有未提交改动和本阶段差异范围。分阶段切换不得以排除目标、关闭测试或长期保留旧接口来维持构建。
- 先完成实现、静态检查和自审，再进行最终验证。Windows MSVC/Qt 使用 `msvc-cmake-validation`，复用现有 Qt 5、Qt 6 配置和构建产物。按影响编译目标。启动 Qt 程序前确认对应 Qt bin 并加入 PATH。缺少配置时记录限制。
- 仅运行直接受影响的最小非 GUI 测试用例。上表测试名供选择。涉及 QWidget 的 `tstbuttontheme`、`tsteffecttheme`、`tststage4theme`、`tststage5theme` 等仅按需编译。GUI、交互、离屏测试及全量测试需另行明确要求。纯文档变更仅做静态检查。
- 最终验证开始后，仅修正具体验证失败，重新自审相关差异并复验受影响目标。阶段复审独立核对交付证据，复用未失效的通过结果。

每阶段按以下格式交接，复审记录集中维护在 `docs/style_system_review.md`。

```text
阶段与状态
起始基线及本阶段差异范围（含新增文件）
交付接口、关键行为和涉及的审查编号
验收场景 → 实现入口 → 静态或运行证据
Qt 5 / Qt 6 构建目标、最小测试用例及结果
待验证项、已知限制和下一阶段依赖
```

## 行为验收场景

- 同层红色基础背景和蓝色悬停背景显示蓝色悬停态。将红色移至更高层后，悬停色从红色推导。单独清除推导强度后恢复继承，保留局部圆角。
- 窗口首次显示前显式提交，已完成同步的按钮可以立即读到最新圆角。重入提交报告延迟。
- 同阶段同序号的两个特效按逆字母顺序添加，跨层覆盖第一项再经过 JSON 往返，绘制顺序保持一致。
- 两个上下文为同一渲染器类型注册不同标识，显式传入 `context.codecContext()` 编码按各自上下文输出。注册项更新回调中请求同名独立预览，后续注册更新保留预览。
- 填充整体 `opacity = 0.8`、纯色或渐变色标 `alpha = 0.5`、`disabledOpacity = 0.45` 时，仅对整体不透明度缩放一次，纯色与渐变最终有效 Alpha 均为 `0.18`（非 GUI 数值验收归入 `tstthemeresolver`）。

- 同一份主题通过文件、Qt 资源和内存加载时得到等价配置。错误颜色返回无效主题并报告字段路径，具名空白主题可正常加载。
- 批量注册后导出已注册主题，独立预览快照不进入导出列表。另存文件后重新加载，主题名称保持原值。
- 在创建 BadgeButton 之前加载示例主题，保存后仍保留其配置。首次绑定时验证角标属性、组合状态、角色和静态特效，结果与等价 C++ 配置一致。
- 严格模式在加载时报告未声明类型。已知控件的静态属性误用于状态时，诊断包含完整字段路径。
- 保留稳定样式名称并重命名 C++ 类后，原文件仍能匹配该控件。重新保存时保留显式零值、禁用标记和未知扩展字段，省略推导值。
- 派生按钮继承基础圆角并独立应用角标属性。切换到省略角标属性的主题后，角标恢复初始值。
- 第三方控件只接受显式绑定的属性。对未声明属性或不兼容的值返回诊断。
- 泛型与强类型样式命中同一扩展类型。特效与渲染器在注册它们的上下文中解析，其他上下文的注册表保持独立。
- 按名称激活后，同名替换刷新当前界面并保留列表位置。替换校验失败后，原主题及其更新关联继续有效。
- 直接应用同名预览后，注册项更新期间预览保持独立。再次按名称切换时使用最新注册快照。
- 移除当前注册项或清空注册表后保留当前外观。重新注册同名主题时，已解除关联的快照保持独立。重置当前主题后仍可切换到已注册主题。
- 两个上下文分别注册同名主题，切换或更新其中一个上下文时，另一个上下文的注册表和当前快照保持独立。
- 同一容器重复创建返回同一对象。传入独立主题后再次调用单参数 `create(root)`，仍使用该独立主题。
- 连续修改同一作用域只触发一次合并刷新。提前调用 `apply()` 后，下一次事件循环跳过已提交的批次。
- 移除作用域后，`find(root)` 返回 `nullptr`，容器恢复外层继承。容器销毁时自动释放作用域并取消待执行的刷新。
- 切换全局主题后，继承面板更新未覆盖的正文颜色，保留局部圆角。嵌套的独立预览面板及其内部继承作用域仍使用预览主题。
- 对同一深灰背景，负强度提亮，正强度加深，零强度保留原填充。移除显式系数后恢复继承或控件默认 Auto 行为。
- 交换选中和悬停方法的调用顺序后结果一致。移除组合背景后，悬停色从选中背景推导，焦点边框继续生效。
- 切换悬停、按下和禁用状态时，特效实例和配置保持稳定，特效自身的动画仍按原有逻辑运行。
- 应用空白主题后，无局部补丁和实例覆盖的控件呈现自身默认外观。
- 主题级添加毛玻璃后，支持该特效的控件自动启用，其他控件跳过该配置。按钮族可禁用，填充按钮可重新启用。逐层移除覆盖后依次恢复按钮族禁用和主题级启用。
- 同层重复添加毛玻璃配置后只保留最后一份。跨层命中仅设置半径的毛玻璃配置时，饱和度使用特效自身默认值，其他类型特效仍独立匹配。
- 单独设置主色后，各关联控件响应主色，悬停与按下状态随之更新。已指定的状态色保留原值。
- 从完整主题切换到只设置圆角的主题后，前一主题的颜色退出解析。
- 同一主题内，控件族角色规则优先于无角色的变体规则。交换添加顺序后结果一致，角色未覆盖的属性继续继承。
- 清除实例覆盖后立即恢复当前角色规则或下一层生效值。
- 修改已提交的本地主题对象，界面在下一次成功提交时更新。校验失败保留上一次成功发布的快照。

相关问题见[样式系统易用性审查](style_system_review.md)。
