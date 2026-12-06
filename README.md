# QuickVote

QuickVote 是课堂投票工具：几秒钟建好一个投票，学生现场投票，结果实时统计。适合课堂表决、意见收集、快速小测等场景。

## 主要功能

- **创建投票**：填写标题、说明与选项；支持单选或多选，并可限制最多可选数量。
- **投票规则**：可设置匿名投票、是否允许修改选票、投票期间是否公开结果，以及截止时间。
- **现场投票**：在“投票”页选择选项即可提交；可记住上次填写的投票人姓名，也可设置为点击即提交。
- **管理**：查看、编辑、复制、删除投票，提前结束投票或重置选票。
- **结果统计**：按“不显示票数 / 数字票数 / 正字计票”展示，选项可横排或网格显示。
- **导入与导出**：投票定义可保存为 JSON 文件，便于备份或在其他设备上使用。
- **默认设置**：可预设默认匿名、默认多选、默认公开结果等，创建新投票时自动套用。

## 快速开始

1. 运行 `WidgetExplorer.exe`。
2. 在“管理”页新建投票，设置选项与规则。
3. 切到“投票”页进行现场投票。
4. 在“结果”页查看统计；侧边栏底部为“设置”和“关于”。

## 许可证

本项目采用 LGPLv3 许可证，详情参见 [LICENSE](LICENSE) 与 [LICENSE.LESSER](LICENSE.LESSER) 文件。

第三方许可证：

- WECore: [Apache License 2.0](licenses/Apache-2.0.txt)
- WidgetExplorer: [Apache License 2.0](licenses/Apache-2.0.txt)
- Qt: [LGPLv3 许可证](licenses/LGPL-3.0.txt)、[GPLv3 许可证](licenses/GPL-3.0.txt)
- JhengJiSong 字体: [SIL Open Font License 1.1](licenses/OFL-1.1.txt)
