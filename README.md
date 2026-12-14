# 图书馆借阅管理系统

《面向对象程序设计（C++）》设计报告 2 项目代码。在前期多文件工程基础上，用**组合、依赖、继承与多态、vector 类模板、文件输入输出流**实现一个可持久化的小型借阅系统。

## 功能

| 模块 | 内容 |
| --- | --- |
| 借阅人管理 | 学生 / 教师两类借阅人的注册、修改、注销与登录验证 |
| 馆藏管理 | 图书、杂志、电子资源的添加与删除、藏量增减、按书名检索、详情查看 |
| 借还业务 | 逾期拦截、重复借阅校验、额度校验、可借副本扣减与归还回补 |
| 统计查询 | 借阅流水、个人在借清单、逾期名单、馆藏与借阅统计 |
| 数据持久化 | 馆藏、借阅人、借阅流水分文件保存，借还成功后立即写盘 |

## 目录结构

```
LibrarySystem/
├─ include/                 头文件
│  ├─ book/                 Resource（抽象基类）、Book、Magazine、EBook
│  ├─ reader/               Reader（抽象基类）、Student、Teacher、BorrowRecord
│  └─ library/              Library（组合三容器）、ConsoleApp、Common
├─ src/                     对应实现，入口 main.cpp
├─ data/                    运行时数据（首次启动自动生成，不纳入版本控制）
│  ├─ resources.txt         一行一条资源，行首类型标签 + 竖线分隔
│  ├─ readers.txt
│  └─ records.txt
├─ LibrarySystem.sln        VS2022 解决方案
├─ LibrarySystem.vcxproj    工程文件
├─ build.bat                不依赖 vcvars 的命令行编译脚本
├─ LibrarySystem-ClassDiagram.puml/.png    类图（PlantUML）
├─ LibrarySystem-borrowFlow.puml/.png      借阅流程流程图（PlantUML）
└─ tools/                   PlantUML 渲染、类图与代码册生成脚本
```

## 编译与运行

**方式一：Visual Studio 2022**

打开 `LibrarySystem.sln`，配置选 `Debug | x64`，按 `Ctrl+F5` 生成并运行。

**方式二：命令行**

```bat
build.bat
build\LibrarySystem.exe
```

`build.bat` 里写死了本机的 VS 与 Windows SDK 路径（`VSDIR`、`SDKROOT`），换机器编译前需要按实际安装位置修改。

## 首次运行

`data/` 下三个 txt 同时不存在时，程序调用 `seed()` 生成一套演示数据（含一本逾期未还的借阅记录，便于验证逾期拦截）。想回到初始状态，删掉这三个文件重新运行即可。

管理员账号：`admin` / `admin`；演示借阅人：`2023001` 张伟（有逾期）、`2023002` 李思思。

## 关键设计

- **抽象基类 + 虚函数**：`Resource` 声明 7 个纯虚函数（`typeName` / `showInfo` / `serialize` 等）与 6 个普通虚函数（`canBorrow` / `takeOne` / `giveOne` / `hasDueDate` / `supportsCopies`），派生类通过 vtable 完成动态绑定。
- **容器存指针**：`vector<Resource*>`。存值会发生对象切片，派生类属性与虚函数分派全部丢失；`Resource` 本身是抽象类也无法实例化。
- **组合 vs 依赖**：`Library` 以三个 vector 成员构成组合关系，析构时逐个 `delete`、拷贝构造与赋值 `=delete`；`Reader::borrow(Resource&, const Date&, BorrowRecord&)` 以形参表达依赖。
- **持久化双向通道**：存对象用虚函数 `serialize()`（对象已存在，能按真实类型输出）；读对象必须用静态工厂 `fromLine()`（此刻对象还不存在、没有虚函数表，只能按行首类型标签 `new` 出对应派生类）。
- **借阅四道校验**：逾期拦截 → 重复借阅 → 额度上限 → 库存，顺序固定，逾期优先于其余检查。
