# 仓库与 Git（Rules · Repository & Git）

Last-Modified: 2026-12-06T10:10:00+08:00

范围：提交身份、分支、提交颗粒度、推送、临时文件、敏感信息。

## R-GIT-001（MUST）提交身份仅在本工作区生效

```text
user.name  = DeepSeek-V4.1-Flash
user.email = <>
```

- 禁止修改全局 Git 配置；本工作区额外设置：`core.autocrlf = false`、`core.eol = lf`。

## R-GIT-002（MUST）分支约定

- 当前开发分支：`fish_experiment`。
- 历史分支（`fish-dev`、`dev`、`main` 等）只作参考，不擅自改写。

## R-GIT-003（MUST）按节点提交

- 一个提交只解决一个可说明的功能/修复/文档节点；不提交半成品。
- 行为变化与对应的 `Documents/Design_Features/*.md`、`ChangesLog.md`、`Documents/README.md` 状态尽量同一提交。
- 提交信息用简洁中文，说明“改了什么 + 为什么”；多行信息写入 `Temp/` 的 UTF-8 文件后用
  `git commit -F <文件>` 提交。

## R-GIT-004（MUST）未经要求不推送

- 提交只在本地；除非用户明确要求，不执行 `git push`。
- 推送前先确认远端分支状态，不擅自改写他人分支。

## R-GIT-005（MUST）临时文件只放 `Temp/`

- 探针、截图、日志、脚本、备份一律放 `Temp/`（已忽略）。
- 构建产物在 `Build/`、`Tools/<工具>/Build/`，不入库。
- 不把测试输出写到仓库根目录或 `Documents/`。

## R-GIT-006（MUST）提交前检查工作区

- `git status` 必须干净可解释：`Build/`、`Temp/`、`*.o`、`*.exe` 不得入库。
- 发现提交含敏感信息或隐私路径，立即在下一提交中移除并登记到 `Documents/Rules/ChangesLog.md`。

验证：`git status --short`、`git log --oneline -5`、`git show --stat`。
