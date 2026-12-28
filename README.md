## 中文说明

sqlite-gui 是一款轻量级的 Windows [SQLite](https://www.sqlite.org/index.html) 数据库编辑器，使用 C++ / MinGW-w64 / WinAPI 编写，无需安装。

**中文界面支持**：本版本新增中英双语切换功能。

- 菜单：**? → Language → Auto / English / 中文**
- `Auto`（默认）会根据 Windows 系统界面语言自动选择；简体中文系统默认显示中文，其他系统显示英文
- 语言选择保存在 `prefs.sqlite` 的 `language` 项中（0 = 自动，1 = 英文，2 = 中文）
- 翻译文件位于 `lang/zh_CN.json`（UTF-8 格式），同时已内嵌到可执行文件中；修改外部文件即可自定义译文，无需重新编译
- 切换语言后菜单立即更新，部分已打开的窗口需重启程序后生效

**自行编译**：使用 MinGW-w64（`g++` + `windres`）或 Code::Blocks 打开 `sqlite-gui.cbp` 编译，构建时需启用 `-DUNICODE -D_UNICODE`。仓库的 GitHub Actions 会自动构建 x64 / x32 版本并在 Actions 页面提供下载。

---

sqlite-gui is a lightweight [SQLite](https://www.sqlite.org/index.html) editor for Windows powered by C++/mingw64/WinAPI.<br>
Small, simple, [powerfull](https://youtu.be/lctkqWD7HTk), fast, free.

|[**Download the latest version**](https://github.com/little-brother/sqlite-gui/releases/latest)|
|-------------------------------------------------------------------------------------------|


![View](resources/demo.webp)


### Features
* Syntax highlighting and code completion
* Edit multiple tables at the same time
* Colorized data grid
* Store an execution history and user scripts
* [AI Assistance](https://github.com/little-brother/sqlite-gui/wiki#ai-assistance)
* Export/Import data
* Database comparison
* Search text in the whole database
* Data generator
* [Add-ons](https://github.com/little-brother/sqlite-gui/wiki#add-ons)
* [Cross-database queries](https://github.com/little-brother/sqlite-gui/wiki#cross-database-queries) (odbc-extension is required)
* [Quick data references](https://github.com/little-brother/sqlite-gui/wiki#quick-references)
* [Terminal mode](https://raw.githubusercontent.com/little-brother/sqlite-gui/master/resources/terminal.webp)
* [Charts](https://github.com/little-brother/sqlite-gui/wiki#charts)
* [Query parameters](https://github.com/little-brother/sqlite-gui/wiki#query-parameters)
* [Query shortcuts](https://github.com/little-brother/sqlite-gui/wiki#query-shortcuts)
* [Custom functions](https://github.com/little-brother/sqlite-gui/wiki#custom-functions)
* [Jinja scripting](https://github.com/little-brother/sqlite-gui/wiki#jinja-scripting)
* [Built-in REST API web server](https://github.com/little-brother/sqlite-gui/wiki#rest-api-web-server)
* Does not require installation

Need a much simpler tool? Try [sqlite-x](https://github.com/little-brother/sqlite-x)!

If you like the project, press the like-button on [AlternativeTo](https://alternativeto.net/software/sqlite-gui/about) or rate the app on [Softpedia](https://www.softpedia.com/get/Internet/Servers/Database-Utils/SQLite-GUI-LB.shtml) to support it.<br>
If you have any problems, comments or suggestions, check [Wiki](https://github.com/little-brother/sqlite-gui/wiki), create [issue](https://github.com/little-brother/sqlite-gui/issues) or just let me know <a href="mailto:lb.im@yandex.ru?subject=sqlite-gui">lb.im@yandex.ru</a>.