# 剧情（Design · Story）

Last-Modified: 2026-12-06T10:10:00+08:00

| Feature | 状态 | 验收 |
| --- | --- | --- |
| F-STORY-001 主线闭环 | verified | `UnitTests` 剧情节点合法性、`OffscreenTest --flow` |
| F-STORY-002 支线：点唱机 | verified | `UnitTests` jukebox 节点、`--flow` 第 4/7/10 步 |

> 对白与事件由 `Components/Game/Src/Game_Story.cpp` 定义，结构体在 `Game_Dialogue.hpp`。
> 原始人物与关系来自 `../Archives/Scene_Script.md`（原 `场景剧本.docx`）；扩展部分以不改变人物为准（R-SCOPE-004）。

---

## 1. 主线结构

| 阶段 | 场景 | 内容 | 结束事件 |
| --- | --- | --- | --- |
| 序章对白 | 酒吧外 | 小明在雨里犹豫要不要继续找人 | 目标：进入余烬酒吧 |
| 接委托 | 酒吧内 | 小帅告诉他大美在最里侧卡座 | `TALK_BIGSISTER` |
| 见大美 | 酒吧内 | 大美说出委托：铁港仓库的货，报酬 180 | `GET_GEAR` |
| 领装备 | 酒吧内 | 东子给新手包，并提示“第一套算我请的” | `GO_WAREHOUSE` |
| 出发 | 酒吧外 | 上车前往铁港 | `FIND_CARGO` |
| 取货 | 铁港 | 搬起货物，警报响起，公司特工增援 | `DEFEAT_AGENTS` |
| 交差 | 酒吧内 | 大美打开箱子：一排未登记的神经桥 | `COMPLETE` |
| 结局 | 酒吧内 | 选择“我接”或“再等等” | 进入结局界面 |

---

## 2. 支线：坏掉的点唱机

1. 与小帅二次对话，他提到点唱机缺一个零件。
2. 玩家在铁港东侧拾取旧零件（`PROP_PART`）。
3. 回酒吧交给小帅，得到 60 信用点 + 1 个医疗包，点唱机开始播放。

支线不阻塞主线，但会给玩家一次额外的资源补充，也把“铁港”这个地点与酒吧的人情网络连起来。

---

## 3. 关键台词基调

| 角色 | 语气 | 例子 |
| --- | --- | --- |
| 小明 | 短句、少形容词、回答常以“嗯”开头 | “……嗯。” / “在口袋里。” |
| 大美 | 直白、判断句、不劝人 | “想清楚。自由城不会因为你接入了就变好，只是你终于有资格排队了。” |
| 小帅 | 客套、绕、带点自嘲 | “不客气。要喝点什么随时叫我。” |
| 东子 | 报价、市侩、偶尔一句提醒 | “第一套算我请你的。” / “接不了网，什么都不是。” |

---

## 4. 结局

| 选项 | 触发 | 文本落点 |
| --- | --- | --- |
| 我接（`EndingChoice::ACCEPT`） | `DialogueEvent::EPILOGUE_ACCEPT` | 他把装置攥在手里，很轻，像一枚硬币。系统里从此多了一个可以被找到的名字。 |
| 再等等（`EndingChoice::WAIT`） | `DialogueEvent::EPILOGUE_WAIT` | 他把手收回来。不是不想要，只是还没想好用什么东西去换。 |

- 两个结局都给“结算”信息（信用点、支线是否完成），但都不给“胜利”措辞。
- 结局界面停留数秒后回到标题，允许玩家重新开始。

---

## 5. 环境叙事

1. **终端**：显示 `ACCESS DENIED` 与账本条目，暗示这家酒吧在为谁记账。
2. **点唱机**：修好前是哑的，修好后播放程序化生成的循环乐句。
3. **招牌**：街边霓虹招牌上写着酒吧名字，靠近可交互查看一句短描述。
4. **雨与警报**：雨声是底噪；搬货触发警报后，红光与音效同时改变场景状态。

---

## 6. 数据结构

```text
DialogueNode { speaker, portrait, text, next, options[], event }
DialogueOption { text, target }
Dialogue { nodes[], completeEvent, cinematic }
DialogueEvent {
    NONE, SIDE_ACCEPT, SIDE_DECLINE, EPILOGUE_ACCEPT, EPILOGUE_WAIT,
    REPAIR_JUKEBOX
}
```

规则：

1. `next == -1` 且无选项时，`MakeDialogue` 自动串到下一节点；最后一个节点用 `-1` 表示结束。
2. 选项的 `target` 是节点索引，必须落在 `nodes` 范围内（`UnitTests` 会校验）。
3. 事件在进入节点时挂起，由 `GameApp::UpdateDialogue` / `HandleDialogueFinished` 统一派发。

---

## 7. 待扩展（不阻塞 Demo）

- 小帅视角的“货为什么会在铁港丢”的短支线。
- 东子的进货渠道，用作第二个商店界面。
- 公司区远景的一镜头（不做可玩区域）。
