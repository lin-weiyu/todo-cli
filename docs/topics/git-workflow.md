# Git 工作流：分支、提交卫生、Pull Request、合并

> 主题：Git 版本控制 / GitHub 协作 / 提交卫生

## 1. Git 的三个区域（核心心智模型）

Git 不是"保存文件"，而是维护三个区域：

```text
工作区 working tree ──git add──▶ 暂存区 staging ──git commit──▶ 仓库 commit
  你正在改的文件                这次要提交哪些             已保存的历史快照
```

- **工作区**：你磁盘上正在编辑的文件。
- **暂存区**：`git add` 之后，"这次提交要包含哪些改动"的清单。
- **仓库**：`git commit` 之后，形成一条不可变的历史快照。

常用命令：

- `git status` —— 看三个区域各自的状态（改了 / 已暂存 / 未跟踪）。
- `git diff` —— 看工作区相对暂存区的具体改动；`git diff --cached` 看暂存区相对上一次提交。
- `git log --oneline --graph` —— 看提交历史的分支图。

## 2. 提交卫生（最常踩的坑）

- **原子提交**：一个 commit = 一个逻辑单元（一个功能 / 一个修复），不要"攒一堆改动成一个 commit"。
- **不提交红色状态**：每个 commit 应让仓库处于"能编译 + 测试通过"的状态。TDD 的 Red 是本地临时的，只提交 Green。
- **commit message 诚实**：消息准确反映代码实际做了什么，不用 `update`/`fix` 这种空话。

推荐 Conventional Commits 前缀：

| 前缀 | 含义 |
|------|------|
| `feat:` | 新功能 |
| `fix:` | 修 bug |
| `test:` | 加测试 |
| `docs:` | 文档 |
| `refactor:` | 重构（不改行为） |

示例：`feat: 实现 AttachmentManager::attach 的元数据+文件编排与失败回滚`

## 3. 分支模型

- **main**：稳定、可发布，不直接在 main 上开发。
- **feature/xxx**：每个功能 / 修复一条分支，开发并测试通过后再合回 main。

```sh
git checkout -b feature/attachments   # 从 main 拉一条功能分支
# ... 在分支上 add / commit ...
```

## 4. GitHub 协作流程（分支 → PR → 合并）

```sh
git push -u origin feature/attachments   # 把分支推到 GitHub
# 在 GitHub 上点 "New Pull Request"：base=main ← compare=feature/attachments
# 等 CI 跑绿 + 他人 review → 通过后 Merge → 删除远程分支
```

- **Pull Request（PR）**：合并前的「评审 + 讨论」入口，CI 也会在 PR 上再跑一遍测试。
- 合并后本地同步：

```sh
git checkout main
git pull
git branch -d feature/attachments   # 删除本地已合并的分支
```

## 5. 同步与合并策略

- `git pull` = `git fetch`（拉远程更新）+ `git merge`（合并到当前分支）。
- **merge**：保留分支历史，产生 merge commit（本项目现在用的，见 PR #12）。
- **rebase**：把分支"搬到" main 最新提交之上，历史更线性，但会改写历史——**不要在已共享/已推送的分支上 rebase**。

## 6. 回退与暂存

- `git checkout -- <file>`：丢弃工作区单个文件的改动（危险，未提交改动会丢）。
- `git reset --soft/--mixed/--hard <commit>`：移动 HEAD；`--hard` 会丢工作区改动（最危险，慎用）。
- `git revert <commit>`：生成一个"反向"提交来撤销，不改写历史（推荐）。
- `git stash`：把未提交改动暂存，切分支干别的，再 `git stash pop` 取回。

## 你项目里的体现

- 提交图里 `feature/AttachmentFileStore` → PR #12 合入 main，是标准的分支 + PR 流程。
- 教训：曾把「空壳 + 失败测试」的红色状态直接 commit（`bf0ff0f`），违反"不提交红色状态"——用后续的绿提交补正，不改写历史。

## 进一步学习资源

- [Conventional Commits](https://www.conventionalcommits.org/) —— commit message 规范。
- Pro Git（中文版）—— 系统学 Git 的经典。
