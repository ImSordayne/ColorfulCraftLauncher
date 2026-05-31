# ColorfulCraftLauncher 插件开发文档

---

## 大纲

[开发前请阅读](#开发前请阅读)
[插件编写指南](#插件编写指南)

## 开发前请阅读

如果您希望为 ColorfulCraftLauncher 编写插件, 请保证您的插件遵寻了以下结构:
插件目录/
    |-plugin.json (插件信息)
    |-icon.png (或icon.svg, 可选, 可包含在 plugin.json 的 icon 字段中, 详细介绍请查看[插件编写指南](#插件编写指南))
    |-README.md (可选, 插件简介, 可包含在 plugin.json 的"synapsis"字段中)
   ...(其他文件)

如果您将其打包成了插件包文件(.zip格式), 请注意以下几点:
    1. 请确保您所编写的插件的所有文件(plugin.json, icon.png等)存在于压缩文件的根目录, 有的压缩软件会自动为压缩文件多创建一层目录, 这会导致ColorfulCraftLauncher无法正确识别您的插件包;
    2. 如果您希望插件被更多的人看到, 请在[ColorfulCraftLauncher插件商城](https://github.com/ImSordayne/ColorfulCraftLauncher-Plugin-Store)上提交Issues或向作者的邮箱(<455248805@qq.com>)发送信息。

## 插件编写指南
